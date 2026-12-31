#pragma once
#include <CrossplaneSnapshot.h>

namespace PocketCrossplane {
enum class FetchState : uint8_t {
    NotConfigured, WifiOffline, ClockPending, Loading, Ready, Unauthorized, Unavailable, Invalid
};
struct Result {
    uint32_t session = 0;
    FetchState state = FetchState::Unavailable;
    Snapshot snapshot;
};

bool configured();
bool hasWifiProfile();
void connectWifi();
bool clockReady();
void beginClockSync();
bool busy();
bool start(uint32_t session);
bool receive(Result &result);
const char *fetchLabel(FetchState state);
}
