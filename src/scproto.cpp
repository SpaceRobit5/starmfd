#include "scproto.h"

#include <cstring>

namespace sc {
namespace {

enum WireType : uint32_t {
    Varint = 0,
    Fixed64 = 1,
    LengthDelimited = 2,
    Fixed32 = 5,
};

struct Reader {
    const uint8_t *ptr = nullptr;
    const uint8_t *end = nullptr;
    bool ok = true;

    bool atEnd() const { return ptr >= end; }

    bool readVarint(uint64_t &out) {
        out = 0;
        unsigned shift = 0;
        while (ptr < end && shift < 64) {
            const uint8_t b = *ptr++;
            out |= static_cast<uint64_t>(b & 0x7Fu) << shift;
            if ((b & 0x80u) == 0)
                return true;
            shift += 7;
        }
        ok = false;
        return false;
    }

    bool readFixed32(uint32_t &out) {
        if (end - ptr < 4) {
            ok = false;
            return false;
        }
        out = static_cast<uint32_t>(ptr[0])
              | (static_cast<uint32_t>(ptr[1]) << 8)
              | (static_cast<uint32_t>(ptr[2]) << 16)
              | (static_cast<uint32_t>(ptr[3]) << 24);
        ptr += 4;
        return true;
    }

    bool readFixed64(uint64_t &out) {
        if (end - ptr < 8) {
            ok = false;
            return false;
        }
        out = static_cast<uint64_t>(ptr[0])
              | (static_cast<uint64_t>(ptr[1]) << 8)
              | (static_cast<uint64_t>(ptr[2]) << 16)
              | (static_cast<uint64_t>(ptr[3]) << 24)
              | (static_cast<uint64_t>(ptr[4]) << 32)
              | (static_cast<uint64_t>(ptr[5]) << 40)
              | (static_cast<uint64_t>(ptr[6]) << 48)
              | (static_cast<uint64_t>(ptr[7]) << 56);
        ptr += 8;
        return true;
    }

    bool readFloat(float &out) {
        uint32_t bits = 0;
        if (!readFixed32(bits))
            return false;
        std::memcpy(&out, &bits, sizeof(float));
        return true;
    }

    bool readDouble(double &out) {
        uint64_t bits = 0;
        if (!readFixed64(bits))
            return false;
        std::memcpy(&out, &bits, sizeof(double));
        return true;
    }

    bool readBool(bool &out) {
        uint64_t v = 0;
        if (!readVarint(v))
            return false;
        out = (v != 0);
        return true;
    }

    bool readTag(uint32_t &field, uint32_t &wire) {
        uint64_t tag = 0;
        if (!readVarint(tag) || tag == 0) {
            ok = false;
            return false;
        }
        field = static_cast<uint32_t>(tag >> 3);
        wire = static_cast<uint32_t>(tag & 0x7u);
        return field != 0;
    }

    bool readSubReader(Reader &sub) {
        uint64_t len = 0;
        if (!readVarint(len) || len > static_cast<uint64_t>(end - ptr)) {
            ok = false;
            return false;
        }
        sub.ptr = ptr;
        sub.end = ptr + len;
        sub.ok = true;
        ptr += len;
        return true;
    }

    bool readString(QString &out) {
        Reader sub;
        if (!readSubReader(sub))
            return false;
        out = QString::fromUtf8(reinterpret_cast<const char *>(sub.ptr),
                                static_cast<qsizetype>(sub.end - sub.ptr));
        return true;
    }

    bool skip(uint32_t wire) {
        uint64_t dummy64 = 0;
        uint32_t dummy32 = 0;
        Reader sub;
        switch (wire) {
        case Varint:
            return readVarint(dummy64);
        case Fixed64:
            return readFixed64(dummy64);
        case LengthDelimited:
            return readSubReader(sub);
        case Fixed32:
            return readFixed32(dummy32);
        default:
            ok = false;
            return false;
        }
    }
};

template <typename Fn>
bool decodeSub(Reader &r, uint32_t wire, Fn &&fn) {
    if (wire != LengthDelimited)
        return r.skip(wire);
    Reader sub;
    if (!r.readSubReader(sub))
        return false;
    fn(sub);
    if (!sub.ok)
        r.ok = false;
    return sub.ok;
}

void decodeAvailability(Reader &r, Availability &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1 && w == Varint)
            r.readBool(out.enabled);
        else if (f == 2 && w == Varint)
            r.readBool(out.active);
        else
            r.skip(w);
    }
}

void decodeGauge(Reader &r, Gauge &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1 && w == Fixed32)
            r.readFloat(out.current);
        else if (f == 2 && w == Fixed32)
            r.readFloat(out.max);
        else
            r.skip(w);
    }
}

void decodeLocationName(Reader &r, LocationName &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1 && w == LengthDelimited)
            r.readString(out.id);
        else if (f == 2 && w == LengthDelimited)
            r.readString(out.displayName);
        else
            r.skip(w);
    }
}

void decodeHeader(Reader &r, FrameHeader &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        if (f == 1 && w == Varint && r.readVarint(v))
            out.sequence = v;
        else if (f == 2 && w == Varint && r.readVarint(v))
            out.gameTimeUnixMs = static_cast<int64_t>(v);
        else
            r.skip(w);
    }
}

void decodeDoorState(Reader &r, VehicleDoorState &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        if (f == 1 && w == Varint && r.readVarint(v))
            out.openState = static_cast<VehicleDoorState::OpenState>(v);
        else if (f == 2 && w == Varint && r.readVarint(v))
            out.lockState = static_cast<VehicleDoorState::LockState>(v);
        else
            r.skip(w);
    }
}

void decodeFlightState(Reader &r, VehicleFlightState &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        if (f == 1 && w == Varint)
            r.readBool(out.isLanded);
        else if (f == 2 && w == Varint && r.readVarint(v))
            out.gear = static_cast<DeploymentState>(v);
        else if (f == 3 && w == Varint && r.readVarint(v))
            out.vtol = static_cast<DeploymentState>(v);
        else if (f == 4 && w == Varint && r.readVarint(v))
            out.transformation = static_cast<DeploymentState>(v);
        else
            r.skip(w);
    }
}

void decodeFlightSettings(Reader &r, VehicleFlightSettings &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        switch (f) {
        case 1: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.coupled); }); break;
        case 2: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.esp); }); break;
        case 3: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.gravityCompensation); }); break;
        case 4: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.gSafe); }); break;
        case 5: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.cruiseMode); }); break;
        case 6: if (w == Varint) r.readBool(out.spacebrakeEnablesBoost); else r.skip(w); break;
        case 7: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.speedLimiter); }); break;
        case 8: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.proximityAssist); }); break;
        case 9: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.proximityAssistLanding); }); break;
        case 10: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.stability); }); break;
        case 11: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.ifcsCore); }); break;
        case 16: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.windCompensation); }); break;
        case 18: decodeSub(r, w, [&](Reader &s) { decodeAvailability(s, out.commandBehaviour); }); break;
        case 19: if (w == Varint) r.readBool(out.lightAmplification); else r.skip(w); break;
        default: r.skip(w); break;
        }
    }
}

void decodeBoost(Reader &r, VehicleThrusterBoost &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1 && w == Varint)
            r.readBool(out.engaged);
        else if (f == 2 && w == Fixed32)
            r.readFloat(out.output);
        else if (f == 3 && w == Fixed32)
            r.readFloat(out.reserves);
        else if (f == 4 && w == Varint)
            r.readBool(out.critical);
        else
            r.skip(w);
    }
}

void decodeFlightInstruments(Reader &r, VehicleFlightInstruments &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        float fl = 0.0f;
        switch (f) {
        case 1: if (w == Fixed32) r.readFloat(out.speed); else r.skip(w); break;
        case 2: if (w == Fixed32) r.readFloat(out.hydrogenFuel); else r.skip(w); break;
        case 3: if (w == Fixed32 && r.readFloat(fl)) out.quantumFuel = fl; else r.skip(w); break;
        case 4: decodeSub(r, w, [&](Reader &s) {
            if (!out.gMeter)
                out.gMeter.emplace();
            decodeGauge(s, *out.gMeter);
        }); break;
        case 5: decodeSub(r, w, [&](Reader &s) { decodeBoost(s, out.boost); }); break;
        case 6: if (w == Fixed32 && r.readFloat(fl)) out.altitude = fl; else r.skip(w); break;
        case 7: if (w == Fixed32) r.readFloat(out.radarAltitude); else r.skip(w); break;
        case 8: if (w == Fixed32) r.readFloat(out.verticalSpeedIndicator); else r.skip(w); break;
        case 9: if (w == Fixed32) r.readFloat(out.atmosphericDensity); else r.skip(w); break;
        case 10: if (w == Fixed32) r.readFloat(out.heading); else r.skip(w); break;
        default: r.skip(w); break;
        }
    }
}

void decodeFlight(Reader &r, VehicleFlight &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1)
            decodeSub(r, w, [&](Reader &s) { decodeFlightState(s, out.state); });
        else if (f == 2)
            decodeSub(r, w, [&](Reader &s) { decodeFlightSettings(s, out.settings); });
        else if (f == 3)
            decodeSub(r, w, [&](Reader &s) { decodeFlightInstruments(s, out.instruments); });
        else
            r.skip(w);
    }
}

void decodePowerState(Reader &r, VehiclePowerState &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (w != Varint) {
            r.skip(w);
            continue;
        }
        switch (f) {
        case 1: r.readBool(out.powerplants); break;
        case 2: r.readBool(out.engines); break;
        case 3: r.readBool(out.weapons); break;
        case 4: r.readBool(out.coolers); break;
        case 5: r.readBool(out.lifeSupport); break;
        case 6: r.readBool(out.gravityGenerators); break;
        case 7: r.readBool(out.sensors); break;
        case 8: r.readBool(out.shieldGenerators); break;
        case 9: r.readBool(out.shieldEmitters); break;
        default: r.skip(w); break;
        }
    }
}

void decodeAnnunciator(Reader &r, VehicleAnnunciator &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        if (w != Varint || !r.readVarint(v)) {
            if (w != Varint)
                r.skip(w);
            continue;
        }
        const auto s = static_cast<AnnunciatorState>(v);
        switch (f) {
        case 1: out.pwr = s; break;
        case 2: out.wpn = s; break;
        case 3: out.thr = s; break;
        case 4: out.shld = s; break;
        case 5: out.cool = s; break;
        case 6: out.qdrv = s; break;
        case 7: out.radr = s; break;
        case 8: out.prox = s; break;
        case 9: out.hit = s; break;
        case 10: out.misl = s; break;
        default: break;
        }
    }
}

void decodeShields(Reader &r, VehicleShields &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1 && w == Fixed32) {
            r.readFloat(out.level);
        } else if (f == 2 && w == Fixed32) {
            float face = 0.0f;
            if (r.readFloat(face))
                out.faces.append(face);
        } else if (f == 2 && w == LengthDelimited) {
            // Packed repeated float in proto3.
            decodeSub(r, w, [&](Reader &s) {
                while (!s.atEnd()) {
                    float face = 0.0f;
                    if (!s.readFloat(face))
                        break;
                    out.faces.append(face);
                }
            });
        } else {
            r.skip(w);
        }
    }
}

void decodeMasterMode(Reader &r, VehicleMasterModeState &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        if (f == 1 && w == Varint && r.readVarint(v))
            out.mode = static_cast<VehicleMasterMode>(v);
        else if (f == 2 && w == Varint)
            r.readBool(out.spooled);
        else
            r.skip(w);
    }
}

void decodeQuantumTravel(Reader &r, VehicleQuantumTravel &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        float fl = 0.0f;
        double dbl = 0.0;
        switch (f) {
        case 1: if (w == Varint && r.readVarint(v)) out.state = static_cast<QuantumTravelState>(v); else r.skip(w); break;
        case 2: if (w == Fixed32) r.readFloat(out.spoolRatio); else r.skip(w); break;
        case 3: if (w == Fixed32) r.readFloat(out.calibrationRatio); else r.skip(w); break;
        case 4: decodeSub(r, w, [&](Reader &s) {
            if (!out.destination)
                out.destination.emplace();
            decodeLocationName(s, *out.destination);
        }); break;
        case 5: if (w == Fixed32 && r.readFloat(fl)) out.etaSeconds = fl; else r.skip(w); break;
        case 6: if (w == Fixed64 && r.readDouble(dbl)) out.remainingDistanceM = dbl; else r.skip(w); break;
        default: r.skip(w); break;
        }
    }
}

void decodeVehicleState(Reader &r, VehicleState &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        float fl = 0.0f;
        switch (f) {
        case 1: if (w == LengthDelimited) r.readString(out.name); else r.skip(w); break;
        case 2: if (w == LengthDelimited) r.readString(out.className); else r.skip(w); break;
        case 3: if (w == LengthDelimited) r.readString(out.manufacturer); else r.skip(w); break;
        case 4: if (w == Varint && r.readVarint(v)) out.type = static_cast<VehicleType>(v); else r.skip(w); break;
        case 5: if (w == Varint) r.readBool(out.lightsEnabled); else r.skip(w); break;
        case 6: decodeSub(r, w, [&](Reader &s) { if (!out.doors) out.doors.emplace(); decodeDoorState(s, *out.doors); }); break;
        case 7: decodeSub(r, w, [&](Reader &s) { if (!out.annunciators) out.annunciators.emplace(); decodeAnnunciator(s, *out.annunciators); }); break;
        case 8: decodeSub(r, w, [&](Reader &s) { if (!out.flight) out.flight.emplace(); decodeFlight(s, *out.flight); }); break;
        case 9: decodeSub(r, w, [&](Reader &s) { if (!out.power) out.power.emplace(); decodePowerState(s, *out.power); }); break;
        case 10: decodeSub(r, w, [&](Reader &s) { if (!out.shields) out.shields.emplace(); decodeShields(s, *out.shields); }); break;
        case 11: if (w == Fixed32 && r.readFloat(fl)) out.health = fl; else r.skip(w); break;
        case 12: decodeSub(r, w, [&](Reader &s) { if (!out.masterMode) out.masterMode.emplace(); decodeMasterMode(s, *out.masterMode); }); break;
        case 13: decodeSub(r, w, [&](Reader &s) { if (!out.quantumTravel) out.quantumTravel.emplace(); decodeQuantumTravel(s, *out.quantumTravel); }); break;
        default: r.skip(w); break;
        }
    }
}

void decodeVehicleFrame(Reader &r, std::optional<VehicleState> &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 2) {
            decodeSub(r, w, [&](Reader &s) {
                if (!out)
                    out.emplace();
                decodeVehicleState(s, *out);
            });
        } else {
            r.skip(w);
        }
    }
}

void decodeWeaponsSettings(Reader &r, WeaponsSettings &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (w != Varint) {
            r.skip(w);
            continue;
        }
        switch (f) {
        case 1: r.readBool(out.fallbackConvergenceDistance); break;
        case 2: r.readBool(out.magnifiedUi); break;
        case 3: r.readBool(out.precisionLines); break;
        case 4: r.readBool(out.staggeredFire); break;
        case 5: r.readBool(out.useLagPips); break;
        case 6: r.readBool(out.useSinglePips); break;
        case 7: r.readBool(out.useFadingPips); break;
        case 8: r.readBool(out.gimbalsLocked); break;
        default: r.skip(w); break;
        }
    }
}

void decodeWeaponState(Reader &r, WeaponState &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1 && w == LengthDelimited)
            r.readString(out.name);
        else if (f == 2 && w == Varint)
            r.readBool(out.isPowered);
        else if (f == 3 && w == Varint)
            r.readBool(out.readyToFire);
        else if (f == 4 && w == Varint)
            r.readBool(out.containedInPreset);
        else
            r.skip(w);
    }
}

void decodeCountermeasures(Reader &r, Countermeasures &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        if (f == 1 && w == Varint && r.readVarint(v))
            out.type = static_cast<CountermeasureType>(v);
        else if (f == 2 && w == Varint && r.readVarint(v))
            out.amount = static_cast<uint32_t>(v);
        else
            r.skip(w);
    }
}

void decodeWeaponsFrame(Reader &r, WeaponsFrame &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        switch (f) {
        case 1: decodeSub(r, w, [&](Reader &s) { decodeWeaponsSettings(s, out.settings); }); break;
        case 2: if (w == Varint && r.readVarint(v)) out.presetIndex = static_cast<uint32_t>(v); else r.skip(w); break;
        case 3: if (w == LengthDelimited) r.readString(out.presetName); else r.skip(w); break;
        case 4: decodeSub(r, w, [&](Reader &s) {
            WeaponState ws;
            decodeWeaponState(s, ws);
            out.weapons.append(ws);
        }); break;
        case 5: decodeSub(r, w, [&](Reader &s) {
            Countermeasures cm;
            decodeCountermeasures(s, cm);
            out.countermeasures.append(cm);
        }); break;
        default: r.skip(w); break;
        }
    }
}

void decodeEventsFrame(Reader &r, QVector<GameEventType> &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1) {
            decodeSub(r, w, [&](Reader &s) {
                uint32_t ef = 0, ew = 0;
                while (!s.atEnd() && s.readTag(ef, ew)) {
                    uint64_t v = 0;
                    if (ef == 1 && ew == Varint && s.readVarint(v))
                        out.append(static_cast<GameEventType>(v));
                    else
                        s.skip(ew);
                }
            });
        } else {
            r.skip(w);
        }
    }
}

void decodeActorVitals(Reader &r, ActorVitals &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        switch (f) {
        case 1: decodeSub(r, w, [&](Reader &s) { decodeGauge(s, out.health); }); break;
        case 2: decodeSub(r, w, [&](Reader &s) { decodeGauge(s, out.oxygen); }); break;
        case 3: decodeSub(r, w, [&](Reader &s) { decodeGauge(s, out.hunger); }); break;
        case 4: decodeSub(r, w, [&](Reader &s) { decodeGauge(s, out.thirst); }); break;
        case 5: decodeSub(r, w, [&](Reader &s) { decodeGauge(s, out.bodyTemperature); }); break;
        case 7: if (w == Fixed32) r.readFloat(out.heartRate); else r.skip(w); break;
        case 8: if (w == Fixed32) r.readFloat(out.gravity); else r.skip(w); break;
        case 9: if (w == Fixed32) r.readFloat(out.pressure); else r.skip(w); break;
        case 10: if (w == Varint && r.readVarint(v)) out.intoxicationLevel = static_cast<int32_t>(v); else r.skip(w); break;
        default: r.skip(w); break;
        }
    }
}

void decodeActorLocation(Reader &r, ActorLocation &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1) {
            decodeSub(r, w, [&](Reader &s) {
                LocationName loc;
                decodeLocationName(s, loc);
                out.hierarchy.append(loc);
            });
        } else if (f == 2) {
            decodeSub(r, w, [&](Reader &s) {
                if (!out.jurisdiction)
                    out.jurisdiction.emplace();
                decodeLocationName(s, *out.jurisdiction);
            });
        } else if (f == 3 && w == Varint) {
            r.readBool(out.armisticeZone);
        } else {
            r.skip(w);
        }
    }
}

void decodeContractDetails(Reader &r, ContractDetails &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        switch (f) {
        case 1: if (w == LengthDelimited) r.readString(out.contractId); else r.skip(w); break;
        case 2: if (w == LengthDelimited) r.readString(out.title); else r.skip(w); break;
        case 3: if (w == LengthDelimited) r.readString(out.giverName); else r.skip(w); break;
        case 4: decodeSub(r, w, [&](Reader &s) {
            uint32_t of = 0, ow = 0;
            QString obj;
            while (!s.atEnd() && s.readTag(of, ow)) {
                if (of == 1 && ow == LengthDelimited)
                    s.readString(obj);
                else
                    s.skip(ow);
            }
            out.currentObjective = obj;
        }); break;
        case 5: if (w == Varint && r.readVarint(v)) out.objectivesCompleted = static_cast<uint32_t>(v); else r.skip(w); break;
        case 6: if (w == Varint && r.readVarint(v)) out.objectivesTotal = static_cast<uint32_t>(v); else r.skip(w); break;
        case 7: if (w == Varint && r.readVarint(v)) out.endsAtUnixMs = static_cast<int64_t>(v); else r.skip(w); break;
        default: r.skip(w); break;
        }
    }
}

void decodeActorContract(Reader &r, ActorContract &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        if (f == 1 && w == Varint && r.readVarint(v)) {
            out.revision = static_cast<uint32_t>(v);
        } else if (f == 2) {
            decodeSub(r, w, [&](Reader &s) {
                if (!out.details)
                    out.details.emplace();
                decodeContractDetails(s, *out.details);
            });
        } else {
            r.skip(w);
        }
    }
}

void decodeActorState(Reader &r, ActorState &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        switch (f) {
        case 1: if (w == Varint && r.readVarint(v)) out.locomotion = static_cast<LocomotionState>(v); else r.skip(w); break;
        case 2: if (w == Varint && r.readVarint(v)) out.crewRole = static_cast<CrewRole>(v); else r.skip(w); break;
        case 3: if (w == LengthDelimited) r.readString(out.seatName); else r.skip(w); break;
        case 4: if (w == Varint && r.readVarint(v)) out.uecBalance = static_cast<int64_t>(v); else r.skip(w); break;
        case 5: if (w == Varint && r.readVarint(v)) out.operatorMode = static_cast<OperatorMode>(v); else r.skip(w); break;
        case 6: decodeSub(r, w, [&](Reader &s) {
            if (!out.location)
                out.location.emplace();
            decodeActorLocation(s, *out.location);
        }); break;
        case 7: decodeSub(r, w, [&](Reader &s) {
            if (!out.trackedContract)
                out.trackedContract.emplace();
            decodeActorContract(s, *out.trackedContract);
        }); break;
        case 8: if (w == Varint && r.readVarint(v)) out.crimeStat = static_cast<uint32_t>(v); else r.skip(w); break;
        case 9: if (w == LengthDelimited) r.readString(out.playerName); else r.skip(w); break;
        default: r.skip(w); break;
        }
    }
}

void decodeActorEnvironment(Reader &r, ActorEnvironment &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1 && w == Fixed32)
            r.readFloat(out.externalTemperature);
        else if (f == 2 && w == Fixed32)
            r.readFloat(out.ambientRadiationRate);
        else if (f == 3 && w == Varint)
            r.readBool(out.breathableAtmosphere);
        else
            r.skip(w);
    }
}

void decodeActorFrame(Reader &r, ActorFrame &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1)
            decodeSub(r, w, [&](Reader &s) { decodeActorVitals(s, out.vitals); });
        else if (f == 2)
            decodeSub(r, w, [&](Reader &s) { decodeActorState(s, out.state); });
        else if (f == 3)
            decodeSub(r, w, [&](Reader &s) { decodeActorEnvironment(s, out.environment); });
        else
            r.skip(w);
    }
}

void decodeForceFeedback(Reader &r, ForceFeedbackFrame &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 4 && w == Fixed32)
            r.readFloat(out.gunfire);
        else if (f == 5 && w == Fixed32)
            r.readFloat(out.stickShaker);
        else
            r.skip(w);
    }
}

void decodeTurret(Reader &r, TurretFrame &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        if (f == 1 && w == Varint)
            r.readBool(out.lightAmplification);
        else
            r.skip(w);
    }
}

void decodeDebugInfo(Reader &r, GameDebugInfo &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        float fl = 0.0f;
        QString str;
        switch (f) {
        case 1: if (w == Fixed32) r.readFloat(out.fps); else r.skip(w); break;
        case 2: if (w == Fixed32) r.readFloat(out.frameTimeMs); else r.skip(w); break;
        case 3: if (w == Fixed32) r.readFloat(out.mainThreadMs); else r.skip(w); break;
        case 4: if (w == Fixed32) r.readFloat(out.renderThreadMs); else r.skip(w); break;
        case 5: if (w == Fixed32 && r.readFloat(fl)) out.gpuMs = fl; else r.skip(w); break;
        case 6: decodeSub(r, w, [&](Reader &s) {
            if (!out.vram)
                out.vram.emplace();
            uint32_t vf = 0, vw = 0;
            while (!s.atEnd() && s.readTag(vf, vw)) {
                uint64_t vv = 0;
                if (vf == 1 && vw == Varint && s.readVarint(vv))
                    out.vram->usedMb = static_cast<uint32_t>(vv);
                else if (vf == 2 && vw == Varint && s.readVarint(vv))
                    out.vram->budgetMb = static_cast<uint32_t>(vv);
                else
                    s.skip(vw);
            }
        }); break;
        case 7: decodeSub(r, w, [&](Reader &s) {
            if (!out.network)
                out.network.emplace();
            uint32_t nf = 0, nw = 0;
            while (!s.atEnd() && s.readTag(nf, nw)) {
                uint64_t nv = 0;
                if (nf == 1 && nw == Fixed32)
                    s.readFloat(out.network->pingMs);
                else if (nf == 2 && nw == Fixed32)
                    s.readFloat(out.network->packetLossPercent);
                else if (nf == 3 && nw == Varint && s.readVarint(nv))
                    out.network->bitsPerSecondIn = static_cast<uint32_t>(nv);
                else if (nf == 4 && nw == Varint && s.readVarint(nv))
                    out.network->bitsPerSecondOut = static_cast<uint32_t>(nv);
                else
                    s.skip(nw);
            }
        }); break;
        case 8: decodeSub(r, w, [&](Reader &s) {
            if (!out.server)
                out.server.emplace();
            uint32_t sf = 0, sw = 0;
            while (!s.atEnd() && s.readTag(sf, sw)) {
                uint64_t sv = 0;
                if (sf == 1 && sw == Fixed32)
                    s.readFloat(out.server->fps);
                else if (sf == 2 && sw == Fixed32)
                    s.readFloat(out.server->minFrameTimeMs);
                else if (sf == 3 && sw == Fixed32)
                    s.readFloat(out.server->maxFrameTimeMs);
                else if (sf == 4 && sw == Varint && s.readVarint(sv))
                    out.server->hitchCount = static_cast<uint32_t>(sv);
                else
                    s.skip(sw);
            }
        }); break;
        case 9: if (w == Varint && r.readVarint(v)) out.universeTimeUnixMs = static_cast<int64_t>(v); else r.skip(w); break;
        case 10: if (w == LengthDelimited && r.readString(str)) out.shardId = str; else r.skip(w); break;
        case 11: if (w == LengthDelimited && r.readString(str)) out.shardName = str; else r.skip(w); break;
        default: r.skip(w); break;
        }
    }
}

void decodeGameFrame(Reader &r, GameFrame &out) {
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        uint64_t v = 0;
        if (f == 1 && w == Varint && r.readVarint(v))
            out.state = static_cast<GameState>(v);
        else if (f == 2 && w == Varint)
            r.readBool(out.menuOpen);
        else if (f == 3 && w == LengthDelimited)
            r.readString(out.gameMode);
        else if (f == 5)
            decodeSub(r, w, [&](Reader &s) {
                if (!out.debug)
                    out.debug.emplace();
                decodeDebugInfo(s, *out.debug);
            });
        else
            r.skip(w);
    }
}

// Minimal protobuf3 wire encoder for tests and mock servers.
struct Writer {
    QByteArray buf;

    void writeVarint(uint64_t v) {
        while (v >= 0x80u) {
            buf.append(static_cast<char>((v & 0x7Fu) | 0x80u));
            v >>= 7;
        }
        buf.append(static_cast<char>(v));
    }

    void writeTag(uint32_t field, uint32_t wire) {
        writeVarint((static_cast<uint64_t>(field) << 3) | wire);
    }

    void writeUInt64(uint32_t field, uint64_t v, bool force = false) {
        if (!force && v == 0)
            return;
        writeTag(field, Varint);
        writeVarint(v);
    }

    void writeBool(uint32_t field, bool v, bool force = false) {
        if (!force && !v)
            return;
        writeTag(field, Varint);
        writeVarint(v ? 1u : 0u);
    }

    void writeFloat(uint32_t field, float v, bool force = false) {
        if (!force && v == 0.0f)
            return;
        writeTag(field, Fixed32);
        uint32_t bits = 0;
        std::memcpy(&bits, &v, sizeof(float));
        char raw[4] = {
            static_cast<char>(bits & 0xFFu),
            static_cast<char>((bits >> 8) & 0xFFu),
            static_cast<char>((bits >> 16) & 0xFFu),
            static_cast<char>((bits >> 24) & 0xFFu),
        };
        buf.append(raw, 4);
    }

    void writeDouble(uint32_t field, double v, bool force = false) {
        if (!force && v == 0.0)
            return;
        writeTag(field, Fixed64);
        uint64_t bits = 0;
        std::memcpy(&bits, &v, sizeof(double));
        char raw[8];
        for (int i = 0; i < 8; ++i)
            raw[i] = static_cast<char>((bits >> (i * 8)) & 0xFFu);
        buf.append(raw, 8);
    }

    void writeString(uint32_t field, const QString &s, bool force = false) {
        if (!force && s.isEmpty())
            return;
        const QByteArray utf8 = s.toUtf8();
        writeTag(field, LengthDelimited);
        writeVarint(static_cast<uint64_t>(utf8.size()));
        buf.append(utf8);
    }

    void writeSub(uint32_t field, const QByteArray &sub, bool writeEmpty = false) {
        if (!writeEmpty && sub.isEmpty())
            return;
        writeTag(field, LengthDelimited);
        writeVarint(static_cast<uint64_t>(sub.size()));
        buf.append(sub);
    }
};

QByteArray encodeGauge(const Gauge &g) {
    Writer w;
    w.writeFloat(1, g.current);
    w.writeFloat(2, g.max);
    return w.buf;
}

QByteArray encodeAvailability(const Availability &a) {
    Writer w;
    w.writeBool(1, a.enabled);
    w.writeBool(2, a.active);
    return w.buf;
}

QByteArray encodeLocationName(const LocationName &l) {
    Writer w;
    w.writeString(1, l.id);
    w.writeString(2, l.displayName);
    return w.buf;
}

} // namespace

std::optional<TelemetryFrame> decodeTelemetryFrame(const QByteArray &data) {
    Reader r{reinterpret_cast<const uint8_t *>(data.constData()),
             reinterpret_cast<const uint8_t *>(data.constData()) + data.size(), true};
    TelemetryFrame frame;
    uint32_t f = 0, w = 0;
    while (!r.atEnd() && r.readTag(f, w)) {
        switch (f) {
        case 1: decodeSub(r, w, [&](Reader &s) { decodeHeader(s, frame.header); }); break;
        case 3: decodeSub(r, w, [&](Reader &s) { decodeVehicleFrame(s, frame.vehicle); }); break;
        case 4: decodeSub(r, w, [&](Reader &s) {
            if (!frame.weapons)
                frame.weapons.emplace();
            decodeWeaponsFrame(s, *frame.weapons);
        }); break;
        case 5: decodeSub(r, w, [&](Reader &s) { decodeEventsFrame(s, frame.events); }); break;
        case 6: decodeSub(r, w, [&](Reader &s) {
            if (!frame.actor)
                frame.actor.emplace();
            decodeActorFrame(s, *frame.actor);
        }); break;
        case 7: decodeSub(r, w, [&](Reader &s) {
            if (!frame.forceFeedback)
                frame.forceFeedback.emplace();
            decodeForceFeedback(s, *frame.forceFeedback);
        }); break;
        case 8: decodeSub(r, w, [&](Reader &s) {
            if (!frame.turret)
                frame.turret.emplace();
            decodeTurret(s, *frame.turret);
        }); break;
        case 9: decodeSub(r, w, [&](Reader &s) { decodeGameFrame(s, frame.game); }); break;
        default: r.skip(w); break;
        }
    }
    if (!r.ok)
        return std::nullopt;
    return frame;
}

QByteArray encodeTelemetryFrame(const TelemetryFrame &frame) {
    Writer root;
    {
        Writer h;
        h.writeUInt64(1, frame.header.sequence);
        h.writeUInt64(2, static_cast<uint64_t>(frame.header.gameTimeUnixMs));
        root.writeSub(1, h.buf, true);
    }
    if (frame.vehicle) {
        const auto &v = *frame.vehicle;
        Writer vs;
        vs.writeString(1, v.name);
        vs.writeString(2, v.className);
        vs.writeString(3, v.manufacturer);
        vs.writeUInt64(4, static_cast<uint64_t>(v.type));
        vs.writeBool(5, v.lightsEnabled);
        if (v.doors) {
            Writer d;
            d.writeUInt64(1, static_cast<uint64_t>(v.doors->openState));
            d.writeUInt64(2, static_cast<uint64_t>(v.doors->lockState));
            vs.writeSub(6, d.buf, true);
        }
        if (v.annunciators) {
            const auto &a = *v.annunciators;
            Writer aw;
            aw.writeUInt64(1, static_cast<uint64_t>(a.pwr));
            aw.writeUInt64(2, static_cast<uint64_t>(a.wpn));
            aw.writeUInt64(3, static_cast<uint64_t>(a.thr));
            aw.writeUInt64(4, static_cast<uint64_t>(a.shld));
            aw.writeUInt64(5, static_cast<uint64_t>(a.cool));
            aw.writeUInt64(6, static_cast<uint64_t>(a.qdrv));
            aw.writeUInt64(7, static_cast<uint64_t>(a.radr));
            aw.writeUInt64(8, static_cast<uint64_t>(a.prox));
            aw.writeUInt64(9, static_cast<uint64_t>(a.hit));
            aw.writeUInt64(10, static_cast<uint64_t>(a.misl));
            vs.writeSub(7, aw.buf, true);
        }
        if (v.flight) {
            Writer fl;
            {
                Writer st;
                st.writeBool(1, v.flight->state.isLanded);
                if (v.flight->state.gear)
                    st.writeUInt64(2, static_cast<uint64_t>(*v.flight->state.gear), true);
                if (v.flight->state.vtol)
                    st.writeUInt64(3, static_cast<uint64_t>(*v.flight->state.vtol), true);
                if (v.flight->state.transformation)
                    st.writeUInt64(4, static_cast<uint64_t>(*v.flight->state.transformation), true);
                fl.writeSub(1, st.buf, true);
            }
            {
                const auto &s = v.flight->settings;
                Writer se;
                se.writeSub(1, encodeAvailability(s.coupled));
                se.writeSub(2, encodeAvailability(s.esp));
                se.writeSub(3, encodeAvailability(s.gravityCompensation));
                se.writeSub(4, encodeAvailability(s.gSafe));
                se.writeSub(5, encodeAvailability(s.cruiseMode));
                se.writeBool(6, s.spacebrakeEnablesBoost);
                se.writeSub(7, encodeAvailability(s.speedLimiter));
                se.writeSub(8, encodeAvailability(s.proximityAssist));
                se.writeSub(9, encodeAvailability(s.proximityAssistLanding));
                se.writeSub(10, encodeAvailability(s.stability));
                se.writeSub(11, encodeAvailability(s.ifcsCore));
                se.writeSub(16, encodeAvailability(s.windCompensation));
                se.writeSub(18, encodeAvailability(s.commandBehaviour));
                se.writeBool(19, s.lightAmplification);
                fl.writeSub(2, se.buf, true);
            }
            {
                const auto &ins = v.flight->instruments;
                Writer iw;
                iw.writeFloat(1, ins.speed);
                iw.writeFloat(2, ins.hydrogenFuel);
                if (ins.quantumFuel)
                    iw.writeFloat(3, *ins.quantumFuel, true);
                if (ins.gMeter)
                    iw.writeSub(4, encodeGauge(*ins.gMeter), true);
                {
                    Writer bw;
                    bw.writeBool(1, ins.boost.engaged);
                    bw.writeFloat(2, ins.boost.output);
                    bw.writeFloat(3, ins.boost.reserves);
                    bw.writeBool(4, ins.boost.critical);
                    iw.writeSub(5, bw.buf, true);
                }
                if (ins.altitude)
                    iw.writeFloat(6, *ins.altitude, true);
                iw.writeFloat(7, ins.radarAltitude);
                iw.writeFloat(8, ins.verticalSpeedIndicator);
                iw.writeFloat(9, ins.atmosphericDensity);
                iw.writeFloat(10, ins.heading);
                fl.writeSub(3, iw.buf, true);
            }
            vs.writeSub(8, fl.buf, true);
        }
        if (v.power) {
            const auto &p = *v.power;
            Writer pw;
            pw.writeBool(1, p.powerplants);
            pw.writeBool(2, p.engines);
            pw.writeBool(3, p.weapons);
            pw.writeBool(4, p.coolers);
            pw.writeBool(5, p.lifeSupport);
            pw.writeBool(6, p.gravityGenerators);
            pw.writeBool(7, p.sensors);
            pw.writeBool(8, p.shieldGenerators);
            pw.writeBool(9, p.shieldEmitters);
            vs.writeSub(9, pw.buf, true);
        }
        if (v.shields) {
            Writer sw;
            sw.writeFloat(1, v.shields->level);
            if (!v.shields->faces.isEmpty()) {
                QByteArray packed;
                packed.reserve(v.shields->faces.size() * 4);
                for (float f : v.shields->faces) {
                    uint32_t bits = 0;
                    std::memcpy(&bits, &f, sizeof(float));
                    char raw[4] = {
                        static_cast<char>(bits & 0xFFu),
                        static_cast<char>((bits >> 8) & 0xFFu),
                        static_cast<char>((bits >> 16) & 0xFFu),
                        static_cast<char>((bits >> 24) & 0xFFu),
                    };
                    packed.append(raw, 4);
                }
                sw.writeSub(2, packed);
            }
            vs.writeSub(10, sw.buf, true);
        }
        if (v.health)
            vs.writeFloat(11, *v.health, true);
        if (v.masterMode) {
            Writer mw;
            mw.writeUInt64(1, static_cast<uint64_t>(v.masterMode->mode));
            mw.writeBool(2, v.masterMode->spooled);
            vs.writeSub(12, mw.buf, true);
        }
        if (v.quantumTravel) {
            const auto &qt = *v.quantumTravel;
            Writer qw;
            qw.writeUInt64(1, static_cast<uint64_t>(qt.state));
            qw.writeFloat(2, qt.spoolRatio);
            qw.writeFloat(3, qt.calibrationRatio);
            if (qt.destination)
                qw.writeSub(4, encodeLocationName(*qt.destination), true);
            if (qt.etaSeconds)
                qw.writeFloat(5, *qt.etaSeconds, true);
            if (qt.remainingDistanceM)
                qw.writeDouble(6, *qt.remainingDistanceM, true);
            vs.writeSub(13, qw.buf, true);
        }
        Writer vf;
        vf.writeSub(2, vs.buf, true);
        root.writeSub(3, vf.buf, true);
    }
    if (frame.weapons) {
        const auto &wf = *frame.weapons;
        Writer ww;
        {
            Writer sw;
            sw.writeBool(1, wf.settings.fallbackConvergenceDistance);
            sw.writeBool(2, wf.settings.magnifiedUi);
            sw.writeBool(3, wf.settings.precisionLines);
            sw.writeBool(4, wf.settings.staggeredFire);
            sw.writeBool(5, wf.settings.useLagPips);
            sw.writeBool(6, wf.settings.useSinglePips);
            sw.writeBool(7, wf.settings.useFadingPips);
            sw.writeBool(8, wf.settings.gimbalsLocked);
            ww.writeSub(1, sw.buf);
        }
        ww.writeUInt64(2, wf.presetIndex);
        ww.writeString(3, wf.presetName);
        for (const auto &ws : wf.weapons) {
            Writer wsw;
            wsw.writeString(1, ws.name);
            wsw.writeBool(2, ws.isPowered);
            wsw.writeBool(3, ws.readyToFire);
            wsw.writeBool(4, ws.containedInPreset);
            ww.writeSub(4, wsw.buf, true);
        }
        for (const auto &cm : wf.countermeasures) {
            Writer cmw;
            cmw.writeUInt64(1, static_cast<uint64_t>(cm.type));
            cmw.writeUInt64(2, cm.amount);
            ww.writeSub(5, cmw.buf, true);
        }
        root.writeSub(4, ww.buf, true);
    }
    if (!frame.events.isEmpty()) {
        Writer ew;
        for (auto ev : frame.events) {
            Writer item;
            item.writeUInt64(1, static_cast<uint64_t>(ev));
            ew.writeSub(1, item.buf, true);
        }
        root.writeSub(5, ew.buf, true);
    }
    if (frame.actor) {
        const auto &a = *frame.actor;
        Writer af;
        {
            Writer vw;
            vw.writeSub(1, encodeGauge(a.vitals.health));
            vw.writeSub(2, encodeGauge(a.vitals.oxygen));
            vw.writeSub(3, encodeGauge(a.vitals.hunger));
            vw.writeSub(4, encodeGauge(a.vitals.thirst));
            vw.writeSub(5, encodeGauge(a.vitals.bodyTemperature));
            vw.writeFloat(7, a.vitals.heartRate);
            vw.writeFloat(8, a.vitals.gravity);
            vw.writeFloat(9, a.vitals.pressure);
            vw.writeUInt64(10, static_cast<uint64_t>(a.vitals.intoxicationLevel));
            af.writeSub(1, vw.buf, true);
        }
        {
            Writer sw;
            sw.writeUInt64(1, static_cast<uint64_t>(a.state.locomotion));
            sw.writeUInt64(2, static_cast<uint64_t>(a.state.crewRole));
            sw.writeString(3, a.state.seatName);
            sw.writeUInt64(4, static_cast<uint64_t>(a.state.uecBalance));
            if (a.state.operatorMode)
                sw.writeUInt64(5, static_cast<uint64_t>(*a.state.operatorMode), true);
            if (a.state.location) {
                Writer lw;
                for (const auto &h : a.state.location->hierarchy)
                    lw.writeSub(1, encodeLocationName(h), true);
                if (a.state.location->jurisdiction)
                    lw.writeSub(2, encodeLocationName(*a.state.location->jurisdiction), true);
                lw.writeBool(3, a.state.location->armisticeZone);
                sw.writeSub(6, lw.buf, true);
            }
            if (a.state.trackedContract) {
                Writer cw;
                cw.writeUInt64(1, a.state.trackedContract->revision);
                if (a.state.trackedContract->details) {
                    const auto &d = *a.state.trackedContract->details;
                    Writer dw;
                    dw.writeString(1, d.contractId);
                    dw.writeString(2, d.title);
                    dw.writeString(3, d.giverName);
                    if (d.currentObjective) {
                        Writer ow;
                        ow.writeString(1, *d.currentObjective);
                        dw.writeSub(4, ow.buf, true);
                    }
                    dw.writeUInt64(5, d.objectivesCompleted);
                    dw.writeUInt64(6, d.objectivesTotal);
                    if (d.endsAtUnixMs)
                        dw.writeUInt64(7, static_cast<uint64_t>(*d.endsAtUnixMs), true);
                    cw.writeSub(2, dw.buf, true);
                }
                sw.writeSub(7, cw.buf, true);
            }
            sw.writeUInt64(8, a.state.crimeStat);
            sw.writeString(9, a.state.playerName);
            af.writeSub(2, sw.buf, true);
        }
        {
            Writer ew;
            ew.writeFloat(1, a.environment.externalTemperature);
            ew.writeFloat(2, a.environment.ambientRadiationRate);
            ew.writeBool(3, a.environment.breathableAtmosphere);
            af.writeSub(3, ew.buf, true);
        }
        root.writeSub(6, af.buf, true);
    }
    if (frame.forceFeedback) {
        Writer ff;
        ff.writeFloat(4, frame.forceFeedback->gunfire);
        ff.writeFloat(5, frame.forceFeedback->stickShaker);
        root.writeSub(7, ff.buf, true);
    }
    if (frame.turret) {
        Writer tf;
        tf.writeBool(1, frame.turret->lightAmplification);
        root.writeSub(8, tf.buf, true);
    }
    {
        Writer gf;
        gf.writeUInt64(1, static_cast<uint64_t>(frame.game.state));
        gf.writeBool(2, frame.game.menuOpen);
        gf.writeString(3, frame.game.gameMode);
        if (frame.game.debug) {
            const auto &dbg = *frame.game.debug;
            Writer dw;
            dw.writeFloat(1, dbg.fps);
            dw.writeFloat(2, dbg.frameTimeMs);
            dw.writeFloat(3, dbg.mainThreadMs);
            dw.writeFloat(4, dbg.renderThreadMs);
            if (dbg.gpuMs)
                dw.writeFloat(5, *dbg.gpuMs, true);
            if (dbg.vram) {
                Writer vw;
                vw.writeUInt64(1, dbg.vram->usedMb);
                vw.writeUInt64(2, dbg.vram->budgetMb);
                dw.writeSub(6, vw.buf, true);
            }
            if (dbg.network) {
                Writer nw;
                nw.writeFloat(1, dbg.network->pingMs);
                nw.writeFloat(2, dbg.network->packetLossPercent);
                nw.writeUInt64(3, dbg.network->bitsPerSecondIn);
                nw.writeUInt64(4, dbg.network->bitsPerSecondOut);
                dw.writeSub(7, nw.buf, true);
            }
            if (dbg.server) {
                Writer sw;
                sw.writeFloat(1, dbg.server->fps);
                sw.writeFloat(2, dbg.server->minFrameTimeMs);
                sw.writeFloat(3, dbg.server->maxFrameTimeMs);
                sw.writeUInt64(4, dbg.server->hitchCount);
                dw.writeSub(8, sw.buf, true);
            }
            dw.writeUInt64(9, static_cast<uint64_t>(dbg.universeTimeUnixMs));
            if (dbg.shardId)
                dw.writeString(10, *dbg.shardId, true);
            if (dbg.shardName)
                dw.writeString(11, *dbg.shardName, true);
            gf.writeSub(5, dw.buf, true);
        }
        root.writeSub(9, gf.buf, true);
    }
    return root.buf;
}

} // namespace sc
