#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>
#include <cstring>
#include <nghttp2/nghttp2.h>

#include "backend.h"
#include "grpcclient.h"
#include "scproto.h"
#include "theme.h"
#include "translator.h"

namespace {

bool write(const QString &path, const QByteArray &contents) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(contents) == contents.size();
}

int lines(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll().count('\n') : 0;
}

QQuickItem *item(QQuickItem *from, const QString &name) {
    for (auto *child : from->childItems()) {
        if (child->objectName() == name)
            return child;
        if (auto *found = item(child, name))
            return found;
    }
    return nullptr;
}

QString fakeHyprctl(const QString &directory) {
    const QString command = directory + "/hyprctl";
    write(command, "#!/bin/bash\necho >> '" + directory.toUtf8() + "/calls'\ncat '" + directory.toUtf8()
                       + "/response.json'\n");
    QFile::setPermissions(command, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return command;
}

QJsonObject readCatalog(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

QStringList placeholders(const QString &text) {
    static const QRegularExpression placeholder("%L?(?:[1-9][0-9]?|n)");
    QStringList found;
    for (auto it = placeholder.globalMatch(text); it.hasNext();)
        found << it.next().captured();
    found.sort();
    return found;
}

QMap<QString, bool> translatables(const QString &folder, QStringList *problems) {
    QMap<QString, bool> found;
    for (const QFileInfo &info : QDir(folder).entryInfoList({"*.qml", "*.js", "*.cpp", "*.h"}, QDir::Files)) {
        QFile file(info.filePath());
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString code = QString::fromUtf8(file.readAll());
        qsizetype i = 0;
        auto literal = [&](QString *text) {
            const QChar quote = code[i++];
            for (; i < code.size() && code[i] != quote; ++i) {
                if (code[i] == '\\' && i + 1 < code.size()) {
                    const QChar escaped = code[++i];
                    const int digits = escaped == 'u' ? 4 : escaped == 'x' ? 2 : 0;
                    bool hex = false;
                    const ushort unit = code.mid(i + 1, digits).toUShort(&hex, 16);
                    if (digits && hex) {
                        *text += QChar(unit);
                        i += digits;
                    } else {
                        *text += escaped == 'n' ? QChar('\n') : escaped == 't' ? QChar('\t') : escaped;
                    }
                } else {
                    *text += code[i];
                }
            }
            ++i;
        };
        auto skipSpace = [&] {
            while (i < code.size() && code[i].isSpace())
                ++i;
        };
        while (i < code.size()) {
            const QChar c = code[i];
            if (code.mid(i, 2) == "//") {
                i = code.indexOf('\n', i);
                if (i < 0)
                    break;
            } else if (code.mid(i, 2) == "/*") {
                i = code.indexOf("*/", i + 2);
                if (i < 0)
                    break;
                i += 2;
            } else if (c == '"' || c == '\'') {
                QString skipped;
                literal(&skipped);
            } else if (c.isLetter() || c == '_') {
                const qsizetype start = i;
                while (i < code.size() && (code[i].isLetterOrNumber() || code[i] == '_'))
                    ++i;
                const QString word = code.mid(start, i - start);
                skipSpace();
                if ((word != "qsTr" && word != "tr") || i >= code.size() || code[i] != '(')
                    continue;
                ++i;
                skipSpace();
                if (i >= code.size() || (code[i] != '"' && code[i] != '\'')) {
                    *problems << info.fileName() + ": not a literal: " + code.mid(start, 40);
                    continue;
                }
                QString text;
                do {
                    literal(&text);
                    skipSpace();
                } while (i < code.size() && code[i] == '"');
                int depth = 0, commas = 0;
                while (i < code.size()) {
                    const QChar d = code[i];
                    if (d == '"' || d == '\'') {
                        QString skipped;
                        literal(&skipped);
                        continue;
                    }
                    if (d == '(' || d == '[' || d == '{')
                        ++depth;
                    else if ((d == ')' || d == ']' || d == '}') && depth-- == 0)
                        break;
                    else if (d == ',' && depth == 0)
                        ++commas;
                    ++i;
                }
                found[text] = found.value(text) || commas >= 2;
            } else {
                ++i;
            }
        }
    }
    return found;
}

// Real local HTTP/2 gRPC server for testing GrpcTelemetryClient end-to-end.
class FakeGrpcServer : public QObject {
public:
    QString expectedPassphrase;
    QByteArray responsePayload;
    QString receivedPath;
    QString receivedAuth;

    explicit FakeGrpcServer(QObject *parent = nullptr)
        : QObject(parent) {
        connect(&m_server, &QTcpServer::newConnection, this, &FakeGrpcServer::acceptClient);
    }

    ~FakeGrpcServer() override { cleanup(); }

    bool listen() { return m_server.listen(QHostAddress::LocalHost, 0); }
    quint16 port() const { return m_server.serverPort(); }

private:
    static nghttp2_nv nv(const char *k, const QByteArray &v) {
        return nghttp2_nv{
            reinterpret_cast<uint8_t *>(const_cast<char *>(k)),
            reinterpret_cast<uint8_t *>(const_cast<char *>(v.constData())),
            std::strlen(k),
            static_cast<size_t>(v.size()),
            NGHTTP2_NV_FLAG_NONE,
        };
    }

    void cleanup() {
        if (m_session) {
            nghttp2_session_del(m_session);
            m_session = nullptr;
        }
        if (m_sock) {
            m_sock->deleteLater();
            m_sock = nullptr;
        }
    }

    void acceptClient() {
        cleanup();
        m_sock = m_server.nextPendingConnection();
        m_streamBody.clear();
        m_bodyOffset = 0;
        receivedPath.clear();
        receivedAuth.clear();

        nghttp2_session_callbacks *cbs = nullptr;
        nghttp2_session_callbacks_new(&cbs);
        nghttp2_session_callbacks_set_send_callback(
            cbs, [](nghttp2_session *, const uint8_t *data, size_t len, int, void *ud) -> ssize_t {
                auto *self = static_cast<FakeGrpcServer *>(ud);
                return self->m_sock ? static_cast<ssize_t>(self->m_sock->write(reinterpret_cast<const char *>(data),
                                                                               static_cast<qint64>(len)))
                                    : static_cast<ssize_t>(NGHTTP2_ERR_CALLBACK_FAILURE);
            });
        nghttp2_session_callbacks_set_on_header_callback(
            cbs, [](nghttp2_session *, const nghttp2_frame *, const uint8_t *name, size_t nlen, const uint8_t *val,
                    size_t vlen, uint8_t, void *ud) -> int {
                auto *self = static_cast<FakeGrpcServer *>(ud);
                const QByteArray k(reinterpret_cast<const char *>(name), static_cast<qsizetype>(nlen));
                const QByteArray v(reinterpret_cast<const char *>(val), static_cast<qsizetype>(vlen));
                if (k == ":path")
                    self->receivedPath = QString::fromUtf8(v);
                else if (k == "authorization")
                    self->receivedAuth = QString::fromUtf8(v);
                return 0;
            });
        nghttp2_session_callbacks_set_on_frame_recv_callback(
            cbs, [](nghttp2_session *sess, const nghttp2_frame *frame, void *ud) -> int {
                auto *self = static_cast<FakeGrpcServer *>(ud);
                if (frame->hd.type == NGHTTP2_DATA && (frame->hd.flags & NGHTTP2_FLAG_END_STREAM)) {
                    const QByteArray status200 = "200";
                    const QByteArray ct = "application/grpc";
                    if (self->receivedAuth != "Bearer " + self->expectedPassphrase) {
                        const QByteArray gs = "16";
                        const QByteArray gm = "invalid%20passphrase";
                        nghttp2_nv hdrs[] = {
                            nv(":status", status200),
                            nv("content-type", ct),
                            nv("grpc-status", gs),
                            nv("grpc-message", gm),
                        };
                        nghttp2_submit_response(sess, frame->hd.stream_id, hdrs, 4, nullptr);
                        return 0;
                    }

                    // Frame protobuf payload as gRPC length-prefixed message.
                    const uint32_t len = static_cast<uint32_t>(self->responsePayload.size());
                    self->m_streamBody.clear();
                    self->m_streamBody.append('\0');
                    self->m_streamBody.append(static_cast<char>((len >> 24) & 0xFFu));
                    self->m_streamBody.append(static_cast<char>((len >> 16) & 0xFFu));
                    self->m_streamBody.append(static_cast<char>((len >> 8) & 0xFFu));
                    self->m_streamBody.append(static_cast<char>(len & 0xFFu));
                    self->m_streamBody.append(self->responsePayload);
                    self->m_bodyOffset = 0;

                    nghttp2_nv hdrs[] = {
                        nv(":status", status200),
                        nv("content-type", ct),
                    };
                    nghttp2_data_provider prd{};
                    prd.source.ptr = self;
                    prd.read_callback = [](nghttp2_session *, int32_t, uint8_t *buf, size_t length, uint32_t *flags,
                                           nghttp2_data_source *src, void *) -> ssize_t {
                        auto *s = static_cast<FakeGrpcServer *>(src->ptr);
                        const qsizetype rem = s->m_streamBody.size() - s->m_bodyOffset;
                        const qsizetype n = std::min<qsizetype>(rem, static_cast<qsizetype>(length));
                        if (n > 0) {
                            std::memcpy(buf, s->m_streamBody.constData() + s->m_bodyOffset, static_cast<size_t>(n));
                            s->m_bodyOffset += n;
                        }
                        if (s->m_bodyOffset >= s->m_streamBody.size())
                            *flags |= NGHTTP2_DATA_FLAG_EOF | NGHTTP2_DATA_FLAG_NO_END_STREAM;
                        return static_cast<ssize_t>(n);
                    };
                    nghttp2_submit_response(sess, frame->hd.stream_id, hdrs, 2, &prd);
                }
                return 0;
            });

        nghttp2_session_server_new(&m_session, cbs, this);
        nghttp2_session_callbacks_del(cbs);
        nghttp2_submit_settings(m_session, NGHTTP2_FLAG_NONE, nullptr, 0);
        nghttp2_session_send(m_session);

        connect(m_sock, &QTcpSocket::readyRead, this, [this] {
            if (!m_session || !m_sock)
                return;
            const QByteArray chunk = m_sock->readAll();
            nghttp2_session_mem_recv(m_session, reinterpret_cast<const uint8_t *>(chunk.constData()),
                                     static_cast<size_t>(chunk.size()));
            nghttp2_session_send(m_session);
        });
    }

    QTcpServer m_server;
    QTcpSocket *m_sock = nullptr;
    nghttp2_session *m_session = nullptr;
    QByteArray m_streamBody;
    qsizetype m_bodyOffset = 0;
};

} // namespace

class StarMFDTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() { QQuickStyle::setStyle("Material"); }

    void protobufRoundTripAllSubframes() {
        sc::TelemetryFrame src;
        src.header = {42, 1735400000000LL};
        src.game.state = sc::GameState::InGame;
        src.game.menuOpen = false;
        src.game.gameMode = "SC_Default";
        src.game.debug = sc::GameDebugInfo{
            68.5f, 14.6f, 8.1f, 6.4f, 11.2f,
            sc::VideoMemory{9800, 16384},
            sc::NetworkStats{31.0f, 0.2f, 150000, 40000},
            sc::ServerPerformance{29.8f, 30.0f, 38.0f, 2},
            1735400000000LL,
            QString("shard-1"),
            QString("pub-eu-02"),
        };

        sc::VehicleState v;
        v.name = "RSI Perseus";
        v.className = "RSI_Perseus";
        v.manufacturer = "Roberts Space Industries";
        v.type = sc::VehicleType::Spaceship;
        v.lightsEnabled = true;
        v.health = 0.87f;
        v.masterMode = sc::VehicleMasterModeState{sc::VehicleMasterMode::Scm, true};
        v.shields = sc::VehicleShields{0.75f, {0.5f, 0.8f, 0.85f, 0.85f}};
        v.power = sc::VehiclePowerState{true, true, true, true, true, false, true, true, true};
        v.annunciators = sc::VehicleAnnunciator{
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::MinorOn,
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal,
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::MajorFlashing,
            sc::AnnunciatorState::Nominal,
        };
        sc::VehicleFlight fl;
        fl.state.isLanded = false;
        fl.state.gear = sc::DeploymentState::Retracted;
        fl.settings.coupled = {true, false};
        fl.instruments.speed = 245.5f;
        fl.instruments.hydrogenFuel = 0.65f;
        fl.instruments.quantumFuel = 0.82f;
        fl.instruments.gMeter = sc::Gauge{2.4f, 5.1f};
        fl.instruments.boost = {true, 0.7f, 0.4f, false};
        fl.instruments.altitude = 12340.0f;
        fl.instruments.radarAltitude = 2100.0f;
        fl.instruments.verticalSpeedIndicator = -12.5f;
        fl.instruments.atmosphericDensity = 0.45f;
        fl.instruments.heading = 187.25f;
        v.flight = fl;
        v.quantumTravel = sc::VehicleQuantumTravel{
            sc::QuantumTravelState::Aligning, 0.8f, 0.45f,
            sc::LocationName{"orison", "Orison"}, 32.0f, 8.5e9,
        };
        src.vehicle = v;

        src.weapons = sc::WeaponsFrame{
            sc::WeaponsSettings{false, false, true, true, true, false, false, true},
            1, "Primary",
            {{"S7 Medusa", true, true, true}},
            {{sc::CountermeasureType::Decoy, 24}, {sc::CountermeasureType::Noise, 8}},
        };
        src.events = {sc::GameEventType::ActorEnterSeat};

        sc::ActorFrame a;
        a.state.locomotion = sc::LocomotionState::Seated;
        a.state.crewRole = sc::CrewRole::Pilot;
        a.state.playerName = "CMDR_TEST";
        a.state.uecBalance = 500000;
        a.state.crimeStat = 2;
        a.state.location = sc::ActorLocation{
            {{"stanton", "Stanton"}, {"crusader", "Crusader"}},
            sc::LocationName{"crusader_sec", "Crusader Security"},
            false,
        };
        a.state.trackedContract = sc::ActorContract{
            5, sc::ContractDetails{"c1", "Patrol Yela", "Crusader", "Scan wreck", 1, 3, 1735400600000LL},
        };
        a.vitals.health = {92.0f, 100.0f};
        a.vitals.oxygen = {98.0f, 100.0f};
        a.vitals.heartRate = 84.0f;
        a.environment = {19.5f, 0.02f, true};
        src.actor = a;

        const QByteArray wire = sc::encodeTelemetryFrame(src);
        const auto decoded = sc::decodeTelemetryFrame(wire);
        QVERIFY(decoded.has_value());
        QCOMPARE(decoded->header.sequence, uint64_t{42});
        QCOMPARE(decoded->game.state, sc::GameState::InGame);
        QVERIFY(decoded->vehicle.has_value());
        QCOMPARE(decoded->vehicle->name, QString("RSI Perseus"));
        QCOMPARE(decoded->vehicle->shields->faces.size(), 4);
        QVERIFY(std::abs(decoded->vehicle->shields->faces[0] - 0.5f) < 0.001f);
        QVERIFY(std::abs(decoded->vehicle->flight->instruments.speed - 245.5f) < 0.01f);
        QCOMPARE(decoded->vehicle->quantumTravel->destination->displayName, QString("Orison"));
        QCOMPARE(decoded->weapons->weapons.size(), 1);
        QCOMPARE(decoded->weapons->countermeasures.size(), 2);
        QCOMPARE(decoded->actor->state.crimeStat, uint32_t{2});
        QCOMPARE(decoded->actor->state.trackedContract->details->title, QString("Patrol Yela"));
        QCOMPARE(decoded->game.debug->shardName.value_or(""), QString("pub-eu-02"));

        // Truncated/invalid wire data fails cleanly instead of crashing.
        QVERIFY(!sc::decodeTelemetryFrame(QByteArray("\x0a\x7f\x01", 3)).has_value());
    }

    void backendSelectsModeAndCachesContractDetails() {
        QTemporaryDir dir;
        Backend backend(dir.filePath("settings.json"), false);
        QCOMPARE(backend.activeMode(), QString("standby"));

        // On-foot frame with contract revision 7 and details.
        sc::TelemetryFrame onFoot;
        onFoot.header = {1, 1000};
        onFoot.game.state = sc::GameState::InGame;
        sc::ActorFrame a;
        a.state.locomotion = sc::LocomotionState::OnFoot;
        a.state.trackedContract = sc::ActorContract{
            7, sc::ContractDetails{"id", "Bunker Clear", "Hurston", "Clear hostiles", 2, 5, std::nullopt},
        };
        onFoot.actor = a;
        backend.applyFrame(onFoot);
        QCOMPARE(backend.activeMode(), QString("on_foot"));
        QCOMPARE(backend.contract().value("title").toString(), QString("Bunker Clear"));

        // Subsequent frame keeps cached contract details when only revision is sent.
        sc::TelemetryFrame next = onFoot;
        next.header.sequence = 2;
        next.actor->state.trackedContract->details.reset();
        backend.applyFrame(next);
        QCOMPARE(backend.contract().value("present").toBool(), true);
        QCOMPARE(backend.contract().value("title").toString(), QString("Bunker Clear"));

        // EVA mode.
        sc::TelemetryFrame eva = onFoot;
        eva.actor->state.locomotion = sc::LocomotionState::Eva;
        backend.applyFrame(eva);
        QCOMPARE(backend.activeMode(), QString("eva"));

        // Ground vehicle mode.
        sc::TelemetryFrame rover = onFoot;
        sc::VehicleState gv;
        gv.name = "RSI Ursa Medivac";
        gv.type = sc::VehicleType::Ground;
        rover.vehicle = gv;
        backend.applyFrame(rover);
        QCOMPARE(backend.activeMode(), QString("ground"));

        // Turret mode takes precedence over host vehicle.
        sc::TelemetryFrame turret = rover;
        turret.turret = sc::TurretFrame{true};
        backend.applyFrame(turret);
        QCOMPARE(backend.activeMode(), QString("turret"));

        // Front-end menu returns to standby.
        sc::TelemetryFrame menu;
        menu.game.state = sc::GameState::FrontEnd;
        backend.applyFrame(menu);
        QCOMPARE(backend.activeMode(), QString("standby"));
    }

    void backendValidatesAndPersistsSettingsAtomically() {
        QTemporaryDir dir;
        const QString settingsPath = dir.filePath("starmfd/settings.json");
        {
            Backend backend(settingsPath, false);
            QCOMPARE(backend.connectLive("not a valid host:abc", "secret"), QString("invalid_endpoint"));
            QCOMPARE(backend.connectLive("127.0.0.1:2942", QString(129, 'a')), QString("passphrase_too_long"));
            QCOMPARE(backend.connectLive("127.0.0.1:2942", QString::fromUtf8("pilot-v\u00e4nguard")),
                     QString("passphrase_non_ascii"));
            QCOMPARE(backend.connectLive("127.0.0.1:2999", "  alpha-bravo  "), QString());
            backend.disconnectLive();
        }
        Backend reloaded(settingsPath, false);
        QCOMPARE(reloaded.endpoint(), QString("127.0.0.1:2999"));
        QCOMPARE(reloaded.passphrase(), QString("alpha-bravo"));
    }

    void grpcClientStreamsFramesAndHandlesAuth() {
        FakeGrpcServer server;
        server.expectedPassphrase = "test-secret-42";
        sc::TelemetryFrame sample;
        sample.header = {99, 1735400000000LL};
        sample.game.state = sc::GameState::InGame;
        sc::VehicleState v;
        v.name = "Anvil Terrapin";
        v.type = sc::VehicleType::Spaceship;
        sc::VehicleFlight fl;
        fl.instruments.speed = 188.0f;
        v.flight = fl;
        sample.vehicle = v;
        server.responsePayload = sc::encodeTelemetryFrame(sample);
        QVERIFY(server.listen());

        QTemporaryDir dir;
        Backend backend(dir.filePath("settings.json"), false);
        const QString ep = QString("127.0.0.1:%1").arg(server.port());

        // Wrong passphrase -> UNAUTHENTICATED -> stops in auth_error.
        QCOMPARE(backend.connectLive(ep, "wrong-pass"), QString());
        QTRY_COMPARE(backend.connectionState(), QString("auth_error"));

        // Correct passphrase -> streams protobuf frame into Backend.
        QCOMPARE(backend.connectLive(ep, "test-secret-42"), QString());
        QTRY_COMPARE(backend.activeMode(), QString("flight"));
        QCOMPARE(server.receivedPath, QString("/sc.game.telemetry.v1.GameTelemetryService/TelemetryStream"));
        QCOMPARE(server.receivedAuth, QString("Bearer test-secret-42"));
        QCOMPARE(backend.vehicle().value("name").toString(), QString("Anvil Terrapin"));
        QCOMPARE(backend.sequence(), qulonglong{99});
        backend.disconnectLive();
    }

    void themeFallsBack() {
        QTemporaryDir dir;
        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#FFD60A"));
        QCOMPARE(theme.accentForeground(), QColor("black"));
        QVERIFY(!theme.light());
        QCOMPARE(theme.radius(), 0);
    }

    void themeReadsThePalette() {
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath("theme"));
        QVERIFY(write(dir.path() + "/theme/colors.toml", "mode = \"light\"\n"
                                                         "theme_type = \"dark\"\n"
                                                         "accent = \"#112233\"\n"
                                                         "bg = #fafafa # paper\n"
                                                         "foreground = '#202020'\n"
                                                         "color1 = \"#aa0000\"\n"));

        Theme theme(dir.path());
        QCOMPARE(theme.accent(), QColor("#112233"));
        QCOMPARE(theme.accentForeground(), QColor("white"));
        QCOMPARE(theme.background(), QColor("#fafafa"));
        QCOMPARE(theme.foreground(), QColor("#202020"));
        QCOMPARE(theme.colors().value("red").value<QColor>(), QColor("#aa0000"));
        QVERIFY(theme.light());
    }

    void themeAsksHyprlandAgainOnlyWhenItReloads() {
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));

        Theme theme(dir.path(), nullptr, command, events.fullServerName());
        QTRY_VERIFY(events.hasPendingConnections());
        QLocalSocket *hyprland = events.nextPendingConnection();
        QTRY_COMPARE(lines(hypr.filePath("calls")), 2);
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":10}"));
        QTest::qWait(300);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        hyprland->write("activewindow>>kitty,~\nconfigrel");
        hyprland->flush();
        QTest::qWait(100);
        QCOMPARE(lines(hypr.filePath("calls")), 2);
        hyprland->write("oaded>>\n");
        QTRY_COMPARE(theme.radius(), 10);
        QCOMPARE(lines(hypr.filePath("calls")), 3);
    }

    void themeReachesHyprlandOnceItListens() {
        QTemporaryDir dir, hypr;
        const QString command = fakeHyprctl(hypr.path());
        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":4}"));
        Theme theme(dir.path(), nullptr, command, hypr.filePath("events.sock"));
        QTRY_COMPARE(theme.radius(), 4);

        QVERIFY(write(hypr.filePath("response.json"), "{\"int\":8}"));
        QLocalServer events;
        QVERIFY(events.listen(hypr.filePath("events.sock")));
        QTRY_VERIFY_WITH_TIMEOUT(events.hasPendingConnections(), 5000);
        QTRY_COMPARE(theme.radius(), 8);
    }

    void translatorFallsBackToEnglish() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("en"));
        QVERIFY(translator.translate("Main", "Save").isNull());
    }

    void translatorFollowsTheLanguageFile() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "pt-BR\n"));
        QVERIFY(write(dir.path() + "/pt.json", R"({"Save": "Guardar", "Open": "Abrir"})"));
        QVERIFY(write(dir.path() + "/pt-BR.json", R"({"Save": "Salvar"})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.language(), QString("pt-BR"));
        QCOMPARE(translator.translate("Main", "Save"), QString("Salvar"));
        QCOMPARE(translator.translate("Main", "Open"), QString("Abrir"));
        QVERIFY(translator.translate("Main", "Quit").isNull());
    }

    void translatorSeesAFirstPick() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/da.json", R"({"Save": "Gem"})"));
        Translator translator(dir.path() + "/omarchy/language", dir.path());
        QVERIFY(QDir(dir.path()).mkpath("omarchy"));
        QVERIFY(write(dir.path() + "/omarchy/language", "da\n"));
        QTRY_COMPARE(translator.translate("Main", "Save"), QString("Gem"));
    }

    void translatorPicksPluralForms() {
        QTemporaryDir dir;
        QVERIFY(write(dir.path() + "/language", "ru\n"));
        QVERIFY(write(dir.path() + "/en.json", R"({"%n clips": {"one": "%n clip", "other": "%n clips"},
                                                   "%n files": {"one": "%n file", "other": "%n files"}})"));
        QVERIFY(write(dir.path() + "/ru.json", R"({"%n clips": {"one": "%n клип", "few": "%n клипа", "many": "%n клипов", "other": "%n клипа"}})"));

        Translator translator(dir.path() + "/language", dir.path());
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 21), QString("%n клип"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 22), QString("%n клипа"));
        QCOMPARE(translator.translate("Main", "%n clips", nullptr, 25), QString("%n клипов"));
        QCOMPARE(translator.translate("Main", "%n files", nullptr, 21), QString("%n files"));
    }

    void englishCatalogListsEveryString() {
        const QString sources = QFileInfo(QFINDTESTDATA("../src/Main.qml")).absolutePath();
        QStringList problems;
        const QMap<QString, bool> used = translatables(sources, &problems);
        const QJsonObject english = readCatalog(sources + "/i18n/en.json");
        for (auto it = used.begin(); it != used.end(); ++it) {
            const QJsonValue value = english.value(it.key());
            if (value.isUndefined())
                problems << "missing from en.json: " + it.key();
            else if (it.value() && (value.toObject().keys() != QStringList{"one", "other"}
                                    || value.toObject().value("other").toString() != it.key()))
                problems << "counted, so needs its one and other forms: " + it.key();
            else if (!it.value() && value.toString() != it.key())
                problems << "should be itself: " + it.key();
        }
        for (const QString &key : english.keys())
            if (!used.contains(key))
                problems << "in en.json but no source translates it: " + key;
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void catalogsMatchTheEnglishOne() {
        const QString folder = QFileInfo(QFINDTESTDATA("../src/i18n/en.json")).absolutePath();
        const QJsonObject english = readCatalog(folder + "/en.json");
        QStringList problems;
        for (const QFileInfo &file : QDir(folder).entryInfoList({"*.json"}, QDir::Files)) {
            const QString code = file.completeBaseName();
            const QJsonObject catalog = readCatalog(file.filePath());
            if (catalog.isEmpty())
                problems << code + ": not a JSON object, or empty";
            QSet<QString> categories{"other", Translator::pluralCategory(code, 1000000)};
            for (long long n = 0; n <= 1000; ++n)
                categories << Translator::pluralCategory(code, n);
            for (auto it = catalog.begin(); it != catalog.end(); ++it) {
                const QString where = code + ": " + it.key() + ": ";
                const QJsonValue source = english.value(it.key());
                if (source.isUndefined()) {
                    problems << where + "not in en.json";
                } else if (source.isString()) {
                    if (!it.value().isString() || it.value().toString().isEmpty())
                        problems << where + "needs a translation";
                    else if (placeholders(it.value().toString()) != placeholders(it.key()))
                        problems << where + "has other placeholders than the English";
                } else {
                    const QJsonObject forms = it.value().toObject();
                    const QStringList wanted = placeholders(source.toObject().value("other").toString());
                    for (const QString &category : categories)
                        if (forms.value(category).toString().isEmpty())
                            problems << where + "needs its " + category + " form";
                    for (auto form = forms.begin(); form != forms.end(); ++form) {
                        const QStringList has = placeholders(form.value().toString());
                        QStringList needed = wanted;
                        if (form.key() != "other")
                            needed.removeIf([&](const QString &p) { return p.endsWith('n') && !has.contains(p); });
                        if (has != needed)
                            problems << where + form.key() + " has other placeholders than the English";
                    }
                }
            }
        }
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
    }

    void windowLoadsAndAnswersTheKeyboard() {
        QTemporaryDir dir;
        Translator translator(dir.path() + "/language");
        QCoreApplication::installTranslator(&translator);
        Theme theme(dir.path());
        Backend backend(dir.filePath("settings.json"), false);

        QQmlApplicationEngine engine;
        QStringList warnings;
        connect(&engine, &QQmlEngine::warnings, this, [&](const QList<QQmlError> &errors) {
            for (const auto &error : errors)
                warnings << error.toString();
        });
        engine.rootContext()->setContextProperty("translator", &translator);
        engine.rootContext()->setContextProperty("theme", &theme);
        engine.rootContext()->setContextProperty("backend", &backend);
        engine.load(QUrl("qrc:/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        window->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window));

        auto *modeLabel = item(window->contentItem(), "modeLabel");
        QVERIFY(modeLabel);
        QCOMPARE(modeLabel->property("text").toString(), QString("STANDBY"));

        // Highlighted CTA reads on accent foreground.
        auto *connectBtn = item(window->contentItem(), "connectButton");
        QVERIFY(connectBtn);
        QCOMPARE(connectBtn->property("contentItem").value<QQuickItem *>()->property("color").value<QColor>(),
                 theme.accentForeground());

        // Toggle live demo mode with D and cycle modes via 1-5.
        QTest::keyClick(window, Qt::Key_D);
        QTRY_COMPARE(modeLabel->property("text").toString(), QString("FLIGHT"));
        QTest::keyClick(window, Qt::Key_3);
        QTRY_COMPARE(modeLabel->property("text").toString(), QString("TURRET"));
        QTest::keyClick(window, Qt::Key_4);
        QTRY_COMPARE(modeLabel->property("text").toString(), QString("ON FOOT"));
        QTest::keyClick(window, Qt::Key_5);
        QTRY_COMPARE(modeLabel->property("text").toString(), QString("EVA"));
        QTest::keyClick(window, Qt::Key_1);
        QTRY_COMPARE(modeLabel->property("text").toString(), QString("FLIGHT"));

        // Pause and resume with Space.
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(backend.paused());
        QTest::keyClick(window, Qt::Key_Space);
        QVERIFY(!backend.paused());

        // Open and close the Connection dialog with C / Escape.
        auto *connectDlg = window->findChild<QObject *>("connectDialog");
        QVERIFY(connectDlg);
        QTest::keyClick(window, Qt::Key_C);
        QTRY_VERIFY(connectDlg->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!connectDlg->property("visible").toBool());

        // Open and close keyboard shortcuts help with ? / Escape.
        auto *help = window->findChild<QObject *>("help");
        QVERIFY(help);
        QTest::keyClick(window, '?');
        QTRY_VERIFY(help->property("opened").toBool());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!help->property("visible").toBool());

        QVERIFY2(warnings.isEmpty(), qPrintable(warnings.join('\n')));
        QCoreApplication::removeTranslator(&translator);
    }
};

QTEST_MAIN(StarMFDTests)
#include "starmfd_tests.moc"
