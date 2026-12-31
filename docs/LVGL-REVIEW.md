# LVGL repository review for Skydar RC20

December 31, 2026. Reviewed against [RC20](RC20.md) on experimental/lvgl-s3. The broad GitHub search returned 300 distinct repository names across three pages. Three targeted reviews covered ESP32-S3 hardware, rendering and profiling, and design and testing tools. Only shortlisted sources were inspected. No third-party implementation or new dependency was added.

## Decision

Keep the native radar and LVGL 9.3.0 Settings pilot. Investigate stalls with correlated timing before a UI migration. The live scope uses [the custom renderer](../device/main/sweep.h). [LVGL](../device/main/lv_controls.h) draws four Settings rows to a 760 by 294 virtual surface using a 16-line tile. Its own FPS monitor would measure the wrong workload.

## Requested projects

* [lvgl/lvgl](https://github.com/lvgl/lvgl/blob/v9.3.0/src/core/lv_refr.c) is the runtime already pinned in the build. [Area invalidation](https://github.com/lvgl/lvgl/blob/v9.3.0/src/core/lv_obj_pos.c) can help retained controls. Preserve each physical destination's content before narrowing invalidation. The current Settings header clears the canvas on a cache miss. Simply removing full invalidation would leave missing rows on alternating buffers. [MIT license](https://github.com/lvgl/lvgl/blob/v9.3.0/LICENCE.txt).
* [lvgl/lvgl_pro](https://github.com/lvgl/lvgl_pro) offers declarative layouts, previews, validation and C export. Evaluate only as a design tool. Confirm generated code builds against 9.3 and review [separate licensing](https://lvgl.io/pro/pricing) before any commercial workflow. No account or purchase required for this review.
* [CURTLab/LVGLBuilder](https://github.com/CURTLab/LVGLBuilder) was supplied twice. Its [page generator](https://github.com/CURTLab/LVGLBuilder/blob/master/widgets/LVGLPage.cpp) emits legacy lv_page APIs. Its [simulator](https://github.com/CURTLab/LVGLBuilder/blob/master/LVGLSimulator.cpp) is useful for studying page previews. Do not integrate the generator into the v9 build. [MIT](https://github.com/CURTLab/LVGLBuilder/blob/master/LICENSE) covers the project, with separate dependencies to check.

## Ranked experiments

1. **Correlate gaps and workload.** [lvgl-bench](https://github.com/yuri-ncs/lvgl-bench/blob/main/bench.c#L159-L181) stores per-frame measurements after warmup. [MIT](https://github.com/yuri-ncs/lvgl-bench/blob/main/LICENSE). In a diagnostic build, retain the worst 16 intervals in RAM with render path, render time, start delay, repeat delta, preceding touch read and acknowledgement times, I2C errors or reset, and a counter for newly published traffic. No coordinates, SSIDs or identities. Report after leaving Radar. Current peak metrics can come from different frames. Do not transfer benchmark FPS from a different panel.
2. **Measure touch waits.** [RC20 touch loop](../hosyond/main/main.c) allows 100 ms per I2C transaction on the display task. Three consecutive failures trigger synchronous recovery. These are possible delays, not observed timeouts. If correlated, use a separate touch worker with a bounded release queue or an interrupt wakeup with polling fallback. [Espressif touch example](https://github.com/espressif/esp-bsp/blob/master/components/esp_lvgl_port/src/lvgl9/esp_lvgl_port_touch.c#L171-L177), Apache-2.0. Preserve GT911 reset sequencing, gesture cancellation, and one UI task. Do not assume the interrupt is wired or configured for this mode.
3. **Measure panel handoff.** [Skydar](../hosyond/main/panel.c) uses two application-owned buffers and no_fb. [ESP-IDF 5.5.5](https://github.com/espressif/esp-idf/blob/v5.5.5/components/esp_lcd/rgb/esp_lcd_panel_rgb.c#L899-L925) calls the bounce fill callback for this mode. Repeats counts buffer preload opportunities, not optical measurements. Consider notifying the producer when pending is consumed instead of retrying on a delay. Preserve startup handling and a timeout for touch. The [ESP-BSP anti-tearing path](https://github.com/espressif/esp-bsp/blob/master/components/esp_lvgl_port/src/lvgl9/esp_lvgl_port_disp.c#L364-L376) asks for driver-owned buffers. It cannot be layered over the current owner. Both Espressif source files carry Apache-2.0 notices.
4. **Compare buffer size only if needed.** [Sunton S3 example](https://github.com/mr-sven/esp32-8048S050C/blob/main/main/sunton_esp32_8048s050c.c#L32-L47) uses 20 lines with a different framebuffer setup. No license verified, so take no source. RC20 uses 10. Compare 12 or 16 only after checking internal DMA memory, with panel clock unchanged. Watch for drift, tearing and touch regressions.

## Radar experiment

[lvgl-radar](https://github.com/va7sdf/lvgl-radar/blob/main/radar/face.c#L165-L278) uses cached geometry and scoped invalidation. [BSD-2-Clause](https://github.com/va7sdf/lvgl-radar/blob/main/LICENSE). Skydar already restores narrow spans. A temporary host-only variant replaced the row square root with 209 unsigned bytes indexed by absolute row offset. Entry i was the integer square root of 208 squared minus i squared. The per-pixel bearing table was excluded.

GCC C++17 size optimization, synthetic traffic in the RC20 benchmark fixture, baseline then variant then variant then baseline, seven trials per invocation. Each trial used 1,600 steady frames and 300 heading-change frames. The latter changed headings on every frame, not coordinates. Median of trial medians and median of trial p95 in microseconds on a shared host.

| Scenario | RC20 median | Table median | RC20 p95 | Table p95 |
| --- | ---: | ---: | ---: | ---: |
| Steady | 52.62 | 50.51 | 179.25 | 196.98 |
| Heading change | 179.70 | 178.74 | 594.59 | 626.43 |

All 28 paired end-of-trial framebuffer digests matched. The p95 values did not improve. No hardware conclusion. Leave this out of the shipping code unless an S3 measurement supports it.

## Tools for later work

* [lv_port_linux](https://github.com/lvgl/lv_port_linux/blob/stable/src/main.c#L174-L220) offers an SDL simulator. Use an 800 by 480 window with synthetic traffic, RGB565 output and replayed touch releases. Preserve the 9.3 pin. [MIT](https://github.com/lvgl/lv_port_linux/blob/stable/LICENSE).
* [lv_font_conv](https://github.com/lvgl/lv_font_conv/blob/master/lib/parse_args.js#L201-L223) supports glyph subsetting for Inter and JetBrains Mono in Settings. Measure binary growth and preserve the fonts' OFL notices. [MIT](https://github.com/lvgl/lv_font_conv/blob/master/LICENSE).
* [lv_web_emscripten](https://github.com/lvgl/lv_web_emscripten/blob/master/main.c#L81-L140) is a browser preview option with synthetic data only. [MIT](https://github.com/lvgl/lv_web_emscripten/blob/master/LICENSE).
* [lvgl-path-gauge](https://github.com/boa-z/lvgl-path-gauge/blob/main/src/lv_path_gauge.c#L409-L454) demonstrates cached path geometry for future instruments. [MIT](https://github.com/boa-z/lvgl-path-gauge/blob/main/LICENSE).

Before importing code, pin a reviewed revision and preserve license notices. Keep private weather artwork and personal data integrations out of public previews. Start with two 60-second RC20 About readings at the same range, one untouched and one with aircraft selections. If the peak summary is ambiguous, use the correlated diagnostic build first.
