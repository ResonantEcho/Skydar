import contextlib
import hashlib
import io
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import resume_s3 as backup


class Flash:
    def __init__(self):
        self.data = bytes(range(256)) * (backup.SIZE // 256)
        self.reads = []
        self.drop = True

    def read_flash(self, offset, size):
        if self.drop and offset == 2 * backup.BLOCK:
            raise OSError("Disconnected")
        self.reads.append(offset)
        return self.data[offset:offset + size]

    def flash_md5sum(self, offset, size):
        return hashlib.md5(self.data[offset:offset + size]).hexdigest()


class ResumeTest(unittest.TestCase):
    def test_disconnect_and_corruption(self):
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()):
            root = Path(tmp)
            flash = Flash()
            with self.assertRaises(OSError):
                backup.snapshot(flash, root)
            self.assertFalse((root / "factory.bin").exists())
            (root / "00000000.part").write_bytes(bytes(backup.BLOCK))
            flash.drop = False
            backup.snapshot(flash, root)
            self.assertEqual(flash.reads.count(0), 2)
            self.assertEqual(flash.reads.count(backup.BLOCK), 1)
            self.assertEqual((root / "factory.bin").read_bytes(), flash.data)
            with self.assertRaises(SystemExit):
                backup.snapshot(flash, root)

    def test_bad_full_checksum(self):
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()):
            flash = Flash()
            flash.drop = False
            original = flash.flash_md5sum
            with patch.object(flash, "flash_md5sum", side_effect=lambda a, n:
                              "bad" if n == backup.SIZE else original(a, n)):
                with self.assertRaises(OSError):
                    backup.snapshot(flash, Path(tmp))
            self.assertFalse((Path(tmp) / "factory.bin").exists())

class PortTest(unittest.TestCase):
    def test_direct_connection(self):
        port = "/dev/cu.usbserial-110"
        with patch.object(backup, "ports", side_effect=AssertionError), \
             patch.object(backup.esptool, "detect_chip") as connect, \
             self.assertRaisesRegex(SystemExit, "unrestricted"):
            connect.return_value.__enter__.return_value.CHIP_NAME = "other"
            backup.main(["-p", port])
        connect.assert_called_once_with(port)

    def test_automatic(self):
        with patch("builtins.input", return_value=""), \
             patch.object(backup, "ports", side_effect=[{"a"}, {"a", "b"}]):
            self.assertEqual(backup.detect_port(), "b")
