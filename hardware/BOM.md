# Prototype bill of materials

| Item | Estimated USD | Notes |
| :--- | ---: | :--- |
| Waveshare ESP32-S3-Touch-LCD-2.1 | 42 | Flat 28169 with integrated ESP32-S3 |
| USB-C data cable | 5 | Reuse if available |
| PETG enclosure | 4 | Wait for actual board fit |
| Screws and feet | 2 | Pending enclosure design |

Planning totals before shipping and tax are $48 with a reused cable or $53 with a new cable. These are estimates. Reuse a USB power supply.

[Manufacturer documentation](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.1)

The demo needs only the board and USB. Live LAN mode assumes an existing readsb server and access to a time server. Receiver hardware is outside this estimate. The optional internet snapshot mode needs Wi-Fi and time synchronization.

## Rectangular displays under evaluation

[800 × 480 layout study](../docs/landscape.svg) uses a 480 × 480 radar and a 320-pixel sidebar. This is an illustration with simulated aircraft. Neither rectangular board has a firmware target yet.

* [Waveshare 4.3-inch ESP32-S3, RobotShop RB-Wav-1219](https://www.robotshop.com/products/waveshare-esp32-s3-43-capacitive-touch-display-development-board-800480-5-point-touch-32-bit-lx7-dual-core-processor) listed at $34.85 on 2026-12-22. The listing specifies 8 MB PSRAM and 8 MB flash. Estimate $40.85 with a reused cable and $6 of enclosure parts. Verify LCD timings, touch controller, actual flash size and partition layout before porting. Keep the 2.1-inch build separate.
* MELIFE 4-inch 320 × 480 ST7796S, $19.99 in the supplied listing. The [similar LCDWiki reference](https://www.lcdwiki.com/4.0inch_ESP32-32E_Display) documents 520 KB SRAM and 4 MB flash. Exact PCB, touch wiring and PSRAM are unverified. A full landscape framebuffer alone needs 300 KiB. A no-PSRAM version would need tiled drawing and streaming input or a separate feed service. A 320 × 320 radar would leave 160 pixels for details.
