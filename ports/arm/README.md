# ARMv4 for Windows CE · A02

[Hardware testing and downloads](../../docs/RELEASE-v0.3.0-alpha1.md) · [Controls](overlay/README.md)

From the repository root on Linux, with Bash, GNU coreutils, tar, Python 3, GCC, GNU binutils and Zig 0.13.0, run

    export ZIG=/absolute/path/to/zig
    bash ports/arm/build.sh

The script copies the shared files listed in shared.txt and the ARM files in overlay/ into a fresh directory under build/. It prints that path for follow-up tests. Both A02 ZIPs appear in dist/. No TTD files are needed for the build.

The [standalone build and test instructions](overlay/BUILD.md) apply inside the printed directory or the extracted ARM source ZIP. The A02 device archive has the suffix -ARM-A02.zip. For this revision the tested OTTDARM.EXE has SHA-256 `1d984e496068db4fa42d35bb7c0d56cfebbf99c07db27eb194784c7697a74d77`.
