# Skydar engineering handoff

## Primary build

The [Waveshare 4.3-inch P4](hardware/BOM.md) supersedes the proposed 5-inch P4. Resolution is 800 × 480 landscape. Use [ESP-IDF with the 4.3-inch board package](docs/P4.md). The left 480 pixels reuse the original projection and selection logic. The remaining 320 pixels show details and range controls. Keeping a common projection avoids scaling errors on touch.

Implemented in the P4 demo are a six-second sweep, heading symbols, stale markers, range changes, selection by aircraft identity and synthetic traffic. The desktop tests check geometry and interaction. No physical panel or wireless test has been performed.

## Next work

1. Confirm panel rotation, touch mapping, board revision and memory using the P4 acceptance checklist.
2. Validate the C6 link on the 4.3-inch board. Preserve factory firmware. Verify clock, HTTPS, DNS and Wi-Fi recovery.
3. P4 live-frame interface now separates demo, receiver and public snapshots, including receive failure, range changes and expiry. Port readsb parsing, HTTPS budget and time validation to the ESP-IDF transport; wire accepted batches through a bounded GUI-task queue. See [Wi-Fi integration](docs/P4-WIFI.md).
4. Add private provisioning, measure sustained rendering performance and run a 24-hour soak. Confirm mounting and cable clearances before enclosure design.
5. Audit dependency versions, vendor code and data attribution before releasing binaries.

## Retained S3 baseline

[Run 51139633288](https://github.com/ResonantEcho/Skydar/actions/runs/51139633288) passed for 952f72d. The 2.1-inch S3 builds the demo, LAN and public snapshot modes. The P4 demo shares traffic.h and demo.h but has its own BSP and graphics backend. Avoid treating S3 network tests as P4 hardware evidence.

[First 4.3-inch P4 build and desktop checks](https://github.com/ResonantEcho/Skydar/actions/runs/51205395391) passed at 8871eea. See P4.md for build warnings and hardware checks.

