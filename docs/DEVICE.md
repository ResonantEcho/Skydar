# V6 Hosyond settings build

Already on V6? Use the [app-only upgrade](RC.md). These archived instructions apply only to the original V6 artifact from [run 52462664014](https://github.com/ResonantEcho/Skydar/actions/runs/52462664014). Current CI produces an application image only.

This is the first persistent ESP32-S3 image for the 5-inch board tested in [the hardware log](HOSYOND.md). It has real 2.4 GHz Wi-Fi. The radar, location-independent weather, forecast and air readings remain simulated. The owner confirmed V6 ran and connected to Wi-Fi. No purchases, server or account credentials are required for setup.

## Installation decision

Unlike the three-minute RAM station, this image boots from flash. Installation replaces the factory bootloader, partition table, app and settings in the first 0x412000 bytes. Power loss during a write can leave the board unable to boot until serial recovery. A complete, matching factory backup is mandatory for this installer. Restoring that backup has not been hardware-tested. Keep it private and retain the original USB cable and the esptool environment. Never use a P4 or round S3 binary.

The script does not alter eFuses or enable secure boot or flash encryption. The initial installation clears the new settings area. Never use it as an updater. It writes a merged image, including blank sectors. Future updates should preserve settings. OTA partition space is reserved, but there is no OTA UI or update service.

## Mac, first installation only

1. Leave only the USB serial cable attached. Close other serial monitors. Download [the device ZIP](https://github.com/ResonantEcho/Skydar/actions/runs/52462664014/artifacts/18119249515) to Downloads. The supplied helper handles an automatically extracted folder too.
2. From this checkout, use the existing esptool 5.7.0 environment. Substitute the verified serial path if macOS assigned a different one.

~~~sh
"$HOME/SkydarEnv/bin/python" tools/install_device.py -p /dev/cu.usbserial-110
~~~

3. Check-only mode verifies the pinned firmware digest, matches the chip to its private backup directory and compares the 16 MiB backup checksum and the first 36 KiB of flash. It skips mutable factory data beyond the partition table. It resets the board without installing. Stop if any check fails.
4. Only when ready to replace the factory firmware, repeat with the installation flag. This repeats every check and requires the exact word INSTALL. Other input cancels the operation. Wait for verification and reset.

~~~sh
caffeinate -i "$HOME/SkydarEnv/bin/python" tools/install_device.py -p /dev/cu.usbserial-110 --install
~~~

If interrupted, keep the original backup. Do not erase flash, override chip protections or replace the original backup with a new dump. Review the serial log before recovery.

## On-device setup

- The first scan lists up to 24 named access points with RSSI. Select a 2.4 GHz WPA2 or WPA3 Personal network or manually enter a hidden SSID. Open, enterprise and captive portal sign-in are unsupported. Network names are 1 to 32 printable ASCII characters. Passphrases are 8 to 63 printable ASCII characters.
- The keyboard masks credentials. Use Shift for uppercase, #+= for symbols and the arrows to edit. Done attempts connection. The test requires association and an IP address, not internet connectivity. It does not query any external service.
- Use once keeps the attempted connection in memory. If an older network is saved, it remains the default on restart. Save network requires a second confirmation and replaces the sole saved network. This prototype stores saved credentials in unencrypted NVS. Use once on a guest network is recommended for testing. Forget and Reset remove active settings but are not secure erasure. Production storage protection remains open.
- On first setup, enter a city, US ZIP or latitude,longitude, or cancel to skip. This field is only stored. Choose brightness, night dimming, timeout, default radar range and weather units. Radar skips setup. A tap wakes a sleeping panel.
- The top-right gear opens Settings on all four pages. Wi-Fi shows the IP and supports rescan, reconnect and forgetting the saved network. System reset clears Skydar preferences and the network. It does not restore the vendor demo.

## Engineering and acceptance

Build device/ with ESP-IDF v5.5.5 using `idf.py set-target esp32s3` and `idf.py build`. Do not reuse hosyond/ RAM build output. The device uses the same touch and scanout code, a dedicated network worker and PSRAM XIP for cache availability during flash operations. The CI job merges bootloader, partition table, firmware and initial OTA data using flash_args. Run `python tools/check_device_image.py path/to/archive.zip` with esptool 5.7.0. Update the SHA-256 pin only after validating the merged artifact. Distribute the [DM Sans license](../hosyond/OFL.txt) with the firmware.

Run `python -m unittest discover -s tools` with esptool installed. The device workflow builds host tests with sanitizers. Compile tools/test_settings.cpp with -DPREVIEW to output four PPM images using dummy networks.

Physical checks still required: display stability while scanning and saving, keyboard response, rejected password, DHCP timeout, session-only reboot, saved reconnect, changing and forgetting networks, brightness and sleep, and NVS persistence. Avoid sharing credentials, network names or device identifiers in logs. Keep the V5 RAM demo available for isolation.
