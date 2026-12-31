#pragma once
#include <stddef.h>
#include <stdint.h>

namespace PocketCrossplane {
constexpr size_t MaxResponseBytes = 2048;
enum class WorkloadState : uint8_t { Unknown, Pending, Ready };
enum class Condition : uint8_t { Unknown, False, True };
struct Workload {
    WorkloadState state = WorkloadState::Unknown;
    int16_t ready = -1;
    int16_t desired = -1;
};
struct Snapshot {
    bool ready = false;
    Condition synced = Condition::Unknown;
    Condition reconciled = Condition::Unknown;
    int16_t professorDesired = -1;
    Workload frontend, api, professor, database;
};

// Accept only the bounded, development-only status projection; never raw K8s objects.
bool parseSnapshot(const char *data, size_t length, Snapshot &out);
const char *workloadLabel(WorkloadState state);
const char *conditionLabel(Condition state);
}
