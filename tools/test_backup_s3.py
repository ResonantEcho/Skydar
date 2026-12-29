import hashlib
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import subprocess
import backup_s3


class BackupTest(unittest.TestCase):
    def simulate(self, ports, secure=False, fail=False, blank=False):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.home = Path(tmp.name)
        self.actions = []

        def run(cmd, check, **kwargs):
            self.assertTrue(check)
            self.assertIn("esp32s3", cmd)
            self.assertEqual(cmd[cmd.index("--port") + 1], "COM7")
            action = next(x for x in cmd if x in
                          ("flash-id", "get-security-info", "read-flash", "verify-flash"))
            self.actions.append(action)
            if action == "get-security-info":
                status = "Enabled" if secure else "Disabled"
                return subprocess.CompletedProcess(cmd, 0, f"Secure Boot: {status}\nFlash Encryption: Disabled")
            if action == "read-flash":
                self.assertEqual(cmd[-5:-1], ["no-reset", action, "0", "ALL"])
                Path(cmd[-1]).write_bytes((b"00" if blank else b"01") * 524288)
            if action == "verify-flash" and fail:
                raise subprocess.CalledProcessError(1, cmd)

        with patch.object(Path, "home", return_value=self.home), \
             patch("backup_s3.ports", side_effect=[set(), set(ports)]), \
             patch("builtins.input", side_effect=["", ""]), \
             patch("subprocess.run", side_effect=run):
            backup_s3.main()

    def test_success(self):
        self.simulate(["COM7"])
        self.assertEqual(self.actions, ["flash-id", "get-security-info", "read-flash", "verify-flash"])
        image, = self.home.glob("*/factory.bin")
        self.assertEqual(image.with_suffix(".bin.sha256").read_text().split()[0],
                         hashlib.sha256(image.read_bytes()).hexdigest())

    def test_ambiguous(self):
        for ports in ([], ["COM7", "COM8"]):
            with self.assertRaises(SystemExit):
                self.simulate(ports)
            self.assertFalse(self.actions)

    def test_protected(self):
        with self.assertRaises(SystemExit):
            self.simulate(["COM7"], secure=True)
        self.assertEqual(len(self.actions), 2)

    def test_verify_failure(self):
        with self.assertRaises(subprocess.CalledProcessError):
            self.simulate(["COM7"], fail=True)
        self.assertFalse(list(self.home.glob("*/factory.bin")))

    def test_blank(self):
        with self.assertRaises(SystemExit):
            self.simulate(["COM7"], blank=True)
        self.assertFalse(list(self.home.glob("*/factory.bin")))
