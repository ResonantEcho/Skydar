# Waveshare 4.3-inch P4 bring-up

This legacy board target is SKU 33874. The offline build is an offline touch and graphics test. It includes no Wi-Fi credentials or aircraft service. Preserve the factory C6 firmware. Only use the P4 programming interface when testing this application.

## Build

Start with an activated ESP-IDF 5.5.5 shell at the repository root. Run in a fresh checkout. Target selection can replace a local sdkconfig.

```sh
cd waveshare
idf.py set-target esp32p4
idf.py build
idf.py size
```

The manifest selects Waveshare BSP 1.0.2 and LVGL 9.5.0. The component manager resolves transitive versions on a fresh build. Archive dependencies.lock and sdkconfig when preparing a hardware test. Verify the chip revision and physical memory sizes against boot output before flashing. See the [vendor guide](https://docs.waveshare.com/ESP32-P4-WIFI6-Touch-LCD-4.3).

## Desktop verification

Run at repository root with a C++17 compiler.

```sh
c++ -std=c++17 -Wall -Wextra -Werror -Ip4/main -Iskydar p4/tests/p4_test.cpp -o /tmp/skydar-p4-test
/tmp/skydar-p4-test
c++ -std=c++17 -Ip4/main -Iskydar tools/p4_preview.cpp -o /tmp/skydar-p4-preview
/tmp/skydar-p4-preview > /tmp/skydar-p4.svg
```

The preview uses the display drawing code with SVG primitives. Font metrics differ from LVGL. It shows a single simulated frame with the first aircraft selected. The sweep is decorative and independent of data freshness.

## Physical acceptance checklist

1. Verify landscape dimensions of 800 × 480, backlight and panel stability. Startup checks the resolution before drawing.
2. Verify orientation with taps near all four edges. The BSP feeds native GT911 coordinates to the rotated adapter. If the position is off, check rotation at both layers before changing touch flags.
3. Tap SIM101 and check altitude, distance, track and age. Tap empty radar space to clear. The selected target should survive distance reordering.
4. Check 25, 50 and 100 NM buttons, including the gaps. Moving out of range should clear selection. Confirm a stale aircraft shows in amber.
5. Check the six-second sweep for flicker and tearing. Record observed refresh, input latency, heap and resets during a sustained run.

## Next integration

Run an isolated C6 connectivity test using the exact 4.3-inch schematic and factory firmware version. Exercise NTP, TLS and reconnects before attaching the existing feed decoders. The S3 network code uses Arduino APIs and needs an ESP-IDF transport adapter. Keep the demo isolated from receiver mode. No simulated fallback on network failures.

## First build evidence

[GitHub Actions run 51205395391](https://github.com/ResonantEcho/Skydar/actions/runs/51205395391) passed both jobs at 8871eea. The build selected Waveshare 1.0.2 and esp_lvgl_adapter 0.8.0~1. Reported image size was 864,744 bytes before possible padding. A vendor default initializer omitted the auto-sleep callbacks member and the size tool could not classify sram_seg. Do not infer available runtime heap from these figures. Measure free internal RAM and PSRAM on the board and test display sleep before enabling it.
