# Hosyond 5-inch ESP32-S3 first unit

December 28, 2026. The factory demo boots over USB and responds to touch. USB communication and memory were confirmed on Windows and macOS. The exact PCB revision remains unconfirmed. The [ES3C50P](https://www.lcdwiki.com/5inch_ESP32-S3_CTP_ES3C50P) is a candidate only. The owner's rear photo shows P3 (19/11/12/13), P4 (17/18/19/20) and a separate touch flex, consistent with this family. No revision is visible. The schematic uses GPIO45 on LCD pin 8 and GPIO42 for pixel clock, whereas the online table duplicates GPIO42. Verify RGB before installation.

## Temporary touch identification

December 28. On the first unit, v1 loaded four segments and returned "GT911 unconfirmed" before resetting over RTS. This establishes serial communication and execution from RAM. It does not identify the controller or prove a hardware fault.

December 28. V2 on the owner's board found SDA and SCL high but no ACK at 0x5D or 0x14 until reset. After the reset and address selection sequence, 0x5D returned ID 39 31 31 00 (GT911) and 800 × 480. Use GPIO19/20 for SDA/SCL and open drain GPIO38 reset with GPIO18 INT held low during release. Preserve the tested timing in probe/main/probe.c. This confirms the touch configuration, not the LCD timings or touch orientation.

## V3 temporary RGB and touch test

Download [the v3 artifact](https://github.com/ResonantEcho/Skydar/actions/runs/52457944326/artifacts/18118321566) to Downloads. With esptool 5.7.0, run `python tools/touch_probe.py -p /dev/cu.usbserial-110` from the matching checkout. The helper selects the pinned SHA-256 from matching ZIPs or extracted folders. Keep expansion ports empty and use the CH340 connector alone. Do not flash the RAM image.

The probe checks the GT911 ID and resolution before enabling RGB. It tries GPIO2 backlight, 16 MHz negative-edge pixel clock, pulse width 4 and front/back porches 8 on both axes. Reference [ES3C50P timings](https://github.com/OpenAMSOrg/openams-ui/blob/main/platform/esp32/main/display_rgb.c). Keep CONFIG_APP_BUILD_TYPE_RAM enabled. V2's extra PURE_RAM_APP optimization stripped the cache helpers required by RGB DMA, so V3 disables that optimization. Two ten-line buffers in internal memory supply scanout. Their performance does not predict full framebuffer performance.

During the 45-second test look for five equal vertical bars, red, green, blue, white and black from left to right, with a white outer border. Check for shifted edges, blank sections and color swaps. Tap near top left, top right, bottom right, bottom left and center in order. Lift between touches. Check whether the square follows your finger. Record the SKYDAR lines and visible result. Expected center is near (400,240). The helper resets the board afterward. Reconnect USB if necessary. The owner reported that everything worked on the first unit. This is a user-reported V3 pass, without raw tap measurements. Retain the tested pin map, timing and unrotated coordinates.

Host pattern test from repository root: `cc -std=c11 -Iprobe/main tools/test_bars.c -o /tmp/test-bars && /tmp/test-bars`.

## Interactive station in RAM

The separate hosyond/ ESP-IDF 5.5.5 project uses the V3 pin map, two 800 × 480 RGB565 buffers in octal PSRAM and the shared Station model and touch logic from p4/main. The RGB callback copies ten lines at a time into internal memory and swaps buffers at the start of a frame. No network, credentials or live feeds. This demo tests the PSRAM path and interaction, which were outside V3.

The owner confirmed V4 worked on the Hosyond. V5 replaces the block font with blended DM Sans and adds a dedicated RGB565 renderer. On the radar, mint represents altitude below 10,000 ft, blue 10,000 to 29,999 ft and violet 30,000 ft or higher. Amber highlights the selected flight. Coral with a slash marks stale data. The dotted tail is a heading cue, not position history. The forecast and air quality illustrations use the sample data. V5 physical performance is pending.

Rebuild the font subset with `python3 tools/pack_font.py DMSans_700Bold.ttf > hosyond/main/font.h` using Pillow. Keep [the OFL notice](../hosyond/OFL.txt) with redistributions. Render a preview with `g++ -std=c++17 -O2 -Ip4/main -Iskydar tools/station_preview.cpp -o /tmp/preview && /tmp/preview > /tmp/screens.ppm`. The output contains four PPM images.

Download [the V5 station artifact](https://github.com/ResonantEcho/Skydar/actions/runs/52460735714/artifacts/18117814508) to Downloads. Use the matching repository helper with esptool 5.7.0, keeping only the USB serial cable connected.

~~~sh
python tools/touch_probe.py --station -p /dev/cu.usbserial-110
~~~

Check the 180-second display for stability and responsiveness. Tap aircraft, try 25/50/100 NM and swipe through the four pages. Select different days on the week page and return via Radar. The helper requests reset on completion or interruption. If needed, power cycle to restore the factory demo. Never write the RAM image to flash.

Build from hosyond/ with `idf.py set-target esp32s3` then `idf.py build`. The loader matches one tested image by SHA-256. New builds require verification and an updated pin. Host tests from the repository root:

~~~sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Ip4/main -Iskydar tools/test_station_ram.cpp -o /tmp/test-station
/tmp/test-station
~~~

## Resumable backup on Mac or Windows

The first unit reports ESP32-S3 v0.2, 16 MB quad flash, 8 MB PSRAM, Secure Boot and flash encryption disabled. Windows CH340 transfers stalled. The owner reports the Mac backup run completed. The final verification output has not been reviewed. No restore has been tested.

Use Python 3.10+ and esptool 5.7.0. From a checkout on macOS run:

~~~sh
python3 -m venv "$HOME/SkydarEnv"
"$HOME/SkydarEnv/bin/python" -m pip install esptool==5.7.0
caffeinate -i "$HOME/SkydarEnv/bin/python" tools/resume_s3.py
~~~

If flash-id works but automatic detection fails, leave the device connected and specify its current port. The first Mac connection succeeded with `/dev/cu.usbserial-110`.

~~~sh
caffeinate -i "$HOME/SkydarEnv/bin/python" tools/resume_s3.py -p /dev/cu.usbserial-110
~~~

Without a port, follow the prompts. On Windows substitute resume_s3.py in the commands below. The tool checks the device, reads 64 blocks with device checksums and verifies the assembled 16 MiB image against flash before naming it factory.bin. It tries 460800, 230400 and 115200 baud. Rerun after disconnects. Each cached block is checked against the connected device again. Keep the entire ~/Skydar/FactoryBackup directory private. Never use incomplete.bin or individual parts for restoration. A restore has not been tested.

## Check the saved image on macOS

In the folder printed after "Private backup", run `wc -c < factory.bin` and `shasum -a 256 -c factory.bin.sha256`. Expect 16777216 and `factory.bin: OK`. This checks the saved file against its original digest. It does not test a restore.

## Windows backup

Use PowerShell with Python 3.10 or newer. Close serial monitors. From a checkout of Skydar run the following commands individually, stopping on errors.

~~~powershell
python -m venv "$HOME\SkydarEnv"
& "$HOME\SkydarEnv\Scripts\python.exe" -m pip install esptool==5.7.0
& "$HOME\SkydarEnv\Scripts\python.exe" .\tools\backup_s3.py
~~~

Follow the unplug and reconnect prompts. The tool compares serial ports, checks for ESP32-S3 and reads security status. It stops if protections are enabled or unknown. It uses [Espressif flash commands](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/basic-commands.html) to read all flash and compare it with the saved file. Expect resets. If the port is missing, check Windows Device Manager under Ports and Other devices, then try a known data cable. Do not erase or modify security settings.

Keep the Skydar-backup folder in your user profile private. A successful backup contains factory.bin and a SHA-256 checksum. Check the byte count against detected flash size. An unverified.bin is incomplete. No restore has been tested. Report only the chip type, detected flash size and verification result. Omit MAC addresses and never upload the dump.

## Engineering handoff

V5 physical station testing is pending. Confirm the backup digest before any persistent install. [V6 adds persistent Wi-Fi and settings](DEVICE.md). Validate network and display performance together before integrating live data. Preserve the P4 project.

Host checks use simulated ports and esptool responses. Run `python -m unittest discover -s tools`.
