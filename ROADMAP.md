# Skydar engineering handoff

[Current decisions and history](docs/PROJECT.md) · [Hardware list](hardware/BOM.md)

## First physical unit, December 28, 2026

[Hosyond 5-inch S3](docs/HOSYOND.md) boots its factory demo and responds to touch. The owner reports the macOS backup run completed. V2 confirmed GT911 at 0x5D, 800 × 480, after reset. Owner reports V3 RGB and touch alignment passed. Owner reported full V4 RAM station functionality and requested a more colorful interface. The owner liked the V5 design. Keep it as the visual baseline for the Hosyond while integrating live data. V5 hardware performance is still unconfirmed. Check readability, sweep smoothness and touch response on the same board. Confirm the private backup checksum before any flash installation.

## Hosyond V6

[Device settings](docs/DEVICE.md) add native S3 Wi-Fi, first-use setup and saved preferences to device/. The four data pages remain simulated. Confirm serial preflight and hardware acceptance before connecting live data. Protect persistent credentials before production, then integrate live feeds, implement configurable filters and refresh limits, and evaluate signed updates. No permanent installation or physical V6 test is recorded.

## Primary build

The [Elecrow CrowPanel Advance 5-inch P4](hardware/BOM.md) is primary as of December 24, 2026. The [ESP-IDF project](docs/P4.md) uses native landscape RGB, GT911 input and an STC8 backlight. The separate Waveshare project retains the earlier MIPI display adapter.

The four pages share one renderer with desktop previews. Simulated traffic and range selection remain independent from the optional connected weather, seven-day and air quality pages. Host tests cover navigation and response validation. Hardware validation remains open.

## Next work

1. Prioritize C6 connectivity and the aircraft API port. Preserve factory firmware. Verify clock, HTTPS, DNS and Wi-Fi recovery.
2. In parallel, confirm panel rotation, touch mapping, board revision and memory when the board is available. Use the P4 acceptance checklist.
3. Separate demo input from a live frame source and reuse readsb parsing, the HTTPS budget and expiry policy. Retain visible source attribution. Test stale, empty and invalid responses.
4. Add private provisioning, measure sustained rendering performance and run a 24-hour soak. Confirm mounting and cable clearances before enclosure design.
5. Audit dependency versions, vendor code and data attribution before releasing binaries.
6. Add configurable location and units, dashboard, aviation observations and forecasts, clock, screen rotation and settings. Evaluate AirNow for observed AQI separately from modeled data.

## Retained S3 baseline

[Run 51139633288](https://github.com/ResonantEcho/Skydar/actions/runs/51139633288) passed for 952f72d. The 2.1-inch S3 builds the demo, LAN and public snapshot modes. The P4 demo shares traffic.h and demo.h but has its own BSP and graphics backend. Avoid treating S3 network tests as P4 hardware evidence.

[First 4.3-inch P4 build and desktop checks](https://github.com/ResonantEcho/Skydar/actions/runs/51205395391) passed at 8871eea. See P4.md for build warnings and hardware checks.
