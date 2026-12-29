"""Run the Skydar touch probe in volatile RAM via esptool 5.7.0."""
import argparse
import hashlib
from pathlib import Path
import sys
import time
import zipfile

import esptool


def read_image(archive, name="skydar_probe.bin"):
    if isinstance(archive, Path) and archive.is_dir():
        binary = archive / name
        if not binary.is_file() or binary.stat().st_size > 512 * 1024:
            raise ValueError("Missing or oversized probe")
        return binary.read_bytes()
    with zipfile.ZipFile(archive) as bundle:
        if not 0 < bundle.getinfo(name).file_size <= 512 * 1024:
            raise ValueError("Unexpected probe size")
        data = bundle.read(name)
        if bundle.getinfo(name + ".sha256").file_size > 256:
            raise ValueError("Unexpected checksum size")
        if bundle.read(name + ".sha256").decode().split() != [hashlib.sha256(data).hexdigest(), name]:
            raise ValueError("Probe checksum mismatch")
        return data


PIN = "fa5c31cd350291484da033c8d14f91b500a7e0f48ac32816f8b42f8e5c0eb8ab"


STATION_PIN = "b627da9bb787bc1a9485402e109f5edac44d58b1954f9397675f02f6c31d74ba"


def verified_image(path=None, station=False):
    kind = "station" if station else "probe"
    expected = STATION_PIN if station else PIN
    run_id = "52459287154" if station else "52457944326"
    # Browsers can append a numeric suffix or extract the ZIP automatically.
    candidates = [path] if path else (Path.home() / "Downloads").glob(f"skydar-s3-ram-{kind}*")
    for candidate in candidates:
        if not (candidate.is_dir() or candidate.suffix.lower() == ".zip"):
            continue
        try:
            data = read_image(candidate, f"skydar_{kind}.bin")
        except (OSError, ValueError, RuntimeError, KeyError, zipfile.BadZipFile):
            continue
        if hashlib.sha256(data).hexdigest() == expected:
            print("Verified", kind, candidate.name)
            return data
    sys.exit(f"No matching {kind} image. Download the artifact from Skydar run {run_id}.")


def run(port, image, timeout=60):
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
            until = time.monotonic() + timeout
            while time.monotonic() < until:
                line = serial.readline(512).decode(errors="replace").strip()
                if "Guru Meditation" in line or "abort() was called" in line:
                    sys.exit(line)
                if line.startswith("SKYDAR "):
                    print(line, flush=True)
                    if "failed" in line:
                        sys.exit("Probe stopped early. Keep the SKYDAR lines for diagnosis.")
                    if line == "SKYDAR complete":
                        return
            raise SystemExit("No complete probe result. Check USB and power cycle.")
        finally:
            chip.hard_reset()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, nargs="?")
    parser.add_argument("-p", "--port", required=True)
    parser.add_argument("--station", action="store_true", help="Launch the simulated four-page station")
    args = parser.parse_args()
    if "://" in args.port:
        parser.error("Use a local serial port")
    run(args.port, verified_image(args.archive, args.station), 205 if args.station else 60)
