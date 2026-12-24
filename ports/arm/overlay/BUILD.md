# Building the ARM alpha

Build in a clean directory on Linux using Bash, Python 3, GCC, GNU binutils, tar, coreutils and Zig 0.13.0. The original engine tarball, generated inputs and port are included. No game assets are needed to compile.

    export ZIG=/absolute/path/to/zig
    bash build_arm.sh

Outputs are OTTDARM.EXE and dist/OpenTTD-CE-v0.3.0-alpha2-ARM-A03.zip. The packaging script uses a fixed file list. Keep commercial assets out of public packages.

prepare.sh verifies and expands OpenTTD 0.4.8, applies patch_upstream.py, creates the title stream and English strings and installs the supplemental GRFs. Edit the patch script to change upstream files. runtime.sh copies Zig compiler_rt to the build directory and adapts BX LR to MOV PC, LR for ARMv4. The installed compiler is unchanged. link.sh compiles the CE platform, generates COREDLL thunks and invokes LLD and the PE converter. The converter accepts this freestanding layout only.

## Verification

After building, put your own Windows TTD files in run/ using lowercase filenames for Linux tests. The five TRG files are listed in README.md. The host roundtrip test writes run/savegame/SAVE3.SAV. Use a clean test directory with no personal saves.

    mkdir -p run/savegame
    bash build_host.sh
    HP_W=640 HP_H=240 HP_WORLD=6 HP_SCROLL=1 HP_ROUNDTRIP=1 build/host/sim
    HP_W=640 HP_H=480 HP_WORLD=6 HP_SCROLL=1 HP_ROUNDTRIP=1 build/host/sim
    HP_W=800 HP_H=480 HP_WORLD=6 HP_SCROLL=1 HP_ROUNDTRIP=1 build/host/sim

For ARM tests install python packages unicorn, pyelftools and pefile, then run the following command.

    bash verify.sh

arm_smoke.py executes the actual PE relocated in Unicorn. It supplies mocked CE calls, synthetic input and time, in-memory files, and simulated display buffers. The harness taps both New Game buttons and uses build/game.elf symbols to directly exercise SaveOrLoad on a 64 x 64 world. It mutates a map byte before reload and compares the resulting map. It does not simulate the Windows loader, real audio output, display speed or pen accuracy. The additional cases cover missing GX.DLL, failed GXBeginDraw, missing TRG1R.GRF, and preservation of an earlier log.

## A03 video tests

The ARM build uses src/tiles.S for 32 x 8 RGB565 conversion and aligned memory operations. verify.sh also runs validate_video.c and memory_test.py. The latter tests the actual linked memory routines using ARM emulation.

Run bash replay.sh after the ARM and host builds with numpy and pyelftools installed in addition to unicorn and pefile. It captures indexed frames, palettes and dirty masks locally in build/test.bin. These frames use your installed graphics and should stay local. The test compiles the A01 and A03 conversion routines for SA-1100, then replays the same 96 frames in the SA-1110 CPU model. For repeatable inputs the host fixture keeps its two-tick cadence. It includes a 64 x 64 world and a scrolling segment at frames 48 through 79.

Each result gives version, mode (3 DIB, 1 GAPI), start and exclusive end frame, then the sum of ARM instruction slots from executed basic blocks and rectangle area in tiles. Area only applies to mode 3. The comparison covers conversion and rectangle planning, excluding driver execution, drawing the world, wall time and cache costs. It checks each converted buffer against a full reference. The separate randomised host test checks the actual union of copied rectangles, including palette-only updates and edge clipping.

## ARM A03 regression checks

Run python3 memory_test.py after the ARM build with unicorn and pyelftools. This needs no game data. The test calls all three linked EABI copy entry points and checks that they return, including for a zero-byte copy. With the five Windows GRFs in run/, bash verify.sh also taps through both New Game dialogs on three emulated CPU/display profiles and checks a save/load round trip.
