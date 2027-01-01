# Building MKDD3DS Native from a PAL disc

[Back to the project overview](../README.md)

You need a raw, uncompressed **GM4P01** ISO or GCM from your own PAL game. No earlier MKDD3DS build, generated source directory or previous port checkout is needed. The repository includes `resources/textures.pak`. Both build methods verify its SHA-256 and copy it to `3ds/mkdd/assets/textures.pak` by default.

## 1. Prepare the environment

The verified host uses macOS, Python 3.12, Git and devkitPro with devkitARM GCC 15.2.0, libctru, Citro3D, picasso and 3dsxtool. Use a volume that supports symlinks. Keep Python assertions enabled. Start in the repository root with `DEVKITPRO` set.

```sh
export PATH="$DEVKITPRO/devkitARM/bin:$DEVKITPRO/tools/bin:$PATH"
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install -r requirements.txt
python3 tools/check.py
git clone --no-checkout https://github.com/doldecomp/mkdd.git work/mkdd
git -C work/mkdd checkout --detach 0c3baef1ba96867f4ebbcdde02f7a43624224a85
```

You can skip the two Git commands when you already have this revision. Supply its path with `--upstream /path/to/mkdd`. The scripts read the checkout without modifying it.

CIA builds require `makerom` in PATH. Install `bannertool` as well if you want to generate the HOME Menu artwork.

### HOME Menu banner and icon

By default, [the CIA packager](../tools/cia.py) reads `opening.bnr` from the extracted disc. It uses `bannertool` to generate a 48×48 icon and a static 256×128 banner with silent audio. Builder runs this step automatically. The custom animated banner and sound used in the hardware build are separate assets and are not included here.

To use an existing banner and icon, place both `banner.bnr` and `icon.icn` in `local/home/`. Builder detects this directory and skips artwork generation. Leave the directory absent to use the disc artwork.

To package your own artwork, start with a 48×48 PNG icon, a CGFX banner and a short WAV file. Run these commands from the repository root in a POSIX shell, replacing the input paths with your own.

```sh
mkdir -p local/home
bannertool makesmdh -s "MKDD3DS" -l "MKDD3DS Native" -p "MKDD3DS" -i "/path/to/icon.png" -o local/home/icon.icn
bannertool makebanner -ci "/path/to/banner.cgfx" -a "/path/to/sound.wav" -o local/home/banner.bnr
```

For a static banner, replace `-ci "/path/to/banner.cgfx"` with `-i "/path/to/banner.png"` using a 256×128 PNG. For a local build without Builder, pass `--home local/home` to `tools/from_disc.py`. To repackage an existing `work/build/mkdd.elf` with the new artwork, run `python3 tools/cia.py --home local/home`.

## 2. Compile and write directly to SD

Leave the game closed. Use a writable checkout outside the SD card. Back up your saves first. Connect a card with `Nintendo 3DS/` or `boot.firm` at its root. Launch `Builder.command` on macOS or `Builder.bat` on Windows. The launcher uses the repository’s Python virtual environment if present. The Windows launcher requires a working native toolchain, symlink support and Python with Tk for dialogs. Only the macOS build was tested. For a terminal with the toolchain configured, use

```sh
python3 tools/builder.py "/path/to/GM4P01.iso" --sd "/path/to/card" -j 6
```

Omit both paths to get file and folder pickers. Confirm with Y after checking the destination. For scripts, `--yes` requires both paths. Use `--upstream`, `--home` or `--pack` for explicit input locations. No source downloads or precompiled game binaries are used by the launcher.

The builder extracts all 323 game files and verifies the PAL executable and file list with their content hashes. It regenerates the five disc inputs, stages the patches and shaders, compiles all 688 units, then builds both launch formats. It checks title ID `000400000F4B7000`, version 4102, product code and ExeFS hashes before touching the card.

- A fresh card gets `3ds/mkdd/whole.3dsx`, `3ds/mkdd/assets/disc-original/` (including three system files) and `cias/MKDD-J316.cia`. An existing `mkdd.3dsx` or `whole.3dsx` keeps its name. If both exist, both are updated.
- The temporary build and extraction are removed after each run. The two compiled files and backups of replaced files stay under a unique `work/J316-*/` directory on the computer. Save data, settings, the movie cache and unrelated files stay in place. Use `--no-pack` to leave an existing SD pack untouched.
- Identical files are skipped. Allow about 700 MB of free card space for a new installation. Changed files are staged and checked on the card before replacement. The builder attempts rollback on a write error. Keep the card connected until completion and eject it safely. Power loss or removal can interrupt recovery.
- Install the CIA on the console for the HOME Menu or use the 3DSX directly. Both read game data from the card.

## 3. Build a fresh SD tree without a card

```sh
python3 tools/from_disc.py "/path/to/GM4P01.iso" --cia -j 6
```

This checks the source manifest and PAL executable, extracts game files, generates the disc-dependent C/C++ data, applies the game-side patches, assembles the three shaders and builds all **688 ARM translation units**. This writes both formats to a local SD staging directory. Omit `--cia` to build only the 3DSX. Use `--home /path/to/home` for a custom HOME pair. It never writes to a physical card.

The script stops if the target build directory or game directory already exists. Use the separate commands below to iterate. Use `--pack /path/to/textures.pak` to select a different copy of the same pack or `--no-pack` to omit it. Builder also recognizes an existing `local/textures.pak` before using the bundled copy. Explicit command-line options take priority.

## 4. Check the result

The reference 3DSX for this source revision has SHA-256 `bb3b0ea912d714d473f853bd5e7e022a10472fc7e16bae4da20e682b34bcf092`. The linked ELF and individual compiler logs remain in `work/build/`. The SD layout is:

```text
work/sd-card/
├── cias/MKDD-J316.cia    (with --cia)
└── 3ds/mkdd/
    ├── mkdd.3dsx
    └── assets/
        ├── disc-original/
        │   ├── sys/
        │   │   ├── boot.bin
        │   │   ├── fst.bin
        │   │   └── main.dol
        │   └── ... extracted game files
        └── textures.pak
```

Back up `3ds/mkdd/saves/` before updating an existing card. Merge the staged files into the SD root, preserving existing saves and settings. The pack and the optional opening-movie cache are separate from the raw disc extraction. Without the pack, the game can fall back to original assets. Some new artwork, the 3DS pause guide and baked material changes will be missing.

The bundled pack is 4,726,400 bytes, SHA-256 `42192cb5a34d993e2fcf7bef91224691ec432647d80a5301b4b5709946e2e059`. Never share the extracted SD tree, binary outputs, logs or personal saves as part of the source repository.

## Individual steps and rebuilds

For the first extraction only, run `python3 tools/prepare_disc.py "/path/to/GM4P01.iso"`. Skip it if the complete original data already exists at the default path. Then run:

```sh
python3 tools/stage.py --out work/rebuild
python3 tools/build.py --out work/rebuild --link -j 6
```

The output is `work/rebuild/mkdd.3dsx`. This sequence does not copy the new executable into the SD tree. The optional `--disc` argument to stage.py names an existing extracted `disc-original` directory. Use a fresh output path for each staging pass.

To try source changes use `stage.py --editable`, which still validates original upstream inputs and regenerated disc data. Re-run the compiler on an existing stage after editing its `source/` tree. Move intentional changes back into the repository before discarding that stage.

To package a linked ELF later, run `python3 tools/cia.py` for the default build or pass `--elf work/rebuild/mkdd.elf`. Use `--out` for a different output CIA path. The default output is `work/sd-card/cias/MKDD-J316.cia`. The CIA packager replaces the selected output only after validation.

### Checks without a disc

Run `python3 tools/test_sd.py` to exercise card selection, path checks, backups, rollback and incremental updates on temporary files.

```sh
python3 tools/stage.py --without-disc --out work/check
python3 tools/build.py --out work/check -j 6
```

This compiles the 684 units that are independent of generated disc data. Full linking requires all five generated inputs. List their names and hashes with `python3 tools/stage.py --list-disc`.

### SDK troubleshooting

The link path uses specific SDK layouts and checks private copies of SDK objects in the build directory. Review [the SDK pins](../sdk/reviewed89.json) if a guard fails. Keep the SDK checks enabled. The game and system libraries use different enum widths, and the compiler flags for the bridge units are deliberately different.
