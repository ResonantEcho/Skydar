# Skydar hardware

Primary target as of December 22, 2026 is the **Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3**, SKU **33874**. Select the no-camera option. A cheaper seller is fine if the manufacturer and complete part number match.

| Item | How to identify it | Planning cost |
| :--- | :--- | ---: |
| Integrated display and development board | 4.3-inch IPS, 480 × 800 portrait, capacitive touch, ESP32-P4 and ESP32-C6 | $44.15 |
| USB data cable and suitable USB power | Reuse if available | $0 |
| Printed stand, screws and feet | Wait until dimensions and cable clearance are verified | $6 |
| Total before shipping and tax | Based on the supplied listing and estimated enclosure materials | $50.15 |

A board price below $44 leaves room for the $6 enclosure within the original $50 target. No camera, GPS module, card, speaker or radio receiver is needed for the demo.

## Check before ordering

* [Waveshare product guide](https://docs.waveshare.com/ESP32-P4-WIFI6-Touch-LCD-4.3) lists 32 MB PSRAM, 32 MB flash and the C6 wireless coprocessor.
* [Waveshare board support package](https://components.espressif.com/components/waveshare/esp32_p4_wifi6_touch_lcd_4_3/versions/1.0.2) uses a two-lane MIPI DSI interface, ST7701 panel and GT911 touch. Match these if the seller omits the SKU.
* The 4.3-inch S3 uses different hardware. The P4 5-inch has different timing and resolution. Neither is a drop-in replacement.
* The original S3 round board (SKU 28169) remains the separate 2.1-inch test target.

The [landscape preview](../docs/p4.svg) is rendered from the P4 demo. The older landscape.svg was an early concept.
