# PAL ISO builder

Drag a raw PAL GameCube ISO onto **Build-PAL.cmd** in a prepared MKDD3DS development workspace. The supported disc ID is `GM4P01`. The builder also verifies the SHA-1 of the disc executable.

From PowerShell, the equivalent command is:

```powershell
.\Build-PAL.ps1 -Disc 'C:\Games\Double Dash PAL.iso' -Workspace 'C:\Projects\MKDD3DS'
```

The builder extracts and indexes the disc locally, links the ARM runtime, and packages the CIA into the workspace's `outputs` directory. Copy the `3ds` directory from `outputs\sd-card` to the SD card alongside your normal SD contents.

This entry point currently requires the project's prepared Windows development workspace, including the translated PAL ARM objects, converted supporting assets, devkitPro, Python, CIA packaging tools, and local banner inputs. A clean GitHub checkout plus an ISO is not sufficient yet. The repository does not supply an ISO, generated game code, extracted assets, or a CIA.
