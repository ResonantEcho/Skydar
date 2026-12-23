# ESP32-P4 Wi-Fi integration contract

Status: desktop source-state tests pass. No P4 Wi-Fi build or hardware test yet. The current P4 app remains offline demo only.

## Hardware bring-up

The [exact Waveshare SKU 33874 guide](https://docs.waveshare.com/ESP32-P4-WIFI6-Touch-LCD-4.3) confirms the C6-MINI-1 SDIO connection. Use the exact board's schematic and factory ESP-IDF examples to determine SDIO routing, reset and compatible firmware/component versions. Do not assume the generic P4 development kit's pin assignments match. ESP-IDF host options are [esp_wifi_remote](https://components.espressif.com/components/espressif/esp_wifi_remote) and [esp_hosted](https://components.espressif.com/components/espressif/esp_hosted). Verify the factory C6 protocol version before selecting and pinning dependencies; do not upgrade or erase C6 firmware during initial tests.

1. Record SKU, revision, C6 boot/firmware version and P4 memory size. Preserve factory images. Use P4 programming interface only.
2. Build an isolated station test based on the exact board's vendor example, with no aircraft endpoint. Check scan, association, DHCP and a 2.4 GHz hotspot. Avoid source-controlled credentials, configure privately at runtime.
3. Verify DNS, SNTP time synchronization and certificate-verified HTTPS against a benign endpoint. Reject invalid certificates and unsynchronized time; no insecure fallback.
4. Remove/restart the access point, confirm bounded exponential reconnect delays (1, 2, 4, 8, 16, 32, 60 seconds maximum), no busy loop and a clean reacquisition of IP and DNS. Clear or replace credentials explicitly, not on transient failure.
5. Confirm SDIO operation and UI responsiveness with the display running; test 24 hours with heap/reset monitoring. Keep passwords and precise location out of logs and screenshots.

## Data pipeline

The network task owns Wi-Fi, clock readiness, HTTPS, timeouts, parsing and provider schedule. It never calls LVGL. Parse the complete response and validate timestamps and document shape before constructing a LiveBatch. Distinguish valid empty aircraft arrays from failures. Use LiveBatch::observe for each validated observation (include provider-specific position and snapshot age in initial age). A separate Frame is computed for each 25/50/100 NM view so changing range does not require another request or introduce coordinate scaling drift.

Pass completed batches and failure notifications via a bounded queue to the GUI owner task. Only that task may call Instrument::selectMode, acceptLive, failLive, refresh or tap. Use monotonic uptime seconds, not Unix time, for receipt/expiry tracking. Discard queued results from previous mode or configuration generations after a provider or origin change. A mode change clears cached frames and selected identity. A failed request keeps existing observations flagged offline until they expire; it must never invoke simulation. A valid empty response clears tracks. Public mode remains a snapshot and retains attribution; the public API request budget and Retry-After rules in DATA-PROVIDERS.md are mandatory. A LAN feed becomes offline after 30 seconds of silence. Observations expire after 300 seconds and advance in age between responses.

## Provisioning

First boot remains demo until explicitly configured. Add on-device 2.4 GHz network scan and password input, opt-in external provider selection, manually configured radar center and source-neutral status. No embedded personal credentials. Evaluate secure storage before enabling persistence (plain NVS is not encrypted by default); do not claim encryption until configured and verified. Avoid automatic public requests from receiver mode. Never expose an unauthenticated provisioning endpoint on the user's LAN.

## Verification

Run from repository root:

```sh
for test in p4/tests/*.cpp; do
  c++ -std=c++17 -Wall -Wextra -Werror -Ip4/main -Iskydar "$test" -o /tmp/skydar-test
  /tmp/skydar-test || exit 1
done
```

The host tests check mode isolation, range changes, empty/failure responses, expiry, monotonic wrap and source labels. They do not test Wi-Fi, TLS, JSON parsing, task queues or physical display. Hardware-independent UI can be exercised now; do not publish live firmware until the transport is integrated and validated.
