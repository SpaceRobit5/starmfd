#include "grpcclient.h"

#include <QUrl>
#include <cstring>
#include <nghttp2/nghttp2.h>

namespace {

constexpr int kConnectTimeoutMs = 5000;
constexpr int kMaxPassphraseLen = 128;
constexpr uint32_t kMaxGrpcFrameBytes = 4 * 1024 * 1024;

nghttp2_nv makeNv(const char *name, const QByteArray &value, uint8_t flags = NGHTTP2_NV_FLAG_NONE) {
    return nghttp2_nv{
        reinterpret_cast<uint8_t *>(const_cast<char *>(name)),
        reinterpret_cast<uint8_t *>(const_cast<char *>(value.constData())),
        std::strlen(name),
        static_cast<size_t>(value.size()),
        flags,
    };
}

} // namespace

GrpcTelemetryClient::GrpcTelemetryClient(QObject *parent)
    : QObject(parent) {
    m_connectTimeout.setSingleShot(true);
    m_connectTimeout.setInterval(kConnectTimeoutMs);

    connect(&m_connectTimeout, &QTimer::timeout, this, [this] {
        teardown(true, Status::DeadlineExceeded, tr("Connection timed out"));
    });

    connect(&m_socket, &QTcpSocket::connected, this, [this] {
        m_connectTimeout.stop();
        // TCP keepalive detects a dead game process even when the main menu sends no frames.
        m_socket.setSocketOption(QAbstractSocket::KeepAliveOption, 1);
        m_socket.setSocketOption(QAbstractSocket::LowDelayOption, 1);
        startHttp2Session();
    });

    connect(&m_socket, &QTcpSocket::readyRead, this, [this] {
        if (!m_session)
            return;
        const QByteArray chunk = m_socket.readAll();
        if (chunk.isEmpty())
            return;
        const ssize_t consumed = nghttp2_session_mem_recv(
            m_session, reinterpret_cast<const uint8_t *>(chunk.constData()), static_cast<size_t>(chunk.size()));
        if (consumed < 0) {
            teardown(true, Status::Internal,
                     tr("HTTP/2 protocol error: %1").arg(QString::fromLatin1(nghttp2_strerror(static_cast<int>(consumed)))));
            return;
        }
        flushSend();
    });

    connect(&m_socket, &QTcpSocket::disconnected, this, [this] {
        if (!m_active)
            return;
        const Status st = m_grpcStatus >= 0 ? static_cast<Status>(m_grpcStatus) : Status::Unavailable;
        const QString msg = !m_grpcMessage.isEmpty() ? m_grpcMessage : tr("Telemetry connection closed");
        teardown(true, st, msg);
    });

    connect(&m_socket, &QAbstractSocket::errorOccurred, this, [this](QAbstractSocket::SocketError err) {
        if (!m_active || err == QAbstractSocket::RemoteHostClosedError)
            return;
        teardown(true, Status::Unavailable, m_socket.errorString());
    });
}

GrpcTelemetryClient::~GrpcTelemetryClient() {
    teardown(false, Status::Cancelled, {});
}

bool GrpcTelemetryClient::parseEndpoint(const QString &endpoint, QString *host, quint16 *port) {
    QString trimmed = endpoint.trimmed();
    if (trimmed.isEmpty())
        return false;
    if (!trimmed.contains("://"))
        trimmed.prepend("http://");
    const QUrl url(trimmed);
    if (!url.isValid() || (url.scheme() != "http" && url.scheme() != "https") || url.host().isEmpty())
        return false;
    const int p = url.port(2942);
    if (p < 1 || p > 65535)
        return false;
    if (host)
        *host = url.host();
    if (port)
        *port = static_cast<quint16>(p);
    return true;
}

bool GrpcTelemetryClient::validatePassphrase(const QString &raw, QString *trimmed, QString *error) {
    const QString t = raw.trimmed();
    if (trimmed)
        *trimmed = t;
    if (t.isEmpty())
        return true;
    const QByteArray bytes = t.toUtf8();
    if (bytes.size() > kMaxPassphraseLen) {
        if (error)
            *error = tr("Passphrase is longer than 128 characters");
        return false;
    }
    for (unsigned char c : bytes) {
        if (c < 0x20 || c > 0x7E) {
            if (error)
                *error = tr("Passphrase may contain only printable ASCII characters");
            return false;
        }
    }
    return true;
}

void GrpcTelemetryClient::connectToService(const QString &endpoint, const QString &passphrase) {
    teardown(false, Status::Cancelled, {});

    if (!parseEndpoint(endpoint, &m_host, &m_port)) {
        emit streamClosed(Status::InvalidArgument, tr("Invalid endpoint address"));
        return;
    }

    QString cleanPass;
    QString passError;
    if (!validatePassphrase(passphrase, &cleanPass, &passError)) {
        emit streamClosed(Status::InvalidArgument, passError);
        return;
    }

    m_authHeader = cleanPass.isEmpty() ? QByteArray() : ("Bearer " + cleanPass.toUtf8());
    m_active = true;
    m_streamNotified = false;
    m_httpStatus = 0;
    m_grpcStatus = -1;
    m_grpcMessage.clear();
    m_grpcBuffer.clear();

    m_connectTimeout.start();
    m_socket.connectToHost(m_host, m_port);
}

void GrpcTelemetryClient::disconnectFromService() {
    teardown(false, Status::Cancelled, {});
}

void GrpcTelemetryClient::startHttp2Session() {
    nghttp2_session_callbacks *cbs = nullptr;
    if (nghttp2_session_callbacks_new(&cbs) != 0) {
        teardown(true, Status::Internal, tr("Could not initialize HTTP/2 callbacks"));
        return;
    }
    nghttp2_session_callbacks_set_send_callback(cbs, onSendCallback);
    nghttp2_session_callbacks_set_on_header_callback(
        cbs, reinterpret_cast<nghttp2_on_header_callback>(onHeaderCallback));
    nghttp2_session_callbacks_set_on_data_chunk_recv_callback(cbs, onDataChunkCallback);
    nghttp2_session_callbacks_set_on_stream_close_callback(cbs, onStreamCloseCallback);

    const int rc = nghttp2_session_client_new(&m_session, cbs, this);
    nghttp2_session_callbacks_del(cbs);
    if (rc != 0 || !m_session) {
        teardown(true, Status::Internal, tr("Could not create HTTP/2 session"));
        return;
    }

    const nghttp2_settings_entry settings[] = {
        {NGHTTP2_SETTINGS_ENABLE_PUSH, 0},
        {NGHTTP2_SETTINGS_INITIAL_WINDOW_SIZE, 1 << 20},
    };
    nghttp2_submit_settings(m_session, NGHTTP2_FLAG_NONE, settings, sizeof(settings) / sizeof(settings[0]));

    // Empty TelemetryStreamRequest framed for gRPC: 1 byte compression flag (0) + 4 byte big-endian length (0).
    m_requestBody = QByteArray(5, '\0');
    m_requestOffset = 0;

    const QByteArray method = "POST";
    const QByteArray scheme = "http";
    const QByteArray path = "/sc.game.telemetry.v1.GameTelemetryService/TelemetryStream";
    const QByteArray authority = QString("%1:%2").arg(m_host).arg(m_port).toUtf8();
    const QByteArray contentType = "application/grpc";
    const QByteArray te = "trailers";
    const QByteArray userAgent = "starmfd/0.1.0";

    QVector<nghttp2_nv> headers;
    headers.append(makeNv(":method", method));
    headers.append(makeNv(":scheme", scheme));
    headers.append(makeNv(":path", path));
    headers.append(makeNv(":authority", authority));
    headers.append(makeNv("content-type", contentType));
    headers.append(makeNv("te", te));
    headers.append(makeNv("user-agent", userAgent));
    if (!m_authHeader.isEmpty())
        headers.append(makeNv("authorization", m_authHeader, NGHTTP2_NV_FLAG_NO_INDEX));

    nghttp2_data_provider provider{};
    provider.source.ptr = this;
    provider.read_callback = reinterpret_cast<nghttp2_data_source_read_callback>(onRequestBodyRead);

    m_streamId = nghttp2_submit_request(m_session, nullptr, headers.constData(),
                                        static_cast<size_t>(headers.size()), &provider, this);
    if (m_streamId < 0) {
        teardown(true, Status::Internal, tr("Could not open gRPC stream"));
        return;
    }

    // Per CIG SDK guidance: socket-up + HTTP/2 stream submitted means connected;
    // the main menu may send frames slowly or pause them.
    m_streamNotified = true;
    emit streamOpened();
    flushSend();
}

void GrpcTelemetryClient::flushSend() {
    if (!m_session || m_socket.state() != QAbstractSocket::ConnectedState)
        return;
    const int rc = nghttp2_session_send(m_session);
    if (rc != 0) {
        teardown(true, Status::Internal,
                 tr("HTTP/2 send error: %1").arg(QString::fromLatin1(nghttp2_strerror(rc))));
    }
}

void GrpcTelemetryClient::processGrpcBuffer() {
    while (m_grpcBuffer.size() >= 5) {
        const auto *b = reinterpret_cast<const uint8_t *>(m_grpcBuffer.constData());
        const uint8_t compressed = b[0];
        const uint32_t length = (static_cast<uint32_t>(b[1]) << 24)
                                | (static_cast<uint32_t>(b[2]) << 16)
                                | (static_cast<uint32_t>(b[3]) << 8)
                                | static_cast<uint32_t>(b[4]);
        if (compressed != 0 || length > kMaxGrpcFrameBytes) {
            teardown(true, Status::Internal, tr("Unsupported or oversized telemetry frame"));
            return;
        }
        if (static_cast<uint32_t>(m_grpcBuffer.size() - 5) < length)
            return;
        const QByteArray payload = m_grpcBuffer.mid(5, static_cast<qsizetype>(length));
        m_grpcBuffer.remove(0, 5 + static_cast<qsizetype>(length));
        emit frameReceived(payload);
    }
}

void GrpcTelemetryClient::teardown(bool emitClosed, Status status, const QString &message) {
    const bool wasActive = m_active;
    m_active = false;
    m_connectTimeout.stop();
    if (m_session) {
        nghttp2_session_del(m_session);
        m_session = nullptr;
    }
    m_streamId = -1;
    m_grpcBuffer.clear();
    if (m_socket.state() != QAbstractSocket::UnconnectedState)
        m_socket.abort();
    if (emitClosed && wasActive)
        emit streamClosed(status, message);
}

ssize_t GrpcTelemetryClient::onSendCallback(nghttp2_session *, const uint8_t *data, size_t length, int, void *userData) {
    auto *self = static_cast<GrpcTelemetryClient *>(userData);
    if (self->m_socket.state() != QAbstractSocket::ConnectedState)
        return NGHTTP2_ERR_CALLBACK_FAILURE;
    const qint64 written = self->m_socket.write(reinterpret_cast<const char *>(data), static_cast<qint64>(length));
    if (written < 0)
        return NGHTTP2_ERR_CALLBACK_FAILURE;
    return static_cast<ssize_t>(written);
}

int GrpcTelemetryClient::onHeaderCallback(nghttp2_session *, const void *framePtr, const uint8_t *name, size_t namelen,
                                          const uint8_t *value, size_t valuelen, uint8_t, void *userData) {
    auto *self = static_cast<GrpcTelemetryClient *>(userData);
    const auto *frame = static_cast<const nghttp2_frame *>(framePtr);
    if (frame->hd.stream_id != self->m_streamId)
        return 0;

    const QByteArray key(reinterpret_cast<const char *>(name), static_cast<qsizetype>(namelen));
    const QByteArray val(reinterpret_cast<const char *>(value), static_cast<qsizetype>(valuelen));
    if (key == ":status") {
        self->m_httpStatus = val.toInt();
    } else if (key == "grpc-status") {
        bool ok = false;
        const int code = val.toInt(&ok);
        if (ok)
            self->m_grpcStatus = code;
    } else if (key == "grpc-message") {
        self->m_grpcMessage = QUrl::fromPercentEncoding(val);
    }
    return 0;
}

int GrpcTelemetryClient::onDataChunkCallback(nghttp2_session *, uint8_t, int32_t streamId, const uint8_t *data,
                                             size_t len, void *userData) {
    auto *self = static_cast<GrpcTelemetryClient *>(userData);
    if (streamId != self->m_streamId)
        return 0;
    self->m_grpcBuffer.append(reinterpret_cast<const char *>(data), static_cast<qsizetype>(len));
    self->processGrpcBuffer();
    return 0;
}

int GrpcTelemetryClient::onStreamCloseCallback(nghttp2_session *, int32_t streamId, uint32_t errorCode, void *userData) {
    auto *self = static_cast<GrpcTelemetryClient *>(userData);
    if (streamId != self->m_streamId || !self->m_active)
        return 0;
    Status st = Status::Unknown;
    if (self->m_grpcStatus >= 0) {
        st = static_cast<Status>(self->m_grpcStatus);
    } else if (errorCode == NGHTTP2_NO_ERROR) {
        st = Status::Ok;
    } else if (self->m_httpStatus == 401) {
        st = Status::Unauthenticated;
    } else {
        st = Status::Unavailable;
    }
    QString msg = self->m_grpcMessage;
    if (msg.isEmpty() && errorCode != NGHTTP2_NO_ERROR)
        msg = tr("Stream reset (%1)").arg(errorCode);
    // Defer teardown out of the nghttp2 callback stack so nghttp2_session_mem_recv returns safely.
    QMetaObject::invokeMethod(self, [self, st, msg] {
        self->teardown(true, st, msg);
    }, Qt::QueuedConnection);
    return 0;
}

ssize_t GrpcTelemetryClient::onRequestBodyRead(nghttp2_session *, int32_t, uint8_t *buf, size_t length,
                                               uint32_t *dataFlags, void *source, void *) {
    auto *self = static_cast<GrpcTelemetryClient *>(static_cast<nghttp2_data_source *>(source)->ptr);
    const qsizetype remaining = self->m_requestBody.size() - self->m_requestOffset;
    const qsizetype toCopy = std::min<qsizetype>(remaining, static_cast<qsizetype>(length));
    if (toCopy > 0) {
        std::memcpy(buf, self->m_requestBody.constData() + self->m_requestOffset, static_cast<size_t>(toCopy));
        self->m_requestOffset += toCopy;
    }
    if (self->m_requestOffset >= self->m_requestBody.size())
        *dataFlags |= NGHTTP2_DATA_FLAG_EOF;
    return static_cast<ssize_t>(toCopy);
}
