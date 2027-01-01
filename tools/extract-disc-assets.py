#!/usr/bin/env python3
"""Extract files from a user-provided raw MKDD GameCube ISO to the SD asset tree."""
import argparse
import hashlib
import json
import os
import struct
import tempfile
from pathlib import Path, PurePosixPath


def u32(data, at):
    return struct.unpack_from(">I", data, at)[0]


def read_fst(disc):
    disc.seek(0, os.SEEK_END)
    image_size = disc.tell()
    if image_size < 0x440:
        raise ValueError("ISO is too small for a GameCube header")
    disc.seek(0)
    header = disc.read(0x440)
    game_id = header[:6].decode("ascii", "replace")
    if game_id != "GM4P01":
        raise ValueError(f"Expected the provided GM4P01 disc; found {game_id}")
    fst_offset, fst_size = u32(header, 0x424), u32(header, 0x428)
    if not fst_size or fst_size > 0x1000000 or fst_offset + fst_size > image_size:
        raise ValueError("Invalid FST range")
    disc.seek(fst_offset)
    fst = disc.read(fst_size)
    if len(fst) != fst_size or len(fst) < 12:
        raise ValueError("Truncated FST")
    count = u32(fst, 8)
    names_at = count * 12
    if count < 1 or names_at > len(fst):
        raise ValueError("Invalid FST root")
    stack = [("", count)]
    files = []
    directories = []
    for i in range(1, count):
        while len(stack) > 1 and i >= stack[-1][1]:
            stack.pop()
        info, offset, size = struct.unpack_from(">III", fst, i * 12)
        name_at = names_at + (info & 0x00FFFFFF)
        if name_at >= len(fst):
            raise ValueError(f"Invalid name offset in FST row {i}")
        end = fst.find(b"\0", name_at)
        if end < 0:
            raise ValueError(f"Unterminated name in FST row {i}")
        name = fst[name_at:end].decode("ascii", "strict")
        if (not name or name.endswith((" ", ".")) or any(ord(c) < 32 or c in '<>"|?*' for c in name)
                or name.split(".")[0].upper() in {"CON", "AUX", "NUL", "PRN",
                    *(f"{s}{n}" for s in ("COM", "LPT") for n in range(1, 10))}
                or "/" in name or "\\" in name or ":" in name):
            raise ValueError(f"Unsafe FST name {name!r}")
        path = stack[-1][0] + name
        if info >> 24:
            if size > count:
                raise ValueError(f"Invalid directory range for {path}")
            directories.append(path)
            stack.append((path + "/", size))
        else:
            if offset + size > image_size:
                raise ValueError(f"File extends beyond ISO: {path}")
            files.append({"path": path, "offset": offset, "size": size})
    return game_id, image_size, files, directories


def extract(image, output):
    image = image.resolve(strict=True)
    output.mkdir(parents=True, exist_ok=True)
    extracted = []
    with image.open("rb") as disc:
        game_id, image_size, files, directories = read_fst(disc)
        base = output.resolve()
        for entry in files:
            relative = PurePosixPath(entry["path"])
            if relative.is_absolute() or any(p in ("", ".", "..") for p in relative.parts):
                raise ValueError(f"Unsafe output path: {entry['path']}")
            destination = base.joinpath(*relative.parts)
            if not destination.resolve().is_relative_to(base):
                raise ValueError(f"Output path escaped asset root: {entry['path']}")
            destination.parent.mkdir(parents=True, exist_ok=True)
            digest = hashlib.sha256()
            remaining = entry["size"]
            disc.seek(entry["offset"])
            fd, temp_name = tempfile.mkstemp(prefix=".mkdd-extract-", dir=destination.parent)
            try:
                with os.fdopen(fd, "wb") as target:
                    while remaining:
                        block = disc.read(min(1024 * 1024, remaining))
                        if not block:
                            raise ValueError(f"Truncated file data: {entry['path']}")
                        target.write(block)
                        digest.update(block)
                        remaining -= len(block)
                os.replace(temp_name, destination)
            except Exception:
                try:
                    os.unlink(temp_name)
                except FileNotFoundError:
                    pass
                raise
            extracted.append({"path": entry["path"], "bytes": entry["size"], "sha256": digest.hexdigest()})
            print(f"Extracted {entry['path']} ({entry['size']} bytes)", flush=True)
    receipt = {
        "format": "mkdd-disc-extraction",
        "schema": 1,
        "game_id": game_id,
        "source_image": image.name,
        "source_bytes": image_size,
        "files_extracted": len(extracted),
        "directories": len(directories),
        "total_extracted_bytes": sum(x["bytes"] for x in extracted),
        "extraction_root": "assets/disc-original",
        "files": extracted,
    }
    receipt_path = output / "extraction-manifest.json"
    receipt_path.write_text(json.dumps(receipt, indent=2) + "\n", encoding="utf-8")
    print(f"Extraction receipt: {receipt_path}")
    return receipt


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disc", type=Path)
    parser.add_argument("output", type=Path, help="assets/disc-original destination")
    args = parser.parse_args()
    result = extract(args.disc, args.output)
    print(f"Complete: {result['game_id']}, {result['files_extracted']} files, {result['total_extracted_bytes']} bytes")


if __name__ == "__main__":
    main()
