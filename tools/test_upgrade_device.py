"""Host-only installer checks using synthetic ESP32-S3 applications and fake serial I/O."""
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import zipfile

from esptool.bin_image import ESP32S3FirmwareImage, ImageSegment
import upgrade_device as app


def example(version):
    desc = bytearray(256)
    desc[:4] = bytes.fromhex("3254cdab")
    if isinstance(version, bytes):
        desc[16:16 + len(version)] = version
    else:
        desc[16] = version
    desc[48:61] = b"skydar_device"
    image = ESP32S3FirmwareImage()
    image.segments = [ImageSegment(0x3c000020, bytes(desc))]
    return image.save(None)


class UpgradeTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.boot = bytes(0x9000)
        self.ota = b"\xff" * 8192
        self.v6, self.rc1, self.rc = example(6), example(7), example(b"1.0.0-rc.22")
        self.rc2 = example(9)
        self.rc3 = example(10)
        self.rc4 = example(11)
        self.rc5 = example(12)
        self.rc6 = example(13)
        self.rc7 = example(14)
        self.rc8 = example(b"1.0.0-rc.8")
        self.rc9 = example(b"1.0.0-rc.9")
        self.rc20 = example(b"1.0.0-rc.20")
        self.rc21 = example(b"1.0.0-rc.21")
        self.rc19 = example(b"1.0.0-rc.19")
        self.rc18 = example(b"1.0.0-rc.18")
        self.rc17 = example(b"1.0.0-rc.17")
        self.rc16 = example(b"1.0.0-rc.16")
        self.rc15 = example(b"1.0.0-rc.15")
        self.rc14 = example(b"1.0.0-rc.14")
        self.rc13 = example(b"1.0.0-rc.13")
        self.rc12 = example(b"1.0.0-rc.12")
        self.rc11 = example(b"1.0.0-rc.11")
        self.rc10 = example(b"1.0.0-rc.10")
        self.installed = self.v6
        patches = [
            patch.multiple(app, V6_SIZE=len(self.v6), V6_SHA=app.digest(self.v6),
                           RC20_SIZE=len(self.rc20), RC20_SHA=app.digest(self.rc20),
                           RC21_SIZE=len(self.rc21), RC21_SHA=app.digest(self.rc21),
                           RC19_SIZE=len(self.rc19), RC19_SHA=app.digest(self.rc19),
                           RC18_SIZE=len(self.rc18), RC18_SHA=app.digest(self.rc18),
                           RC17_SIZE=len(self.rc17), RC17_SHA=app.digest(self.rc17),
                           RC16_SIZE=len(self.rc16), RC16_SHA=app.digest(self.rc16),
                           RC15_SIZE=len(self.rc15), RC15_SHA=app.digest(self.rc15),
                           RC14_SIZE=len(self.rc14), RC14_SHA=app.digest(self.rc14),
                           RC13_SIZE=len(self.rc13), RC13_SHA=app.digest(self.rc13),
                           RC12_SIZE=len(self.rc12), RC12_SHA=app.digest(self.rc12),
                           RC11_SIZE=len(self.rc11), RC11_SHA=app.digest(self.rc11),
                           RC10_SIZE=len(self.rc10), RC10_SHA=app.digest(self.rc10),
                           RC9_SIZE=len(self.rc9), RC9_SHA=app.digest(self.rc9),
                           RC8_SIZE=len(self.rc8), RC8_SHA=app.digest(self.rc8),
                           RC7_SIZE=len(self.rc7), RC7_SHA=app.digest(self.rc7),
                           RC6_SIZE=len(self.rc6), RC6_SHA=app.digest(self.rc6),
                           RC5_SIZE=len(self.rc5), RC5_SHA=app.digest(self.rc5),
                           RC4_SIZE=len(self.rc4), RC4_SHA=app.digest(self.rc4),
                           RC3_SIZE=len(self.rc3), RC3_SHA=app.digest(self.rc3),
                           RC2_SIZE=len(self.rc2), RC2_SHA=app.digest(self.rc2),
                           RC1_SIZE=len(self.rc1), RC1_SHA=app.digest(self.rc1),
                           BOOT_SHA=app.digest(self.boot), RC_SHA=app.digest(self.rc),
                           FLASH_SIZE=4096),
            patch.object(app, "esptool"), patch("builtins.input"),
        ]
        for p in patches:
            self.addCleanup(p.stop)
        _, self.esp, self.prompt = [p.start() for p in patches]
        self.chip = self.esp.detect_chip.return_value.__enter__.return_value
        self.chip.CHIP_NAME = "ESP32-S3"
        self.chip.secure_download_mode = False
        self.chip.get_secure_boot_enabled.return_value = False
        self.chip.get_flash_encryption_enabled.return_value = False
        self.chip.read_mac.return_value = b"unit A"
        self.esp.detect_flash_size.return_value = "16MB"
        self.esp.run_stub.return_value.read_flash.side_effect = self.read
        self.folder = self.root / "Skydar" / "FactoryBackup" / app.digest(b"unit A")[:16]
        self.folder.mkdir(parents=True)
        self.old = self.folder / "skydar-v6-app.bin"
        data = b"\xe9" + bytes(4095)
        (self.folder / "factory.bin").write_bytes(data)
        (self.folder / "factory.bin.sha256").write_text(app.digest(data) + "  factory.bin")
        self.zip = self.root / "Downloads" / "skydar-hosyond-rc22.zip"
        self.zip.parent.mkdir()
        with zipfile.ZipFile(self.zip, "w") as z:
            z.writestr(app.NAME, self.rc)

    def read(self, address, size):
        return {0: self.boot, 0x410000: self.ota, 0x10000: self.installed}[address][:size]

    def test_preflight_and_install(self):
        app.upgrade("port", self.root)
        self.assertEqual(self.old.read_bytes(), self.v6)
        self.prompt.assert_not_called()
        self.prompt.return_value = "no"
        app.upgrade("port", self.root, "install")
        self.esp.write_flash.assert_not_called()
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        stub = self.esp.run_stub.return_value
        self.esp.write_flash.assert_called_once_with(stub, [(0x10000, self.rc)], compress=True)
        self.esp.verify_flash.assert_called_once_with(stub, [(0x10000, self.rc)])

    def test_mismatch_stops_before_writing(self):
        for attr in ("ota", "boot", "installed"):
            previous = getattr(self, attr)
            setattr(self, attr, b"?")
            with self.assertRaises(SystemExit):
                app.upgrade("port", self.root, "install")
            setattr(self, attr, previous)
        self.chip.read_mac.return_value = b"unit B"
        with self.assertRaises(SystemExit):
            app.upgrade("port", self.root)
        self.chip.read_mac.return_value = b"unit A"
        self.old.write_bytes(b"do not overwrite")
        with self.assertRaises(SystemExit):
            app.upgrade("port", self.root)
        self.assertEqual(self.old.read_bytes(), b"do not overwrite")
        with self.assertRaises(SystemExit):
            app.upgrade("port", self.root, "rollback")
        self.chip.get_secure_boot_enabled.return_value = True
        with self.assertRaises(SystemExit):
            app.upgrade("port", self.root)
        self.prompt.assert_not_called()
        self.esp.write_flash.assert_not_called()

    def test_interrupted_install_and_offline_recovery(self):
        self.prompt.return_value = "INSTALL"
        self.esp.verify_flash.side_effect = IOError("disconnect")
        with self.assertRaises(IOError):
            app.upgrade("port", self.root, "install")
        self.chip.hard_reset.assert_not_called()
        self.esp.verify_flash.side_effect = None
        self.zip.unlink()
        self.installed = self.rc[:10]
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.v6)])
        self.chip.hard_reset.assert_called_once()

    def test_rc21_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc21-previous.txt"
        previous_marker.write_text("rc20")
        self.installed = self.rc21
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc21-app.bin").read_bytes(), self.rc21)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc21")
        self.assertEqual(previous_marker.read_text(), "rc20")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc21)])

    def test_rc20_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc20-previous.txt"
        previous_marker.write_text("rc19")
        self.installed = self.rc20
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc20-app.bin").read_bytes(), self.rc20)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc20")
        self.assertEqual(previous_marker.read_text(), "rc19")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc20)])

    def test_rc19_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc19-previous.txt"
        previous_marker.write_text("rc18")
        self.installed = self.rc19
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc19-app.bin").read_bytes(), self.rc19)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc19")
        self.assertEqual(previous_marker.read_text(), "rc18")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc19)])

    def test_rc18_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc18-previous.txt"
        previous_marker.write_text("rc17")
        self.installed = self.rc18
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc18-app.bin").read_bytes(), self.rc18)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc18")
        self.assertEqual(previous_marker.read_text(), "rc17")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc18)])

    def test_rc17_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc17-previous.txt"
        previous_marker.write_text("rc16")
        self.installed = self.rc17
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc17-app.bin").read_bytes(), self.rc17)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc17")
        self.assertEqual(previous_marker.read_text(), "rc16")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc17)])

    def test_rc16_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc16-previous.txt"
        previous_marker.write_text("rc15")
        self.installed = self.rc16
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc16-app.bin").read_bytes(), self.rc16)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc16")
        self.assertEqual(previous_marker.read_text(), "rc15")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc16)])

    def test_rc15_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc15-previous.txt"
        previous_marker.write_text("rc14")
        self.installed = self.rc15
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc15-app.bin").read_bytes(), self.rc15)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc15")
        self.assertEqual(previous_marker.read_text(), "rc14")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc15)])

    def test_rc14_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc14-previous.txt"
        previous_marker.write_text("rc13")
        self.installed = self.rc14
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc14-app.bin").read_bytes(), self.rc14)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc14")
        self.assertEqual(previous_marker.read_text(), "rc13")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc14)])

    def test_rc13_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc13-previous.txt"
        previous_marker.write_text("rc12")
        self.installed = self.rc13
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc13-app.bin").read_bytes(), self.rc13)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc13")
        self.assertEqual(previous_marker.read_text(), "rc12")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc13)])

    def test_rc12_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc12-previous.txt"
        previous_marker.write_text("rc11")
        self.installed = self.rc12
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc12-app.bin").read_bytes(), self.rc12)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc12")
        self.assertEqual(previous_marker.read_text(), "rc11")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc12)])

    def test_rc11_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc11-previous.txt"
        previous_marker.write_text("rc10")
        self.installed = self.rc11
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc11-app.bin").read_bytes(), self.rc11)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc11")
        self.assertEqual(previous_marker.read_text(), "rc10")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc11)])

    def test_rc10_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc10-previous.txt"
        previous_marker.write_text("rc9")
        self.installed = self.rc10
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc10-app.bin").read_bytes(), self.rc10)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc10")
        self.assertEqual(previous_marker.read_text(), "rc9")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc10)])

    def test_rc9_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc9-previous.txt"
        previous_marker.write_text("rc8")
        self.installed = self.rc9
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc9-app.bin").read_bytes(), self.rc9)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc9")
        self.assertEqual(previous_marker.read_text(), "rc8")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc9)])

    def test_rc8_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc8-previous.txt"
        previous_marker.write_text("rc7")
        self.installed = self.rc8
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc8-app.bin").read_bytes(), self.rc8)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc8")
        self.assertEqual(previous_marker.read_text(), "rc7")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc8)])

    def test_rc7_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc7-previous.txt"
        previous_marker.write_text("rc6")
        self.installed = self.rc7
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc7-app.bin").read_bytes(), self.rc7)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc7")
        self.assertEqual(previous_marker.read_text(), "rc6")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc7)])

    def test_rc6_rollback_preserves_earlier_record(self):
        previous_marker = self.folder / "skydar-rc6-previous.txt"
        previous_marker.write_text("rc5")
        self.installed = self.rc6
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc6-app.bin").read_bytes(), self.rc6)
        self.assertEqual((self.folder / "skydar-rc22-previous.txt").read_text(), "rc6")
        self.assertEqual(previous_marker.read_text(), "rc5")
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc6)])

    def test_rc5_rollback(self):
        self.installed = self.rc5
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc5-app.bin").read_bytes(), self.rc5)
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc5)])

    def test_rc4_rollback(self):
        self.installed = self.rc4
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc4-app.bin").read_bytes(), self.rc4)
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc4)])

    def test_rc3_rollback(self):
        self.installed = self.rc3
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc3-app.bin").read_bytes(), self.rc3)
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc3)])

    def test_rc2_rollback(self):
        self.installed = self.rc2
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        self.assertEqual((self.folder / "skydar-rc2-app.bin").read_bytes(), self.rc2)
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc2)])

    def test_rc1_rollback_preserves_v6(self):
        self.old.write_bytes(self.v6)
        self.installed = self.rc1
        self.prompt.return_value = "INSTALL"
        app.upgrade("port", self.root, "install")
        rc1_path = self.folder / "skydar-rc1-app.bin"
        self.assertEqual(rc1_path.read_bytes(), self.rc1)
        self.assertEqual(self.old.read_bytes(), self.v6)
        self.zip.unlink()
        self.installed = self.rc
        self.prompt.return_value = "ROLLBACK"
        app.upgrade("port", self.root, "rollback")
        self.esp.verify_flash.assert_called_with(self.esp.run_stub.return_value, [(0x10000, self.rc1)])
        rc1_path.write_bytes(self.v6)
        with self.assertRaises(SystemExit):
            app.upgrade("port", self.root, "rollback")
        self.assertEqual(self.esp.write_flash.call_count, 2)

    def test_cancel_does_not_select_rollback(self):
        self.prompt.return_value = "no"
        app.upgrade("port", self.root, "install")
        with self.assertRaises(SystemExit):
            app.upgrade("port", self.root, "rollback")
        self.esp.write_flash.assert_not_called()

    def test_wrong_version_prevents_connection_even_when_pinned(self):
        with zipfile.ZipFile(self.zip, "w") as archive:
            archive.writestr(app.NAME, self.rc20)
        with patch.object(app, "RC_SHA", app.digest(self.rc20)), self.assertRaises(SystemExit):
            app.upgrade("port", self.root, "install")
        self.esp.detect_chip.assert_not_called()

    def test_invalid_segment_checksum_rejected(self):
        import hashlib
        data = bytearray(self.rc)
        data[-33] ^= 1
        data[-32:] = hashlib.sha256(data[:-32]).digest()
        with self.assertRaises(SystemExit):
            app.validate(bytes(data), app.digest(data))

    def test_archive_and_image_checks(self):
        self.zip.unlink()
        folder = self.zip.with_suffix("")
        folder.mkdir()
        (folder / app.NAME).write_bytes(self.rc)
        self.assertEqual(app.firmware(self.zip.parent), self.rc)
        (folder / app.NAME).write_bytes(self.v6)
        with self.assertRaises(SystemExit):
            app.upgrade("port", self.root)
        self.esp.detect_chip.assert_not_called()
        trailing = self.rc + b"trailing bytes"
        with self.assertRaises(SystemExit):
            app.validate(trailing, app.digest(trailing))
