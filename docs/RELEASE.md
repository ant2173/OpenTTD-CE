## OpenTTD-CE v0.2.0-beta1 • Stage10

One SH-3 build for the HP 620LX and experimental HP Jornada 680 support. For hardware testing. Back up your files and keep the previous executable.

- Copy HPC10.EXE into an existing 0.1.0 installation. For a fresh installation add TRG1R.GRF, TRGIR.GRF, TRGCR.GRF, TRGHR.GRF and TRGTR.GRF from your own Windows copy of Transport Tycoon Deluxe. No commercial game files are included.
- 8-bit display uses the existing automatic direct mode. A 16-bit display starts in partial GDI. On a Jornada 680 press V to try the experimental HD64461 RGB565 path. A two-pass readback check must pass before direct output. Hardware-specific register reads carry risk. Use V again to return to GDI.
- Short arrow taps are captured between frames. D selects reduced detail at maximum zoom. Screen updates use dirty regions. Terrain generation, startup, saving and loading show stage indicators.
- A toggles optional single-voice sound. Original Windows SAMPLE.CAT is optional. Without it, a subset of events uses synthesized cues. No music.
- After normal exit share HPC10.TXT with the model, display mode and symptoms. No changes to the save format.

Based on OpenTTD 0.4.8 and [HP 620LX VRAM Lab](https://github.com/ant2173/hp620lx-vram-lab). Thanks to the creators of Transport Tycoon Deluxe, the OpenTTD contributors and [CERF](https://github.com/gweslab/cerf). See CREDITS.md and COPYING. GNU GPL v2.
