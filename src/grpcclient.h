#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QTimer>

struct nghttp2_session;

// Async HTTP/2 gRPC streaming client for Star Citizen's local
// sc.game.telemetry.v1.GameTelemetryService/TelemetryStream RPC.
// Runs entirely on Qt's event loop via QTcpSocket + libnghttp2 (no polling or blocking).
class GrpcTelemetryClient : public QObject {
    Q_OBJECT

public:
    enum class Status {
        Ok = 0,
        Cancelled = 1,
        Unknown = 2,
        InvalidArgument = 3,
        DeadlineExceeded = 4,
        NotFound = 5,
        PermissionDenied = 7,
        ResourceExhausted = 8,
        Unimplemented = 12,
        Internal = 13,
        Unavailable = 14,
        Unauthenticated = 16,
    };
    Q_ENUM(Status)

    explicit GrpcTelemetryClient(QObject *parent = nullptr);
    ~GrpcTelemetryClient() override;

    // Parses an endpoint like "127.0.0.1:2942" or "http://127.0.0.1:2942".
    static bool parseEndpoint(const QString &endpoint, QString *host, quint16 *port);

    // Validates a pasted passphrase per CIG's Telemetry API rules:
    // trimmed, up to 128 bytes of printable ASCII (0x20..0x7E).
    static bool validatePassphrase(const QString &raw, QString *trimmed, QString *error);

    void connectToService(const QString &endpoint, const QString &passphrase);
    void disconnectFromService();
    bool isActive() const { return m_active; }

signals:
    void streamOpened();
    void frameReceived(const QByteArray &protobufPayload);
    void streamClosed(GrpcTelemetryClient::Status status, const QString &message);

private:
    void startHttp2Session();
    void flushSend();
    void processGrpcBuffer();
    void teardown(bool emitClosed, Status status, const QString &message);

    // nghttp2 callbacks.
    static ssize_t onSendCallback(nghttp2_session *session, const uint8_t *data, size_t length, int flags, void *userData);
    static int onHeaderCallback(nghttp2_session *session, const void *frame, const uint8_t *name, size_t namelen,
                                const uint8_t *value, size_t valuelen, uint8_t flags, void *userData);
    static int onDataChunkCallback(nghttp2_session *session, uint8_t flags, int32_t streamId, const uint8_t *data,
                                   size_t len, void *userData);
    static int onStreamCloseCallback(nghttp2_session *session, int32_t streamId, uint32_t errorCode, void *userData);
    static ssize_t onRequestBodyRead(nghttp2_session *session, int32_t streamId, uint8_t *buf, size_t length,
                                     uint32_t *dataFlags, void *source, void *userData);

    QTcpSocket m_socket;
    QTimer m_connectTimeout;
    nghttp2_session *m_session = nullptr;
    int32_t m_streamId = -1;
    bool m_active = false;
    bool m_streamNotified = false;
    QString m_host;
    quint16 m_port = 2942;
    QByteArray m_authHeader;
    QByteArray m_requestBody;
    qsizetype m_requestOffset = 0;
    QByteArray m_grpcBuffer;
    int m_httpStatus = 0;
    int m_grpcStatus = -1;
    QString m_grpcMessage;
};
