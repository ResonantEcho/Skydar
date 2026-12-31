# Skydar personal-use license register

Reviewed 2026-12-31 for the Hosyond 5-inch ESP32-S3 test unit. Personal use is the current goal. Accept noncommercial components when their terms cover the intended use. A public repository, free download or private build alone grants no permission. Check publication rights separately before committing outside code or assets to GitHub. Keep required credits and usage limits in effect now.

## In the build

| Component | Source and action |
| --- | --- |
| Device framework | [ESP-IDF 5.5.5](https://github.com/espressif/esp-idf/blob/v5.5.5/LICENSE) uses Apache 2.0 at the project level. Preserve the license, applicable notices and modification markings. Inventory linked components and separate terms for bundled libraries and radio binaries before distributing a build. |
| Settings UI | [LVGL 9.3.0](https://github.com/lvgl/lvgl/blob/c033a98afddd65aaafeebea625382a94020fe4a7/LICENCE.txt) is MIT. Keep the copyright and license text in the package. [LVGL Pro](https://lvgl.io/pro/pricing) is a separate tool, currently unused. |
| Fonts | [Dashboard atlas](GLASS.md) uses DM Sans, Inter and JetBrains Mono. Keep the matching SIL OFL notices. [LVGL's generated fonts](https://github.com/lvgl/lvgl/blob/v9.3.0/src/font/lv_font_montserrat_18.c) also use [Montserrat](https://github.com/google/fonts/blob/main/ofl/montserrat/OFL.txt) and [Font Awesome 5](https://github.com/FortAwesome/Font-Awesome/blob/5.9.0/LICENSE.txt). The 9.3.0 font generator inputs identify Montserrat Medium 7.200 and Font Awesome 5 Free Solid 5.9.0. RC21 includes the corresponding copyright and OFL notices. Check these again when changing LVGL. |
| Weather graphics | The private archive contains a separate weather tile pack. Redistribution permission is unverified. Keep it out of Git, public artifacts and previews. Use the public fallback or replace with documented original or licensed artwork. |
| Aircraft and maps | [Model references](AIRCRAFT.md) document facts and original schematic drawings. [GeoNames](https://www.geonames.org/export/) coordinates are filtered, projected and relabeled. Credit GeoNames under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and describe changes. Credit the US Census Bureau for adapted [2024 TIGER/Line](https://www.census.gov/geographies/mapping-files/time-series/geo/tiger-line-file.2024.html) roads and waterways. Retain About credits. |

## Network services

* **Personal aircraft feed.** [adsb.fi terms](https://github.com/adsbfi/opendata#terms) restrict the service to personal, noncommercial use. Credit [adsb.fi](https://adsb.fi/) and keep the homepage link in Settings. Obtain permission or replace this integration for commercial use.
* **Standard aircraft feed.** Credit [ADSB.lol contributors](https://www.adsb.lol/docs/open-data/api) under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Review derivative database obligations if retaining or republishing data. Respect quotas and throttling for both [feeds](PROVIDERS.md).
* **Weather, geocoding and air quality.** The [Open-Meteo free service](https://open-meteo.com/en/terms) has noncommercial limits distinct from data licensing. Credit Open-Meteo, GeoNames and [CAMS ENSEMBLE via Open-Meteo](https://open-meteo.com/en/docs/air-quality-api). Disclose filtering, rounding and unit conversions. Verify display credits and commercial API access before launch.
* **Optional IP location.** [ipwho.is](https://ipwhois.io/documentation) sees the public IP when automatic lookup is selected. Keep manual entry available. Check [plan eligibility](https://ipwhois.io/pricing), request limits and privacy disclosures before broader deployment.

## Reuse and release checks

The [LVGL review](LVGL-REVIEW.md) lists reference projects separately from incorporated dependencies. The original round board and P4 targets require their own inventories. Before importing code, record the source URL, revision, paths, license, modifications, notices and redistribution conditions here. Where terms are absent or unclear, use an independent implementation or obtain permission.

Before public distribution, audit the exact source tree, binary, assets and installer for required notices, permitted redistribution and any source-sharing duties. Before sales, also replace or clear personal-only services, confirm artwork rights, recheck third-party terms and document service costs. This register is a working inventory, not a release clearance.
