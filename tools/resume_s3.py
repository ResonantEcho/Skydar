"""Resumable read-only backup for the 16 MiB S3. Use esptool 5.7.0."""
import argparse
import hashlib
import os
from pathlib import Path
import sys
import time

import esptool
from serial import SerialException
from serial.tools import list_ports

SIZE = 16 * 1024 * 1024
BLOCK = 256 * 1024


def ports():
    return {p.device for p in list_ports.comports()}


def matches(data, length, digest):
    return len(data) == length and hashlib.md5(data, usedforsecurity=False).hexdigest() == digest


def snapshot(esp, folder):
    folder.mkdir(mode=0o700, parents=True, exist_ok=True)
    image = folder / "factory.bin"
    if image.exists():
        raise SystemExit(f"Existing backup preserved at {image}.")
    parts = []
    for offset in range(0, SIZE, BLOCK):
        path = folder / f"{offset:08x}.part"
        digest = esp.flash_md5sum(offset, BLOCK)
        data = path.read_bytes() if path.exists() else b""
        status = "reused"
        if not matches(data, BLOCK, digest):
            data = esp.read_flash(offset, BLOCK)
            if not matches(data, BLOCK, digest):
                raise OSError(f"Mismatch at {offset:#x}")
            path.write_bytes(data)
            status = "saved"
        parts.append(data)
        print(f"{len(parts)}/{SIZE // BLOCK} {status}", flush=True)

    pending = folder / "incomplete.bin"
    pending.write_bytes(b"".join(parts))
    data = pending.read_bytes()
    if not matches(data, SIZE, esp.flash_md5sum(0, SIZE)) or data.count(data[:1]) == SIZE:
        raise OSError("Full image verification failed")
    digest = hashlib.sha256(data).hexdigest()
    (folder / "factory.bin.sha256").write_text(f"{digest}  factory.bin\n", encoding="ascii")
    pending.rename(image)
    print(f"Verified {len(data)} bytes. Private backup: {image}", flush=True)


def detect_port():
    input("Unplug the display and press Enter. ")
    before = ports()
    input("Connect only the display, wait 5 seconds and press Enter. ")
    added = ports() - before
    if len(added) != 1:
        raise SystemExit(f"Expected one new serial port. Found {len(added)}. Check your data cable.")
    return added.pop()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-p", "--port", help="Use a local serial port directly, skipping USB detection")
    port = parser.parse_args(argv).port or detect_port()
    if "://" in port:
        parser.error("Use a local serial port")
    print("Using", port)
    for speed in (460800, 230400, 115200):
        try:
            with esptool.detect_chip(port) as chip:
                if chip.CHIP_NAME != "ESP32-S3" or chip.secure_download_mode:
                    raise SystemExit("Expected an unrestricted ESP32-S3.")
                if chip.get_secure_boot_enabled() or chip.get_flash_encryption_enabled():
                    raise SystemExit("Device protections enabled. Stopping.")
                key = hashlib.sha256(bytes(chip.read_mac())).hexdigest()[:16]
                esp = esptool.run_stub(chip)
                if speed != 115200:
                    esp.change_baud(speed)
                esptool.attach_flash(esp)
                if esptool.detect_flash_size(esp) != "16MB":
                    raise SystemExit("Expected 16 MB flash. Stopping.")
                esp.flash_set_parameters(SIZE)
                snapshot(esp, Path.home() / "Skydar" / "FactoryBackup" / key)
                try:
                    esp.hard_reset()
                except (SerialException, OSError, esptool.FatalError):
                    print("Reconnect the board to restart the demo.")
                return
        except (SerialException, OSError, esptool.FatalError) as error:
            print(f"Attempt at {speed} stopped: {error}", flush=True)
            time.sleep(1)
    sys.exit("Incomplete. Check USB and rerun. Verified chunks will be checked again.")


if __name__ == "__main__":
    os.umask(0o077)
    main()
