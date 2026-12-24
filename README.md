# OpenTTD-CE

An unofficial port of OpenTTD 0.4.8 for Windows CE handhelds. Choose the download for your processor. All builds require graphics from your own Windows edition of Transport Tycoon Deluxe.

| Device | Download | Run |
| --- | --- | --- |
| Compaq iPAQ H3660 | [Pocket PC v0.3.0-alpha1 · P02](https://github.com/ant2173/OpenTTD-CE/releases/tag/v0.3.0-alpha1-ppc-p02) | `OTTDP02.EXE` |
| HP Jornada 720, Jornada 820, Sigmarion III | [ARM v0.3.0-alpha2 · A03](https://github.com/ant2173/OpenTTD-CE/releases/tag/v0.3.0-alpha2) | `OTTDARM.EXE` |
| HP 620LX, Jornada 680 | [SH-3 v0.2.0 · Stage10](https://github.com/ant2173/OpenTTD-CE/releases/tag/v0.2.0) | `HPC10.EXE` |

## Pocket PC branch

P02 was tested on a Compaq iPAQ H3660 with Pocket PC 2000. Hold the D-pad on the left. Use the stylus to switch toolbar pages, adjust brightness or open the system keyboard.

[Install and play](docs/RELEASE-v0.3.0-alpha1-ppc-p02.md) · [Build Pocket PC](ports/pocketpc/README.md) · [Other handhelds on main](https://github.com/ant2173/OpenTTD-CE/tree/main)

## ARM hardware testing

**Upgrade A02 to A03** to fix a freeze when starting a game or switching between windows. Existing ARM users can replace just `OTTDARM.EXE`. The same executable targets all three ARM devices. Reports from real hardware are welcome. Start with a 64 × 64 map and leave GDI enabled. Press **L** to mark a problem, then attach the matching log to a report.

[ARM installation and known issues](docs/RELEASE-v0.3.0-alpha2.md) · [Send an ARM report](https://github.com/ant2173/OpenTTD-CE/issues/new?template=arm-hardware.md) · [Build ARM](ports/arm/README.md) · [Build SH-3](BUILD.md)

[![20261219-194939.jpg](https://i.postimg.cc/1XLx5mhd/20261219-194939.jpg)](https://postimg.cc/sG9HTR2P)

## Gameplay video

4 minutes of gameplay captured on a real HP 620LX.

[![OpenTTD on HP 620LX](https://img.youtube.com/vi/5nisPDsbuWQ/hqdefault.jpg)](https://www.youtube.com/watch?v=5nisPDsbuWQ)

▶ [Watch on YouTube](https://www.youtube.com/watch?v=5nisPDsbuWQ)

## SH-3 guide for HP 620LX and Jornada 680

**v0.2.0-beta1 · Stage10 · SH-3 · Windows CE 2.0**

An unofficial handheld port of [OpenTTD](https://www.openttd.org/) 0.4.8. Build a transport network, set vehicle orders and compete with the classic AI on a 640 × 240 screen. Stage10 is a hardware-test beta. Its predecessor ran on a physical HP 620LX. Jornada 680 support is experimental. Development also used [CERF](https://github.com/gweslab/cerf).

**Bring your own Windows copy of Transport Tycoon Deluxe.** The download omits all original TTD game files. The five graphics files below are required even for the title screen.

## Install

1. Download **OpenTTD-CE-v0.2.0-beta1-SH3.zip**. Extract it on your PC.
2. Copy these files from the Windows edition of Transport Tycoon Deluxe into the extracted folder, beside **HPC10.EXE**. Keep the supplied OpenTTD files in place.

   | Required file | Graphics |
   | --- | --- |
   | TRG1R.GRF | Base set (digit 1) |
   | TRGIR.GRF | Additional sprites (letter I) |
   | TRGCR.GRF | Sub-arctic |
   | TRGHR.GRF | Sub-tropical |
   | TRGTR.GRF | Toyland |

3. Copy the complete folder to a writable location such as `\Storage Card\OpenTTD-CE\`. Keep the directory path including its final backslash within 187 UTF-16 code units. No installer or registry setup is needed.
4. Close other applications and launch **HPC10.EXE**. For a first game choose Temperate, 64 × 64 and **New Game**. Set terrain, sea level, towns, industry and competitors. Press **New Game** again to generate the map.

Keep the GRFs next to the executable, outside any data subfolder. Renaming DOS files will not convert them. OpenGFX is unsupported by this build. An optional Windows SAMPLE.CAT goes beside the EXE. Music is unavailable.

## Hardware and limits

- **Back up your work.** Target hardware is HP 620LX (8-bit) or HP Jornada 680 (experimental 16-bit), 640 × 240 with Hitachi HD64461. Hardware access uses privileged register reads. Other devices may crash. Keep HPC09.EXE for rollback.
- On the 620LX automatic direct mode is unchanged. On a 16-bit display, start in GDI and press **V** on the Jornada 680 to try RGB565. Wait for DIRECT VRAM or GDI ONLY. V switches back to GDI. A failed probe never enables direct writes. Partial GDI converts changed tiles and copies their bounding rectangle.
- **A** toggles effects outside text fields. Sound starts off. SOUND ON uses SAMPLE.CAT, SYNTH SOUND uses simple original sounds for selected events. One asynchronous mono channel, 11025 Hz. Busy sounds suppress new ones. Long samples are limited to about 4.46 seconds. AUDIO ERROR indicates playback failed.
- Progress bars show stages, not elapsed percentages. They appear after Windows loads the program. Quick arrow taps are latched between frames. At maximum zoom use **D** to reduce tree density to one tree per wooded tile. This affects drawing only.
- Use **64 × 64** or **128 × 128** for ordinary play. Each dimension accepts 64, 128 or 256. A 256 × 256 world, large fleets, several rivals and multiple live vehicle windows can cause slowdowns. Start with one rival and close tracking windows when busy. The private game heap is 3 MiB. The executable, OS and other allocations need additional memory.
- English only. Single-player with classic computer opponents. No music, networking or multiplayer. No support promised for external NewGRF sets or modern OpenTTD features.
- Direct video uses [HP 620LX VRAM Lab](https://github.com/ant2173/hp620lx-vram-lab) work. Stage10 combines SH-3 conversion of changed 32 × 8 regions with aligned C memory routines and handles palette changes. GDI is a slower fallback.
- To try CERF, select the HP 620LX profile with your own compatible system ROM and copy the same prepared folder to a writable emulated storage card. Emulator speed may differ from the handheld. No ROM or card image is supplied.

## Controls

| Control | Action |
| --- | --- |
| Stylus | Tap to select or build. Drag the body of an oversized dialog away from its scrollbars to reach hidden controls. |
| Arrow keys / Space | Scroll the map / pause or resume |
| X / D | Toggle transparency / detail |
| M / N | Return to title / start a new game from the title |
| A | Enable or disable effects |
| V | Select GDI manually or retry direct output from GDI |
| F | Force full redraw if pixels look stale. Press again to restore partial updates. |
| Esc | Close the front eligible window. **If none is available this can exit immediately.** |

Save before returning to the title or quitting. Use the normal Quit command for the **Exit to Windows CE?** prompt.

## Saves and PC exchange

Use the disk menu to save manually. Autosave defaults to off. A writable **savegame** folder is created next to the EXE. The proposed name uses **Company _ game date.SAV** with a number for collisions. Ctrl+U clears the field. Use up to 59 ASCII characters for the base name. Selecting an existing file can overwrite it.

Copy backed-up .SAV files directly into **savegame** while the game is closed. The browser lists up to 128 files and does not traverse subfolders. Manage or delete files in Explorer. Use standard OpenTTD 0.4.8 PC saves within the map limits. The port writes uncompressed OTTN version 21 and reads compatible OTTN, OTTZ (zlib) and OTTD (LZO) streams. Newer save versions are rejected. Keep an untouched copy before transferring between systems.

## Troubleshooting

If startup fails, check all five names, ENGLISH.LNG, TITLE.DAT, the six supplied GRFs and write access. Check HPC10.TXT beside the EXE after normal exit or a handled error. Temporary direct-display failures trigger an automatic retry. If you manually selected GDI, use V to switch back.

Video probe codes are 0 for success, 1 for unsupported mode or origin, 2 for controller layout or busy, 3 for a failed GDI probe or lost focus, and 4 for mismatched pixels. A default zero without a probe does not confirm direct mode. Check Direct frames and GDI frames.

For bug reports include the build, hardware or emulator profile, map size, vehicle count, steps and relevant log lines. Redact private paths. Never attach proprietary game files, ROMs or a populated card image.

## Source and acknowledgements

See [build instructions](BUILD.md), [release notes](docs/RELEASE.md), [full credits](CREDITS.md) and [GNU GPL version 2](COPYING). The device ZIP includes CREDITS.TXT and COPYING.TXT. Matching source is supplied with the same release.

Thanks to Chris Sawyer, Simon Foster, John Broomhall and MicroProse for Transport Tycoon Deluxe, Ludvig Strigeus and the OpenTTD contributors, Josef Drexler and TTDPatch contributors, ant2173 for hardware work and testing, GWES Lab and CERF contributors, the Linux and NetBSD driver authors and GNU toolchain maintainers. This community port is independent of those projects and rights holders.
