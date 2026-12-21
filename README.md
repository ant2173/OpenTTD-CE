# OpenTTD-CE for HP 620LX

**v0.1.0 · Stage09 Hybrid · SH-3 · Windows CE 2.0**

An unofficial handheld port of [OpenTTD](https://www.openttd.org/) 0.4.8. Build a transport network, set vehicle orders and compete with the classic AI on a 640 × 240 screen. The Stage09 executable was tested on a physical HP 620LX. Development also used [CERF](https://github.com/gweslab/cerf).

**Bring your own Windows copy of Transport Tycoon Deluxe.** The download omits all original TTD game files. The five graphics files below are required even for the title screen.

[![20261219-194939.jpg](https://i.postimg.cc/1XLx5mhd/20261219-194939.jpg)](https://postimg.cc/sG9HTR2P)

## Gameplay video

4 minutes of gameplay captured on a real HP 620LX.

[![OpenTTD on HP 620LX](https://img.youtube.com/vi/5nisPDsbuWQ/hqdefault.jpg)](https://www.youtube.com/watch?v=5nisPDsbuWQ)

▶ [Watch on YouTube](https://www.youtube.com/watch?v=5nisPDsbuWQ)

## Install

1. Download **OpenTTD-CE-v0.1.0-HP620LX-SH3.zip** from Releases. Extract it on your PC.
2. Copy these files from the Windows edition of Transport Tycoon Deluxe into the extracted folder, beside **HPC09.EXE**. Keep the supplied OpenTTD files in place.

   | Required file | Graphics |
   | --- | --- |
   | TRG1R.GRF | Base set (digit 1) |
   | TRGIR.GRF | Additional sprites (letter I) |
   | TRGCR.GRF | Sub-arctic |
   | TRGHR.GRF | Sub-tropical |
   | TRGTR.GRF | Toyland |

3. Copy the complete folder to a writable location such as `\Storage Card\OpenTTD-CE\`. Keep the directory path including its final backslash within 187 UTF-16 code units. No installer or registry setup is needed.
4. Close other applications and launch **HPC09.EXE**. For a first game choose Temperate, 64 × 64 and **New Game**. Set terrain, sea level, towns, industry and competitors. Press **New Game** again to generate the map.

Keep the GRFs next to the executable, outside any data subfolder. Renaming DOS files will not convert them. OpenGFX is unsupported by this build. No SAMPLE.CAT or music files are needed.

## Hardware and limits

- **HP 620LX only.** Windows CE 2.0, Hitachi SH7709, HD64461, 640 × 240 with an 8-bit framebuffer. The program probes device-specific addresses with elevated privileges at startup. Other models may crash before the video fallback is available. Back up the device first.
- Use **64 × 64** or **128 × 128** for ordinary play. Each dimension accepts 64, 128 or 256. A 256 × 256 world, large fleets, several rivals and multiple live vehicle windows can cause slowdowns. Start with one rival and close tracking windows when busy. The private game heap is 3 MiB. The executable, OS and other allocations need additional memory.
- English only. Single-player with classic computer opponents. No sound effects, music, networking or multiplayer. No support promised for external NewGRF sets or modern OpenTTD features.
- Direct video uses [HP 620LX VRAM Lab](https://github.com/ant2173/hp620lx-vram-lab) work. Stage09 combines SH-3 conversion of changed 32 × 8 regions with aligned C memory routines and handles palette changes. GDI is a slower fallback.
- To try CERF, select the HP 620LX profile with your own compatible system ROM and copy the same prepared folder to a writable emulated storage card. Emulator speed may differ from the handheld. No ROM or card image is supplied.

## Controls

| Control | Action |
| --- | --- |
| Stylus | Tap to select or build. Drag the body of an oversized dialog away from its scrollbars to reach hidden controls. |
| Arrow keys / Space | Scroll the map / pause or resume |
| X / D | Toggle transparency / detail |
| M / N | Return to title / start a new game from the title |
| V | Select GDI manually or retry direct output from GDI |
| F | Force full redraw if pixels look stale. Press again to restore partial updates. |
| Esc | Close the front eligible window. **If none is available this can exit immediately.** |

Save before returning to the title or quitting. Use the normal Quit command for the **Exit to Windows CE?** prompt.

## Saves and PC exchange

Use the disk menu to save manually. Autosave defaults to off. A writable **savegame** folder is created next to the EXE. The proposed name uses **Company _ game date.SAV** with a number for collisions. Ctrl+U clears the field. Use up to 59 ASCII characters for the base name. Selecting an existing file can overwrite it.

Copy backed-up .SAV files directly into **savegame** while the game is closed. The browser lists up to 128 files and does not traverse subfolders. Manage or delete files in Explorer. Use standard OpenTTD 0.4.8 PC saves within the map limits. The port writes uncompressed OTTN version 21 and reads compatible OTTN, OTTZ (zlib) and OTTD (LZO) streams. Newer save versions are rejected. Keep an untouched copy before transferring between systems.

## Troubleshooting

If startup fails, check all five names, ENGLISH.LNG, TITLE.DAT, the six supplied GRFs and write access. Check HPC09.TXT beside the EXE after normal exit or a handled error. Temporary direct-display failures trigger an automatic retry. If you manually selected GDI, use V to switch back.

For bug reports include the build, hardware or emulator profile, map size, vehicle count, steps and relevant log lines. Redact private paths. Never attach proprietary game files, ROMs or a populated card image.

## Source and acknowledgements

See [build instructions](BUILD.md), [release notes](docs/RELEASE.md), [full credits](CREDITS.md) and [GNU GPL version 2](COPYING). The device ZIP includes CREDITS.TXT and COPYING.TXT. Matching source is supplied with the same release.

Thanks to Chris Sawyer, Simon Foster, John Broomhall and MicroProse for Transport Tycoon Deluxe, Ludvig Strigeus and the OpenTTD contributors, Josef Drexler and TTDPatch contributors, ant2173 for hardware work and testing, GWES Lab and CERF contributors, the Linux and NetBSD driver authors and GNU toolchain maintainers. This community port is independent of those projects and rights holders.
