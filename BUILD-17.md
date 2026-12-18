# Build 17 prerelease

Experimental New Nintendo 3DS source release. The latest runtime contains native indexed course buffers, driver GPU-state reuse, a targeted clear-quad correction and CPU/GPU performance logging. The clear-quad correction was verified on Luigi Circuit in Azahar; it has not been verified across all courses or on physical hardware. The driving benchmark measured 6.2 FPS in Azahar. Shadows are disabled because the existing compositing path is incompatible. Full-speed gameplay and complete course compatibility are ongoing goals.

## USA companion asset builder

Install Python 3, Pillow (`python -m pip install Pillow`) and devkitPro tex3ds. Obtain your own WiiDS checkout and a matching raw USA GM4E01 ISO. Run:

```
python Build-USA.py "your-disc.iso" --wiids "path-to-WiiDS" --output "local-output"
```

The builder invokes WiiDS's own extractor, which validates the exact supported disc revision, and converts the results to native 3DS textures. Merge `local-output/3ds` into an existing local installation. Game data and generated artwork must remain local.

## Runtime build

The current translated executable is PAL GM4P01-specific. A USA ISO alone cannot build the game runtime. `Build-PAL.ps1` is intended for an existing prepared development workspace, including the separately generated PAL translation and original local assets. The source-only release includes the five previously missing preparation files, plus the runtime and asset preparation scripts. The project does not provide proprietary game data, translated retail executable code or generated binaries in this release. See the source README for build dependencies.

Performance logs are written to `sdmc:/3ds/MKDD3DS/performance.log`.
