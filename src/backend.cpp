#include "backend.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <algorithm>
#include <cmath>

namespace {

constexpr int kMaxBackoffMs = 5000;
constexpr int kRateLimitDelayMs = 2000;
constexpr int kMaxEvents = 6;

QString defaultSettingsPath() {
    const QString config = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    return (config.isEmpty() ? QDir::homePath() + "/.config" : config) + "/starmfd/settings.json";
}

QString deploymentName(sc::DeploymentState s) {
    switch (s) {
    case sc::DeploymentState::Retracted: return "retracted";
    case sc::DeploymentState::Deploying: return "deploying";
    case sc::DeploymentState::Deployed: return "deployed";
    case sc::DeploymentState::Retracting: return "retracting";
    case sc::DeploymentState::Unspecified: break;
    }
    return "unknown";
}

QString vehicleTypeName(sc::VehicleType t) {
    switch (t) {
    case sc::VehicleType::Spaceship: return "spaceship";
    case sc::VehicleType::Ground: return "ground";
    case sc::VehicleType::Gravlev: return "gravlev";
    case sc::VehicleType::Boat: return "boat";
    case sc::VehicleType::Unspecified: break;
    }
    return "unknown";
}

QString masterModeName(sc::VehicleMasterMode m) {
    switch (m) {
    case sc::VehicleMasterMode::Navigation: return "NAV";
    case sc::VehicleMasterMode::Scm: return "SCM";
    case sc::VehicleMasterMode::Stealth: return "STEALTH";
    case sc::VehicleMasterMode::Unspecified: break;
    }
    return "";
}

QString annunciatorName(sc::AnnunciatorState s) {
    switch (s) {
    case sc::AnnunciatorState::Nominal: return "nominal";
    case sc::AnnunciatorState::Off: return "off";
    case sc::AnnunciatorState::MinorFlashing: return "minor_flashing";
    case sc::AnnunciatorState::MinorOn: return "minor_on";
    case sc::AnnunciatorState::MajorFlashing: return "major_flashing";
    case sc::AnnunciatorState::MajorOn: return "major_on";
    case sc::AnnunciatorState::Unspecified: break;
    }
    return "off";
}

QString locomotionName(sc::LocomotionState s) {
    switch (s) {
    case sc::LocomotionState::OnFoot: return "on_foot";
    case sc::LocomotionState::Eva: return "eva";
    case sc::LocomotionState::Seated: return "seated";
    case sc::LocomotionState::Unspecified: break;
    }
    return "unknown";
}

QString crewRoleName(sc::CrewRole r) {
    switch (r) {
    case sc::CrewRole::Pilot: return "pilot";
    case sc::CrewRole::Gunner: return "gunner";
    case sc::CrewRole::Crew: return "crew";
    case sc::CrewRole::Unspecified: break;
    }
    return "";
}

QString operatorModeName(sc::OperatorMode m) {
    switch (m) {
    case sc::OperatorMode::Inactive: return "INACTIVE";
    case sc::OperatorMode::Flight: return "FLIGHT";
    case sc::OperatorMode::Combat: return "COMBAT";
    case sc::OperatorMode::Turret: return "TURRET";
    case sc::OperatorMode::Missile: return "MISSILE";
    case sc::OperatorMode::Scanning: return "SCAN";
    case sc::OperatorMode::Mining: return "MINING";
    case sc::OperatorMode::QuantumNavigation: return "QUANTUM";
    case sc::OperatorMode::Refuel: return "REFUEL";
    case sc::OperatorMode::Salvage: return "SALVAGE";
    case sc::OperatorMode::Unspecified: break;
    }
    return "";
}

QString quantumStateName(sc::QuantumTravelState s) {
    switch (s) {
    case sc::QuantumTravelState::Off: return "off";
    case sc::QuantumTravelState::Idle: return "idle";
    case sc::QuantumTravelState::Aligning: return "aligning";
    case sc::QuantumTravelState::Traveling: return "traveling";
    case sc::QuantumTravelState::Cooldown: return "cooldown";
    case sc::QuantumTravelState::Unspecified: break;
    }
    return "off";
}

QString gameStateName(sc::GameState s) {
    switch (s) {
    case sc::GameState::FrontEnd: return "front_end";
    case sc::GameState::Loading: return "loading";
    case sc::GameState::InGame: return "in_game";
    case sc::GameState::Unspecified: break;
    }
    return "unknown";
}

QString eventTypeName(sc::GameEventType e) {
    switch (e) {
    case sc::GameEventType::ActorSpawn: return "spawn";
    case sc::GameEventType::ActorDead: return "dead";
    case sc::GameEventType::ActorEnterSeat: return "enter_seat";
    case sc::GameEventType::ActorLeaveSeat: return "leave_seat";
    case sc::GameEventType::ActorRespawn: return "respawn";
    case sc::GameEventType::ActorDowned: return "downed";
    case sc::GameEventType::Unspecified: break;
    }
    return "";
}

QVariantMap availabilityMap(const sc::Availability &a) {
    return {{"enabled", a.enabled}, {"active", a.active}};
}

double gaugeRatio(const sc::Gauge &g) {
    if (g.max > 0.0f)
        return std::clamp(static_cast<double>(g.current / g.max), 0.0, 1.0);
    return std::clamp(static_cast<double>(g.current), 0.0, 1.0);
}

QVariantMap emptyMap() {
    return {{"present", false}};
}

} // namespace

Backend::Backend(const QString &settingsPath, bool autoConnect, QObject *parent)
    : QObject(parent)
    , m_settingsPath(settingsPath.isEmpty() ? defaultSettingsPath() : settingsPath) {
    m_actor = emptyMap();
    m_contract = emptyMap();
    m_vehicle = emptyMap();
    m_weapons = emptyMap();
    m_turret = emptyMap();
    m_debugInfo = emptyMap();

    loadSettings();

    m_reconnectTimer.setSingleShot(true);
    connect(&m_reconnectTimer, &QTimer::timeout, this, &Backend::startLiveConnection);

    m_demoTimer.setInterval(50); // 20 Hz to match Star Citizen's default telemetry interval.
    connect(&m_demoTimer, &QTimer::timeout, this, &Backend::tickDemo);

    connect(&m_client, &GrpcTelemetryClient::streamOpened, this, [this] {
        m_backoffMs = 1000;
        m_connectionState = "connected";
        m_errorDetail.clear();
        m_rateClock.start();
        m_framesInWindow = 0;
        emit connectionChanged();
    });

    connect(&m_client, &GrpcTelemetryClient::frameReceived, this, [this](const QByteArray &payload) {
        if (!m_paused)
            applyRawFrame(payload);
    });

    connect(&m_client, &GrpcTelemetryClient::streamClosed, this,
            [this](GrpcTelemetryClient::Status status, const QString &message) {
                if (m_demoMode || m_manualDisconnect)
                    return;
                m_errorDetail = message;
                switch (status) {
                case GrpcTelemetryClient::Status::Unauthenticated:
                    // Stop retrying until the user updates the passphrase; never flood the server.
                    m_connectionState = "auth_error";
                    emit connectionChanged();
                    return;
                case GrpcTelemetryClient::Status::ResourceExhausted:
                    m_connectionState = "rate_limited";
                    emit connectionChanged();
                    scheduleReconnect(kRateLimitDelayMs);
                    return;
                case GrpcTelemetryClient::Status::Unavailable:
                case GrpcTelemetryClient::Status::DeadlineExceeded:
                    m_connectionState = "unavailable";
                    emit connectionChanged();
                    scheduleReconnect(m_backoffMs);
                    m_backoffMs = std::min(m_backoffMs * 2, kMaxBackoffMs);
                    return;
                case GrpcTelemetryClient::Status::Ok:
                    m_connectionState = "disconnected";
                    emit connectionChanged();
                    scheduleReconnect(1000);
                    return;
                default:
                    m_connectionState = "error";
                    emit connectionChanged();
                    scheduleReconnect(m_backoffMs);
                    m_backoffMs = std::min(m_backoffMs * 2, kMaxBackoffMs);
                    return;
                }
            });

    if (autoConnect)
        startLiveConnection();
}

void Backend::loadSettings() {
    QFile file(m_settingsPath);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject obj = QJsonDocument::fromJson(file.readAll()).object();
    const QString ep = obj.value("endpoint").toString().trimmed();
    if (!ep.isEmpty())
        m_endpoint = ep;
    const QString pass = obj.value("passphrase").toString().trimmed();
    if (!pass.isEmpty())
        m_passphrase = pass;
    if (obj.contains("showDebugBar"))
        m_showDebugBar = obj.value("showDebugBar").toBool(true);
}

bool Backend::saveSettings() const {
    const QFileInfo info(m_settingsPath);
    if (!QDir().mkpath(info.absolutePath()))
        return false;
    QSaveFile file(m_settingsPath);
    // Atomic save only: never truncate the file in place if a temp file cannot be created.
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    QJsonObject obj;
    obj.insert("endpoint", m_endpoint);
    obj.insert("passphrase", m_passphrase);
    obj.insert("showDebugBar", m_showDebugBar);
    const QByteArray bytes = QJsonDocument(obj).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        file.cancelWriting();
        return false;
    }
    return file.commit();
}

QString Backend::connectLive(const QString &endpoint, const QString &passphrase) {
    QString host;
    quint16 port = 2942;
    if (!GrpcTelemetryClient::parseEndpoint(endpoint, &host, &port))
        return "invalid_endpoint";

    QString cleanPass;
    QString passErr;
    if (!GrpcTelemetryClient::validatePassphrase(passphrase, &cleanPass, &passErr)) {
        return cleanPass.toUtf8().size() > 128 ? "passphrase_too_long" : "passphrase_non_ascii";
    }

    m_endpoint = endpoint.trimmed();
    m_passphrase = cleanPass;
    saveSettings();
    emit settingsChanged();

    m_demoMode = false;
    m_demoTimer.stop();
    m_manualDisconnect = false;
    m_backoffMs = 1000;
    clearTelemetry();
    startLiveConnection();
    return {};
}

void Backend::reconnect() {
    if (m_demoMode)
        return;
    m_manualDisconnect = false;
    m_backoffMs = 1000;
    startLiveConnection();
}

void Backend::disconnectLive() {
    m_manualDisconnect = true;
    m_reconnectTimer.stop();
    m_client.disconnectFromService();
    if (!m_demoMode) {
        m_connectionState = "disconnected";
        m_errorDetail.clear();
        clearTelemetry();
        emit connectionChanged();
    }
}

void Backend::toggleDemo() {
    if (m_demoMode) {
        m_demoMode = false;
        m_demoTimer.stop();
        clearTelemetry();
        m_manualDisconnect = false;
        m_backoffMs = 1000;
        startLiveConnection();
        return;
    }
    m_reconnectTimer.stop();
    m_client.disconnectFromService();
    m_demoMode = true;
    m_paused = false;
    m_connectionState = "demo";
    m_errorDetail.clear();
    m_demoPhase = 0.0;
    m_rateClock.start();
    m_framesInWindow = 0;
    m_frameRateHz = 20.0;
    emit connectionChanged();
    tickDemo();
    m_demoTimer.start();
}

void Backend::setDemoScenario(int scenario) {
    const int clamped = std::clamp(scenario, 0, 4);
    m_demoScenario = clamped;
    if (!m_demoMode) {
        toggleDemo();
        return;
    }
    m_demoPhase = 0.0;
    emit connectionChanged();
    tickDemo();
}

void Backend::togglePause() {
    m_paused = !m_paused;
    emit connectionChanged();
}

void Backend::toggleDebugBar() {
    m_showDebugBar = !m_showDebugBar;
    saveSettings();
    emit connectionChanged();
}

void Backend::startLiveConnection() {
    if (m_demoMode || m_manualDisconnect)
        return;
    m_reconnectTimer.stop();
    m_connectionState = "connecting";
    m_errorDetail.clear();
    emit connectionChanged();
    m_client.connectToService(m_endpoint, m_passphrase);
}

void Backend::scheduleReconnect(int delayMs) {
    if (m_demoMode || m_manualDisconnect)
        return;
    m_reconnectTimer.start(delayMs);
}

void Backend::clearTelemetry() {
    m_hasFrame = false;
    m_activeMode = "standby";
    m_sequence = 0;
    m_frameRateHz = 0.0;
    m_gameMenuOpen = false;
    m_gameState = "unknown";
    m_gameMode.clear();
    m_actor = emptyMap();
    m_contract = emptyMap();
    m_vehicle = emptyMap();
    m_weapons = emptyMap();
    m_turret = emptyMap();
    m_debugInfo = emptyMap();
    m_recentEvents.clear();
    m_cachedContractRevision.reset();
    m_cachedContractDetails.reset();
    emit telemetryChanged();
}

QString Backend::determineMode(const sc::TelemetryFrame &frame) {
    if (frame.game.state == sc::GameState::FrontEnd || frame.game.state == sc::GameState::Loading)
        return "standby";

    const bool isGunner = frame.turret.has_value()
                          || (frame.actor && frame.actor->state.crewRole == sc::CrewRole::Gunner)
                          || (frame.actor && frame.actor->state.operatorMode
                              && *frame.actor->state.operatorMode == sc::OperatorMode::Turret);
    if (isGunner)
        return "turret";

    if (frame.vehicle) {
        const auto t = frame.vehicle->type;
        if (t == sc::VehicleType::Ground || t == sc::VehicleType::Gravlev || t == sc::VehicleType::Boat)
            return "ground";
        return "flight";
    }

    if (frame.actor) {
        if (frame.actor->state.locomotion == sc::LocomotionState::Eva)
            return "eva";
        return "on_foot";
    }

    return "standby";
}

bool Backend::applyRawFrame(const QByteArray &protobufPayload) {
    const auto decoded = sc::decodeTelemetryFrame(protobufPayload);
    if (!decoded)
        return false;
    applyFrame(*decoded);
    return true;
}

void Backend::applyFrame(const sc::TelemetryFrame &frame) {
    m_hasFrame = true;
    m_sequence = frame.header.sequence;

    if (!m_rateClock.isValid()) {
        m_rateClock.start();
        m_framesInWindow = 1;
    } else {
        ++m_framesInWindow;
        const qint64 elapsed = m_rateClock.elapsed();
        if (elapsed >= 1000) {
            m_frameRateHz = static_cast<double>(m_framesInWindow) * 1000.0 / static_cast<double>(elapsed);
            m_framesInWindow = 0;
            m_rateClock.restart();
        }
    }

    m_gameState = gameStateName(frame.game.state);
    m_gameMenuOpen = frame.game.menuOpen;
    m_gameMode = frame.game.gameMode;
    m_activeMode = determineMode(frame);

    // Events feed (newest first, capped).
    for (auto ev : frame.events) {
        const QString name = eventTypeName(ev);
        if (!name.isEmpty()) {
            m_recentEvents.prepend(QVariantMap{{"type", name}, {"sequence", static_cast<qulonglong>(frame.header.sequence)}});
            while (m_recentEvents.size() > kMaxEvents)
                m_recentEvents.removeLast();
        }
    }

    // Actor subframe.
    if (frame.actor) {
        const auto &a = *frame.actor;
        QStringList hierarchyNames;
        QString jurisdiction;
        bool armistice = false;
        if (a.state.location) {
            for (const auto &loc : a.state.location->hierarchy) {
                const QString n = !loc.displayName.isEmpty() ? loc.displayName : loc.id;
                if (!n.isEmpty())
                    hierarchyNames.append(n);
            }
            if (a.state.location->jurisdiction) {
                jurisdiction = !a.state.location->jurisdiction->displayName.isEmpty()
                                   ? a.state.location->jurisdiction->displayName
                                   : a.state.location->jurisdiction->id;
            }
            armistice = a.state.location->armisticeZone;
        }

        m_actor = {
            {"present", true},
            {"playerName", a.state.playerName},
            {"locomotion", locomotionName(a.state.locomotion)},
            {"crewRole", crewRoleName(a.state.crewRole)},
            {"seatName", a.state.seatName},
            {"operatorMode", a.state.operatorMode ? operatorModeName(*a.state.operatorMode) : QString()},
            {"uecBalance", static_cast<qlonglong>(a.state.uecBalance)},
            {"crimeStat", static_cast<int>(a.state.crimeStat)},
            {"locationPath", hierarchyNames.join(QString::fromUtf8(" \u203A "))},
            {"jurisdiction", jurisdiction},
            {"armisticeZone", armistice},
            {"health", gaugeRatio(a.vitals.health)},
            {"healthCurrent", static_cast<double>(a.vitals.health.current)},
            {"healthMax", static_cast<double>(a.vitals.health.max)},
            {"oxygen", gaugeRatio(a.vitals.oxygen)},
            {"hunger", gaugeRatio(a.vitals.hunger)},
            {"thirst", gaugeRatio(a.vitals.thirst)},
            {"bodyTemp", static_cast<double>(a.vitals.bodyTemperature.current)},
            {"bodyTempMax", static_cast<double>(a.vitals.bodyTemperature.max)},
            {"heartRate", static_cast<double>(a.vitals.heartRate)},
            {"gravity", static_cast<double>(a.vitals.gravity)},
            {"pressure", static_cast<double>(a.vitals.pressure)},
            {"intoxicationLevel", static_cast<int>(a.vitals.intoxicationLevel)},
            {"externalTemp", static_cast<double>(a.environment.externalTemperature)},
            {"radiationRate", static_cast<double>(a.environment.ambientRadiationRate)},
            {"breathable", a.environment.breathableAtmosphere},
        };

        // Tracked contract caching: CIG sends details only once per revision.
        if (a.state.trackedContract) {
            const auto &tc = *a.state.trackedContract;
            if (tc.details) {
                m_cachedContractRevision = tc.revision;
                m_cachedContractDetails = *tc.details;
            } else if (!m_cachedContractRevision || *m_cachedContractRevision != tc.revision) {
                m_cachedContractRevision = tc.revision;
                m_cachedContractDetails.reset();
            }
            if (m_cachedContractDetails) {
                const auto &d = *m_cachedContractDetails;
                double remainingSec = -1.0;
                if (d.endsAtUnixMs && frame.header.gameTimeUnixMs > 0)
                    remainingSec = std::max(0.0, static_cast<double>(*d.endsAtUnixMs - frame.header.gameTimeUnixMs) / 1000.0);
                m_contract = {
                    {"present", true},
                    {"revision", static_cast<int>(tc.revision)},
                    {"title", d.title},
                    {"giverName", d.giverName},
                    {"objective", d.currentObjective.value_or(QString())},
                    {"completed", static_cast<int>(d.objectivesCompleted)},
                    {"total", static_cast<int>(d.objectivesTotal)},
                    {"hasTimer", remainingSec >= 0.0},
                    {"remainingSec", remainingSec},
                };
            } else {
                m_contract = emptyMap();
            }
        } else {
            m_cachedContractRevision.reset();
            m_cachedContractDetails.reset();
            m_contract = emptyMap();
        }
    } else {
        m_actor = emptyMap();
        m_contract = emptyMap();
    }

    // Vehicle subframe.
    if (frame.vehicle) {
        const auto &v = *frame.vehicle;
        QVariantMap vm{
            {"present", true},
            {"name", !v.name.isEmpty() ? v.name : v.className},
            {"className", v.className},
            {"manufacturer", v.manufacturer},
            {"type", vehicleTypeName(v.type)},
            {"lightsEnabled", v.lightsEnabled},
            {"hasHealth", v.health.has_value()},
            {"health", v.health ? std::clamp(static_cast<double>(*v.health), 0.0, 1.0) : 1.0},
            {"masterMode", v.masterMode ? masterModeName(v.masterMode->mode) : QString()},
            {"masterModeSpooled", v.masterMode ? v.masterMode->spooled : true},
            {"hasDoors", v.doors.has_value()},
            {"doorOpen", v.doors && v.doors->openState == sc::VehicleDoorState::OpenState::Opened},
            {"doorLocked", v.doors && v.doors->lockState == sc::VehicleDoorState::LockState::Locked},
        };

        if (v.flight) {
            const auto &fl = *v.flight;
            vm["hasFlight"] = true;
            vm["isLanded"] = fl.state.isLanded;
            vm["hasGear"] = fl.state.gear.has_value();
            vm["gear"] = fl.state.gear ? deploymentName(*fl.state.gear) : QString();
            vm["hasVtol"] = fl.state.vtol.has_value();
            vm["vtol"] = fl.state.vtol ? deploymentName(*fl.state.vtol) : QString();
            vm["speed"] = static_cast<double>(fl.instruments.speed);
            vm["hydrogenFuel"] = std::clamp(static_cast<double>(fl.instruments.hydrogenFuel), 0.0, 1.0);
            vm["hasQuantumFuel"] = fl.instruments.quantumFuel.has_value();
            vm["quantumFuel"] = fl.instruments.quantumFuel
                                    ? std::clamp(static_cast<double>(*fl.instruments.quantumFuel), 0.0, 1.0)
                                    : 0.0;
            vm["hasGMeter"] = fl.instruments.gMeter.has_value();
            vm["gCurrent"] = fl.instruments.gMeter ? static_cast<double>(fl.instruments.gMeter->current) : 0.0;
            vm["gPeak"] = fl.instruments.gMeter ? static_cast<double>(fl.instruments.gMeter->max) : 0.0;
            vm["boostEngaged"] = fl.instruments.boost.engaged;
            vm["boostOutput"] = std::clamp(static_cast<double>(fl.instruments.boost.output), 0.0, 1.0);
            vm["boostReserves"] = std::clamp(static_cast<double>(fl.instruments.boost.reserves), 0.0, 1.0);
            vm["boostCritical"] = fl.instruments.boost.critical;
            vm["hasAltitude"] = fl.instruments.altitude.has_value();
            vm["altitude"] = fl.instruments.altitude ? static_cast<double>(*fl.instruments.altitude) : 0.0;
            vm["radarAltitude"] = static_cast<double>(fl.instruments.radarAltitude);
            vm["vsi"] = static_cast<double>(fl.instruments.verticalSpeedIndicator);
            vm["atmoDensity"] = static_cast<double>(fl.instruments.atmosphericDensity);
            vm["heading"] = std::fmod(std::fmod(static_cast<double>(fl.instruments.heading), 360.0) + 360.0, 360.0);
            vm["coupled"] = availabilityMap(fl.settings.coupled);
            vm["esp"] = availabilityMap(fl.settings.esp);
            vm["gravityComp"] = availabilityMap(fl.settings.gravityCompensation);
            vm["gSafe"] = availabilityMap(fl.settings.gSafe);
            vm["cruiseMode"] = availabilityMap(fl.settings.cruiseMode);
            vm["speedLimiter"] = availabilityMap(fl.settings.speedLimiter);
            vm["proxAssist"] = availabilityMap(fl.settings.proximityAssist);
            vm["stability"] = availabilityMap(fl.settings.stability);
            vm["ifcsCore"] = availabilityMap(fl.settings.ifcsCore);
            vm["lightAmp"] = fl.settings.lightAmplification;
        } else {
            vm["hasFlight"] = false;
        }

        if (v.shields) {
            QVariantList faces;
            for (float f : v.shields->faces)
                faces.append(std::clamp(static_cast<double>(f), 0.0, 1.0));
            vm["hasShields"] = true;
            vm["shieldLevel"] = std::clamp(static_cast<double>(v.shields->level), 0.0, 1.0);
            vm["shieldFaces"] = faces;
        } else {
            vm["hasShields"] = false;
            vm["shieldLevel"] = 0.0;
            vm["shieldFaces"] = QVariantList{};
        }

        if (v.power) {
            const auto &p = *v.power;
            vm["hasPower"] = true;
            vm["power"] = QVariantMap{
                {"powerplants", p.powerplants},
                {"engines", p.engines},
                {"weapons", p.weapons},
                {"coolers", p.coolers},
                {"lifeSupport", p.lifeSupport},
                {"gravity", p.gravityGenerators},
                {"sensors", p.sensors},
                {"shieldGen", p.shieldGenerators},
                {"shieldEmit", p.shieldEmitters},
            };
        } else {
            vm["hasPower"] = false;
        }

        if (v.annunciators) {
            const auto &an = *v.annunciators;
            vm["hasAnnunciators"] = true;
            vm["annunciators"] = QVariantList{
                QVariantMap{{"id", "PWR"}, {"state", annunciatorName(an.pwr)}},
                QVariantMap{{"id", "WPN"}, {"state", annunciatorName(an.wpn)}},
                QVariantMap{{"id", "THR"}, {"state", annunciatorName(an.thr)}},
                QVariantMap{{"id", "SHLD"}, {"state", annunciatorName(an.shld)}},
                QVariantMap{{"id", "COOL"}, {"state", annunciatorName(an.cool)}},
                QVariantMap{{"id", "QDRV"}, {"state", annunciatorName(an.qdrv)}},
                QVariantMap{{"id", "RADR"}, {"state", annunciatorName(an.radr)}},
                QVariantMap{{"id", "PROX"}, {"state", annunciatorName(an.prox)}},
                QVariantMap{{"id", "HIT"}, {"state", annunciatorName(an.hit)}},
                QVariantMap{{"id", "MISL"}, {"state", annunciatorName(an.misl)}},
            };
        } else {
            vm["hasAnnunciators"] = false;
            vm["annunciators"] = QVariantList{};
        }

        if (v.quantumTravel) {
            const auto &qt = *v.quantumTravel;
            vm["hasQuantum"] = true;
            vm["qtState"] = quantumStateName(qt.state);
            vm["qtSpool"] = std::clamp(static_cast<double>(qt.spoolRatio), 0.0, 1.0);
            vm["qtCalibration"] = std::clamp(static_cast<double>(qt.calibrationRatio), 0.0, 1.0);
            vm["qtDestination"] = qt.destination
                                      ? (!qt.destination->displayName.isEmpty() ? qt.destination->displayName
                                                                                : qt.destination->id)
                                      : QString();
            vm["qtHasEta"] = qt.etaSeconds.has_value();
            vm["qtEtaSec"] = qt.etaSeconds ? static_cast<double>(*qt.etaSeconds) : 0.0;
            vm["qtHasDist"] = qt.remainingDistanceM.has_value();
            vm["qtDistM"] = qt.remainingDistanceM ? *qt.remainingDistanceM : 0.0;
        } else {
            vm["hasQuantum"] = false;
        }

        m_vehicle = vm;
    } else {
        m_vehicle = emptyMap();
    }

    // Weapons subframe.
    if (frame.weapons) {
        const auto &wf = *frame.weapons;
        QVariantList list;
        for (const auto &w : wf.weapons) {
            list.append(QVariantMap{
                {"name", w.name},
                {"powered", w.isPowered},
                {"ready", w.readyToFire},
                {"inPreset", w.containedInPreset},
            });
        }
        int decoys = 0;
        int noise = 0;
        for (const auto &cm : wf.countermeasures) {
            if (cm.type == sc::CountermeasureType::Decoy)
                decoys += static_cast<int>(cm.amount);
            else if (cm.type == sc::CountermeasureType::Noise)
                noise += static_cast<int>(cm.amount);
        }
        m_weapons = {
            {"present", true},
            {"presetIndex", static_cast<int>(wf.presetIndex)},
            {"presetName", wf.presetName},
            {"gimbalsLocked", wf.settings.gimbalsLocked},
            {"staggeredFire", wf.settings.staggeredFire},
            {"lagPips", wf.settings.useLagPips},
            {"singlePips", wf.settings.useSinglePips},
            {"fadingPips", wf.settings.useFadingPips},
            {"precisionLines", wf.settings.precisionLines},
            {"magnifiedUi", wf.settings.magnifiedUi},
            {"items", list},
            {"decoys", decoys},
            {"noise", noise},
        };
    } else {
        m_weapons = emptyMap();
    }

    // Turret subframe.
    if (frame.turret) {
        m_turret = {
            {"present", true},
            {"lightAmplification", frame.turret->lightAmplification},
        };
    } else {
        m_turret = emptyMap();
    }

    // Debug performance subframe.
    if (frame.game.debug) {
        const auto &d = *frame.game.debug;
        m_debugInfo = {
            {"present", true},
            {"fps", static_cast<double>(d.fps)},
            {"frameTimeMs", static_cast<double>(d.frameTimeMs)},
            {"mainThreadMs", static_cast<double>(d.mainThreadMs)},
            {"renderThreadMs", static_cast<double>(d.renderThreadMs)},
            {"hasGpu", d.gpuMs.has_value()},
            {"gpuMs", d.gpuMs ? static_cast<double>(*d.gpuMs) : 0.0},
            {"hasVram", d.vram.has_value()},
            {"vramUsedMb", d.vram ? static_cast<int>(d.vram->usedMb) : 0},
            {"vramBudgetMb", d.vram ? static_cast<int>(d.vram->budgetMb) : 0},
            {"hasNetwork", d.network.has_value()},
            {"pingMs", d.network ? static_cast<double>(d.network->pingMs) : 0.0},
            {"packetLoss", d.network ? static_cast<double>(d.network->packetLossPercent) : 0.0},
            {"hasServer", d.server.has_value()},
            {"serverFps", d.server ? static_cast<double>(d.server->fps) : 0.0},
            {"serverHitches", d.server ? static_cast<int>(d.server->hitchCount) : 0},
            {"shardName", d.shardName.value_or(d.shardId.value_or(QString()))},
        };
    } else {
        m_debugInfo = emptyMap();
    }

    emit telemetryChanged();
}

void Backend::tickDemo() {
    if (m_paused)
        return;

    m_demoPhase += 0.05;
    ++m_demoSeq;
    const double t = m_demoPhase;
    const int64_t nowMs = QDateTime::currentMSecsSinceEpoch();

    sc::TelemetryFrame frame;
    frame.header.sequence = m_demoSeq;
    frame.header.gameTimeUnixMs = nowMs;
    frame.game.state = sc::GameState::InGame;
    frame.game.gameMode = "SC_Default";

    sc::GameDebugInfo dbg;
    dbg.fps = static_cast<float>(72.0 + 4.5 * std::sin(t * 0.7));
    dbg.frameTimeMs = 1000.0f / dbg.fps;
    dbg.mainThreadMs = 7.8f;
    dbg.renderThreadMs = 6.2f;
    dbg.gpuMs = 11.4f;
    dbg.vram = sc::VideoMemory{10420, 16384};
    dbg.network = sc::NetworkStats{static_cast<float>(28.0 + 3.0 * std::sin(t * 0.4)), 0.0f, 185000, 42000};
    dbg.server = sc::ServerPerformance{static_cast<float>(29.4 + 0.5 * std::cos(t * 0.3)), 31.2f, 36.8f, 0};
    dbg.shardName = "pub-us-east-04";
    frame.game.debug = dbg;

    sc::ActorFrame actor;
    actor.state.playerName = "CMDR_VANCE";
    actor.state.uecBalance = 1482500;
    actor.vitals.health = {98.0f, 100.0f};
    actor.vitals.oxygen = {100.0f, 100.0f};
    actor.vitals.hunger = {84.0f, 100.0f};
    actor.vitals.thirst = {76.0f, 100.0f};
    actor.vitals.bodyTemperature = {37.0f, 40.0f};
    actor.vitals.heartRate = static_cast<float>(74.0 + 4.0 * std::sin(t * 1.1));
    actor.vitals.gravity = 1.0f;
    actor.vitals.pressure = 1.0f;
    actor.environment.externalTemperature = 21.5f;
    actor.environment.breathableAtmosphere = true;

    if (m_demoScenario == 0) {
        // Scenario 0: Ship Flight (RSI Perseus patrolling Crusader).
        actor.state.locomotion = sc::LocomotionState::Seated;
        actor.state.crewRole = sc::CrewRole::Pilot;
        actor.state.seatName = "Bridge Helm";
        actor.state.operatorMode = sc::OperatorMode::Flight;
        actor.state.location = sc::ActorLocation{
            {{"stanton", "Stanton"}, {"crusader", "Crusader"}, {"orison", "Orison"}},
            sc::LocationName{"crusader_sec", "Crusader Security"},
            false,
        };
        actor.state.trackedContract = sc::ActorContract{
            1,
            sc::ContractDetails{
                "bounty_vh_01",
                "HRT Group Bounty: Crusader",
                "Crusader Security",
                "Neutralize pirate patrol near Yela Orbital Marker 3",
                2,
                3,
                nowMs + 1480 * 1000,
            },
        };

        sc::VehicleState v;
        v.name = "RSI Perseus";
        v.className = "RSI_Perseus";
        v.manufacturer = "Roberts Space Industries";
        v.type = sc::VehicleType::Spaceship;
        v.lightsEnabled = true;
        v.health = 0.96f;
        v.doors = sc::VehicleDoorState{sc::VehicleDoorState::OpenState::Closed, sc::VehicleDoorState::LockState::Locked};
        v.masterMode = sc::VehicleMasterModeState{sc::VehicleMasterMode::Scm, true};

        sc::VehicleFlight fl;
        fl.state.isLanded = false;
        fl.state.gear = sc::DeploymentState::Retracted;
        fl.state.vtol = sc::DeploymentState::Retracted;
        fl.settings.coupled = {true, true};
        fl.settings.esp = {true, true};
        fl.settings.gravityCompensation = {true, true};
        fl.settings.gSafe = {true, true};
        fl.settings.cruiseMode = {true, true};
        fl.settings.speedLimiter = {true, true};
        fl.settings.proximityAssist = {true, false};
        fl.settings.stability = {true, true};
        fl.settings.ifcsCore = {true, true};
        fl.instruments.speed = static_cast<float>(214.0 + 18.0 * std::sin(t * 0.45));
        fl.instruments.hydrogenFuel = 0.78f;
        fl.instruments.quantumFuel = 0.92f;
        fl.instruments.gMeter = sc::Gauge{static_cast<float>(1.2 + 0.7 * std::abs(std::sin(t * 0.5))), 3.4f};
        fl.instruments.boost = {false, 0.0f, static_cast<float>(0.86 + 0.08 * std::sin(t * 0.3)), false};
        fl.instruments.altitude = static_cast<float>(14280.0 + 95.0 * std::sin(t * 0.25));
        fl.instruments.radarAltitude = static_cast<float>(3840.0 + 95.0 * std::sin(t * 0.25));
        fl.instruments.verticalSpeedIndicator = static_cast<float>(14.0 * std::cos(t * 0.25));
        fl.instruments.atmosphericDensity = 0.34f;
        fl.instruments.heading = static_cast<float>(std::fmod(112.0 + t * 4.5, 360.0));
        v.flight = fl;

        v.power = sc::VehiclePowerState{true, true, true, true, true, true, true, true, true};
        v.shields = sc::VehicleShields{0.93f, {0.88f, 0.96f, 0.94f, 0.94f}};
        v.annunciators = sc::VehicleAnnunciator{
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal,
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal,
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal,
            sc::AnnunciatorState::Nominal,
        };
        v.quantumTravel = sc::VehicleQuantumTravel{
            sc::QuantumTravelState::Idle, 0.0f, 0.0f, std::nullopt, std::nullopt, std::nullopt,
        };
        frame.vehicle = v;

        frame.weapons = sc::WeaponsFrame{
            sc::WeaponsSettings{false, false, true, false, true, false, false, false},
            0,
            "All Weapons",
            {
                {"S7 Medusa Ballistic Cannon (L)", true, true, true},
                {"S7 Medusa Ballistic Cannon (R)", true, true, true},
                {"CF-337 Panther Repeater (Port)", true, true, true},
                {"CF-337 Panther Repeater (Stbd)", true, true, true},
            },
            {
                {sc::CountermeasureType::Decoy, 48},
                {sc::CountermeasureType::Noise, 12},
            },
        };
    } else if (m_demoScenario == 1) {
        // Scenario 1: Combat & Quantum Spooling (Anvil F7A Hornet Mk II).
        actor.state.locomotion = sc::LocomotionState::Seated;
        actor.state.crewRole = sc::CrewRole::Pilot;
        actor.state.seatName = "Pilot Seat";
        actor.state.operatorMode = sc::OperatorMode::QuantumNavigation;
        actor.state.crimeStat = 1;
        actor.state.location = sc::ActorLocation{
            {{"stanton", "Stanton"}, {"microtech", "microTech"}},
            sc::LocationName{"mt_ps", "microTech Protection Services"},
            false,
        };
        actor.vitals.heartRate = static_cast<float>(108.0 + 8.0 * std::sin(t * 2.0));

        sc::VehicleState v;
        v.name = "Anvil F7A Hornet Mk II";
        v.className = "ANVL_Hornet_F7A_Mk2";
        v.manufacturer = "Anvil Aerospace";
        v.type = sc::VehicleType::Spaceship;
        v.lightsEnabled = false;
        v.health = 0.74f;
        v.masterMode = sc::VehicleMasterModeState{sc::VehicleMasterMode::Navigation, true};

        sc::VehicleFlight fl;
        fl.state.isLanded = false;
        fl.state.gear = sc::DeploymentState::Retracted;
        fl.settings.coupled = {true, false};
        fl.settings.esp = {true, true};
        fl.settings.gSafe = {true, false};
        fl.settings.speedLimiter = {true, false};
        fl.settings.ifcsCore = {true, true};
        fl.instruments.speed = static_cast<float>(945.0 + 35.0 * std::sin(t * 0.9));
        fl.instruments.hydrogenFuel = 0.42f;
        fl.instruments.quantumFuel = 0.61f;
        fl.instruments.gMeter = sc::Gauge{static_cast<float>(3.9 + 1.4 * std::sin(t * 1.4)), 6.8f};
        fl.instruments.boost = {true, 0.85f, static_cast<float>(0.22 + 0.08 * std::sin(t)), true};
        fl.instruments.radarAltitude = 0.0f;
        fl.instruments.verticalSpeedIndicator = -42.5f;
        fl.instruments.atmosphericDensity = 0.0f;
        fl.instruments.heading = static_cast<float>(std::fmod(278.0 + t * 9.0, 360.0));
        v.flight = fl;

        v.power = sc::VehiclePowerState{true, true, true, true, true, false, true, true, true};
        v.shields = sc::VehicleShields{0.56f, {0.31f, 0.84f, 0.42f, 0.67f}};
        v.annunciators = sc::VehicleAnnunciator{
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::MinorOn,
            sc::AnnunciatorState::MinorFlashing, sc::AnnunciatorState::MinorOn, sc::AnnunciatorState::Nominal,
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::MajorFlashing,
            sc::AnnunciatorState::MajorOn,
        };
        const double cycle = std::fmod(t * 0.08, 1.0);
        v.quantumTravel = sc::VehicleQuantumTravel{
            sc::QuantumTravelState::Traveling,
            1.0f,
            1.0f,
            sc::LocationName{"new_babbage", "New Babbage"},
            static_cast<float>(std::max(1.0, 48.0 * (1.0 - cycle))),
            std::max(1000.0, 14.2e9 * (1.0 - cycle)),
        };
        frame.vehicle = v;

        frame.weapons = sc::WeaponsFrame{
            sc::WeaponsSettings{false, true, true, true, true, false, true, true},
            1,
            "Combat Group",
            {
                {"M6A Laser Cannon (Nose)", true, true, true},
                {"M6A Laser Cannon (Turret)", true, true, true},
                {"CF-337 Panther (Left Wing)", true, false, true},
                {"CF-337 Panther (Right Wing)", true, true, true},
            },
            {
                {sc::CountermeasureType::Decoy, 14},
                {sc::CountermeasureType::Noise, 4},
            },
        };
    } else if (m_demoScenario == 2) {
        // Scenario 2: Manned Turret Gunner.
        actor.state.locomotion = sc::LocomotionState::Seated;
        actor.state.crewRole = sc::CrewRole::Gunner;
        actor.state.seatName = "Dorsal Twin S7 Turret";
        actor.state.operatorMode = sc::OperatorMode::Turret;
        actor.state.location = sc::ActorLocation{
            {{"stanton", "Stanton"}, {"crusader", "Crusader"}, {"yela", "Yela Belt"}},
            sc::LocationName{"crusader_sec", "Crusader Security"},
            false,
        };
        actor.vitals.heartRate = static_cast<float>(92.0 + 5.0 * std::sin(t * 1.5));

        sc::VehicleState v;
        v.name = "RSI Perseus";
        v.className = "RSI_Perseus";
        v.manufacturer = "Roberts Space Industries";
        v.type = sc::VehicleType::Spaceship;
        v.health = 0.89f;
        v.shields = sc::VehicleShields{0.81f, {0.72f, 0.91f, 0.78f, 0.83f}};
        v.annunciators = sc::VehicleAnnunciator{
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal,
            sc::AnnunciatorState::MinorOn, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal,
            sc::AnnunciatorState::Nominal, sc::AnnunciatorState::Nominal, sc::AnnunciatorState::MajorFlashing,
            sc::AnnunciatorState::Nominal,
        };
        frame.vehicle = v;
        frame.turret = sc::TurretFrame{true};
        frame.weapons = sc::WeaponsFrame{
            sc::WeaponsSettings{false, true, true, true, true, false, false, false},
            0,
            "Dorsal S7 Battery",
            {
                {"Behring S7 Medusa Cannon — Left", true, true, true},
                {"Behring S7 Medusa Cannon — Right", true, true, true},
                {"Point Defense Repeater — Aux", true, false, false},
            },
            {
                {sc::CountermeasureType::Decoy, 36},
                {sc::CountermeasureType::Noise, 10},
            },
        };
    } else if (m_demoScenario == 3) {
        // Scenario 3: On-Foot FPS (Hurston / Lorville).
        actor.state.locomotion = sc::LocomotionState::OnFoot;
        actor.state.location = sc::ActorLocation{
            {{"stanton", "Stanton"}, {"hurston", "Hurston"}, {"lorville", "Lorville — Teasa Spaceport"}},
            sc::LocationName{"hurston_dyn", "Hurston Dynamics"},
            true,
        };
        actor.state.trackedContract = sc::ActorContract{
            2,
            sc::ContractDetails{
                "merc_bunker_04",
                "Defend Occupants: HDSF-Adlai",
                "Hurston Dynamics",
                "Eliminate remaining hostiles inside underground facility",
                7,
                10,
                nowMs + 920 * 1000,
            },
        };
        actor.vitals.health = {94.0f, 100.0f};
        actor.vitals.oxygen = {99.0f, 100.0f};
        actor.vitals.hunger = {81.0f, 100.0f};
        actor.vitals.thirst = {68.0f, 100.0f};
        actor.vitals.bodyTemperature = {37.2f, 40.0f};
        actor.vitals.heartRate = static_cast<float>(78.0 + 3.0 * std::sin(t * 1.3));
        actor.vitals.gravity = 1.00f;
        actor.vitals.pressure = 1.12f;
        actor.vitals.intoxicationLevel = 0;
        actor.environment.externalTemperature = 38.4f;
        actor.environment.ambientRadiationRate = 0.08f;
        actor.environment.breathableAtmosphere = false;
    } else {
        // Scenario 4: EVA Zero-G (Yela Asteroid Belt).
        actor.state.locomotion = sc::LocomotionState::Eva;
        actor.state.location = sc::ActorLocation{
            {{"stanton", "Stanton"}, {"crusader", "Crusader"}, {"yela_belt", "Yela Asteroid Belt"}},
            sc::LocationName{"crusader_sec", "Crusader Security"},
            false,
        };
        actor.state.trackedContract = sc::ActorContract{
            3,
            sc::ContractDetails{
                "eva_blackbox_09",
                "Black Box Recovery: Covalex Wreck",
                "Covalex Shipping",
                "Retrieve flight recorder from derelict hull",
                1,
                2,
                nowMs + 640 * 1000,
            },
        };
        actor.vitals.health = {88.0f, 100.0f};
        actor.vitals.oxygen = {static_cast<float>(64.0 - std::fmod(t * 0.25, 12.0)), 100.0f};
        actor.vitals.hunger = {72.0f, 100.0f};
        actor.vitals.thirst = {61.0f, 100.0f};
        actor.vitals.bodyTemperature = {36.4f, 40.0f};
        actor.vitals.heartRate = static_cast<float>(104.0 + 6.0 * std::sin(t * 1.9));
        actor.vitals.gravity = 0.0f;
        actor.vitals.pressure = 0.0f;
        actor.environment.externalTemperature = -148.5f;
        actor.environment.ambientRadiationRate = 0.42f;
        actor.environment.breathableAtmosphere = false;
    }

    frame.actor = actor;
    applyFrame(frame);
}
