# Experimental GX runtime for New Nintendo 3DS

<a href="https://discord.gg/bWfbfGHgR"><img src="discord.jpg" alt="Join the project Discord" width="48" height="48"></a>

This source snapshot contains experimental New Nintendo 3DS runtime and tooling work for Mario Kart: Double Dash!! (PAL). It includes the project's GX rendering adapter, input and audio adapters, guest runtime services, and development tools.

The snapshot contains no disc image, extracted game assets, translated game executable, saves, or installable builds. Any local integration requires independently obtained dependencies, a locally supplied disc, and locally generated files. The scripts retain their original directory conventions and are provided for development reference. A clean-checkout build has not been established from this snapshot.

The port is experimental. Azahar has reached the title screen, menus, and course intros. Correct course rendering, sustained driving frame rates, and full playability remain unverified.

## Dependencies and references

- **External libraries.** Citro3D is a linked build dependency. The project's rendering adapter calls its API for GPU access, and a compiled build includes library code through linking. This source-only repository contains the adapter and excludes Citro3D's own implementation files. The runtime also uses libctru for 3DS system services. Install both libraries separately through devkitPro.
- **Translation dependency.** The local build scripts expect a separate [GCN Recomp](https://github.com/EthanNicholas/gcn-recomp) checkout and locally generated translation output. Those files are outside this export.
- **Development references.** The [Double Dash decompilation](https://github.com/doldecomp/mkdd), [Mario Kart Wii 3DS](https://github.com/MiniBandit/MKW-3DS), and [DuskLight 3DS](https://github.com/EstebanPdN/dusklight-3ds) were consulted during development. Their source trees are outside this export.

Mario Kart and Nintendo are trademarks of their respective owners. This is an unofficial development project.
