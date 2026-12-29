import hashlib
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import install_device as app


class InstallTest(unittest.TestCase):
    def test_first_install(self):
        with tempfile.TemporaryDirectory() as tmp, patch.object(app,"esptool") as esp, \
             patch("builtins.input") as confirm:
            chip=esp.detect_chip.return_value.__enter__.return_value
            chip.CHIP_NAME="ESP32-S3"
            chip.secure_download_mode=False
            chip.get_secure_boot_enabled.return_value=False
            chip.get_flash_encryption_enabled.return_value=False
            chip.read_mac.return_value=b"unit-A"
            esp.detect_flash_size.return_value="16MB"
            root=Path(tmp)
            backup=root/"Skydar"/"FactoryBackup"/hashlib.sha256(b"unit-A").hexdigest()[:16]
            backup.mkdir(parents=True)
            data=b"\xe9"+bytes(app.SIZE-1)
            (backup/"factory.bin").write_bytes(data)
            stub=esp.run_stub.return_value
            stub.read_flash.return_value=data[:0x9000]
            image=root/"Downloads"/"skydar-hosyond-device"/"skydar-v6.bin"
            image.parent.mkdir(parents=True)
            image.write_bytes(b"fake")
            with self.assertRaises(SystemExit):
                app.install("port",True,root)
            with patch.object(app,"PIN",hashlib.sha256(b"fake").hexdigest()):
                for digest in ("bad",hashlib.sha256(data).hexdigest()):
                    (backup/"factory.bin.sha256").write_text(digest+"  factory.bin")
                    if digest=="bad":
                        with self.assertRaises(SystemExit):
                            app.install("port",True,root)
                chip.read_mac.return_value=b"unit-B"
                with self.assertRaises(SystemExit):
                    app.install("port",True,root)
                chip.read_mac.return_value=b"unit-A"
                app.install("port",False,root)
                confirm.assert_not_called()
                confirm.return_value="cancel"
                app.install("port",True,root)
                esp.write_flash.assert_not_called()
                confirm.return_value="INSTALL"
                app.install("port",True,root)
                esp.write_flash.assert_called_once_with(stub,[(0,b"fake")],compress=True)
                esp.verify_flash.assert_called_once_with(stub,[(0,b"fake")])
