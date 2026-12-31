#include "crossplane_status.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <time.h>
#include <cstring>

#if __has_include("crossplane_secrets.h")
#include "crossplane_secrets.h"
#endif
#ifndef POCKET_XP_URL
#define POCKET_XP_URL ""
#endif
#ifndef POCKET_XP_TOKEN
#define POCKET_XP_TOKEN ""
#endif
#ifndef POCKET_XP_CA_PEM
#define POCKET_XP_CA_PEM ""
#endif
#ifndef POCKET_XP_WIFI_SSID
#define POCKET_XP_WIFI_SSID ""
#endif
#ifndef POCKET_XP_WIFI_PASSWORD
#define POCKET_XP_WIFI_PASSWORD ""
#endif
#ifndef POCKET_XP_NTP_HOST
#define POCKET_XP_NTP_HOST "pool.ntp.org"
#endif

namespace PocketCrossplane {
static QueueHandle_t replies = nullptr;
static bool inFlight = false; // Accessed only on the UI task.

bool configured() {
    const char *url = POCKET_XP_URL;
    return strncmp(url, "https://", 8) == 0 && strlen(url) > 8 &&
        strlen(POCKET_XP_TOKEN) >= 32 && strlen(POCKET_XP_CA_PEM) >= 50;
}
bool hasWifiProfile() { return POCKET_XP_WIFI_SSID[0] != '\0'; }
void connectWifi() {
    if (WiFi.status() != WL_CONNECTED && hasWifiProfile()) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(POCKET_XP_WIFI_SSID, POCKET_XP_WIFI_PASSWORD);
    }
}
bool clockReady() { return time(nullptr) >= 1700000000; }
void beginClockSync() { configTime(0, 0, POCKET_XP_NTP_HOST); }

static Result fetch(uint32_t session) {
    Result result;
    result.session = session;
    if (!configured()) { result.state = FetchState::NotConfigured; return result; }
    if (WiFi.status() != WL_CONNECTED) { result.state = FetchState::WifiOffline; return result; }
    if (!clockReady()) { result.state = FetchState::ClockPending; return result; }
    WiFiClientSecure client;
    client.setCACert(POCKET_XP_CA_PEM); // Verify the server chain and hostname.
    client.setHandshakeTimeout(5);
    HTTPClient http;
    http.setConnectTimeout(3000);
    http.setTimeout(15000);
    http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    http.setReuse(false);
    if (!http.begin(client, POCKET_XP_URL)) return result;
    http.addHeader("Authorization", String("Bearer ") + POCKET_XP_TOKEN);
    http.addHeader("Accept", "application/json");
    int code = http.GET();
    int bytes = http.getSize();
    if (code != 200) {
        result.state = code == 401 || code == 403 ? FetchState::Unauthorized : FetchState::Unavailable;
    } else if (bytes <= 0 || bytes > static_cast<int>(MaxResponseBytes)) {
        result.state = FetchState::Invalid;
    } else {
        // Read only the declared bounded length. Never buffer arbitrary/chunked data.
        char buffer[MaxResponseBytes];
        size_t length = http.getStream().readBytes(buffer, bytes);
        result.state = length == static_cast<size_t>(bytes) &&
            parseSnapshot(buffer, length, result.snapshot) ? FetchState::Ready : FetchState::Invalid;
    }
    http.end();
    return result;
}

static void fetchTask(void *arg) {
    Result result = fetch(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(arg)));
    xQueueOverwrite(replies, &result);
    vTaskDelete(nullptr);
}
bool busy() { return inFlight; }
bool start(uint32_t session) {
    if (inFlight) return false;
    if (!replies) replies = xQueueCreate(1, sizeof(Result));
    if (!replies) return false;
    inFlight = true;
    if (xTaskCreate(fetchTask, "xp-status", 12288, reinterpret_cast<void *>(static_cast<uintptr_t>(session)),
                    1, nullptr) != pdPASS) {
        inFlight = false;
        return false;
    }
    return true;
}
bool receive(Result &result) {
    if (!replies || xQueueReceive(replies, &result, 0) != pdTRUE) return false;
    inFlight = false;
    return true;
}

const char *fetchLabel(FetchState state) {
    switch (state) {
        case FetchState::NotConfigured: return "NOT CONFIGURED";
        case FetchState::WifiOffline: return "WI-FI OFFLINE";
        case FetchState::ClockPending: return "WAITING FOR CLOCK";
        case FetchState::Loading: return "CHECKING STATUS";
        case FetchState::Ready: return "STATUS RECEIVED";
        case FetchState::Unauthorized: return "TOKEN REJECTED";
        case FetchState::Invalid: return "INVALID RESPONSE";
        default: return "UNAVAILABLE";
    }
}
}
