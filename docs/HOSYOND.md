# Hosyond 5-inch ESP32-S3 first unit

December 28, 2026. The factory demo boots over USB and responds to touch. USB communication and memory were confirmed on Windows and macOS. The exact PCB revision remains unconfirmed. The [ES3C50P](https://www.lcdwiki.com/5inch_ESP32-S3_CTP_ES3C50P) is a candidate only. The owner's rear photo shows P3 (19/11/12/13), P4 (17/18/19/20) and a separate touch flex, consistent with this family. No revision is visible. The schematic uses GPIO45 on LCD pin 8 and GPIO42 for pixel clock, whereas the online table duplicates GPIO42. Verify RGB before installation.

## Temporary touch identification

December 28. On the first unit, v1 loaded four segments and returned "GT911 unconfirmed" before resetting over RTS. This establishes serial communication and execution from RAM. It does not identify the controller or prove a hardware fault.

December 28. V2 on the owner's board found SDA and SCL high but no ACK at 0x5D or 0x14 until reset. After the reset and address selection sequence, 0x5D returned ID 39 31 31 00 (GT911) and 800 × 480. Use GPIO19/20 for SDA/SCL and open drain GPIO38 reset with GPIO18 INT held low during release. Preserve the tested timing in probe/main/probe.c. This confirms the touch configuration, not the LCD timings or touch orientation.

## V3 temporary RGB and touch test

Download [the v3 artifact](https://github.com/ResonantEcho/Skydar/actions/runs/52457944326/artifacts/18118321566) to Downloads. With esptool 5.7.0, run `python tools/touch_probe.py -p /dev/cu.usbserial-110` from the matching checkout. The helper selects the pinned SHA-256 from matching ZIPs or extracted folders. Keep expansion ports empty and use the CH340 connector alone. Do not flash the RAM image.

The probe checks the GT911 ID and resolution before enabling RGB. It tries GPIO2 backlight, 16 MHz negative-edge pixel clock, pulse width 4 and front/back porches 8 on both axes. Reference [ES3C50P timings](https://github.com/OpenAMSOrg/openams-ui/blob/main/platform/esp32/main/display_rgb.c). Keep CONFIG_APP_BUILD_TYPE_RAM enabled. V2's extra PURE_RAM_APP optimization stripped the cache helpers required by RGB DMA, so V3 disables that optimization. Two ten-line buffers in internal memory supply scanout. Their performance does not predict full framebuffer performance.

During the 45-second test look for five equal vertical bars, red, green, blue, white and black from left to right, with a white outer border. Check for shifted edges, blank sections and color swaps. Tap near top left, top right, bottom right, bottom left and center in order. Lift between touches. Check whether the square follows your finger. Record the SKYDAR lines and visible result. Expected center is near (400,240). The helper resets the board afterward. Reconnect USB if necessary. The first physical V3 result is pending.

Host pattern test from repository root: `cc -std=c11 -Iprobe/main tools/test_bars.c -o /tmp/test-bars && /tmp/test-bars`.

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

Before flashing, match the PCB against the schematic and confirm memory, RGB timing, touch and backlight pins. Prepare a separate ESP-IDF S3 target, test color bars and touch coordinates, then reuse the landscape UI and test native Wi-Fi while refreshing. Preserve the P4 project. No 5-inch S3 image is approved yet.

Host checks use simulated ports and esptool responses. Run `python -m unittest discover -s tools`.
