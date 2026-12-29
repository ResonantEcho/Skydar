"""First installation only. Default is check-only. Requires esptool 5.7.0."""
import argparse
import hashlib
from pathlib import Path
import zipfile

import esptool

PIN = "5831df35320186ebb13ef0580436216443d428cfe220bf11d98c61442084d4ee"
SIZE = 16 * 1024 * 1024


def factory(chip, root):
    if chip.CHIP_NAME != "ESP32-S3" or chip.secure_download_mode:
        raise SystemExit("Expected the Hosyond ESP32-S3.")
    if chip.get_secure_boot_enabled() or chip.get_flash_encryption_enabled():
        raise SystemExit("Protected device. Stopping.")
    key = hashlib.sha256(bytes(chip.read_mac())).hexdigest()[:16]
    folder = root / key
    file = folder / "factory.bin"
    digest = folder / "factory.bin.sha256"
    if not file.is_file() or file.stat().st_size != SIZE or not digest.is_file():
        raise SystemExit("No complete backup for this chip. Stopping.")
    data = file.read_bytes()
    if digest.read_text(encoding="ascii").split() != [hashlib.sha256(data).hexdigest(), file.name]:
        raise SystemExit("Factory backup checksum mismatch. Stopping.")
    if data[0] != 0xe9 or data.count(data[:1]) == SIZE:
        raise SystemExit("Unexpected factory image. Stopping.")
    return data


def firmware(folder):
    name = "skydar-v6.bin"
    for path in folder.glob("skydar-hosyond-device*"):
        try:
            if path.is_dir():
                file = path / name
                if not file.is_file() or file.stat().st_size > SIZE:
                    continue
                data = file.read_bytes()
            elif path.suffix.lower() == ".zip":
                with zipfile.ZipFile(path) as z:
                    if z.getinfo(name).file_size > SIZE:
                        continue
                    data = z.read(name)
            else:
                continue
            if hashlib.sha256(data).hexdigest() == PIN:
                return data
        except (OSError, KeyError, zipfile.BadZipFile, RuntimeError):
            continue
    raise SystemExit("Missing or different V6 image. Download GitHub run 52462664014.")


def install(port, write, root):
    image = firmware(root / "Downloads")
    with esptool.detect_chip(port) as chip:
        started = False
        try:
            backup = factory(chip, root / "Skydar" / "FactoryBackup")
            esp = esptool.run_stub(chip)
            esptool.attach_flash(esp)
            if esptool.detect_flash_size(esp) != "16MB":
                raise SystemExit("Flash size mismatch.")
            esp.flash_set_parameters(SIZE)
            # Factory NVS may change on boot. Only compare bootloader + partition table.
            if esp.read_flash(0, 0x9000) != backup[:0x9000]:
                raise SystemExit("Boot or partition data changed. This tool is for a first install only.")
            print("Verified V6, matching 16 MiB backup checksum and original boot region.")
            if not write:
                print("Check only. Nothing written.")
                return
            print("Installing replaces the factory bootloader, partitions, application and settings.")
            print("This build stores saved passwords unencrypted. Use once avoids saving.")
            if input("Type INSTALL on this Hosyond 5-inch S3 to continue: ") != "INSTALL":
                print("Cancelled.")
                return
            started = True
            esptool.write_flash(esp, [(0, image)], compress=True)
            esptool.verify_flash(esp, [(0, image)])
            started = False
            print("V6 verified. Restarting.")
        finally:
            if started:
                print("Interrupted or unverified. Keep the backup and stop before retrying.")
            else:
                chip.hard_reset()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-p", "--port", required=True)
    parser.add_argument("--install", action="store_true")
    args = parser.parse_args()
    if "://" in args.port:
        parser.error("Use a local serial port")
    install(args.port, args.install, Path.home())
