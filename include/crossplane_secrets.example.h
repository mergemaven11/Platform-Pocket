#pragma once
// Copy to include/crossplane_secrets.h (gitignored) for a private build.
// Use a dedicated read-only gateway token, NEVER a Kubernetes or cloud token.
#define POCKET_XP_URL ""
#define POCKET_XP_TOKEN ""
#define POCKET_XP_CA_PEM ""
// Optional: only used to connect when no Wi-Fi is already connected.
#define POCKET_XP_WIFI_SSID ""
#define POCKET_XP_WIFI_PASSWORD ""
#define POCKET_XP_NTP_HOST "pool.ntp.org"
