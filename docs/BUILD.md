# Building Skydar for the round S3

For the primary 4.3-inch ESP32-P4 target, use [P4.md](P4.md). The PlatformIO commands here apply only to the S3.

Use a fresh clone with Bash, Git, Python 3.11 and PlatformIO Core 6.1.18. The first build downloads dependencies and rebuilds parts of ESP-IDF. Start at the repository root.

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install platformio==6.1.18
bash scripts/prepare.sh
pio run -d build-skydar
```

The preparation script checks the exact upstream revision before staging the drivers. It refuses to replace an existing build-skydar directory. To refresh the staged source, move the old directory aside first. Keep its local.h private. Subsequent builds of the same staged source need only the pio command.

## Local aircraft receiver

The default build uses simulated traffic. To enable the network mode, copy skydar/local.example to build-skydar/src/local.h, replacing the empty placeholder. Edit the copy with your Wi-Fi credentials, receiver URL, center latitude and longitude in decimal degrees, and an NTP server. Use a local time server for isolated networks. Rebuild with the same pio command. The firmware image embeds your settings. Keep that image and the header private.

Provide a trusted LAN HTTP URL with a Content-Length header, an uncompressed JSON body no larger than 256 KiB and a readsb aircraft array. Use a network you control. Plain HTTP provides no confidentiality or authentication. No public aircraft API, GPS, location lookup or remote provisioning is used.

The network task waits five seconds between requests. The filtered parser has a 128 KiB allocation budget. The snapshot timestamp now must be Unix seconds within 30 seconds behind or five seconds ahead of device time. Each plotted track requires lat, lon, track, seen_pos, numeric alt_baro and flight or hex. Ground records with a string altitude are skipped. A failed poll or more than 15 seconds without a successful poll marks retained tracks offline.

## Hardware checks

Confirm model 28169 before uploading with PlatformIO. Save any existing firmware you need before flashing. No connected device is required for compilation.

1. Boot the demo. Check the circle, compass alignment, selected flight and amber stale marker.
2. Tap targets in every quadrant and tap blank space. Watch for rotated or mirrored coordinates.
3. In receiver mode, compare a known nearby track with the source. Disconnect Wi-Fi, confirm the offline indicator and check expiry after five minutes.
4. Restore Wi-Fi and check recovery without reboot. Repeat with an outdated snapshot and with a valid empty aircraft list.
5. Run for 24 hours and record resets, display drift, touch response and memory use.

## Upstream comparison

The separate upstream workflow builds the full Capsule Radar application. It is a driver reference, not Skydar. The Skydar LCD workflow builds the demo, local and internet configurations.

## Standalone internet mode

After preparation, copy skydar/internet.example to build-skydar/src/local.h instead of the LAN example. Set SSID, password, latitude, longitude and time server in the private copy. The zero coordinates are placeholders. Run the same PlatformIO build. Keep the binary private. Enable exactly one source or leave the header empty for demo mode.

This configuration shares a rounded center with ADSB.lol. See [provider policy](DATA-PROVIDERS.md). The 256 KiB response cap and 128 KiB JSON allocation limit still apply. A busy airspace can exceed either limit. Failed responses must show offline without inventing tracks.

For physical acceptance, verify a trusted HTTPS connection, compare the displayed observation age with the source, confirm the poll interval across a reboot, and check loss of DNS, invalid time and Wi-Fi recovery. Test quota handling with synthetic inputs only. Never exhaust a public quota to trigger an error.
