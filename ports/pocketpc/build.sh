#!/usr/bin/env bash
set -euo pipefail
port=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$port/../.." && pwd)
mkdir -p "$root/build" "$root/dist"
stage=$(mktemp -d "$root/build/ppc.XXXXXXXX")
echo "Pocket PC build directory: $stage"
while read -r source target; do
    mkdir -p "$stage/$(dirname "$target")"
    cp "$root/$source" "$stage/$target"
done < "$port/shared.txt"
cp -R "$port/overlay/." "$stage/"
cd "$stage"
bash build_arm.sh
python3 source_pack.py
cp dist/OpenTTD-CE-v0.3.0-alpha1-PocketPC-P02{,-source}.zip "$root/dist/"
sha256sum OTTDARM.EXE
