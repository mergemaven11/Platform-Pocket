# Crossplane — Phase 1

This development-only client is part of the existing Platform Pocket firmware. It displays a small status projection from a privately reachable HTTPS gateway; it does not contact Kubernetes directly or send mutations. The gateway must authenticate a dedicated read-only device token and expose only the permitted development workloads and Crossplane conditions.

## Configure and build

1. Have the platform owner deploy a compatible development gateway. Obtain its HTTPS endpoint (for example, `https://dev-gateway.example.invalid/v1/status`), public CA certificate and a dedicated revocable, at least 32-character device token. The hostname must match the server certificate, and the Cardputer must have network access to the gateway. Never expose the Kubernetes API or a development gateway publicly just to connect the device.
2. Copy `include/crossplane_secrets.example.h` to `include/crossplane_secrets.h`. Set `POCKET_XP_URL`, `POCKET_XP_TOKEN` and `POCKET_XP_CA_PEM` (trusted CA in PEM format). Optionally set the private Wi-Fi SSID/password and an accessible NTP host. The local header is ignored by Git. A private firmware binary contains these credentials: protect it, revoke the token if a device is lost, and do not distribute it. The example contains none.
3. Run `pio test -e native` then `pio run -e cardputer-adv`. After reviewing the build, flash the target using `pio run -e cardputer-adv --target upload` (adjust the port in `platformio.ini` for your machine).
4. On the Cardputer choose **Crossplane → Live Status**, or type `xp` in Terminal. Press Enter to manually refresh or reconnect, Escape to return. Polling occurs only on this page. The connection page describes prerequisites.

## Gateway contract (synthetic example)

`GET /v1/status` with `Authorization: Bearer <dedicated-token>`; HTTP 200 requires `Content-Length` and a JSON response of at most 2048 bytes. Certificate and hostname verification are mandatory; redirects are disabled. 401/403 means token rejected. Other failed requests are unavailable. A clock must be synchronized before TLS requests.

```json
{"schema":1,"environment":"development","state":"ready","crossplane":{"synced":"True","ready":"True","desired":1},"services":{"frontend":{"state":"ready","ready":1,"desired":1},"api":{"state":"ready","ready":1,"desired":1},"professor":{"state":"ready","ready":1,"desired":1},"database":{"state":"ready","ready":1,"desired":1}}}
```

The overall state is `ready` or `degraded`; workloads use `ready`, `pending` or `unknown`; counts are integers from 0 to 1000 or `null` when unknown. Crossplane conditions use `True`, `False`, or `Unknown`. A `ready` response must agree with the replica and reconciliation information. The client rejects malformed, oversized, contradictory, wrong-version or non-development results and discards prior health on failed refresh. Workload readiness is not proof of application correctness, service availability to end users, or scientific validity.

## Acceptance and limits

- Native regression tests cover valid/degraded snapshots, malformed input, non-development environments, schema mismatch, missing/invalid counts and contradictory health.
- Physical acceptance: verify a valid gateway, no Wi-Fi, failed TLS trust, rejected token, degraded workload, reconnect, refresh, and Escape/back navigation without freezing the rest of the firmware. No health may be displayed without a valid current response.
- No write APIs, production access, cluster credentials, resource creation, restart, scaling, log access or arbitrary commands are implemented. Those require a later, independently authorized and audited phase.
