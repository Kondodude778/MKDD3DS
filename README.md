# MKDD3DS Native WIP

An experimental native port of Mario Kart: Double Dash!! (PAL) for New Nintendo 3DS,
based on [Kondo778’s MKDD3DS](https://github.com/Kondodude778/MKDD3DS).

Luigi Circuit is playable in Azahar. Menus, animation, audio and performance
still need work. Real hardware is untested.

## Build

You’ll need Git, Python 3.12, the [devkitPro](https://github.com/devkitPro)
3DS toolchain and your own uncompressed PAL disc image (GM4P01).
No game files are included.

```sh
export PATH="$DEVKITPRO/devkitARM/bin:$DEVKITPRO/tools/bin:$PATH"
python3 fetch_deps.py
python3 outputs/native/whole/prepare.py "/path/to/GM4P01.iso"
python3 outputs/native/whole/build.py --refresh --link --jobs 6
```

## Play

Copy the contents of `outputs/sd-card/` to Azahar’s virtual SD card root.
Enable New 3DS mode and open `work/native-build/whole.3dsx`.

Use **ZR** to swap drivers and **X**, **Y** or **ZL** to use items.

## Credits

Game sources from [doldecomp/mkdd](https://github.com/doldecomp/mkdd).
Symbols from [Ethan Nicholas’s mariokartdd-recomp](https://github.com/EthanNicholas/mariokartdd-recomp).
