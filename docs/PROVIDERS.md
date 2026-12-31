# Hosted aircraft feed decision

Reviewed 2026-12-30 for the Hosyond S3 and planned Waveshare P4.

## Personal S3 default from RC13

Start on [adsb.fi](https://adsb.fi/) for this private test unit. The rounded center is sent when online with a resolved location. Allow 15 seconds after success and 60 seconds after ordinary errors. Preserve throttling. Standard is available until restart or settings reset. Both UI and worker take their initial value from live::defaultPersonal in device/main/feeds.h. Weather and location lookup are separate. Do not ship the personal endpoint in commercial firmware.

## Standard option

Keep [ADSB.lol](https://www.adsb.lol/docs/open-data/api) over HTTPS. One location query serves every screen. Wait at least 180 seconds between requests, including across resets. That allows up to 480 attempts per day on one board. The keyless allowance is 500 per public IP per day, so other clients behind the same router can exhaust it. Respect HTTP 429 and Retry-After. Keep the last observation age visible, mark stale data and expire positions. Never rotate keys or providers to bypass throttling.

ADSB.lol publishes the data under [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Keep visible attribution. Before commercial distribution, review license notices, any derived database obligations and service capacity separately. Free access has no service guarantee. Check provider terms again before release.

## Options evaluated

| Service | Free access without a receiver | Decision |
| --- | --- | --- |
| [ADSB.lol keys](https://www.adsb.lol/docs/open-data/api) | Anonymous key gives 500 requests/day. An approved [ad hoc key](https://www.adsb.lol/mmb) gives 1,000/day. The 7,200/day tier requires feeding. | A future user-supplied ad hoc key could support 90 seconds between attempts, at most 960/day. Never ship a shared key or log its value. |
| [adsb.fi public API](https://github.com/adsbfi/opendata/blob/main/README.md) | Public geographic v3 query supports a radius up to 250 NM. Ceiling of one request per second. Personal, noncommercial use only. Requires attribution and a link to [adsb.fi](https://adsb.fi/). | Personal S3 default in RC13. Exclude from commercial builds absent permission. Verify local coverage, response size, field compatibility and device load first. |
| [OpenSky](https://openskynetwork.github.io/opensky-api/rest.html) | 400 anonymous or 4,000 standard credits/day for states. Each bounded query costs 1 to 4 credits. | [Terms](https://opensky-network.org/about/terms-of-use) require prior agreement for operational integration and a license for commercial use. Exclude pending written clearance. |
| [Airplanes.live](https://airplanes.live/api-plans/) | No free public tier identified on the current plans page. Entry plan lists 250,000 monthly requests at USD 25. | Exclude. Commercial access starts with the paid Pioneer plan. |

## Next validation

Use one provider at a time. Compare matched locations, valid position ages, missing fields, peak memory, TLS reliability and bytes per refresh. Avoid storing raw traffic or aircraft history. Reuse the current snapshot for Spotlight, filters and current statistics. No local receiver or paid subscription is in scope. The [personal compatibility sample](https://github.com/ResonantEcho/Skydar/actions/runs/52833246528) decoded 32 positions from each service at SFO. The check was removed from routine CI. RC10 does not enable adsb.fi unless selected. Standard and Personal have independent cooldowns. Switching feeds clears tracks and rejects previous in-flight responses. Local coverage, sustained throughput and TLS on the S3 still need hardware testing.

## Provider regression test

The host harness stubs ESP memory, NVS and HTTP. It checks request URLs, the independent provider deadlines, the absence of per-request flash writes in personal mode and an HTTP 429 response. Run from the repository root on Linux with libcjson-dev installed.

```sh
g++ -std=c++17 -DESP_PLATFORM -Itools/feedmock -Idevice/main -I/usr/include/cjson -Ip4/main -Iskydar tools/feedmock/test.cpp -lcjson -o /tmp/check-feeds
/tmp/check-feeds
```
