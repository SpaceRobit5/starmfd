#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <optional>

#include "grpcclient.h"
#include "scproto.h"

// Owns Star Citizen telemetry state, gRPC connection lifecycle, settings
// persistence, mode selection, and the live 20 Hz demo simulator.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString endpoint READ endpoint NOTIFY settingsChanged)
    Q_PROPERTY(QString passphrase READ passphrase NOTIFY settingsChanged)
    Q_PROPERTY(bool demoMode READ demoMode NOTIFY connectionChanged)
    Q_PROPERTY(int demoScenario READ demoScenario NOTIFY connectionChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY connectionChanged)
    Q_PROPERTY(bool showDebugBar READ showDebugBar NOTIFY connectionChanged)
    Q_PROPERTY(QString connectionState READ connectionState NOTIFY connectionChanged)
    Q_PROPERTY(QString errorDetail READ errorDetail NOTIFY connectionChanged)
    Q_PROPERTY(QString activeMode READ activeMode NOTIFY telemetryChanged)
    Q_PROPERTY(bool hasFrame READ hasFrame NOTIFY telemetryChanged)
    Q_PROPERTY(qulonglong sequence READ sequence NOTIFY telemetryChanged)
    Q_PROPERTY(double frameRateHz READ frameRateHz NOTIFY telemetryChanged)
    Q_PROPERTY(bool gameMenuOpen READ gameMenuOpen NOTIFY telemetryChanged)
    Q_PROPERTY(QString gameState READ gameState NOTIFY telemetryChanged)
    Q_PROPERTY(QString gameMode READ gameMode NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantMap actor READ actor NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantMap contract READ contract NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantMap vehicle READ vehicle NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantMap weapons READ weapons NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantMap turret READ turret NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantMap debugInfo READ debugInfo NOTIFY telemetryChanged)
    Q_PROPERTY(QVariantList recentEvents READ recentEvents NOTIFY telemetryChanged)

public:
    explicit Backend(const QString &settingsPath = {}, bool autoConnect = true, QObject *parent = nullptr);

    QString endpoint() const { return m_endpoint; }
    QString passphrase() const { return m_passphrase; }
    bool demoMode() const { return m_demoMode; }
    int demoScenario() const { return m_demoScenario; }
    bool paused() const { return m_paused; }
    bool showDebugBar() const { return m_showDebugBar; }
    QString connectionState() const { return m_connectionState; }
    QString errorDetail() const { return m_errorDetail; }
    QString activeMode() const { return m_activeMode; }
    bool hasFrame() const { return m_hasFrame; }
    qulonglong sequence() const { return m_sequence; }
    double frameRateHz() const { return m_frameRateHz; }
    bool gameMenuOpen() const { return m_gameMenuOpen; }
    QString gameState() const { return m_gameState; }
    QString gameMode() const { return m_gameMode; }
    QVariantMap actor() const { return m_actor; }
    QVariantMap contract() const { return m_contract; }
    QVariantMap vehicle() const { return m_vehicle; }
    QVariantMap weapons() const { return m_weapons; }
    QVariantMap turret() const { return m_turret; }
    QVariantMap debugInfo() const { return m_debugInfo; }
    QVariantList recentEvents() const { return m_recentEvents; }

    // Validates and saves connection settings, exits demo mode, and connects.
    // Returns an empty string on success, or a validation error code.
    Q_INVOKABLE QString connectLive(const QString &endpoint, const QString &passphrase);
    Q_INVOKABLE void reconnect();
    Q_INVOKABLE void disconnectLive();
    Q_INVOKABLE void toggleDemo();
    Q_INVOKABLE void setDemoScenario(int scenario);
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void toggleDebugBar();

    // Direct frame ingestion for gRPC stream and unit tests.
    bool applyRawFrame(const QByteArray &protobufPayload);
    void applyFrame(const sc::TelemetryFrame &frame);

    static QString determineMode(const sc::TelemetryFrame &frame);

signals:
    void settingsChanged();
    void connectionChanged();
    void telemetryChanged();

private:
    void loadSettings();
    bool saveSettings() const;
    void startLiveConnection();
    void scheduleReconnect(int delayMs);
    void tickDemo();
    void clearTelemetry();

    QString m_settingsPath;
    QString m_endpoint = "127.0.0.1:2942";
    QString m_passphrase;
    bool m_demoMode = false;
    int m_demoScenario = 0;
    bool m_paused = false;
    bool m_showDebugBar = true;
    bool m_manualDisconnect = false;
    QString m_connectionState = "disconnected";
    QString m_errorDetail;
    int m_backoffMs = 1000;

    QString m_activeMode = "standby";
    bool m_hasFrame = false;
    qulonglong m_sequence = 0;
    double m_frameRateHz = 0.0;
    bool m_gameMenuOpen = false;
    QString m_gameState = "unknown";
    QString m_gameMode;
    QVariantMap m_actor;
    QVariantMap m_contract;
    QVariantMap m_vehicle;
    QVariantMap m_weapons;
    QVariantMap m_turret;
    QVariantMap m_debugInfo;
    QVariantList m_recentEvents;

    // Contract details are sent once per revision; keep the latest until revision changes or clears.
    std::optional<uint32_t> m_cachedContractRevision;
    std::optional<sc::ContractDetails> m_cachedContractDetails;

    GrpcTelemetryClient m_client;
    QTimer m_reconnectTimer;
    QTimer m_demoTimer;
    QElapsedTimer m_rateClock;
    int m_framesInWindow = 0;
    double m_demoPhase = 0.0;
    uint64_t m_demoSeq = 0;
};
