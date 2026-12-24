# Skydar engineering handoff

[Current decisions and history](docs/PROJECT.md) · [Hardware list](hardware/BOM.md)

## Primary build

The [Waveshare 4.3-inch P4](hardware/BOM.md) supersedes the proposed 5-inch P4. Resolution is 800 × 480 landscape. Use [ESP-IDF with the 4.3-inch board package](docs/P4.md). The left 480 pixels reuse the original projection and selection logic. The remaining 320 pixels show details and range controls. Keeping a common projection avoids scaling errors on touch.

Implemented in the P4 demo are a six-second sweep, heading symbols, stale markers, range changes, selection by aircraft identity and synthetic traffic. The desktop tests check geometry and interaction. No physical panel or wireless test has been performed.

## Next work

1. Prioritize C6 connectivity and the aircraft API port. Preserve factory firmware. Verify clock, HTTPS, DNS and Wi-Fi recovery.
2. In parallel, confirm panel rotation, touch mapping, board revision and memory when the board is available. Use the P4 acceptance checklist.
3. Separate demo input from a live frame source and reuse readsb parsing, the HTTPS budget and expiry policy. Retain visible source attribution. Test stale, empty and invalid responses.
4. Add private provisioning, measure sustained rendering performance and run a 24-hour soak. Confirm mounting and cable clearances before enclosure design.
5. Audit dependency versions, vendor code and data attribution before releasing binaries.

## Retained S3 baseline

[Run 51139633288](https://github.com/ResonantEcho/Skydar/actions/runs/51139633288) passed for 952f72d. The 2.1-inch S3 builds the demo, LAN and public snapshot modes. The P4 demo shares traffic.h and demo.h but has its own BSP and graphics backend. Avoid treating S3 network tests as P4 hardware evidence.

[First 4.3-inch P4 build and desktop checks](https://github.com/ResonantEcho/Skydar/actions/runs/51205395391) passed at 8871eea. See P4.md for build warnings and hardware checks.
