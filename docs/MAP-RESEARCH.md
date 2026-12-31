# Geographic radar and weather map research

December 30, 2026. Design proposal for the existing landscape interface. No firmware or provider change in RC10.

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
