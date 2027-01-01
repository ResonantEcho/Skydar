# Skydar project record

Consolidated December 24, 2026. Dates below use Pacific time. Follow the most recent explicit decision on each subject. Check build logs and hardware results separately from design choices.

## December 31, 2026 · RC22

[RC22](RC22.md) labels the default feed adsb.fi and adds a manual update check on About. Keep the experimental channel separate from main. Wi-Fi currently commits one station after explicit Save. Multiple remembered networks are a future option. Preserve the existing profile on migration and prefer the last successful saved network. Never join an unfamiliar SSID automatically.

## December 31, 2026 · Personal use and RC21

Prioritize personal use and product quality. No immediate sales plan. Consider noncommercial code and services when their terms permit this use. Record obligations in the [license register](LICENSES.md) and check publication rights independently of sales. [RC21](RC21.md) targets LCD handoff and GT911 stalls. Keep RC20 rollback support and RC16 on main.

## December 31, 2026 · RC20

Occasional pauses remain on RC19 hardware. [RC20](RC20.md) measures LCD repeats, retains clean background tiles and separates the display and network tasks. Keep the release on experimental/lvgl-s3. Collect About readings before attributing the issue to hardware or making further timing changes.

## December 31, 2026 · RC19

The user confirmed RC18 mostly resolved sweep lag, with hesitation on initial selection. [RC19](RC19.md) prepares card backgrounds before the first tap and adds offline military specifications and aircraft outlines. Retain the personal S3 testing branch and verify on hardware before merging.

## December 31, 2026 · RC18

RC17 improved motion on the unit, with pauses during aircraft updates and selection. The [RC18 experiment](RC18.md) targets those pauses. Keep RC16 on main and retain RC17 rollback support.

## December 31, 2026 · S3 experiment

The active test is [RC17 on experimental/lvgl-s3](LVGL.md). Main retains RC16. Verify frame timing and touch on the physical device before further UI migration. Keep the radar renderer independent of LVGL and provider requests.

## December 30, 2026 · Current scope

The Hosyond 5-inch S3 is the active RC10 test platform. The December 24 hardware record names the Elecrow CrowPanel Advance 5-inch P4, while the subsequent memory comparison used the Waveshare 4.3-inch P4. Preserve both P4 build targets. Confirm the exact module and revision before any board-specific port, purchase or flash. Neither P4 demo is the S3 release.

Use free hosted APIs. No local receiver, mandatory subscriptions or home server. See [provider decisions](PROVIDERS.md). The private RC13 S3 test unit boots into Personal (adsb.fi). Keep commercial firmware independent of personal-only integrations. Do not put the personal feed, artwork or noncommercial service assumptions into a commercial release without clearance.

Keep Radar as the default screen. Retain Traffic Board, Aircraft Spotlight, Weather, seven-day forecast and Air Quality. Next, add sortable traffic and live statistics for the current snapshot, with explicit sample size and range. Do not describe the nearest 32 positions as all aircraft. Optional screen rotation should pause on touch. No clock or Airport Watch. Defer flight logs, historical statistics, trails and playback. Keep only current observations and the operational settings needed to respect request limits.

For the future P4, plan a geographic map with offline caching, airport and city labels, adjustable opacity, and a radar-only switch. Evaluate licensed aircraft images and additional model specifications, JPEG decoding, accelerated drawing, and optional microSD for assets. Benchmark memory and LCD bandwidth on the actual board. Keep the provider, metadata, rendering and hardware driver layers separate.

## December 24 baseline

Build a standalone USB-powered desktop aircraft display centered on a configurable location. Use the **Elecrow CrowPanel Advance 5-inch ESP32-P4, 800 × 480**, without the camera. Keep the complete parts cost around $50 before shipping and tax. Prefer reliable, maintainable hardware and open components with commercial flexibility. Avoid mandatory subscriptions or home servers. The board has Wi-Fi through the onboard C6. It needs an external data source for aircraft positions.

**Wi-Fi and aircraft API integration are the next software priority.** Use the Elecrow V1.0 RGB wiring and preserve the C6 factory firmware. Test reconnects, DNS, time synchronization and certificate validation. Keep network credentials private. Preserve source attribution, freshness and quota handling. Never substitute demo tracks for unavailable data.

## Earlier decisions in order

| Pacific date | Decision or evidence |
| :--- | :--- |
| Dec 21 | Skydar became the project and repository name. SkyScope was a working title. |
| Dec 22, early | The round 2.1-inch S3 became the first compiled platform. Keep it as a regression reference. |
| Dec 22, daytime | Rectangular displays became acceptable. The low-cost yellow boards, 4.3-inch S3 and 5-inch P4 were alternatives. |
| Dec 22, afternoon | The 4.3-inch P4 replaced the 5-inch proposal. The landscape demo compiled and host tests passed. |
| Dec 22, late evening | The 4.3-inch P4 was reaffirmed. Wi-Fi for API access became the first integration priority. Enclosure evaluation remained open. |
| Dec 23 | Consolidated the hardware and software decisions. The original round firmware remains available. |
| Dec 24 | Selected Elecrow CrowPanel Advance 5-inch P4 after comparing both Elecrow models. Added swipeable weather, forecast and AQI screens. The older Waveshare target is now secondary. |

## What works and what remains

* **P4** uses ESP-IDF and LVGL 9. A 480 × 480 radar and 320-pixel sidebar fill the 800 × 480 landscape display. An optional C6 build retrieves modeled environmental data with an initial Modesto location. Radar remains simulated. The offline demo has a sweep, aircraft selection, position age, stale indications and 25, 50 and 100 NM controls. [P4 checks and warnings](P4.md) cover the build and physical validation still needed.
* **S3** has separate demo, local readsb and HTTPS snapshot builds. The [data policy](DATA-PROVIDERS.md) documents the three-minute public polling interval and local alternative. These capabilities still need porting and testing on P4. Check coverage when adding 100 NM network mode. The current public query covers the 50 NM view only.
* **Enclosure** remains a design study. Prefer an angled landscape stand, ventilated PETG or ABS, removable back, clear antenna area and accessible USB, buttons and microSD. Check the actual mounting pattern, panel clearance, cable bend and connector positions before producing CAD, STEP or STL files. Never use a nominal screen diagonal as a mounting template.
* **Later candidates** include map overlays, trails, aviation weather, clock, alerts, web configuration, updates and optional home automation. Confirm memory, performance and data rights before enabling them.
* **Licensing** follows the [upstream record](UPSTREAM.md). Keep the S3 reference pinned to the verified MIT source and preserve notices. Review third-party libraries, panel code, artwork and data rights separately before distribution.

## Continuity

Use this record for decisions, the [hardware list](../hardware/BOM.md) for parts, and the [roadmap](../ROADMAP.md) for implementation status. Update the appropriate record when decisions change. A successful build does not establish physical compatibility. Skydar is a hobby display and must not be used for navigation or collision avoidance.
