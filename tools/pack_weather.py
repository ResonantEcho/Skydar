"""Populate the reserved slot of an unsigned Skydar RC20 application offline."""
import argparse
import hashlib
from functools import reduce
from operator import xor
from pathlib import Path

from esptool.bin_image import LoadFirmwareImage

SLOT = b"SKYDAR_WX_SLOT07"
PACK = b"SKYDAR_WX_PACK7!"
SIZE = 16 + 10 * 208 * 220 * 2


def verify(data):
    image = LoadFirmwareImage("esp32s3", data)
    if not (image.chip_id == 9 and data[48:80].rstrip(b"\0") == b"1.0.0-rc.20"
            and data[80:112].rstrip(b"\0") == b"skydar_device"
            and image.stored_digest == image.calc_digest == data[-32:]
            and image.calculate_checksum() == image.checksum == data[-33]):
        raise ValueError("Invalid RC20 template or checksum")
    last = image.segments[-1]
    if ((last.file_offs + 8 + len(last.data)) | 15) != len(data) - 33:
        raise ValueError("Expected an unsigned image without trailing data")
    return image


def pack(data, tiles):
    image = verify(data)
    start = data.index(SLOT)
    end = start + SIZE
    if (len(tiles) != SIZE or not tiles.startswith(PACK) or data.count(SLOT) != 1
            or any(data[start + 16:end]) or not any(
                s.file_offs + 8 <= start and end <= s.file_offs + 8 + len(s.data)
                for s in image.segments)):
        raise ValueError("Invalid tile pack or template slot")
    result = bytearray(data)
    result[start:end] = tiles
    # Remove the old slot's XOR contribution and include the packed pixels.
    result[-33] ^= reduce(xor, SLOT) ^ reduce(xor, tiles)
    result[-32:] = hashlib.sha256(result[:-32]).digest()
    output = bytes(result)
    verify(output)
    return output


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("template", "tiles", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    packed = pack(args.template.read_bytes(), args.tiles.read_bytes())
    with args.output.open("xb") as file:
        file.write(packed)
    print(hashlib.sha256(packed).hexdigest())
