**Please upgrade from A02.** That build can freeze when you confirm **New Game** or bring a window to the front. A03 fixes the ARM memory copy routine responsible for the freeze.

### Update

Download **OpenTTD-CE-v0.3.0-alpha2-ARM-A03.zip**. If you already have A02, quit the game, back up your saves and replace just **OTTDARM.EXE**. Keep your graphics, sound files and savegame folder. The first line of a new log should identify **build A03**.

The same executable targets the **Jornada 720, Jornada 820 and Sigmarion III**. The [SH-3 build](https://github.com/ant2173/OpenTTD-CE/releases/tag/v0.2.0) is unchanged.

For a fresh installation, extract the device ZIP to a writable folder. Copy TRG1R.GRF, TRGIR.GRF, TRGCR.GRF, TRGHR.GRF and TRGTR.GRF from your Windows edition of Transport Tycoon Deluxe beside OTTDARM.EXE. SAMPLE.CAT is optional.

### Please test on hardware

1. Start a 64 × 64 game. Change the terrain setting and press New Game again.
2. Open two overlapping windows and bring the rear one to the front several times.
3. Save under a fresh name and reload. Leave GDI enabled for the first test.
4. Outside text fields, press **L** to mark the log. [Send a report](https://github.com/ant2173/OpenTTD-CE/issues/new?template=arm-hardware.md) with the device model, OS and the matching file from the logs folder. A partial log after a freeze is useful. Review the file before posting and keep original game assets private.

The old copy routine failed the new regression test. A03 passed it and completed New Game, save and reload under emulation for all three profiles. Physical-device confirmation is still needed. This hotfix keeps the A02 video and sound behavior.
