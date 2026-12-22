# Build validation

From repository root, run `bash scripts/bootstrap-upstream.sh` to obtain a separate upstream checkout for evaluation. Install PlatformIO Core and SDL2 (macOS: `brew install sdl2`).

```
cd firmware
pio run -e esp32-s3-lcd-21
pio run -e native -t exec
```

Do not flash until board identity is confirmed. Test display alignment, touch, Wi-Fi reconnect, stale data, memory, settings writes and 24-hour operation. These commands have not yet been executed successfully in this project.
