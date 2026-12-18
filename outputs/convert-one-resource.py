#!/usr/bin/env python3
"""Convert one MKDD BTI course-name image to PNG for 3DS texture cooking.

Currently handles the GM4P01 Mario Circuit RGB5A3 BTI used for the first
SD-loaded game resource. Game data stays local; output is written only where
the caller directs it.
"""
import argparse
import json
import struct
import zlib
from pathlib import Path

GAME_ID = "GM4P01"
RESOURCE_PATH = "CourseName/English/Mario_name.bti"


def be16(data, offset):
    return struct.unpack_from(">H", data, offset)[0]


def be32(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def png_chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)


def write_png(path, width, height, rgba):
    scanlines = bytearray()
    row_bytes = width * 4
    for y in range(height):
        scanlines.append(0)  # PNG filter: None
        scanlines.extend(rgba[y * row_bytes:(y + 1) * row_bytes])
    content = bytearray(b"\x89PNG\r\n\x1a\n")
    content.extend(png_chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)))
    content.extend(png_chunk(b"IDAT", zlib.compress(bytes(scanlines), 9)))
    content.extend(png_chunk(b"IEND", b""))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(content)


def decode_rgb5a3_bti(raw):
    if len(raw) < 0x20:
        raise ValueError("BTI header is truncated")
    image_format = raw[0]
    width, height = be16(raw, 2), be16(raw, 4)
    image_offset = be32(raw, 0x1C)
    if image_format != 5:
        raise ValueError(f"This first converter supports BTI RGB5A3 only; source format is {image_format}")
    if not width or not height or width % 4 or height % 4:
        raise ValueError(f"Unsupported RGB5A3 dimensions {width}x{height}; expected multiples of 4")
    expected = (width // 4) * (height // 4) * 32
    if image_offset + expected > len(raw):
        raise ValueError("BTI image data is truncated")

    pixels = bytearray(width * height * 4)
    src = image_offset
    for tile_y in range(0, height, 4):
        for tile_x in range(0, width, 4):
            for local_y in range(4):
                for local_x in range(4):
                    value = be16(raw, src)
                    src += 2
                    if value & 0x8000:
                        r = (value >> 10) & 0x1F
                        g = (value >> 5) & 0x1F
                        b = value & 0x1F
                        a = 255
                        r = (r << 3) | (r >> 2)
                        g = (g << 3) | (g >> 2)
                        b = (b << 3) | (b >> 2)
                    else:
                        a = ((value >> 12) & 0x7) * 255 // 7
                        r = ((value >> 8) & 0xF) * 17
                        g = ((value >> 4) & 0xF) * 17
                        b = (value & 0xF) * 17
                    x, y = tile_x + local_x, tile_y + local_y
                    dst = (y * width + x) * 4
                    pixels[dst:dst + 4] = bytes((r, g, b, a))
    return width, height, pixels


def convert(image, output):
    image = image.resolve(strict=True)
    with image.open("rb") as disc:
        header = disc.read(0x440)
        if len(header) != 0x440:
            raise ValueError("GameCube disc header is truncated")
        game_id = header[:6].decode("ascii", "replace")
        if game_id != GAME_ID:
            raise ValueError(f"This conversion was validated for {GAME_ID}; image is {game_id}")
        fst_offset, fst_size = be32(header, 0x424), be32(header, 0x428)
        if not fst_size or fst_size > 0x1000000:
            raise ValueError("Invalid FST size")
        disc.seek(fst_offset)
        fst = disc.read(fst_size)
        if len(fst) != fst_size or len(fst) < 12:
            raise ValueError("FST is truncated")
        count = be32(fst, 8)
        names_at = count * 12
        if not count or names_at > len(fst):
            raise ValueError("Malformed FST root table")
        stack = [("", count)]
        target = None
        for i in range(1, count):
            while len(stack) > 1 and i >= stack[-1][1]:
                stack.pop()
            info, offset, size = struct.unpack_from(">III", fst, i * 12)
            name_at = names_at + (info & 0x00FFFFFF)
            end = fst.find(b"\0", name_at)
            if name_at >= len(fst) or end < 0:
                raise ValueError(f"Invalid FST name at entry {i}")
            name = fst[name_at:end].decode("ascii", "replace")
            if "/" in name or "\\" in name or name in (".", ".."):
                raise ValueError(f"Unsafe FST path component: {name!r}")
            path = stack[-1][0] + name
            if info >> 24:
                stack.append((path + "/", size))
            elif path == RESOURCE_PATH:
                target = (offset, size)
                break
        if target is None:
            raise ValueError(f"Disc is missing {RESOURCE_PATH}")
        offset, size = target
        disc.seek(offset)
        raw = disc.read(size)
    if len(raw) != size:
        raise ValueError("BTI resource was truncated while reading")
    width, height, rgba = decode_rgb5a3_bti(raw)
    output = output.resolve()
    write_png(output, width, height, rgba)
    receipt = {
        "game_id": GAME_ID,
        "source_path": RESOURCE_PATH,
        "source_bytes": size,
        "source_format": "BTI RGB5A3",
        "output_format": "RGBA PNG",
        "width": width,
        "height": height,
        "output": output.name,
        "output_bytes": output.stat().st_size,
    }
    return receipt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, help="your GM4P01 GameCube ISO/GCM")
    parser.add_argument("output", type=Path, help="destination PNG")
    args = parser.parse_args()
    print(json.dumps(convert(args.image, args.output), indent=2))


if __name__ == "__main__":
    main()
