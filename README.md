# MKDD3DS Native

MKDD3DS Native is a single player port of *Mario Kart: Double Dash!!* for the New Nintendo 3DS family. It runs natively on the console and supports all 16 race courses and six battle arenas. During races, the upper screen shows the driving view and the lower screen displays the course map and standings.
The game targets 30-40 FPS in GP, VS, and Battle.60 in TT.

## Game modes

| Mode | Features |
| --- | --- |
| Grand Prix | Four cups and the 16-course All-Cup Tour |
| Time Trials | Personal best races |
| Versus | Course selection after each race, with cumulative scores until you exit |
| Battle | Balloon Battle, Shine Thief and Bob-omb Blast against three CPU teams |

Under `Options → CPUs`, you can set the difficulty of each of the seven CPU teams. Battle uses the first three slots.

## Build and installation

This repository includes the source code, build tools, [texture pack](resources/textures.pak) and [HOME Menu icon and animated banner](docs/BUILD.md). It excludes the disc image and compiled game binaries.

Start with the [build guide](docs/BUILD.md) to install the toolchain and check out the [required revision of doldecomp/mkdd](https://github.com/doldecomp/mkdd/tree/0c3baef1ba96867f4ebbcdde02f7a43624224a85). Both build methods require your own PAL disc image. The game runs in English regardless of the console language.

Both build methods verify the ELF and 3DSX against the [release hashes](docs/BUILD.md). A mismatch stops the build and removes both new executables before anything is written to the card.

### Build directly to an SD card

1. Back up `3ds/mkdd/saves/` before updating an existing installation. This folder contains both progress and settings.
2. Connect an SD card initialized by the console.
3. Run `Builder.command` on macOS, `Builder.bat` on Windows or `sh Builder.command` on Linux.
4. Select the disc image and the root of the SD card, then confirm both paths.

Builder extracts the game data, compiles the port in a fresh directory and writes the data, 3DSX and verified CIA to the card. Launch the 3DSX through the Homebrew Launcher or install `cias/MKDD-J316.cia` on the console. Both formats require the extracted data on the SD card.

### Build locally

From the repository root, run the following command after completing the toolchain setup.

```sh
python3 tools/from_disc.py "/path/to/GM4P01.iso" --cia -j 6
```

The output directory is `work/sd-card/`. Omit `--cia` to build only the 3DSX. Both build methods install the bundled texture pack automatically. It includes custom menu artwork, the 3DS pause guide and updated materials.

## Controls

Select the control layout under `Options → Modern Controls`.

| Action | Classic | Modern |
| --- | --- | --- |
| Steer | Circle Pad | Circle Pad |
| Accelerate | A | A |
| Brake or reverse | B | B |
| Drift | L or R | R |
| Use item or honk | X, Y or ZL | L or Y |
| Switch drivers | ZR | ZL |
| Rear view | Unavailable | Hold X or ZR |
| Pause | Start | Start |

Modern controls also give newly collected items to the teammate with an empty slot when possible. Item boxes respawn in one quarter of the usual time.

With modern controls enabled, `Options → Rear View` offers three views. Windowed adds a mirror to the upper screen. Fullscreen uses the lower screen. Classic turns the main camera around.

## Performance settings

Open `Options → Performance` to adjust rendering settings and select a detail level for each course.

| Setting | Available options |
| --- | --- |
| Dynamic resolution | Off (fixed at 400×240), Lite (minimum 350×210), On (minimum 300×180) |
| Dynamic shadows | Off, On, Extended (includes local light sources) |
| Draw distance | Full, Optimized |

### Course detail

| Preset | Course data |
| --- | --- |
| Normal | Original single-player course |
| Simple | Lighter version used by the original game in split-screen mode |
| Simple+ | Simple with selected objects and landmarks restored from Normal |


## Project documentation

The [technical overview](docs/ARCHITECTURE.md) maps the runtime, renderer and game patches to their source files. See [credits and notices](NOTICE.md) for upstream contributions and licensing information.
