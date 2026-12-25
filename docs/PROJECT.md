# Skydar project record

Consolidated December 24, 2026. Dates below use Pacific time. Follow the most recent explicit decision on each subject. Check build logs and hardware results separately from design choices.

## Current direction

Build a standalone USB-powered desktop aircraft display centered on a configurable location. Use the **Elecrow CrowPanel Advance 5-inch ESP32-P4, 800 × 480**, without the camera. Keep the complete parts cost around $50 before shipping and tax. Prefer reliable, maintainable hardware and open components with commercial flexibility. Avoid mandatory subscriptions or home servers. The board has Wi-Fi through the onboard C6. It needs an external data source for aircraft positions.

**Wi-Fi and aircraft API integration are the next software priority.** Use the Elecrow V1.0 RGB wiring and preserve the C6 factory firmware. Test reconnects, DNS, time synchronization and certificate validation. Keep network credentials private. Preserve source attribution, freshness and quota handling. Never substitute demo tracks for unavailable data.

## Decisions in order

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
