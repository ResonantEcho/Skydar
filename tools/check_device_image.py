"""Check V6 boot and app digests and partition layout. Run with Python and esptool 5.7.0."""
import hashlib
import struct
import sys
import zipfile
from esptool.bin_image import LoadFirmwareImage


def check(path):
    with zipfile.ZipFile(path) as archive:
        data = archive.read("skydar-v6.bin")
        expected = archive.read("skydar-v6.bin.sha256").decode().split()[0]
    if hashlib.sha256(data).hexdigest() != expected or len(data) != 0x412000:
        raise ValueError("Merged image digest or size mismatch")
    for offset in (0, 0x10000):
        image = LoadFirmwareImage("esp32s3", data[offset:])
        if image.chip_id != 9 or not image.stored_digest or image.calc_digest != image.stored_digest:
            raise ValueError(f"Invalid ESP32-S3 image at {offset:#x}")
    entries = [
        ("nvs", 0x9000, 0x6000), ("phy_init", 0xf000, 0x1000),
        ("factory", 0x10000, 0x400000), ("otadata", 0x410000, 0x2000),
        ("ota_0", 0x420000, 0x400000), ("ota_1", 0x820000, 0x400000),
    ]
    for i, (label, offset, size) in enumerate(entries):
        magic, addr, length, name = struct.unpack_from("<H2xII16s", data, 0x8000 + 32*i)
        if (magic, addr, length, name.rstrip(b"\x00")) != (0x50aa, offset, size, label.encode()):
            raise ValueError(f"Unexpected {label} partition")
    if set(data[0x9000:0x10000]) != {255} or set(data[0x410000:]) != {255}:
        raise ValueError("Nonempty settings or OTA metadata")
    print("ESP32-S3 bootloader, app, partitions and digest verified", expected)


if __name__ == "__main__":
    check(sys.argv[1])
