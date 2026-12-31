# Hosyond S3 performance experiment · RC17

December 31, 2026. The experimental/lvgl-s3 branch preserves the RC16 baseline on main. Target the Hosyond 800 × 480 S3 with 8 MiB PSRAM. The [device workflow](https://github.com/ResonantEcho/Skydar/actions/runs/52999102666) builds firmware commit be86ccdd670c3384436229b879a06a9645d313f0 and exercises the host renderer. Keep the private installer and artwork out of Git.

## Rendering decisions

The LCD bounce callback releases a buffer at the next frame boundary. The radar producer retries on its next polling pass and no longer adds a competing 25 ms deadline. The clock still determines the sweep angle, with a ten second revolution. At 16 MHz and 820 × 500 total clocks, nominal scanout is 39.02 Hz. A submitted frame can still miss a boundary. Flight polling and saved preferences are unchanged.

The renderer restores each back buffer independently, uses Q12 projections and saves pixels as it blends. It checks only active targets. Time changes repaint two age indicators. Staleness transitions, expiry, aircraft selection, map changes and new positions invalidate the scene. The full redraw remains the likely source of occasional long frames.

LVGL 9.3.0 is pinned at c033a98afddd65aaafeebea625382a94020fe4a7, under MIT. Only the four main settings rows use LVGL. A 760 × 16 RGB565 tile takes 24,320 bytes plus widget and library overhead. The existing GT911 dispatcher owns touch. Only the render task calls LVGL, synchronously with an explicit refresh. No timed LVGL animations or second task. Both settings buffers can be reused until the address, location, notice, source, night mode or destination changes. Keyboard screens never use this cache. Monitor heap after the first visit to Settings.

## Host measurements

Five paired runs on a shared Linux host, alternating run order. GCC C++17 with size optimization, simulated Modesto traffic with 12 aircraft, alternating 800 × 480 destinations. Values are medians of run medians and run 95th percentiles, in microseconds. Repeated runs vary with host scheduling. These numbers exclude LCD, radio, PSRAM and touch polling.

| Scenario | RC16 median | RC17 median | RC16 p95 | RC17 p95 |
| :--- | ---: | ---: | ---: | ---: |
| Steady radar | 72.68 | 51.80 | 418.33 | 151.25 |
| Age changes every frame | 1363.24 | 56.73 | 3961.31 | 128.48 |
| Age changes every 40 frames | 70.19 | 52.08 | 1092.53 | 151.51 |
| Changing selection | 1517.01 | 1488.01 | 3489.26 | 3993.26 |
| Traffic | 804.23 | 626.76 | 2345.73 | 1602.07 |
| Weather | 423.05 | 412.54 | 1662.74 | 1475.59 |
| Unchanged settings | 236.90 | 0.05 | 1232.82 | 0.05 |
| Settings transition | 230.80 | 0.98 | 497.19 | 442.93 |
| Options | 234.69 | 229.01 | 851.27 | 1153.40 |

Settings transitions alternate destinations, so the median includes cache hits. Selection and Options tail latencies increased in this sample. Recheck those on hardware. Avoid projecting host speedups onto the board.

## Reproduce and continue

Follow .github/workflows/device.yml for the pinned sparse checkout under third_party/lvgl, host commands and ESP-IDF 5.5.5 build. Run the benchmark normally for CSV and with SKYDAR_VERIFY=1 for 620 comparisons against forced full redraws in day and night mode. To measure RC16, copy tools/bench_ui.cpp to the RC16 checkout, omit the LVGL flags and archive, and run normally. Use the private archive and [upgrade procedure](RC.md) for device evaluation. The CI binary has a blank weather slot.

After boot, connect at 115200 baud and leave Radar awake for a minute. Capture SKYDAR PERF before and after opening Settings and while fresh network data arrives. Compare map on and off with identical range. Logs every ten seconds report successful submissions per second, mean and peak render time, longest completion gap, gaps above 50 ms and remaining internal and external heap. This measures producer timing, not scanout or input latency. Leave the serial monitor closed during flashing. Set SKYDAR_PERF=0 at compile time to silence instrumentation. Verify no tearing, ghost trails, touch loss or restarts. If spikes align with aircraft updates, profile the cost of rebuilding the static map and selected card next. Do not merge or expand LVGL until hardware results are available.

## Verification record

The [device build and host checks](https://github.com/ResonantEcho/Skydar/actions/runs/52999102666) and [RAM build](https://github.com/ResonantEcho/Skydar/actions/runs/52999102691) passed. The local Settings suite ran under address and undefined behavior sanitizers with leak detection disabled because the local process tracer prevents LeakSanitizer startup. The packed binary passed esptool 5.7.0 image checksum and digest checks, 38 Python tests passed and a mocked serial upgrade and rollback exercised the real RC16 and RC17 binaries. The unit was not flashed in this session.

Private RC17 app size is 2,407,728 bytes. The SHA-256 values below identify the package with weather artwork restored from the verified private RC16 archive.

* App `5ae15e9c32f8a800b6dcad3be538fb5cef63d91725d3a33d9e73460fe51422e7`
* ZIP `a3f649be73bc313a8983b303b9c50b0cfba82097ea8e2c5a577e4dfe3b1dcb54`
