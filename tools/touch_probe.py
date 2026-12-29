"""Run the Skydar touch probe in volatile RAM via esptool 5.7.0."""
import argparse
import hashlib
from pathlib import Path
import sys
import time
import zipfile

import esptool


def read_image(archive):
    if isinstance(archive, Path) and archive.is_dir():
        return (archive / "skydar_probe.bin").read_bytes()
    with zipfile.ZipFile(archive) as bundle:
        name = "skydar_probe.bin"
        if not 0 < bundle.getinfo(name).file_size <= 512 * 1024:
            raise ValueError("Unexpected probe size")
        data = bundle.read(name)
        if bundle.getinfo(name + ".sha256").file_size > 256:
            raise ValueError("Unexpected checksum size")
        if bundle.read(name + ".sha256").decode().split() != [hashlib.sha256(data).hexdigest(), name]:
            raise ValueError("Probe checksum mismatch")
        return data


def run(port, image):
    with esptool.detect_chip(port) as chip:
        if chip.CHIP_NAME != "ESP32-S3" or chip.secure_download_mode or chip.IS_STUB:
            raise SystemExit("Expected an ESP32-S3 ROM session. Power cycle the display.")
        if chip.get_secure_boot_enabled() or chip.get_flash_encryption_enabled():
            raise SystemExit("Device protection enabled. Stopping.")
        # Keep the CH340 open through the RAM handoff so DTR does not reset the chip.
        serial = chip._port
        try:
            esptool.load_ram(chip, image)
            serial.timeout = 0.5
            until = time.monotonic() + 16
            while time.monotonic() < until:
                line = serial.readline(512).decode(errors="replace").strip()
                if line.startswith("SKYDAR "):
                    print(line)
                    if "detected" in line or "unconfirmed" in line or "failed" in line:
                        return
            raise SystemExit("No complete probe result. Check USB and power cycle.")
        finally:
            chip.hard_reset()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("-p", "--port", required=True)
    args = parser.parse_args()
    if "://" in args.port:
        parser.error("Use a local serial port")
    image = read_image(args.archive)
    # Pin the tested artifact, including when Safari unpacks it automatically.
    if hashlib.sha256(image).hexdigest() != "aa68e4f8b9ae4a58e990721cc513392d03821733c3ce1a0b8d928008409dcc5a":
        sys.exit("Unexpected binary. Use the artifact from Skydar run 52450265116.")
    run(args.port, image)

