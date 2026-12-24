#!/usr/bin/env bash
set -euo pipefail
port=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$port/../.." && pwd)
mkdir -p "$root/build" "$root/dist"
stage=$(mktemp -d "$root/build/arm.XXXXXXXX")
echo "ARM build directory: $stage"
cd "$root"
while IFS= read -r file; do
    cp --parents "$file" "$stage/"
done < "$port/shared.txt"
cp -R "$port/overlay/." "$stage/"
cd "$stage"
bash build_arm.sh
python3 source_pack.py
cp dist/OpenTTD-CE-v0.3.0-alpha2-ARM-A03{,-source}.zip "$root/dist/"
sha256sum OTTDARM.EXE
