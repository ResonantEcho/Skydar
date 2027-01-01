"""Hosyond V6 or RC1 through RC21 to experimental RC22 factory-app upgrade. Check only unless explicitly confirmed. esptool 5.7.0."""
import argparse
import hashlib
import os
from pathlib import Path
from tempfile import NamedTemporaryFile
import zipfile

import esptool
from esptool.bin_image import LoadFirmwareImage

# Verified against V6 artifact 18119249515 from GitHub Actions run 52462664014.
BOOT_SHA = "23a29c2b7709af3f5d2b0c81b8868f2c66ff6a58fa363f857331fea363065d30"
V6_SHA = "47b1bce7cad89bb1007dc3fa9bab520fbb15bcc60b5eccb4c40e8c4238bd035c"
V6_SIZE = 0xc3700
RC1_SIZE = 1004992
RC1_SHA = "600ecc46fcc938bbc49a3117d3b2e33bb858853cbc7ef56e7a131465cc13e5ac"
RC2_SIZE = 1005456
RC2_SHA = "25643044b66cb89ac5565b3da91c412606b35ea1952e51f40fb5b81ca20c33ac"
RC3_SIZE = 1006320
RC3_SHA = "2f7396e1adfe682d713ccec4b9ba91e589601d02297c6d61502c331e76a024fd"
RC4_SIZE = 1011568
RC4_SHA = "03bf9ba1d500d3193fcf84c7e161bedb000d004a7a17ef0049a3ac842dd89205"
RC5_SIZE = 1011584
RC5_SHA = "7bb7525cb8f1d73c95ba38349bfc18dbce6b5ad4b891257ea1d9673b0fa0afd1"
RC6_SIZE = 1013552
RC6_SHA = "98ea74b69430cc1d70223b46085b10f36bdc39c9a3bcceed73c51fabde6d3a72"
RC7_SIZE = 1930784
RC7_SHA = "8027d308a6f94d831e844a2df973cedb05ce4dbef7a6acd243c328e067af0843"
RC8_SIZE = 1931648
RC8_SHA = "b953312d28d575e22143c10a3144f2485c374e3c860547c1fea556aa1500e0b6"
RC9_SIZE = 1949472
RC9_SHA = "1d450954e2f7913940ca8b85c98c423990d2f7778c3b81c1453a2f8d57e18e4b"
RC_SHA = '7a839eebb05c30454dcd84ca5f37f1d775007e10e1ab81591c51cfa81f3e821f'
RC21_SIZE = 2427664
RC21_SHA = '241d64d729ebb42fd219ac32facd8ac8ca5bc3bb88e2fe3ffa4889e92feb0687'
RC20_SIZE = 2426752
RC20_SHA = 'd4d635b5da1424d1bc106af65cac18dcfdef613195491e73d6869186568db1c2'
RC19_SIZE = 2426432
RC19_SHA = 'ba7c21e06c8d5622d9b1bfad71aeede322202d754bd2568f1d1a18a2a8ff9aab'
RC18_SIZE = 2421280
RC18_SHA = '305694e69327b7abda769cd19e8adf05d71b8b3579e4ed4a8d0b151fe20ed296'
RC17_SIZE = 2407728
RC17_SHA = '5ae15e9c32f8a800b6dcad3be538fb5cef63d91725d3a33d9e73460fe51422e7'
RC16_SIZE = 2221088
RC16_SHA = '9e11057e1c2cea8d6af65641af8b775e9857fc78ef81b4ddaeae0f92d817bb43'
RC15_SIZE = 2207552
RC15_SHA = '42b6095010467ed6bef9ed871d638f93ac891bbafac6d65be9551961164794c8'
RC14_SIZE = 2016432
RC14_SHA = '045d01a9aa989d8c0ab53a251e6f157b15fe4ee88b042e8c4df566e35247d8ac'
RC13_SIZE = 2014096
RC13_SHA = '54e794f9ac9fe3260155ca8ed771eb7d5fe6524a9a975ab2238769e391f4d1b6'
RC12_SIZE = 2014096
RC12_SHA = '20adac4ae93a2c03b9e73c8b07777655ce6f8736488d02ad7d6c90a09601c87d'
RC11_SIZE = 2009920
RC11_SHA = "cb08098b25aadb62e78e2feb04dd675fd280b14c9ebdb7f35bdac1d0810eb713"
RC10_SIZE = 1956656
RC10_SHA = "ff137997e7c3b31d8d448e00e5878908bcb76396c735be3380a3a395d808242a"
FLASH_SIZE = 16 * 1024 * 1024
APP, LIMIT = 0x10000, 0x400000
NAME = "skydar_device.bin"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def require(ok, reason):
    if not ok:
        raise SystemExit(reason)


def validate(data, expected):
    require(256 <= len(data) <= LIMIT and digest(data) == expected,
            "Unexpected application size or SHA-256.")
    image = LoadFirmwareImage("esp32s3", data)
    require(image.chip_id == 9 and image.stored_digest and image.stored_digest == image.calc_digest
            and image.checksum == image.calculate_checksum()
            and data[-32:] == image.stored_digest and data[0x20:0x24] == bytes.fromhex("3254cdab")
            and data[0x50:0x70].split(b"\0")[0] == b"skydar_device",
            "Expected a verified ESP32-S3 Skydar application only.")
    return data


def firmware(downloads):
    for path in downloads.glob("skydar-hosyond-rc22*"):
        try:
            if path.is_dir():
                app = path / NAME
                if not app.is_file() or app.stat().st_size > LIMIT:
                    continue
                data = app.read_bytes()
            elif path.suffix.lower() == ".zip":
                with zipfile.ZipFile(path) as archive:
                    if archive.getinfo(NAME).file_size > LIMIT:
                        continue
                    data = archive.read(NAME)
            else:
                continue
            if digest(data) == RC_SHA:
                require(data[0x30:0x50].split(b"\0")[0] == b"1.0.0-rc.22",
                        "Expected the RC22 application version.")
                return validate(data, RC_SHA)
        except (OSError, KeyError, RuntimeError, zipfile.BadZipFile):
            continue
    raise SystemExit("No verified RC22 in Downloads. Keep skydar-hosyond-rc22.zip or its extracted folder.")


def backup_folder(chip, root):
    require(chip.CHIP_NAME == "ESP32-S3" and not chip.secure_download_mode
            and not chip.get_secure_boot_enabled() and not chip.get_flash_encryption_enabled(),
            "Expected an unprotected Hosyond ESP32-S3. Stopping.")
    key = digest(bytes(chip.read_mac()))[:16]
    folder = root / "Skydar" / "FactoryBackup" / key
    factory = folder / "factory.bin"
    checksum = folder / "factory.bin.sha256"
    require(factory.is_file() and checksum.is_file() and factory.stat().st_size == FLASH_SIZE,
            "Missing complete factory backup for this board.")
    data = factory.read_bytes()
    require(data[:1] == b"\xe9" and checksum.read_text(encoding="ascii").split() ==
            [digest(data), factory.name], "Factory backup checksum mismatch.")
    return folder


def check_layout(esp):
    require(esptool.detect_flash_size(esp) == "16MB", "Expected 16 MiB flash.")
    esp.flash_set_parameters(FLASH_SIZE)
    # Exact V6 bootloader and partition table, excluding mutable NVS and PHY.
    require(digest(esp.read_flash(0, 0x9000)) == BOOT_SHA, "Not the supported Skydar V6 layout.")
    # With the stock V6 bootloader, empty otadata selects the factory app.
    require(esp.read_flash(APP + LIMIT, 8192) == b"\xff" * 8192,
            "OTA selection is in use. Refusing factory-slot update.")


def previous_apps():
    return {"v6": (V6_SIZE, V6_SHA), "rc1": (RC1_SIZE, RC1_SHA), "rc2": (RC2_SIZE, RC2_SHA),
            "rc3": (RC3_SIZE, RC3_SHA), "rc4": (RC4_SIZE, RC4_SHA),
            "rc5": (RC5_SIZE, RC5_SHA), "rc6": (RC6_SIZE, RC6_SHA),
            "rc7": (RC7_SIZE, RC7_SHA), "rc8": (RC8_SIZE, RC8_SHA),
            "rc9": (RC9_SIZE, RC9_SHA), "rc10": (RC10_SIZE, RC10_SHA),
            "rc11": (RC11_SIZE, RC11_SHA),
            "rc12": (RC12_SIZE, RC12_SHA),
            "rc13": (RC13_SIZE, RC13_SHA),
            "rc14": (RC14_SIZE, RC14_SHA),
            "rc15": (RC15_SIZE, RC15_SHA),
            "rc16": (RC16_SIZE, RC16_SHA),
            "rc17": (RC17_SIZE, RC17_SHA),
            "rc18": (RC18_SIZE, RC18_SHA),
            "rc19": (RC19_SIZE, RC19_SHA),
            "rc20": (RC20_SIZE, RC20_SHA),
            "rc21": (RC21_SIZE, RC21_SHA)}


def save_previous(esp, folder):
    print("Checking installed V6 or RC1 through RC21 app. Allow about 2 minutes.", flush=True)
    size = 256 * 1024
    length = max(size for size, _ in previous_apps().values())
    data = b"".join(esp.read_flash(APP + i, min(size, length - i))
                    for i in range(0, length, size))
    for version, (length, expected) in previous_apps().items():
        if digest(data[:length]) == expected:
            data = validate(data[:length], expected)
            break
    else:
        raise SystemExit("Installed app does not match V6 or RC1 through RC21.")
    path = folder / f"skydar-{version}-app.bin"
    if not path.exists():
        with path.open("xb") as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
    require(path.read_bytes() == data, f"Different or incomplete rollback file at {path}.")
    return version


def record_previous(marker, version):
    # Commit the rollback choice before erasing any sectors, even after an earlier update.
    with NamedTemporaryFile(dir=marker.parent, delete=False) as f:
        f.write(version.encode("ascii"))
        f.flush()
        os.fsync(f.fileno())
    os.replace(f.name, marker)
    directory = os.open(marker.parent, os.O_RDONLY)
    try:
        os.fsync(directory)
    finally:
        os.close(directory)


def upgrade(port, root, mode="check"):
    require(mode in ("check", "install", "rollback") and "://" not in port, "Invalid mode or port.")
    data = None if mode == "rollback" else firmware(root / "Downloads")
    with esptool.detect_chip(port) as chip:
        writing = False
        try:
            folder = backup_folder(chip, root)
            marker = folder / "skydar-rc22-previous.txt"
            esp = esptool.run_stub(chip)
            esptool.attach_flash(esp)
            check_layout(esp)
            if mode == "rollback":
                # Permit recovery even when a previous app write was interrupted.
                require(marker.is_file(), "Missing RC22 rollback record.")
                version = marker.read_text(encoding="ascii")
                require(version in previous_apps(), "Invalid RC22 rollback record.")
                length, expected = previous_apps()[version]
                old = folder / f"skydar-{version}-app.bin"
                require(old.is_file() and old.stat().st_size == length, "Missing or incomplete rollback app.")
                data = validate(old.read_bytes(), expected)
            else:
                version = save_previous(esp, folder)
                print(f"Verified RC22, factory backup, V6 layout and {version.upper()} rollback file.")
            if mode == "check":
                print("Check complete. No flash writes.")
                return
            print("This overwrites the factory app only. Settings partitions stay in place.")
            print(f"Keep USB powered until verified. Rollback restores {version.upper()} code only.")
            if mode == "install":
                print("RC22 is an experimental LVGL build. Keep your verified rollback backup.")
                print("adsb.fi is for noncommercial use only. Each startup sends the rounded radar center to https://adsb.fi/ when online and configured.")
            word = mode.upper()
            if input(f"Type {word} to continue: ") != word:
                print("Cancelled.")
                return
            if mode == "install":
                record_previous(marker, version)
            writing = True
            esptool.write_flash(esp, [(APP, data)], compress=True)
            esptool.verify_flash(esp, [(APP, data)])
            writing = False
            print("App verified. Restarting.")
        finally:
            if writing:
                print("Write not verified. Keep the backups. Use the rollback option for recovery.")
            else:
                chip.hard_reset()


if __name__ == "__main__":
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-p", "--port", required=True)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--install", dest="mode", action="store_const", const="install")
    group.add_argument("--rollback", dest="mode", action="store_const", const="rollback")
    upgrade_args = parser.parse_args()
    upgrade(upgrade_args.port, Path.home(), upgrade_args.mode or "check")
