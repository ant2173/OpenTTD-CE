# OpenTTD CE 0.3.0-alpha2 · ARM Universal · A03

This experimental port of OpenTTD 0.4.8 targets the HP Jornada 720 (640 x 240), HP Jornada 820 (640 x 480) and NTT DoCoMo Sigmarion III (800 x 480). All three use the same ARMv4 Windows CE executable. Tests used emulated CPUs with simulated Windows calls. Hardware reports are welcome. See TESTING.TXT.

**Bring your own Windows copy of Transport Tycoon Deluxe.** The download omits all original TTD game files. The five graphics files below are required even for the title screen.

## Install

1. Download **OpenTTD-CE-v0.3.0-alpha2-ARM-A03.zip**. Extract it on your PC.
2. Copy these files from the Windows edition of Transport Tycoon Deluxe into the extracted folder, beside **OTTDARM.EXE**. Keep the supplied OpenTTD files in place.

   | Required file | Graphics |
   | --- | --- |
   | TRG1R.GRF | Base set (digit 1) |
   | TRGIR.GRF | Additional sprites (letter I) |
   | TRGCR.GRF | Sub-arctic |
   | TRGHR.GRF | Sub-tropical |
   | TRGTR.GRF | Toyland |

3. Copy the complete folder to a writable location such as `\Storage Card\OpenTTD-CE\`. Keep the directory path including its final backslash within 187 UTF-16 code units. No installer or registry setup is needed.
4. Close other applications and launch **OTTDARM.EXE**. For a first game choose Temperate, 64 × 64 and **New Game**. Set terrain, sea level, towns, industry and competitors. Press **New Game** again to generate the map.

Keep the GRFs next to the executable, outside any data subfolder. Renaming DOS files will not convert them. OpenGFX is unsupported by this build. An optional Windows SAMPLE.CAT goes beside the EXE. Music is unavailable.

## Hardware and limits

- Keep backups of existing saves. Install in a separate folder for initial testing. Use a writable card with enough free memory on the device. The executable targets Windows CE 2.11, 3.0 and 4.1 on the listed screens.
- Partial GDI starts automatically. Only changed 32 x 8 regions are converted. Sparse changes are sent as up to four rectangles when that substantially reduces the area. Dense changes use one rectangle. The 8-bit Jornada 820 uses RGB332. The other targets try RGB565 and can fall back to RGB332.
- V tries GAPI on a 16-bit screen with GX.DLL. Only a top-down linear RGB565 buffer with matching dimensions and pitch is accepted. V returns to GDI. If focus is lost or the driver fails, the game switches back to GDI. No raw controller addresses are used.
- **A** toggles effects outside text fields. Sound starts off. SOUND ON uses SAMPLE.CAT, SYNTH SOUND uses simple original sounds for selected events. One asynchronous mono channel, 11025 Hz. Busy sounds suppress new ones. Long samples are limited to about 4.46 seconds. AUDIO ERROR indicates playback failed.
- Progress bars show stages, not elapsed percentages. They appear after Windows loads the program. Quick arrow taps are latched between frames. At maximum zoom use **D** to reduce tree density to one tree per wooded tile. This affects drawing only.
- Use **64 × 64** or **128 × 128** for ordinary play. Each dimension accepts 64, 128 or 256. A 256 × 256 world, large fleets, several rivals and multiple live vehicle windows can cause slowdowns. Start with one rival and close tracking windows when busy. The private game heap is 3 MiB. The executable, OS and other allocations need additional memory.
- English only. Single-player with classic computer opponents. No music, networking or multiplayer. No support promised for external NewGRF sets or modern OpenTTD features.

## Reporting problems

Press L outside text fields to write a USER REPORT marker and show the log number. For example, ARM0003 means logs/ARM0003.LOG. On a freeze, use the log of that launch. The program creates a separate file on every run and closes it after major steps. It also writes a summary roughly every minute during active play. A partial log may end before the actual fault. A loader failure can prevent log creation entirely.

Logs contain timing, OS and memory information when available, screen geometry, resource sizes, game activity and diagnostic messages. Review the file before sharing. Logs stay on the device until you copy or delete them. The next available number from 0000 to 9999 is used. Archive or remove old logs periodically. See TESTING.TXT for the reporting template.

## Controls

| Control | Action |
| --- | --- |
| Stylus or touchpad | Tap to select or build. Drag the body of an oversized dialog away from its scrollbars to reach hidden controls. |
| Arrow keys / Space | Scroll the map / pause or resume |
| X / D | Toggle transparency / detail |
| M / N | Toggle title menu / open new game settings at title |
| A | Enable or disable effects |
| V | Toggle GAPI on compatible 16-bit displays |
| F | Force full redraw if pixels look stale. Press again to restore partial updates. |
| Esc | Close the front eligible window. **If none is available this can exit immediately.** |

Save before returning to the title or quitting. Use the normal Quit command for the **Exit to Windows CE?** prompt.

## Saves and PC exchange

Use the disk menu to save manually. Autosave defaults to off. A writable **savegame** folder is created next to the EXE. The proposed name uses **Company _ game date.SAV** with a number for collisions. Ctrl+U clears the field. Use up to 59 ASCII characters for the base name. Selecting an existing file can overwrite it.

Copy backed-up .SAV files directly into **savegame** while the game is closed. The browser lists up to 128 files and does not traverse subfolders. Manage or delete files in Explorer. Use standard OpenTTD 0.4.8 PC saves within the map limits. The port writes uncompressed OTTN version 21 and reads compatible OTTN, OTTZ (zlib) and OTTD (LZO) streams. Newer save versions are rejected. Keep an untouched copy before transferring between systems.

## Source and acknowledgements

See [build instructions](BUILD.md), [full credits](CREDITS.md) and [GNU GPL version 2](COPYING). The device ZIP includes CREDITS.TXT and COPYING.TXT. Matching source is supplied with the same release.

Thanks to Chris Sawyer, Simon Foster, John Broomhall and MicroProse for Transport Tycoon Deluxe, Ludvig Strigeus and the OpenTTD contributors, Josef Drexler and TTDPatch contributors, ant2173 for hardware work and testing, GWES Lab and CERF contributors, the Linux and NetBSD driver authors and GNU toolchain maintainers. This community port is independent of those projects and rights holders.

## A03 performance log

The default target is one display opportunity per 30 ms simulation step. When late, the game groups up to four steps before drawing. It can skip unchanged screen output. The target is a ceiling. A slower device or a busy map may fall short.

Each INTERVAL section is specific to one display mode. L, V, status screens and loss of focus separate the samples. The log also records switching time. Loop gap measures successive completed loops, while Shown gap records actual output calls and may grow during a static scene. Logic includes input processing. Paint measures engine drawing. Convert includes palette and region selection. Driver includes BitBlt, or GX acquisition and release. Present measures total output cost for a submitted frame, including conversion. Scroll present is the subset with keyboard scrolling. GX begin includes the window origin check. Percentiles use 1 ms bins and the last bin means 255 ms or more. The maximum is uncapped. Use the sample count and sum of gaps to calculate the rate. Total GDI and GAPI frame counters are cumulative.
