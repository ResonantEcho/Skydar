# Skydar roadmap

## Implemented in source

* Circular north-up display with touch selection and 50 NM radius
* Offline traffic generator, SVG preview and host checks
* Optional LAN input from readsb with age filtering, expiry and offline status
* Opt-in standalone ADSB.lol snapshots with HTTPS, persistent polling interval and age display
* Separate build checks for upstream, Skydar demo and configured Skydar

## Prototype validation

* Confirm boot, backlight, touch orientation and Wi-Fi behavior on SKU 28169
* Compare real receiver timestamps and positions against the source
* Test reconnection and run a 24-hour soak
* Audit dependency notices and vendor initialization code before redistribution

## Next features

* On-device network and location setup with private settings
* Touch range controls, trails and a selectable moving sweep
* Clock, weather and enclosure after panel validation

## Handoff, 2026-12-22

[Run 51139633288](https://github.com/ResonantEcho/Skydar/actions/runs/51139633288) passed for source 952f72d. Demo, LAN and public snapshot configurations compiled for the 2.1-inch ESP32-S3 LCD. Synthetic decoder, budget, response buffer, geometry and renderer checks passed. No live HTTPS or hardware checks have been performed.

The product can use a rectangular display. See [display options](hardware/BOM.md) and [landscape concept](docs/landscape.svg). Next engineering step is a separate display adapter for the 800 × 480 candidate after confirming its board revision and timing requirements. Preserve the existing build and its tests. Avoid allocating a second full screen just for the sidebar.
