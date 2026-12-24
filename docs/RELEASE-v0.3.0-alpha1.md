> **Superseded by [A03](https://github.com/ant2173/OpenTTD-CE/releases/tag/v0.3.0-alpha2)** to fix an ARM freeze when starting a game or switching windows.

**One Windows CE executable for the HP Jornada 720, HP Jornada 820 and NTT DoCoMo Sigmarion III.** We have tested A02 on a real Jornada 720. We especially need reports from the 820 and Sigmarion III, even if everything works or the game never opens.

This preview of OpenTTD 0.4.8 includes sound effects, progress bars for loading, generating and saving games, and controls for moving windows that extend beyond the screen. HP 620LX and Jornada 680 owners should use the [SH-3 release](https://github.com/ant2173/OpenTTD-CE/releases/tag/v0.2.0).

### Try it in five minutes

1. Extract **OpenTTD-CE-v0.3.0-alpha1-ARM-A02.zip** into a new writable folder. Keep a backup of your saves.
2. Place these files from your own **Windows** edition of Transport Tycoon Deluxe beside **OTTDARM.EXE** — `TRG1R.GRF`, `TRGIR.GRF`, `TRGCR.GRF`, `TRGHR.GRF` and `TRGTR.GRF`. The first name uses the digit 1, the second uses the letter I. Add `SAMPLE.CAT` for optional effects. Music is unavailable.
3. Run **OTTDARM.EXE**. Start a 64 × 64 map, scroll with the arrow keys, try **X** for transparency and **A** for sound. Save under a new name and load it again.

### Why scrolling can feel slow

When the view stays still, the game can update small parts of the screen. While scrolling, it has to redraw almost every pixel. The game clock can slow down too, especially on busy maps.

**Leave the default display mode (GDI) on for your first test.** During long scrolls on one Jornada 720 we saw about 15 frames per second with GDI and 12 with GAPI. These were separate gameplay samples. Other devices may behave differently.

On the 720 or Sigmarion III, save first and press **V** to try GAPI if available. Switching can take a few seconds. Press **V** again to return. “GDI ONLY” is fine. The 8-bit Jornada 820 uses GDI. If parts of the picture stop updating, try **F** and tell us whether it helped.

### [Send a hardware report](https://github.com/ant2173/OpenTTD-CE/issues/new?template=arm-hardware.md)

- When you see a problem, leave any text field and press **L**. This marks the log and briefly shows a number such as **ARM0003**. Quit through the game menu if possible.
- Attach **one file** from that run, for example `logs\ARM0003.LOG`. Every launch gets a new number. After a freeze, the partial log from the failed run is useful. If needed, zip the log or rename a copy to `.txt`.
- Include your model, Windows CE version, what you were doing and what happened. If the game never created a log, send the exact error or a photo of the screen.

Logs stay on your device until you share them. Review them before posting publicly. Please keep original game files, ROMs and personal data out of reports. See **TESTING.TXT** for a longer scrolling test.
