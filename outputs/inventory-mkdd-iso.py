#!/usr/bin/env python3
"""Read-only GameCube ISO/GCM header and FST inventory for MKDD.

This writes a file listing only; it does not extract or copy disc contents.
Supports standard uncompressed GameCube ISO/GCM images.
"""
import argparse
import json
import struct
from pathlib import Path


def u32(buf, offset):
    return struct.unpack_from(">I", buf, offset)[0]


def inventory(image: Path):
    with image.open("rb") as disc:
        if disc.seek(0, 2) < 0x440:
            raise ValueError("image is too small for a GameCube boot header")
        disc.seek(0)
        header = disc.read(0x440)
        game_id = header[:6].decode("ascii", "replace")
        if not game_id.startswith("GM4"):
            raise ValueError(f"expected a Mario Kart Double Dash disc ID (GM4*), found {game_id!r}")

        dol_offset = u32(header, 0x420)
        fst_offset = u32(header, 0x424)
        fst_size = u32(header, 0x428)
        image_size = disc.seek(0, 2)
        if not fst_size or fst_size > 0x1000000 or fst_offset + fst_size > image_size:
            raise ValueError("invalid or unsupported GameCube FST offset/size")
        disc.seek(fst_offset)
        fst = disc.read(fst_size)
        if len(fst) != fst_size or len(fst) < 12:
            raise ValueError("truncated FST")

        count = u32(fst, 8)
        names_at = count * 12
        if count < 1 or names_at > len(fst):
            raise ValueError("invalid FST root table")

        stack = [("", count)]
        files = []
        directories = []
        for i in range(1, count):
            while len(stack) > 1 and i >= stack[-1][1]:
                stack.pop()
            info, offset, size = struct.unpack_from(">III", fst, i * 12)
            name_at = names_at + (info & 0x00FFFFFF)
            if name_at >= len(fst):
                raise ValueError(f"FST name offset out of range at entry {i}")
            name_end = fst.find(b"\0", name_at)
            if name_end < 0:
                raise ValueError(f"unterminated FST name at entry {i}")
            name = fst[name_at:name_end].decode("ascii", "replace")
            if "/" in name or "\\" in name or name in (".", ".."):
                raise ValueError(f"unsafe FST name at entry {i}")
            path = stack[-1][0] + name
            if info >> 24:
                if size > count:
                    raise ValueError(f"directory end index out of range: {path}")
                directories.append(path)
                stack.append((path + "/", size))
            else:
                if offset + size > image_size:
                    raise ValueError(f"file extends past end of image: {path}")
                files.append({"path": path, "offset": offset, "size": size})

    return {
        "format": "mkdd-gc-iso-inventory",
        "schema": 1,
        "game_id": game_id,
        "title": header[0x20:0x40].split(b"\0", 1)[0].decode("ascii", "replace"),
        "source_image": image.name,
        "image_bytes": image_size,
        "dol_offset": dol_offset,
        "fst_offset": fst_offset,
        "fst_size": fst_size,
        "file_count": len(files),
        "directory_count": len(directories),
        "files": files,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, help="your legally dumped raw .iso/.gcm")
    parser.add_argument("--output", type=Path, help="inventory JSON output path (defaults beside this script)")
    args = parser.parse_args()
    image = args.image.resolve(strict=True)
    result = inventory(image)
    output = args.output or Path(__file__).with_name("mkdd-disc-inventory.json")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"Validated {result['game_id']}: {result['file_count']} files, {result['directory_count']} directories")
    print(f"Inventory: {output.resolve()}")


if __name__ == "__main__":
    main()
