#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>
#include <cstdint>
#include <optional>

namespace sc {

struct Availability {
    bool enabled = false;
    bool active = false;
};

struct Gauge {
    float current = 0.0f;
    float max = 0.0f;
};

enum class DeploymentState {
    Unspecified = 0,
    Retracted = 1,
    Deploying = 2,
    Deployed = 3,
    Retracting = 4,
};

struct VehicleDoorState {
    enum class OpenState { Unspecified = 0, Opened = 1, Closed = 2 };
    enum class LockState { Unspecified = 0, Unlocked = 1, Locked = 2 };
    OpenState openState = OpenState::Unspecified;
    LockState lockState = LockState::Unspecified;
};

enum class VehicleType {
    Unspecified = 0,
    Spaceship = 1,
    Ground = 2,
    Gravlev = 3,
    Boat = 4,
};

enum class VehicleMasterMode {
    Unspecified = 0,
    Navigation = 1,
    Scm = 2,
    Stealth = 3,
};

enum class AnnunciatorState {
    Unspecified = 0,
    Nominal = 1,
    Off = 2,
    MinorFlashing = 3,
    MinorOn = 4,
    MajorFlashing = 5,
    MajorOn = 6,
};

enum class LocomotionState {
    Unspecified = 0,
    OnFoot = 1,
    Eva = 2,
    Seated = 3,
};

enum class CrewRole {
    Unspecified = 0,
    Pilot = 1,
    Gunner = 2,
    Crew = 3,
};

enum class OperatorMode {
    Unspecified = 0,
    Inactive = 1,
    Flight = 2,
    Combat = 3,
    Turret = 4,
    Missile = 5,
    Scanning = 6,
    Mining = 7,
    QuantumNavigation = 8,
    Refuel = 9,
    Salvage = 11,
};

enum class QuantumTravelState {
    Unspecified = 0,
    Off = 1,
    Idle = 2,
    Aligning = 3,
    Traveling = 4,
    Cooldown = 5,
};

enum class GameState {
    Unspecified = 0,
    FrontEnd = 1,
    Loading = 2,
    InGame = 3,
};

enum class GameEventType {
    Unspecified = 0,
    ActorSpawn = 1,
    ActorDead = 2,
    ActorEnterSeat = 3,
    ActorLeaveSeat = 4,
    ActorRespawn = 5,
    ActorDowned = 6,
};

enum class CountermeasureType {
    Unspecified = 0,
    Decoy = 1,
    Noise = 2,
};

struct LocationName {
    QString id;
    QString displayName;
};

struct VehicleFlightState {
    bool isLanded = false;
    std::optional<DeploymentState> gear;
    std::optional<DeploymentState> vtol;
    std::optional<DeploymentState> transformation;
};

struct VehicleFlightSettings {
    Availability coupled;
    Availability esp;
    Availability gravityCompensation;
    Availability gSafe;
    Availability cruiseMode;
    bool spacebrakeEnablesBoost = false;
    Availability speedLimiter;
    Availability proximityAssist;
    Availability proximityAssistLanding;
    Availability stability;
    Availability ifcsCore;
    Availability windCompensation;
    Availability commandBehaviour;
    bool lightAmplification = false;
};

struct VehicleThrusterBoost {
    bool engaged = false;
    float output = 0.0f;
    float reserves = 0.0f;
    bool critical = false;
};

struct VehicleFlightInstruments {
    float speed = 0.0f;
    float hydrogenFuel = 0.0f;
    std::optional<float> quantumFuel;
    std::optional<Gauge> gMeter;
    VehicleThrusterBoost boost;
    std::optional<float> altitude;
    float radarAltitude = 0.0f;
    float verticalSpeedIndicator = 0.0f;
    float atmosphericDensity = 0.0f;
    float heading = 0.0f;
};

struct VehicleFlight {
    VehicleFlightState state;
    VehicleFlightSettings settings;
    VehicleFlightInstruments instruments;
};

struct VehiclePowerState {
    bool powerplants = false;
    bool engines = false;
    bool weapons = false;
    bool coolers = false;
    bool lifeSupport = false;
    bool gravityGenerators = false;
    bool sensors = false;
    bool shieldGenerators = false;
    bool shieldEmitters = false;
};

struct VehicleAnnunciator {
    AnnunciatorState pwr = AnnunciatorState::Unspecified;
    AnnunciatorState wpn = AnnunciatorState::Unspecified;
    AnnunciatorState thr = AnnunciatorState::Unspecified;
    AnnunciatorState shld = AnnunciatorState::Unspecified;
    AnnunciatorState cool = AnnunciatorState::Unspecified;
    AnnunciatorState qdrv = AnnunciatorState::Unspecified;
    AnnunciatorState radr = AnnunciatorState::Unspecified;
    AnnunciatorState prox = AnnunciatorState::Unspecified;
    AnnunciatorState hit = AnnunciatorState::Unspecified;
    AnnunciatorState misl = AnnunciatorState::Unspecified;
};

struct VehicleShields {
    float level = 0.0f;
    QVector<float> faces;
};

struct VehicleMasterModeState {
    VehicleMasterMode mode = VehicleMasterMode::Unspecified;
    bool spooled = false;
};

struct VehicleQuantumTravel {
    QuantumTravelState state = QuantumTravelState::Unspecified;
    float spoolRatio = 0.0f;
    float calibrationRatio = 0.0f;
    std::optional<LocationName> destination;
    std::optional<float> etaSeconds;
    std::optional<double> remainingDistanceM;
};

struct VehicleState {
    QString name;
    QString className;
    QString manufacturer;
    VehicleType type = VehicleType::Unspecified;
    bool lightsEnabled = false;
    std::optional<VehicleDoorState> doors;
    std::optional<VehicleAnnunciator> annunciators;
    std::optional<VehicleFlight> flight;
    std::optional<VehiclePowerState> power;
    std::optional<VehicleShields> shields;
    std::optional<float> health;
    std::optional<VehicleMasterModeState> masterMode;
    std::optional<VehicleQuantumTravel> quantumTravel;
};

struct WeaponsSettings {
    bool fallbackConvergenceDistance = false;
    bool magnifiedUi = false;
    bool precisionLines = false;
    bool staggeredFire = false;
    bool useLagPips = false;
    bool useSinglePips = false;
    bool useFadingPips = false;
    bool gimbalsLocked = false;
};

struct WeaponState {
    QString name;
    bool isPowered = false;
    bool readyToFire = false;
    bool containedInPreset = false;
};

struct Countermeasures {
    CountermeasureType type = CountermeasureType::Unspecified;
    uint32_t amount = 0;
};

struct WeaponsFrame {
    WeaponsSettings settings;
    uint32_t presetIndex = 0;
    QString presetName;
    QVector<WeaponState> weapons;
    QVector<Countermeasures> countermeasures;
};

struct ActorLocation {
    QVector<LocationName> hierarchy;
    std::optional<LocationName> jurisdiction;
    bool armisticeZone = false;
};

struct ContractDetails {
    QString contractId;
    QString title;
    QString giverName;
    std::optional<QString> currentObjective;
    uint32_t objectivesCompleted = 0;
    uint32_t objectivesTotal = 0;
    std::optional<int64_t> endsAtUnixMs;
};

struct ActorContract {
    uint32_t revision = 0;
    std::optional<ContractDetails> details;
};

struct ActorVitals {
    Gauge health;
    Gauge oxygen;
    Gauge hunger;
    Gauge thirst;
    Gauge bodyTemperature;
    float heartRate = 0.0f;
    float gravity = 0.0f;
    float pressure = 0.0f;
    int32_t intoxicationLevel = 0;
};

struct ActorEnvironment {
    float externalTemperature = 0.0f;
    float ambientRadiationRate = 0.0f;
    bool breathableAtmosphere = false;
};

struct ActorState {
    LocomotionState locomotion = LocomotionState::Unspecified;
    CrewRole crewRole = CrewRole::Unspecified;
    QString seatName;
    int64_t uecBalance = 0;
    std::optional<OperatorMode> operatorMode;
    std::optional<ActorLocation> location;
    std::optional<ActorContract> trackedContract;
    uint32_t crimeStat = 0;
    QString playerName;
};

struct ActorFrame {
    ActorVitals vitals;
    ActorState state;
    ActorEnvironment environment;
};

struct TurretFrame {
    bool lightAmplification = false;
};

struct ForceFeedbackFrame {
    float gunfire = 0.0f;
    float stickShaker = 0.0f;
};

struct VideoMemory {
    uint32_t usedMb = 0;
    uint32_t budgetMb = 0;
};

struct NetworkStats {
    float pingMs = 0.0f;
    float packetLossPercent = 0.0f;
    uint32_t bitsPerSecondIn = 0;
    uint32_t bitsPerSecondOut = 0;
};

struct ServerPerformance {
    float fps = 0.0f;
    float minFrameTimeMs = 0.0f;
    float maxFrameTimeMs = 0.0f;
    uint32_t hitchCount = 0;
};

struct GameDebugInfo {
    float fps = 0.0f;
    float frameTimeMs = 0.0f;
    float mainThreadMs = 0.0f;
    float renderThreadMs = 0.0f;
    std::optional<float> gpuMs;
    std::optional<VideoMemory> vram;
    std::optional<NetworkStats> network;
    std::optional<ServerPerformance> server;
    int64_t universeTimeUnixMs = 0;
    std::optional<QString> shardId;
    std::optional<QString> shardName;
};

struct GameFrame {
    GameState state = GameState::Unspecified;
    bool menuOpen = false;
    QString gameMode;
    std::optional<GameDebugInfo> debug;
};

struct FrameHeader {
    uint64_t sequence = 0;
    int64_t gameTimeUnixMs = 0;
};

struct TelemetryFrame {
    FrameHeader header;
    std::optional<VehicleState> vehicle;
    std::optional<WeaponsFrame> weapons;
    QVector<GameEventType> events;
    std::optional<ActorFrame> actor;
    std::optional<ForceFeedbackFrame> forceFeedback;
    std::optional<TurretFrame> turret;
    GameFrame game;
};

// Decodes a serialized sc.game.telemetry.v1.TelemetryStreamResponse protobuf message.
// Returns std::nullopt if the wire encoding is truncated or malformed.
std::optional<TelemetryFrame> decodeTelemetryFrame(const QByteArray &data);

// Encodes a TelemetryFrame back to protobuf wire format (used by tests and mock servers).
QByteArray encodeTelemetryFrame(const TelemetryFrame &frame);

} // namespace sc
