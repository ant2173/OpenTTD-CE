# Pocket PC P02

[Installation and controls](overlay/README.md) · [Test checklist](overlay/TESTING.txt)

From the repository root on Linux, with Bash, GCC, GNU tools, Python 3 and Zig 0.13.0, run

    export ZIG=/absolute/path/to/zig
    bash ports/pocketpc/build.sh

The script combines the files listed in shared.txt with overlay/ in an isolated directory under build/. Both ZIPs go to dist/. The device archive contains OTTDP02.EXE. No commercial game files are needed for compilation.

Follow [standalone test instructions](overlay/BUILD.md) in the printed build directory or in a fresh extraction of the Pocket PC source archive. The tested executable has SHA-256 `2dc224104adaad2375d875130e5e565031c5ce4649350d408403afb2110e70b8`.
