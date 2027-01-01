# Skydar 1.0.0-rc.22 • Hosyond 5-inch

For the tested ESP32-S3 with 16 MiB flash, 8 MiB PSRAM, 800 × 480 RGB and GT911. Evaluation only. Never use for navigation or collision avoidance.

## RC22 update check

Tap SKYDAR, then Check updates. [RC22](RC22.md) checks the published Hosyond version on GitHub. Installation still requires USB. Wi-Fi saves one network at a time.

## RC21 personal S3 test

[RC21](RC21.md) runs touch recovery outside the display task and wakes the renderer when a queued frame is accepted. About identifies the render path at the longest gap. See the [license register](LICENSES.md) before distributing code, builds or assets.

## RC20 intermittent radar pauses

Leave Radar awake for at least one minute with the map and normal aircraft feed active. Tap SKYDAR to view the timing summary for that session. See [metrics and hardware checks](RC20.md). The default build no longer prints periodic timing logs to USB.

## RC19 aircraft identification and first selection

Tap an aircraft, More Info and Model specs. The [offline catalog](AIRCRAFT.md) adds 17 military designators and Spotlight now draws an aircraft schematic. Radar prepares the telemetry cards before selection and shows placeholders until a target is selected. Range and live track remain independent of the drawing. See [timing and checks](RC19.md).

## RC18 radar updates

The S3 retains static radar layers across aircraft movement and taps. See [benchmarks and remaining hardware checks](RC18.md). The RC18 installer accepts the verified private RC17 application and saves it for rollback.

## RC17 experimental S3 build

Map On matches Legend and Traffic matches Weather. Altitude is violet, Distance is blue, Ground speed and the active range are teal. The LCD paces the sweep. Age-only updates usually reuse the radar scene. The main Settings rows use LVGL. See [performance, verification and hardware follow-up](LVGL.md). RC16 remains on main.

## RC16 radar legend and motion

Tap Legend at bottom right and tap anywhere to return. Teal indicates below 10,000 ft, blue 10,000 through 29,999 ft, violet 30,000 ft and above. A selection adds an amber ring and callsign. Positions over 180 seconds old show a coral aircraft and slash even when selected. Amber corners and the MIL badge indicate a provider military flag. Absence of the flag cannot establish civilian status. Tap anywhere on the selected model and callsign card for More Info. The compass remains north up.

The S3 device caches each back buffer independently and saves the original pixels under the animated sector. On the next use of that buffer it restores those scanlines and draws the new sweep. Data changes, other screens or failed allocations require full redraws. Each scratch area holds up to 14,000 RGB565 pixels. Display pacing targets one frame per 25 ms while awake on Radar, subject to LCD scanout, CPU time and bus load. The RAM demo retains its previous renderer. The revolution takes ten seconds and never triggers a provider request.

## RC15 map and navigation

Traffic and Weather are paired below Radar Range. Tap Traffic for the full board. The track count and current temperature appear on the buttons. The map switch sits at lower left when local data is available. Tap SKYDAR for map credits. Labels overlapping the selected aircraft are suppressed.

After manual entry or optional IP detection resolves a center, the device loads geography from firmware. The existing detailed Escalon and Modesto layer takes priority. Outside its boundaries, 9,103 selected GeoNames entries provide city labels where available. This does not download road tiles. If no label fits, try a wider range. See docs/MAP-RESEARCH.md for coverage.

## RC14 radar and location

Radar Range sits above Weather. RC14 requested frames at 40 ms intervals instead of 150 ms, with fractional sweep angles and a ten-second revolution. This is a rendering target. Actual cadence depends on scanout, Wi-Fi and rendering load. Feed polling stays independent. Source links live in Aircraft data source settings. More Info retains the ICAO code.

Settings > Location > Use approximate IP location replaces the saved location with Auto by IP. This is optional. The firmware asks [ipwho.is](https://ipwhois.io/documentation) for the location of its public IP at startup, when enabled and on changes in connected Wi-Fi name. It sends no SSID, passwords or nearby access point list. Radar, the local map when covered, and weather use the resulting estimate. An amber IP label identifies the approximate center. This can be far from the device, especially with 5G, ISP gateways or a VPN. No GPS or continuous tracking. On failure, retry after five minutes. Use Settings > Location > Manual to replace it with coordinates, city or ZIP. Before rolling back to older firmware, restore a manual location because older versions do not understand Auto by IP.

## RC12 aircraft names

Radar and More Info recognize 160 type designators locally. The 12 full specification cards remain separate. See [aircraft lookup](AIRCRAFT.md) for details.

## RC11 offline geography

Set Location to Modesto, CA or Escalon, CA for offline startup, or use decimal latitude,longitude. Tap Map on to hide the layer until toggled again or restarted. The existing flight and weather feeds still need Wi-Fi. A ZIP or unqualified city name still needs online lookup to establish its center. Never replace a ZIP with an approximate city center.

The map appears for centers from 37.52 to 37.95 N and 121.32 to 120.75 W. Outside that rectangle or on allocation failure the classic scope remains available. Only selected major roads, waterways and towns are included. No street navigation, ocean fill or terrain. Towns may be omitted for readability or obscured by aircraft. All three ranges share the aircraft projection. The existing 100 NM feed rounds aircraft to pixels before rescaling, so allow up to two pixels per axis at the closest zoom.

City positions adapted from GeoNames via geonamescache 3.0.2 cities1000. Selected 42 California places and added label priorities. https://www.geonames.org/export/ (CC BY 4.0, https://creativecommons.org/licenses/by/4.0/). Roads and waterways derived from US Census Bureau TIGER/Line 2024, clipped, filtered, simplified and quantized.

## RC10 dashboard

Tap the SKYDAR wordmark to open About. Tap anywhere to return. The version and developer now use 24 px type on both About and the startup screen. Traffic board headings use three 24 px digits with a drawn degree symbol.

Radar and Traffic board display statute miles. Internal ranges stay in nautical miles so saved coverage and filtering remain unchanged. Aircraft cards use feet, pounds and statute miles. Weather defaults to Fahrenheit, mph and inches of mercury. Explicit temperature and wind choices persist. Air quality keeps the conventional pollutant concentrations and US AQI.

In Standard, a saved request deadline after restart or location change displays a countdown when no tracks are visible. On HTTP 429, a numeric Retry-After is used within 180 seconds to 24 hours. Missing or invalid hints fall back to 24 hours. Rebooting will not clear it.

## Free hosted feeds

Settings > Aircraft data source selects a single source. RC22 starts on adsb.fi and sends the rounded radar center to [adsb.fi](https://adsb.fi/) when configured and online. Standard uses ADSB.lol for the current session. Restarting or resetting settings restores adsb.fi. Noncommercial use only. Wait 15 seconds after successful requests, 60 seconds after ordinary errors, and respect provider throttling. Network time and other HTTPS tasks add latency. No automatic fallback. Provider changes clear aircraft and invalidate pending results. The 15-second cooldown uses RAM to avoid frequent flash writes. See [comparison and limits](PROVIDERS.md).

## Recovery and display

See [the display and font pipeline](GLASS.md). A failed GT911 read or acknowledgement cancels the gesture and schedules another poll while rendering continues. Three consecutive failures trigger a bus and controller reset. A clean release is required before accepting a new gesture. Startup identification is still mandatory.

Incomplete or invalid weather sections keep the last good reading until expiry and retry after five minutes. A successful pair refreshes after fifteen minutes. Invalid daylight flags cannot select a daytime scene.

## Timing and animated weather

Standard requests a snapshot 180 seconds after the previous attempt finishes. NVS enforces a minimum interval across restarts. The ten-second sweep is visual only. Weather and air normally refresh every 15 minutes. Network errors and provider limits may delay updates.

On the Weather screen, the current [Open-Meteo weather code and is_day flag](https://open-meteo.com/en/docs) drive the scene. Clear skies show a sun or moon. Clouds, precipitation, fog and thunderstorms are drawn on the existing canvas. Lightning is a small illustrative bolt, not real lightning detection. No additional network calls or animation frame buffers are needed. The Night mode setting controls screen brightness and tint separately. Check the display on hardware for smooth motion and touch response while data refreshes.

## Traffic Board

Radar is the default after initial Wi-Fi setup, including when the board was showing the list before shutdown. Tap Traffic below the aircraft details or swipe left from Radar. Swipe right from Weather for the same list. Use Previous and Next for six rows at a time. Tap a flight to select it on Radar, or use the Radar button to return without changing selection. Swipe left from the list to continue to Weather.

Both views share the current 28.8, 57.5 or 115.1 mi range and the same nearest 32 qualifying tracks. No extra network calls. The board shows the model under each callsign, altitude in feet, ground speed in mph, distance in statute miles and track in degrees. A coral icon marks positions older than 180 seconds. The highlighted row follows the selected aircraft identifier. Position expiry and changes in range can remove the selection.

## Aircraft specifications

Tap an aircraft on Radar and select More Info for Aircraft Spotlight. A missing model does not prevent inspection. The page follows the selected identifier and reports when the aircraft leaves the snapshot. Vertical speed uses barometric rate when valid and geometric rate otherwise. Registration and climb data show N/A when absent. MIL on Radar and an amber ring around a Traffic Board icon require the military database flag. An absent flag is inconclusive. Model specs opens [reference data](AIRCRAFT.md) for the 12 supported types. The model name appears above the callsign when matched. Other aircraft show the reported type code or a fallback. Engine options describe the family, not an individual aircraft. Use Radar or swipe to leave the reference page.

## Display changes

* Tap an aircraft for ground speed in mph alongside altitude, track and distance. The feed reports gs in knots. Multiply by 1852 / 1609.344 before rounding to whole mph. Radar and Traffic Board share the same converted value. Weather wind units are independently selectable. Zero stays visible. Missing, invalid or out-of-range data shows N/A. Position age appears below the four readings. These are snapshots, with no extrapolation between updates.
* The [public sample](https://github.com/ResonantEcho/Skydar/actions/runs/52660918838) contained ground speed on 97 of 97 reports, with no indicated or true airspeed values. Coverage varies by receiver and aircraft.

* The startup screen runs for 5.2 seconds. Network setup can proceed while the intro is visible.
* 28.8 mi (25 NM) is the smallest and default radius. Previous releases stored both automatic and manual 50 NM choices identically. Both open at 25 NM after upgrading. Existing 100 NM preferences stay intact. Save 57.5 mi (50 NM) again in Display and units to keep that range on reboot. Radar buttons only change the current view.
* Night mode immediately previews warmer colors and a lower backlight. The four brightness levels request 5%, 8%, 12% and 16% in Night mode. These are PWM duty settings, not measured luminance. Back or Radar discards edits. Save preferences keeps them, including after sleep.

## Upgrade from V6, RC1, RC2, RC3, RC4, RC5, RC6, RC7, RC8, RC9, RC10, RC11, RC12, RC13, RC14 or RC15 on macOS

Keep the private factory backup and use the same Mac account and esptool 5.7.0 environment as V6. Save the private `skydar-hosyond-rc22.zip` to Downloads. Extract it into a folder of the same name and use the included installer. Close serial monitors. Check the port with `ls /dev/cu.*` if it changed.

```sh
cd ~/Downloads/skydar-hosyond-rc22
caffeinate -i ~/SkydarEnv/bin/python upgrade_device.py -p /dev/cu.usbserial-210 --install
```

Omit the install flag for a check only. Both paths validate the candidate, device-specific factory backup, boot region, empty OTA data and installed V6, RC1, RC2, RC3, RC4, RC5, RC6, RC7, RC8, RC9, RC10, RC11, RC12, RC13, RC14, RC15, RC16, RC17, RC18, RC19, RC20 or RC21 app. They save the verified app beside factory.bin. Use the new RC22 updater even if you already downloaded the previous one. Type INSTALL only when ready. Keep USB connected through verification. The updater writes the app at 0x10000. Bootloader, partition table, OTA selection, network and display preferences are outside that write. Power loss can leave the board unbootable until serial recovery.

To restore the immediately preceding app after a failed test, run this and type ROLLBACK. It works without the candidate archive and preserves current settings, including changes since installation. Avoid the merged first-install tool for updates.

```sh
caffeinate -i ~/SkydarEnv/bin/python ~/Downloads/skydar-hosyond-rc22/upgrade_device.py -p /dev/cu.usbserial-210 --rollback
```

## First boot

The intro shows the firmware version and developer. Confirm Wi-Fi in Settings. Enter a location such as San Francisco, CA or a five-digit US ZIP. A city must have one matching result among the first ten. If ambiguous, use the state or decimal latitude,longitude. Coordinates skip geocoding and appear as coordinates. Allow time for synchronization and HTTPS. Blocked NTP can leave the display on Syncing clock.

* Radar shows the nearest 32 qualifying positions within 115.1 mi, filtered locally by range. Tap a plane for details. The sweep is decorative. Positions stay fixed between reports, turn stale after 180 seconds and expire after 300 seconds. Absence of tracks does not imply empty airspace.
* Swipe to Weather, 7 days and Air quality. The header shows the resolved place and provider sample age. Weather and air models expire independently after one and three hours. Forecast requests normally run every 15 minutes. No synthetic fallback.
* The network worker publishes snapshots under a mutex. Location revisions discard late results. One ADSB.lol attempt per 180 seconds per board is reserved in NVS across reboots. The persisted deadline also covers provider throttling. A shared IP may still exhaust its allowance.

## Privacy and sources

Connecting with a saved location enables external requests automatically. [Open-Meteo](https://open-meteo.com/) receives city or ZIP queries and forecast and air coordinates to five decimal places. [ADSB.lol](https://www.adsb.lol/) receives the center rounded to two decimal places. Providers see the public IP. Time uses pool.ntp.org. Saved network credentials and location are readable from flash. Use once avoids saving a new network. Protect local backups.

Default aircraft data via [adsb.fi](https://adsb.fi/). Standard aircraft data © ADSB.lol contributors, [ODbL](https://opendatacommons.org/licenses/odbl/1-0/). Forecast by Open-Meteo. Air quality uses [CAMS via Open-Meteo](https://open-meteo.com/en/docs/air-quality-api). Location data by [GeoNames](https://www.geonames.org/). Credit under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) where applicable. Skydar filters, rounds and converts data. The [free weather service](https://open-meteo.com/en/terms) is for noncommercial evaluation. Review service terms and licensing before distribution. Include all three font notices listed in [the display guide](GLASS.md).

## Verification and release gates

RC16 [device and host tests](https://github.com/ResonantEcho/Skydar/actions/runs/52933609870) and [RAM build](https://github.com/ResonantEcho/Skydar/actions/runs/52933609873) passed at e3cee4ae5cbda0be0f466624bf1a871800fafc3b. Verified 37 Python tests, ESP image checksum and digest, and simulated RC15 upgrade and rollback. Sweep restoration tests cover 1,600 day/night buffer draws. A separate 400-frame comparison matched forced redraws on host across map and night mode changes. The [military example](rc16-military.png) and [legend](rc16-legend.png) are host renders with synthetic data. Actual frame cadence, touch latency and LCD stability under network load remain unverified on the S3.

RC16 application 2,221,088 bytes, SHA-256 `9e11057e1c2cea8d6af65641af8b775e9857fc78ef81b4ddaeae0f92d817bb43`. Private ZIP SHA-256 `69df978d5cc870bcbe4ed2cbe11df5eeb95516eb93a4620aed3326ae230d1676`.

### RC15

RC15 [device and host tests](https://github.com/ResonantEcho/Skydar/actions/runs/52931040898) and [RAM build](https://github.com/ResonantEcho/Skydar/actions/runs/52931041007) passed at 58ffb363d18119fb601aaaf87d90f6e147d97b8a. Verified 36 Python tests, ESP image checksum and digest, and simulated RC14 upgrade and rollback. Host tests included the new touch positions and every nonregional index center at 25 NM. A separate sweep across all three ranges yielded at least one label for each of 27,288 city and range pairs. Other locations may have no labels. The preview uses sample traffic. Physical verification pending.

RC15 application 2,207,552 bytes, SHA-256 `42b6095010467ed6bef9ed871d638f93ac891bbafac6d65be9551961164794c8`. Private ZIP SHA-256 `5925844f61d7906b873573af1cde53e6e2d7a97537d2ee1b1b63c0bd4cba261a`.

### RC14

RC14 [device and host tests](https://github.com/ResonantEcho/Skydar/actions/runs/52929401631) and [RAM build](https://github.com/ResonantEcho/Skydar/actions/runs/52929401627) passed at bf75eaf42e7a51ff361307359664a28b6713f26b. Verified 35 Python tests, image digest and checksum, and simulated RC13 upgrade and rollback. Host previews use synthetic positions. Physical frame rate, display stability and live IP geolocation are unverified.

RC14 application 2,016,432 bytes, SHA-256 `045d01a9aa989d8c0ab53a251e6f157b15fe4ee88b042e8c4df566e35247d8ac`. Private ZIP SHA-256 `f67063b740ddc7a6c737d8f6ce9c965862e82d2b6a806d4f6105b719bfe1d37a`.

### RC13

RC13 [device build and host tests](https://github.com/ResonantEcho/Skydar/actions/runs/52926459104) passed at 3eea79bf43e90b1d76d31ac67660a0529a614941. Checked initial Personal selection, Standard override, switching back and settings reset. All 34 Python tests passed. Verified ESP checksum and digest and simulated upgrade and rollback with RC12 and RC13 images. Physical power cycling and live requests on the S3 remain to be verified.

RC13 application 2,014,096 bytes, SHA-256 `54e794f9ac9fe3260155ca8ed771eb7d5fe6524a9a975ab2238769e391f4d1b6`. Private ZIP SHA-256 `118f15d4118dfc46637ffadaec95f37780cb01a732c4bd269cc16a21a61d39a5`.

### RC12

RC12 [device build and host tests](https://github.com/ResonantEcho/Skydar/actions/runs/52922513072) passed on 2055bbfff93abf9220707fc12e06279f4b387f38. Verified simulated B752 and C750 taps on Radar and Spotlight, all 33 Python tests, private RC11 weather payload reuse, ESP checksum and digest, plus simulated RC11 upgrade and rollback with both actual images. Physical board verification pending.

RC12 application 2,014,096 bytes, SHA-256 `20adac4ae93a2c03b9e73c8b07777655ce6f8736488d02ad7d6c90a09601c87d`. Private ZIP SHA-256 `92ad2bf588ddc7403667f3d838d1a93f46aa322f1d48bd7659c2aba1864850b3`.

### RC11

RC11 [device and host checks](https://github.com/ResonantEcho/Skydar/actions/runs/52884033742) and [RAM station](https://github.com/ResonantEcho/Skydar/actions/runs/52884033734) passed at 435cd150e81e57305089c2ffcac8c68a16f5a5d5. Verified the private RC10 weather payload, ESP image digest and checksum, 32 Python tests, simulated RC10 update and rollback with both release binaries, and rendered both weather paths on host. The device projection was checked at all three ranges. A separate host sweep of 648 in-range city comparisons measured at most two pixels of rounding per axis. Physical performance and touch remain untested for RC11.

Private application 2,009,920 bytes, SHA-256 `cb08098b25aadb62e78e2feb04dd675fd280b14c9ebdb7f35bdac1d0810eb713`. ZIP SHA-256 `adc2553a1ed7d987f67673354c31a7f0f20a540b9f1d158864c0925ea922e678`. The CI template omits the private artwork and has a different digest.

### RC10 and earlier

[S3 device](https://github.com/ResonantEcho/Skydar/actions/runs/52833648556) and [S3 RAM](https://github.com/ResonantEcho/Skydar/actions/runs/52833648549) passed on 942d723d1e9b5fc41d75f126dcb0bdd113d0e4a9. [Standard integration](https://github.com/ResonantEcho/Skydar/actions/runs/52833648638) returned four HTTP 200s and retained 32 positions. The [one-off personal API check](https://github.com/ResonantEcho/Skydar/actions/runs/52833246528) decoded both public SFO samples on host TLS. No raw data is included in the release.

[P4 regression builds](https://github.com/ResonantEcho/Skydar/actions/runs/52833648610) and [LCD validation](https://github.com/ResonantEcho/Skydar/actions/runs/52833648658) passed. These builds check shared code and are not P4 releases.

RC10 is 1,956,656 bytes, SHA-256 `ff137997e7c3b31d8d448e00e5878908bcb76396c735be3380a3a395d808242a`. ZIP SHA-256 `8980942c70524ab6560e15d2911f713b8bf132b3d5c7ffc97a27c71da0e36be3`. Reused the verified private RC9 illustration pack. Checked the app with esptool 5.7.0, both rendering paths, six host test programs, mock provider deadlines, 31 tests via Python discovery and simulated upgrade and rollback using RC9 and RC10 binaries. Verify real touch, TLS, frame rate, data consumption and sustained operation on the physical unit.

Historical RC9 [Device CI](https://github.com/ResonantEcho/Skydar/actions/runs/52714970403) and [RAM CI](https://github.com/ResonantEcho/Skydar/actions/runs/52714970387) passed for cf18e965ba5d222bbe94cb37034ea007fa4576a6. The [provider check](https://github.com/ResonantEcho/Skydar/actions/runs/52715888071) returned four HTTP 200 responses and decoded the forecast, AQI and 30 qualifying SFO tracks over host TLS. Its earlier run timed out during dependency setup. CI now separates installation and endpoint checks.

The private app is 1,949,472 bytes, SHA-256 `1d450954e2f7913940ca8b85c98c423990d2f7778c3b81c1453a2f8d57e18e4b`. The complete ZIP SHA-256 is `df5dd78fbbd6943d60cc90e1ed611dd9f527e01f5e5a726ae57be7555cfe1b58`. Reused verified RC8 tiles. Checked esptool image integrity, both render paths, six C++ host programs, request budget, HTTP header parsing, 30 tests via Python discovery and simulated RC8 upgrade and rollback with real binaries. The injected touch faults exercise host stubs. Physical validation is pending.

Historical [RC8 device CI](https://github.com/ResonantEcho/Skydar/actions/runs/52702750473) and [RAM CI](https://github.com/ResonantEcho/Skydar/actions/runs/52702750430) passed. The public build is a template. The RC8 private app is 1,931,648 bytes, SHA-256 `b953312d28d575e22143c10a3144f2485c374e3c860547c1fea556aa1500e0b6`. RC8 reuses the unchanged RC7 tile format and private artwork. Both rendering paths, ESP checksums, 26 Python tests and a simulated RC7 upgrade and rollback with the actual app binaries passed. Physical verification pending.

Historical [RC7 build 52669420334](https://github.com/ResonantEcho/Skydar/actions/runs/52669420334) passed. The public artifact is a template with fallback illustrations. The RC7 updater accepts only the private 1,930,784-byte application with SHA-256 `8027d308a6f94d831e844a2df973cedb05ce4dbef7a6acd243c328e067af0843`. ESP image checks, 25 Python tests, RC6 backup capture and host tests with both render paths passed. Physical validation pending.

Clouds, sun, moon and fog stay still. Rain and snow fall inside the illustration. A brief local flash fades during storms. To package locally with esptool 5.7.0, use `python tools/pack_weather.py skydar_device.bin tiles.raw private.bin`. Keep the tile pack and packed binary private pending redistribution clearance. The pack starts with ASCII `SKYDAR_WX_PACK7!` followed by ten 208 × 220 RGB565 little-endian tiles in the order defined by hosyond/main/calm.h. Retain the original private ZIP for recovery. A new build requires a separate verified installer pin.

Historical RC6 [Build 52664457644](https://github.com/ResonantEcho/Skydar/actions/runs/52664457644) passed. RC6 is 1,013,552 bytes, SHA-256 `98ea74b69430cc1d70223b46085b10f36bdc39c9a3bcceed73c51fabde6d3a72`. Verified the archive, app, prior RC5 backup capture and 24 Python tests. Host animation tests passed. Physical verification remains pending.

Historical RC5 [build 52663769525](https://github.com/ResonantEcho/Skydar/actions/runs/52663769525) passed. RC5 is 1,011,584 bytes, SHA-256 `7bb7525cb8f1d73c95ba38349bfc18dbce6b5ad4b891257ea1d9673b0fa0afd1`. Verified the archive, application, prior RC4 backup capture, rendered screens, host tests and 23 Python tests. Physical verification pending.

Historical RC4 [build 52662545350](https://github.com/ResonantEcho/Skydar/actions/runs/52662545350) passed. RC4 is 1,011,568 bytes, SHA-256 `03bf9ba1d500d3193fcf84c7e161bedb000d004a7a17ef0049a3ac842dd89205`. Verified firmware and archive digests, version and RC3 rollback file capture against the prior app. Host tests and 22 Python tests passed. Physical installation remains unverified.

Historical RC3 [build 52661417105](https://github.com/ResonantEcho/Skydar/actions/runs/52661417105) passed. RC3 is 1006320 bytes, SHA-256 `2f7396e1adfe682d713ccec4b9ba91e589601d02297c6d61502c331e76a024fd`. The app image, version and archive digests passed validation. The firmware host tests and 21 Python tests passed. Hardware verification remains pending.

Historical RC2 [build 52659019523](https://github.com/ResonantEcho/Skydar/actions/runs/52659019523) passed. RC2 is 1,005,456 bytes, SHA-256 `25643044b66cb89ac5565b3da91c412606b35ea1952e51f40fb5b81ca20c33ac`. Display and feed tests and 20 Python tests passed. Simulated flash round trips from both V6 and RC1 preserved the settings region. Physical display brightness and rollback remain unverified.

Historical RC1 [build 52551944917](https://github.com/ResonantEcho/Skydar/actions/runs/52551944917) passed. The 1,004,992-byte app has SHA-256 `600ecc46fcc938bbc49a3117d3b2e33bb858853cbc7ef56e7a131465cc13e5ac`. Archive and image digests, ESP32-S3 target, version and project identity checked. Six C++ test programs and 18 Python tests passed. A simulated flash upgrade and rollback using the actual V6 and RC binaries preserved the test settings region. Physical upgrade still pending.

Use [device CI](https://github.com/ResonantEcho/Skydar/actions/workflows/device.yml) for sanitized host tests and ESP-IDF compilation. The separate [provider check](https://github.com/ResonantEcho/Skydar/actions/workflows/providers.yml) uses public airport coordinates and host TLS. For a new build verify archive, app digest, chip ID, project, size and version before updating the installer pin. CI artifacts expire. An arbitrary rebuild may differ.

[December 29 integration run](https://github.com/ResonantEcho/Skydar/actions/runs/52551501123) returned four HTTP 200 responses, resolved San Francisco, CA, decoded the forecast and AQI, and retained 32 qualifying tracks at the test airport. This exercises the C++ parsers over host TLS. The board uses a separate ESP-IDF transport.

Verify on hardware before tagging. Check saved Wi-Fi and units after restart, splash timing, place label, aircraft selection and refresh, range changes, model ages, network recovery, location switching, screen sleep, rollback and a 24-hour stability run with LCD and HTTPS active. Review credential protection and signed updates before production.
