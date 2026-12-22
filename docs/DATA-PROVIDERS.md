# Data provider policy

Verified 2026-12-22: https://www.adsb.lol/docs/open-data/free-adsb-api publishes 500 requests/day/IP without a key, 1000/day with an adhoc key, 7200/day for eligible feeders. Data is ODbL 1.0; attribution and applicable database share-alike obligations must be honored.

Default keyless interval: 180 seconds minimum (480 polls/day), with a persistent daily budget and Retry-After handling. Shared IPs may exhaust quota sooner. Do not rotate providers to evade quotas. Clearly label observation age; do not imply interpolated positions are fresh observations.

Prefer configurable local readsb aircraft.json for frequent updates. Other providers disabled by default pending terms review. No credentials in repository.
