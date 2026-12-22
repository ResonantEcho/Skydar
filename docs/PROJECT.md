# Skydar

USB-powered, Wi-Fi connected desktop aircraft tracker and weather instrument.

## Design goals
- Target hardware cost under $50 before tax and shipping.
- No mandatory subscription.
- Standalone operation with optional local ADS-B feed.
- Clearly indicate stale or unavailable data.

## Development gates
1. Audit upstream Capsule Radar v1.10.0 license and dependencies before importing code.
2. Verify board pinout, display driver, touch driver and firmware build.
3. Establish simulator and automated builds.
4. Validate physical prototype before enclosure design.

Not an aviation navigation or safety instrument.
