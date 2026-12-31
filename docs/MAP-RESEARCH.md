# Geographic radar and weather map research

December 30, 2026. Design proposal for the existing landscape interface. No firmware or provider change in RC10.

## RC15 city coverage

The 5-inch S3 device resolves manual or automatic coordinates before selecting a map. A fixed coordinate can start without online geocoding. The regional layer below takes priority. Elsewhere the renderer selects up to 12 labels from a local index. Population ordering, distance, ASCII glyph support, collision checks and the screen edge determine visibility. No global roads, borders or terrain. A public IP centered elsewhere can show different cities. A blank scope is valid when no nearby city is available. The RAM-only demo omits the expanded index.

Rebuild with Python and geonamescache 3.0.2 using `python3 tools/pack_cities.py`. The 9,103 entries are adapted from [GeoNames](https://www.geonames.org/export/) cities15000 under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Filter US records and international places with population at least 100,000, remove combining marks and unsupported names, quantize coordinates and prioritize by population. Keep source notices on About and in the package. No extra map requests or local history.

## RC11 implementation


Set Location to Modesto, CA or Escalon, CA for offline startup, or use decimal latitude,longitude. Tap Map on to hide the layer until toggled again or restarted. The existing flight and weather feeds still need Wi-Fi. A ZIP or unqualified city name still needs online lookup to establish its center. Never replace a ZIP with an approximate city center.

The map appears for centers from 37.52 to 37.95 N and 121.32 to 120.75 W. Outside that rectangle or on allocation failure the classic scope remains available. Only selected major roads, waterways and towns are included. No street navigation, ocean fill or terrain. Towns may be omitted for readability or obscured by aircraft. All three ranges share the aircraft projection. The existing 100 NM feed rounds aircraft to pixels before rescaling, so allow up to two pixels per axis at the closest zoom.

City positions adapted from GeoNames via geonamescache 3.0.2 cities1000. Selected 42 California places and added label priorities. https://www.geonames.org/export/ (CC BY 4.0, https://creativecommons.org/licenses/by/4.0/). Roads and waterways derived from US Census Bureau TIGER/Line 2024, clipped, filtered, simplified and quantized.

The compiled vectors supersede the raster proposal below. The renderer caches one 421 by 421 byte mask in PSRAM (177,241 bytes) and rebuilds it on center or range changes. Palette application follows the display night setting. No external storage, flash layout change, network tile request or periodic map writes. No precipitation overlay in RC11.

For a deliberate data refresh, use Python with pyshp 2.3.1 and shapely 2.1.2 in a clean checkout. Run `python3 tools/valley_data.py` then `python3 tools/pack_valley.py`. Review changes to the three generated headers before committing. The manual California geography workflow also exports valley.txt for the packer. [Initial extraction](https://github.com/ResonantEcho/Skydar/actions/runs/52883543562) used [California roads](https://www2.census.gov/geo/tiger/TIGER2024/PRISECROADS/) and [eight counties of linear water features](https://www2.census.gov/geo/tiger/TIGER2024/LINEARWATER/). The separate valley_places.h records each GeoNames ID. Firmware builds only need committed headers.

## References

* [FlightAirMap](https://github.com/Ysurac/FlightAirMap) is a PHP, database and web server project under AGPL-3.0. Study geographic display, layer selection and aircraft filtering. No server dependency or flight logging is planned.
* [FlightScnr Pi](https://github.com/yashmulgaonkar/FlightScnr_Pi) is a Raspberry Pi application. Its author specifies CC BY-NC-SA 4.0 and separate commercial permission. Study its [precipitation attribution](https://github.com/yashmulgaonkar/FlightScnr_Pi/blob/main/flightscnr/display/round_touch/PRECIP_ATTRIBUTION.md), follow view and tap interactions. Implement independently. Do not import its code, images, fonts or sounds.
* The supplied photos illustrate a design goal. They do not establish which software or weather provider that product uses.

## Proposed sequence

1. Keep Radar as the default. Add a map toggle using the same center and radius, with roads, rivers, towns and a home marker. Keep controls, range rings and the detail pane accessible. Suppress low-priority labels near selected targets. No aircraft history.
2. Share the geographic renderer with Weather. Start with a single current precipitation frame, a provider-specific scale, source credit and observation age. Distinguish no coverage, no precipitation and a failed download. Never mix tiles with different observation times. Consider a short weather loop later, separately from aircraft history.
3. Test optional Follow for one selected identity. Return to the saved center if the position expires. No extra aircraft queries, route guesses, receiver or paid plan.

## Data and engineering checks

* Evaluate [LibreWXR](https://librewxr.net/) public tiles with US NOAA MRMS data. See [metadata](https://api.librewxr.net/public/weather-maps.json) and [source and terms](https://github.com/JoshuaKimsey/LibreWXR). Display attribution, verify upstream regional terms and public service capacity before distribution. Request only a new observation. Use HTTPS, bound sizes, allowlist origins and reject unexpected redirect hosts.
* Choose a basemap source with explicit embedded and cache rights. The [standard OpenStreetMap tile policy](https://operations.osmfoundation.org/policies/tiles/) prohibits offline downloads. Consider a separately generated regional vector extract with proper attribution and licensing. Do not prefetch public OSM tiles.
* Project the aircraft, center, map tiles and precipitation consistently. The current aircraft view uses great-circle bearing and distance. Web Mercator tiles cannot simply be placed behind those coordinates. Test cardinal directions, edge clipping and tap selection at all three radii before shipping.
* An extra 480 × 480 RGB565 layer costs 460,800 bytes. A one-byte intensity mask adds 230,400 bytes before decoder and network buffers. Benchmark on S3 while HTTPS and touch are active. Reuse decoded layers across sweep frames. Defer additional caching and animation to the P4 if needed. The plain scope must remain usable without a map or SD card.

## Superseded raster proposal

For fixed locations, generate three north-up 480 × 480 backgrounds on a computer from a regional [OSM extract](https://download.geofabrik.de/north-america/us/california.html), with [attribution and licensing](https://www.openstreetmap.org/copyright). No standard OSM tile harvesting. Match the device's bearing and distance projection using a 210 px radius for 25, 50 and 100 NM. Draw rings, sweeps, aircraft and precipitation separately. Use one 8-bit indexed palette per image. Three backgrounds including 256 RGB565 entries each occupy 692,736 bytes before metadata or compression. An optional second palette can support dimming without duplicating pixels.

The 16 MiB S3 partition table ends at 0xC12000, leaving 4,120,576 bytes outside named partitions. This is not an allocated map filesystem. For prototype tests bundle one location inside the app if validated against the 4 MiB image limit. Avoid repartitioning existing units. Consider separately importable packs on microSD for multiple locations.

Validate dimensions, projection version, center coordinates, range and checksum before display. If validation fails or the location changes, show classic radar until a matching map is installed. No runtime basemap service required. Keep existing packs independently of upstream availability. A stale or unavailable feed must never be presented as live weather or traffic. No firmware change in this proposal.
