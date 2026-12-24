# ARMv4 for Windows CE · A03

[Hardware testing and downloads](../../docs/RELEASE-v0.3.0-alpha2.md) · [Controls](overlay/README.md)

From the repository root on Linux, with Bash, GNU coreutils, tar, Python 3, GCC, GNU binutils and Zig 0.13.0, run

    export ZIG=/absolute/path/to/zig
    bash ports/arm/build.sh

The script copies the shared files listed in shared.txt and the ARM files in overlay/ into a fresh directory under build/. It prints that path for follow-up tests. Both A03 ZIPs appear in dist/. No TTD files are needed for the build.

The [standalone build and test instructions](overlay/BUILD.md) apply inside the printed directory or the extracted ARM source ZIP. The A03 device archive has the suffix -ARM-A03.zip. For this revision the tested OTTDARM.EXE has SHA-256 `e1ca1d583f49dcf5adc5622b417b4ab062ac35331f82d146ee53e0425a00b938`.
