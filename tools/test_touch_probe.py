import hashlib
import io
import tempfile
from pathlib import Path
import unittest
from unittest.mock import patch
import zipfile

import touch_probe as probe


class ProbeTests(unittest.TestCase):
    def test_archive(self):
        for data in [b"good", b"bad"]:
            fp = io.BytesIO()
            with zipfile.ZipFile(fp, "w") as bundle:
                bundle.writestr("skydar_probe.bin", data)
                bundle.writestr("skydar_probe.bin.sha256",
                                hashlib.sha256(b"good").hexdigest() + "  skydar_probe.bin\n")
            if data == b"good":
                self.assertEqual(probe.read_image(fp), data)
            else:
                with self.assertRaises(ValueError):
                    probe.read_image(fp)

    def test_session(self):
        with patch.object(probe.esptool, "detect_chip") as detect, \
             patch.object(probe.esptool, "load_ram") as load:
            chip = detect.return_value.__enter__.return_value
            chip.CHIP_NAME = "ESP32-S3"
            chip.secure_download_mode = chip.IS_STUB = False
            chip.get_secure_boot_enabled.return_value = True
            with self.assertRaises(SystemExit):
                probe.run("COM12", b"a")
            load.assert_not_called()
            chip.get_secure_boot_enabled.return_value = False
            chip.get_flash_encryption_enabled.return_value = False
            chip._port.readline.side_effect = [b"boot", b"SKYDAR RGB running", b"SKYDAR tap 1 x=1 y=2", b"SKYDAR complete"]
            probe.run("COM12", b"a")
            load.assert_called_once_with(chip, b"a")
            chip.hard_reset.assert_called_once()
            self.assertEqual(chip._port.readline.call_count, 4)
            chip._port.readline.side_effect = [b"SKYDAR failed touch identity check, RGB skipped"]
            with self.assertRaises(SystemExit):
                probe.run("COM12", b"a")
            self.assertEqual(chip.hard_reset.call_count, 2)


    def test_duplicate_downloads(self):
        with tempfile.TemporaryDirectory() as root, patch.object(Path, "home", return_value=Path(root)), \
             patch.object(probe, "PIN", hashlib.sha256(b"second").hexdigest()):
            folder = Path(root) / "Downloads"
            folder.mkdir()
            (folder / "skydar-s3-ram-probe.zip").write_bytes(b"truncated")
            stale = folder / "skydar-s3-ram-probe"
            stale.mkdir()
            (stale / "skydar_probe.bin").write_bytes(b"first")
            with self.assertRaises(SystemExit):
                probe.verified_image()
            current = folder / "skydar-s3-ram-probe 2"
            current.mkdir()
            (current / "skydar_probe.bin").write_bytes(b"second")
            self.assertEqual(probe.verified_image(), b"second")
            with self.assertRaises(SystemExit):
                probe.verified_image(stale)

    def test_station_separate_from_probe(self):
        with tempfile.TemporaryDirectory() as root, patch.object(Path, "home", return_value=Path(root)), \
             patch.object(probe, "STATION_PIN", hashlib.sha256(b"station").hexdigest()):
            folder = Path(root) / "Downloads"
            folder.mkdir()
            path = folder / "skydar-s3-ram-station (1).zip"
            with zipfile.ZipFile(path, "w") as z:
                z.writestr("skydar_station.bin", b"station")
                z.writestr("skydar_station.bin.sha256",
                           hashlib.sha256(b"station").hexdigest()+"  skydar_station.bin")
            self.assertEqual(probe.verified_image(station=True), b"station")
            with self.assertRaises(SystemExit):
                probe.verified_image(path)
