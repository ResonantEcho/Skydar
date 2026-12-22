# Skydar roadmap

## Implemented in source

* Circular north-up display with touch selection and 50 NM radius
* Offline traffic generator, SVG preview and host checks
* Optional LAN input from readsb with age filtering, expiry and offline status
* Separate build checks for upstream, Skydar demo and configured Skydar

## Prototype validation

* Confirm boot, backlight, touch orientation and Wi-Fi behavior on SKU 28169
* Compare real receiver timestamps and positions against the source
* Test reconnection and run a 24-hour soak
* Audit dependency notices and vendor initialization code before redistribution

## Next features

* Standalone internet input with provider attribution, usage limits and explicit snapshot age
* On-device network and location setup with private settings
* Touch range controls, trails and a selectable moving sweep
* Clock, weather and enclosure after panel validation
