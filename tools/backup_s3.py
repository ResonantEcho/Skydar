"""Read and verify a factory image on Windows or macOS. Requires esptool 5."""
import hashlib
import subprocess
import sys
import tempfile
from pathlib import Path


def ports():
    from serial.tools import list_ports
    return {entry.device for entry in list_ports.comports()}


def main():
    input("Unplug the display, close serial monitors and press Return. ")
    before = ports()
    input("Connect only the display with a data cable. Wait 5 seconds and press Return. ")
    added = ports() - before
    if len(added) != 1:
        raise SystemExit(f"Expected one new serial port, found {len(added)}. Check cable and retry.")
    port = added.pop()
    print("Detected", port, flush=True)
    cmd = [sys.executable, "-m", "esptool", "--chip", "esp32s3", "--port", port]
    subprocess.run(cmd + ["flash-id"], check=True)
    info = subprocess.run(cmd + ["get-security-info"], check=True, stdout=subprocess.PIPE, text=True).stdout
    print(info, flush=True)
    lines = {line.strip() for line in info.splitlines()}
    if not {"Secure Boot: Disabled", "Flash Encryption: Disabled"} <= lines:
        raise SystemExit("Security settings enabled or unknown. Stop and review before proceeding.")
    out = Path(tempfile.mkdtemp(prefix="Skydar-backup-", dir=Path.home()))
    print("Private backup directory:", out, flush=True)
    image = out / "unverified.bin"
    fast = cmd + ["--baud", "460800"]
    subprocess.run(fast + ["--after", "no-reset", "read-flash", "0", "ALL", str(image)], check=True)
    data = image.read_bytes()
    if len(data) not in (2**n for n in range(20, 26)) or data.count(data[:1]) == len(data):
        raise SystemExit("Unexpected image size or blank contents. Stop before flashing.")
    subprocess.run(fast + ["verify-flash", "0", str(image)], check=True)
    digest = hashlib.sha256(data).hexdigest()
    (out / "factory.bin.sha256").write_text(f"{digest}  factory.bin\n", encoding="ascii")
    image.rename(out / "factory.bin")
    print(f"Verified {len(data)} bytes. Keep this directory private. No firmware installed.")


if __name__ == "__main__":
    try:
        main()
    except (subprocess.CalledProcessError, OSError, KeyboardInterrupt, EOFError):
        sys.exit("Backup incomplete. Do not flash. Check the connection and output above.")
