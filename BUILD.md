# Build Stage09 Hybrid

Use a fresh checkout on little-endian x86-64 Linux with Bash, Python 3.10+, GNU tar, coreutils, host GCC and sh-elf-gcc 13.3 with Binutils 2.44 and little-endian SH-3 libgcc on PATH. WSL users should build in the Linux filesystem. No Microsoft SDK, network download or commercial graphics are needed to compile or package.

~~~sh
bash prepare.sh
bash build_native.sh
python3 package_device.py
~~~

Preparation verifies and unpacks the included pristine OpenTTD 0.4.8 source archive, installs the generated headers and revision, applies patch_upstream.py, converts the title world, prepares supplemental GRFs and builds English strings. Edit the patches or src/, since preparation replaces upstream files in engine/. The generated headers and revision are pinned build inputs. Upstream language sources and strgen live inside the archive.

The native build uses sources.txt, ce.ld and imports.txt. The Python converter turns the linked SH-3 ELF into HPC09.EXE. The reference EXE is 4,870,144 bytes with SHA-256
`4071cfb2c9f326e1f4c6a6d746048f2a2e147550e3c664dfd5c20edb5c1a7bed`.
Different toolchains may change this digest.

The packager writes the device ZIP under dist/ using an explicit list. For the matching source archive use a reviewed clean commit and run
`git archive --format=zip --prefix=OpenTTD-CE/ -o dist/OpenTTD-CE-v0.1.0-source.zip HEAD`.
From dist/ run `sha256sum OpenTTD-CE-v0.1.0-*.zip > SHA256SUMS.txt` with only the two release ZIPs present. Always publish the matching source with the binary.

## Optional checks

~~~sh
bash test_libc.sh
bash test_title_io.sh
gcc tests/paths.c -o build/paths && build/paths
gcc -O2 -fno-strict-aliasing -ffunction-sections -Wl,--gc-sections test_video.c -o build/video && build/video
bash test_sh3.sh
~~~

The title test deliberately injects faults, including an unrecoverable read. Look for ALL TITLE IO TESTS PASS. The last command needs sh-elf-run. These checks cannot verify physical VRAM timing or CE APIs.

For optional host rendering, copy your own five Windows GRFs into run/ using lowercase filenames. Use a disposable checkout. Run `bash build_host.sh`, then `bash test_runtime.sh` with GNU objcopy installed. These checks create temporary saves and frames. Never publish run/, build/, engine/, populated cards or local game folders.
