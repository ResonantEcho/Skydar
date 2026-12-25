# Aircraft data sources

## Internet snapshots

Only an explicit SKYDAR_PUBLIC build contacts [ADSB.lol](https://www.adsb.lol/docs/open-data/free-adsb-api). The free keyless limit is 500 requests per day per public IP as checked on 2026-12-22. A device reserves one request every 180 seconds at most (480 per day under normal timekeeping). Shared networks can reach the quota sooner. Use one network receiver for several displays where possible.

The device saves its next eligible Unix time in NVS before a request. Numeric Retry-After on HTTP 429 can extend the wait. Missing or malformed values on 429 trigger a 24-hour delay. If saving fails the task stops. Avoid erasing NVS on firmware updates. There is no provider rotation or subscription.

The HTTPS query uses [the point endpoint](https://github.com/adsblol/api/blob/main/src/adsb_api/utils/api_v2.py) and a 51 NM search radius. The provider receives your IP address and center rounded to two decimals. Skydar filters locally to 50 NM. The ESP-IDF certificate bundle verifies the server. A time server and working DNS are required. Redirects are disabled.

Source attribution is displayed on screen. [ADSB.lol open data](https://www.adsb.lol/docs/open-data/api) uses [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Review attribution, database distribution obligations and current service terms before shipping. This implementation uses transient snapshots, with no historical database.

The v2 parser accepts ac arrays with seconds or milliseconds in now. Fixtures cover both formats. Aircraft and snapshot ages are distinct. Snapshots remain static until replaced. Positions older than 30 seconds are crossed out and expire after 300 seconds. Treat public mode as snapshots only.

## Local receiver

A configured readsb server provides frequent updates on a trusted LAN. This mode polls every five seconds after completion and expects aircraft arrays. No failover to external services occurs. See [build instructions](BUILD.md).

## CrowPanel environmental data

The optional personal build uses [Open-Meteo forecast](https://open-meteo.com/en/docs) and [Open-Meteo air quality](https://open-meteo.com/en/docs/air-quality-api) with CAMS ENSEMBLE attribution. These are modeled values. US AQI is a regional estimate, separate from a local AirNow monitoring station. Source coordinates and IP address reach the providers, and time synchronization uses pool.ntp.org. Attribution is shown in the connected interface. Values are rounded, formatted and plotted by Skydar. See [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and [service terms](https://open-meteo.com/en/terms). Review commercial API and upstream data rights before distribution or fleet use.
