#include "CrossplaneSnapshot.h"
#include <ArduinoJson.h>
#include <string.h>

namespace PocketCrossplane {
static bool constant(JsonVariantConst value, const char *expected) {
    return value.is<const char *>() && strcmp(value.as<const char *>(), expected) == 0;
}

static bool parseCount(JsonVariantConst value, int16_t &out) {
    if (value.isNull()) { out = -1; return true; }
    if (!value.is<int>()) return false;
    int count = value.as<int>();
    if (count < 0 || count > 1000) return false;
    out = static_cast<int16_t>(count);
    return true;
}

static bool parseWorkload(JsonVariantConst value, Workload &out) {
    if (!value.is<JsonObjectConst>()) return false;
    JsonObjectConst obj = value.as<JsonObjectConst>();
    JsonVariantConst state = obj["state"];
    if (constant(state, "ready")) out.state = WorkloadState::Ready;
    else if (constant(state, "pending")) out.state = WorkloadState::Pending;
    else if (constant(state, "unknown")) out.state = WorkloadState::Unknown;
    else return false;
    if (!obj.containsKey("ready") || !obj.containsKey("desired") ||
        !parseCount(obj["ready"], out.ready) || !parseCount(obj["desired"], out.desired)) return false;
    if (out.state == WorkloadState::Ready && (out.desired <= 0 || out.ready != out.desired)) return false;
    return true;
}

static bool parseCondition(JsonVariantConst value, Condition &out) {
    if (constant(value, "True")) out = Condition::True;
    else if (constant(value, "False")) out = Condition::False;
    else if (constant(value, "Unknown")) out = Condition::Unknown;
    else return false;
    return true;
}

bool parseSnapshot(const char *data, size_t length, Snapshot &out) {
    out = Snapshot{};
    if (!data || !length || length > MaxResponseBytes || memchr(data, '\0', length)) return false;
    JsonDocument doc;
    if (deserializeJson(doc, data, length, DeserializationOption::NestingLimit(6))) return false;
    if (!doc.is<JsonObject>() || !doc["schema"].is<int>() || doc["schema"].as<int>() != 1 ||
        !constant(doc["environment"], "development") ||
        !doc["services"].is<JsonObject>() || !doc["crossplane"].is<JsonObject>()) return false;
    Snapshot candidate;
    const auto xp = doc["crossplane"].as<JsonObjectConst>();
    const auto services = doc["services"].as<JsonObjectConst>();
    if (!parseCondition(xp["synced"], candidate.synced) ||
        !parseCondition(xp["ready"], candidate.reconciled) ||
        !xp.containsKey("desired") || !parseCount(xp["desired"], candidate.professorDesired) ||
        !parseWorkload(services["frontend"], candidate.frontend) ||
        !parseWorkload(services["api"], candidate.api) ||
        !parseWorkload(services["professor"], candidate.professor) ||
        !parseWorkload(services["database"], candidate.database)) return false;
    JsonVariantConst state = doc["state"];
    if (!constant(state, "ready") && !constant(state, "degraded")) return false;
    const bool converged = candidate.synced == Condition::True && candidate.reconciled == Condition::True &&
        candidate.professorDesired > 0 && candidate.professorDesired == candidate.professor.desired &&
        candidate.frontend.state == WorkloadState::Ready && candidate.api.state == WorkloadState::Ready &&
        candidate.professor.state == WorkloadState::Ready && candidate.database.state == WorkloadState::Ready;
    // A malformed, contradictory claim of readiness must not turn the screen green.
    if (constant(state, "ready") && !converged) return false;
    candidate.ready = constant(state, "ready") && converged;
    out = candidate;
    return true;
}

const char *workloadLabel(WorkloadState state) {
    switch (state) {
        case WorkloadState::Ready: return "READY";
        case WorkloadState::Pending: return "PENDING";
        default: return "UNKNOWN";
    }
}
const char *conditionLabel(Condition state) {
    switch (state) {
        case Condition::True: return "YES";
        case Condition::False: return "NO";
        default: return "?";
    }
}
}
