# Skydar engineering handoff

[Current decisions and history](docs/PROJECT.md) · [Hardware list](hardware/BOM.md)

## December 30, 2026 · Current scope

The Hosyond 5-inch S3 is the active RC16 test platform. The December 24 hardware record names the Elecrow CrowPanel Advance 5-inch P4, while the subsequent memory comparison used the Waveshare 4.3-inch P4. Preserve both P4 build targets. Confirm the exact module and revision before any board-specific port, purchase or flash. Neither P4 demo is the S3 release.

Use free hosted APIs. No local receiver, mandatory subscriptions or home server. See [provider decisions](docs/PROVIDERS.md). The private RC13 S3 test unit boots into Personal (adsb.fi). Keep commercial firmware independent of personal-only integrations. Do not put the personal feed, artwork or noncommercial service assumptions into a commercial release without clearance.

Keep Radar as the default screen. Retain Traffic Board, Aircraft Spotlight, Weather, seven-day forecast and Air Quality. Next, add sortable traffic and live statistics for the current snapshot, with explicit sample size and range. Do not describe the nearest 32 positions as all aircraft. Optional screen rotation should pause on touch. No clock or Airport Watch. Defer flight logs, historical statistics, trails and playback. Keep only current observations and the operational settings needed to respect request limits.

For the future P4, plan a geographic map with offline caching, airport and city labels, adjustable opacity, and a radar-only switch. Evaluate licensed aircraft images and additional model specifications, JPEG decoding, accelerated drawing, and optional microSD for assets. Benchmark memory and LCD bandwidth on the actual board. Keep the provider, metadata, rendering and hardware driver layers separate.

[Geographic radar and precipitation research](docs/MAP-RESEARCH.md) records candidate data sources and prototype checks.

## RC16 handoff

Measure actual frame cadence and touch latency on the S3 under concurrent HTTPS, Wi-Fi failure and reconnect. Check for trails over several revolutions, toggle night mode and zoom, open Legend and return. See docs/RC.md for the buffer strategy. Verify MIL on a flagged track. Do not infer military status from a type code alone.

## RC15 handoff

Check the lower navigation row, lower-left Map toggle and About credits on the S3. Try a Central Valley location, a distant city, then return to verify regional linework. The city fallback is local. Additional regional road layers or downloadable packs remain future work.

## RC14 handoff

Check sweep cadence and touch response with the regional overlay during network activity. Test approximate centering on a real connection, network change, public IP error and manual recovery. The IP mode is opt-in. Avoid using the approximate center to infer a precise home address. Preserve [release instructions](docs/RC.md) and settings attribution.

## RC13 handoff

Power-cycle after selecting Standard and confirm Personal returns on the S3. Test the 15-second wait after successful responses, Wi-Fi recovery and noise-free source switching. Check the UI credit against the active source. Settings reset restores Personal. No preferences format change. The RC10 boot behavior below is historical.

## RC12 handoff

[Type names](docs/AIRCRAFT.md) now work independently of detailed specifications on Radar and Spotlight. Verify taps, text fit next to More Info and return to the same aircraft on the S3. Use the type card to identify remaining lookup gaps. No new service, data logging or API requests.

## RC11 handoff

[Offline radar](docs/RC.md) ships local vector geography for Escalon and Modesto. Preserve the same API clients for live observations. See [map generation](docs/MAP-RESEARCH.md). Pending physical tests include cold start with saved city and router off, reconnect, zoom changes while loading HTTPS data, selection in dense traffic, night palette and sustained scanout. Never publish private weather artwork.

## RC10 handoff

See [installation and tests](docs/RC.md). Verify the active board on USB, personal-mode refresh over HTTPS, power cycling back to Standard, touch during refresh, long-run memory and callback latency. Verify signed updates and credential protection before production. The earlier sections below record prior decisions.

## Hosyond RC.9

[RC9 installation and verification](docs/RC.md) · [Display and font pipeline](docs/GLASS.md)

The S3 firmware now includes glass-style controls and illustrations, weather validation, GT911 recovery, a server-directed aircraft retry countdown and verified RC8 rollback support. Use only the privately packaged RC9 for the pinned installer. Verify actual device operation, touch recovery after sustained use, fresh feeds, nighttime readability, display stability during TLS and a 24-hour soak before production. No P4 validation is implied.

## Hosyond RC.8

[Upgrade and verification](docs/RC.md). The live S3 display now uses US units, type-based model names, engine examples, consistent track digits and an About screen. Retry countdowns use the saved budget deadline. Keep SD optional. No SD data is required to run RC8. Test the About return gesture, saved range, retry after restart, offline behavior and on-device typography before release.

## Hosyond RC.7

[Installation and verification](docs/RC.md). Motion is limited to precipitation and storm illumination. Keep artwork separate from the public build. Verify on the 5-inch S3 under active HTTPS, including touch latency, free PSRAM, sleep and wake. Check for flicker or clipping in both day and night modes.

## Hosyond RC.6

[Weather animation and timing](docs/RC.md). Weather scene rendering uses the current code and daylight at the saved location. Host regression tests compare day and night frames for 21 codes, checking that motion stays in the illustration. Hardware timing, refresh stability and sleep still need a device check.

### Faster refresh options

The current 180-second interval fits the [anonymous allowance](https://www.adsb.lol/docs/open-data/api). A potential on-demand mode could use 10-second requests for one minute, at most twice per day with a persistent cap, leaving a small buffer above 480 regular requests. Keep the normal spacing on failures. For continuous high-frequency updates, prefer a LAN receiver. A free ad hoc key permits a roughly 90-second sustained interval. No change to RC6 request timing.

## Hosyond RC.5

[Upgrade notes](docs/RC.md). Ground speed is displayed in mph on both Radar and Traffic Board. The parser converts knots once before rounding. Verify matching speed between views on hardware. Range remains in nautical miles and published airspeeds retain their reference units.

## Hosyond RC.4

Radar stays the startup page after Wi-Fi setup. [Traffic Board](docs/RC.md) shares its snapshot, with six rows per page and selection by aircraft ID. [Model references](docs/AIRCRAFT.md) are local for 12 codes. Next check physical startup, list pagination during refresh, tap selection, return from Specs, night visibility and sustained operation. Scope and Horizon remain design studies.

## Hosyond RC.3

[Verified build and upgrade](docs/RC.md). Ground speed in knots is in the selected aircraft panel. The Scope, Traffic board and Horizon interface concepts remain previews. Verify live speed and age on the device before changing layouts.

## December 29, 2026 • Hosyond RC.2

[Upgrade and test notes](docs/RC.md). RC2 starts at 25 NM, previews warm Night mode and backlight changes, and shows startup credits for 5.2 seconds. Confirm the physical backlight response at all levels and verify restart, cancellation, sleep and wake before redesigning the interface.

Aircraft symbol proposal for the interface comparison. Preserve altitude colors by default. Offer a category color setting and use icon shape for rotorcraft and size tiers for light, medium and heavy aircraft. Keep the same tap area. Show a MIL badge only when the provider database flag is set (dbFlags bit 0). No guesses from callsign, speed or aircraft type. Retain a generic icon for unknowns. The [SFO sample](https://github.com/ResonantEcho/Skydar/actions/runs/52659335481) returned 99 records before filtering, 98 with nonzero category, 95 with type, one dbFlags field and zero military flags. Add fixtures with combined flags and unknowns before implementing. RC2 retains altitude colors.

Next, compare three 800 × 480 layouts using the same traffic and weather data. Explore a full-width map with a collapsible flight panel, a high-contrast instrument layout and an ambient weather and traffic dashboard. Compare legibility at desk distance, touch accuracy, refresh timing and memory use on the S3. Preserve the current layout until a replacement is selected.

## December 29, 2026 • Hosyond RC.1

[Live app, upgrade and acceptance checklist](docs/RC.md). The V6 owner reported working Wi-Fi and controls. This candidate brings the splash, device feed worker, location, radar, weather, forecast and AQI together. Next gate is physical verification on that unit, including settings persistence and extended uptime. Prior milestones below are historical.

## First physical unit, December 28, 2026

[Hosyond 5-inch S3](docs/HOSYOND.md) boots its factory demo and responds to touch. The owner reports the macOS backup run completed. V2 confirmed GT911 at 0x5D, 800 × 480, after reset. Owner reports V3 RGB and touch alignment passed. Owner reported full V4 RAM station functionality and requested a more colorful interface. The owner liked the V5 design. Keep it as the visual baseline for the Hosyond while integrating live data. V5 hardware performance is still unconfirmed. Check readability, sweep smoothness and touch response on the same board. Confirm the private backup checksum before any flash installation.

## Hosyond V6

[Device settings](docs/DEVICE.md) add native S3 Wi-Fi, first-use setup and saved preferences to device/. The four data pages remain simulated. Confirm serial preflight and hardware acceptance before connecting live data. Protect persistent credentials before production, then integrate live feeds, implement configurable filters and refresh limits, and evaluate signed updates. December 28, 2026. Owner confirmed V6 installation, Wi-Fi association and an IP address on the Hosyond. Reboot and credential persistence still need separate tests.

## First release candidate (v1.0.0-rc.1)

Target the tested Hosyond 5-inch S3 first. Preserve the V5 visuals, V6 Wi-Fi credentials and preferences. Do not reuse the merged first-install image for updates.

1. Resolve the saved city, ZIP or coordinates. Show the actual forecast city and region on Weather and a last-updated time. Handle ambiguous locations without silently selecting a different city.
2. Connect weather, seven-day forecast and AQI, then aircraft around that same location. Verify provider permissions, attribution, quotas, HTTPS, stale data and reconnect behavior. No synthetic fallback in live mode.
3. Test the app-only upgrade, settings retention, reboot and 24-hour stability on hardware. Review credential protection and release packaging before tagging. No release published.

## Earlier P4 build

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

## Startup branding

The Hosyond device branch displays an animated 2.2-second radar splash with "Developed by Joshua Franklin" while network startup proceeds. The device reads the ESP-IDF app version from metadata populated via device/version.txt. Current development version 0.6.1-dev. Bump it for release. Validate on the next settings-preserving upgrade. Do not use the original merged installer to upgrade an existing unit.
