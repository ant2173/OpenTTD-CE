#!/usr/bin/env python3
"""Convert a ZLIB OpenTTD save to the engine's original uncompressed format."""
import argparse
import pathlib
import struct
import zlib

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    args = parser.parse_args()
    original = args.input.read_bytes()
    if len(original) < 8 or original[:4] != b"OTTZ":
        parser.error("Expected OTTZ savegame")
    header = original[4:8]
    data = zlib.decompress(original[8:])
    # Version 4 of the bundled intro uses implicit 256x256 maps.
    if header[:2] == b"\x00\x04":
        if data[:4] != b"MAPT" or struct.unpack(">I", data[4:8])[0] != 65536:
            parser.error("Unexpected v4 tile map")
        print("Legacy map: 256 x 256")
    output = b"OTTN" + header + data
    args.output.write_bytes(output)
    print(f"{len(original)} -> {len(output)} bytes")
if __name__ == "__main__":
    main()
