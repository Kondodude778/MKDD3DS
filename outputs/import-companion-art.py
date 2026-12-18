"""Convert an existing WiiDS lower-art folder into local PICA200 textures."""
import argparse
import json
import re
import math
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path

from PIL import Image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Folder containing duo_hud.json and its PNGs")
    parser.add_argument("destination", type=Path, help="Local 3DS companion asset folder")
    parser.add_argument("--tex3ds", type=Path, default=Path("C:/devkitPro/tools/bin/tex3ds.exe"))
    args = parser.parse_args()
    root = args.source.resolve()
    manifest = json.loads((root / "duo_hud.json").read_text(encoding="utf-8"))
    if manifest.get("schema") != 1:
        raise ValueError("Unsupported companion art manifest")
    destination = args.destination.resolve()
    destination.mkdir(parents=True, exist_ok=True)
    converted = {}

    def convert(filename):
        if not isinstance(filename, str) or not re.fullmatch(r"duo_[a-z0-9_]+\.png", filename):
            raise ValueError(f"Invalid asset filename {filename!r}")
        if filename in converted:
            return converted[filename]
        original = (root / filename).resolve()
        if original.parent != root:
            raise ValueError("Asset must be contained in the supplied folder")
        output = destination / original.with_suffix(".t3x").name
        with tempfile.TemporaryDirectory(dir=destination) as temp:
            png = Path(temp) / "image.png"
            texture = Path(temp) / "image.t3x"
            with Image.open(original) as image:
                image = image.convert("RGBA")
                image.thumbnail((256, 256), Image.Resampling.LANCZOS)
                image.save(png)
            subprocess.run([str(args.tex3ds.resolve()), "-f", "rgba8888", "-o",
                            str(texture), str(png)], check=True)
            texture.replace(output)
        converted[filename] = output.name
        return output.name

    result = {"schema": 1, "game": manifest.get("game"), "format": "tex3ds"}
    for section, entries in manifest.items():
        if section in ("schema", "game") or not isinstance(entries, dict):
            continue
        result[section] = {}
        for key, entry in entries.items():
            if isinstance(entry, str) and entry.endswith(".png"):
                result[section][key] = convert(entry)
            elif isinstance(entry, dict) and "png" in entry:
                result[section][key] = {**entry, "png": convert(entry["png"])}
            else:
                result[section][key] = entry
    # Stable runtime names and compact map records for native loading.
    for section, prefix in (("faces", "face"), ("items", "item")):
        for key, filename in result.get(section, {}).items():
            if not key.isdecimal() or not isinstance(filename, str):
                continue
            source = destination / filename
            target = destination / f"duo_{prefix}_{int(key):02d}.t3x"
            if source != target:
                shutil.copyfile(source, target)
    axes = {"x": 1, "-x": -1, "z": 2, "-z": -2}
    for key, entry in result.get("maps", {}).items():
        if not key.isdecimal() or entry.get("alignment") != "verified":
            continue
        axis = [axes.get(a, 0) for a in entry.get("axes", [])]
        bounds = entry.get("bounds", [])
        if len(axis) != 2 or sorted(map(abs, axis)) != [1, 2] or len(bounds) != 4:
            continue
        if not all(math.isfinite(v) for v in bounds) or bounds[0]>=bounds[2] or bounds[1]>=bounds[3]:
            continue
        stem = f"duo_map_{int(key):02d}"
        source = destination / entry["png"]
        target = destination / (stem + ".t3x")
        if source != target:
            shutil.copyfile(source, target)
        (destination / (stem + ".bin")).write_bytes(struct.pack("<4s2i4f", b"MAP1", *axis, *bounds))
    temporary = destination / "duo_hud.json.tmp"
    temporary.write_text(json.dumps(result, indent=2), encoding="utf-8")
    temporary.replace(destination / "duo_hud.json")
    print(f"Converted {len(converted)} textures into {destination}")


if __name__ == "__main__":
    main()
