#!/bin/bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
: "${IDF_PATH:?Export ESP-IDF 5.3.1 first}"
retrogo="${1:?Pass the isolated V1C RetroGo checkout}"
retrogo="$(cd "$retrogo" && pwd)"
python3 "$root/scripts/check-partitions.py" "$root/firmware/activities/partitions.csv"
idf.py -C "$root/firmware/activities" build
cd "$retrogo"
cp gbsp/profiles/performance-v13.sdkconfig gbsp/sdkconfig
python3 rg_tool.py build launcher retro-core snes9x gwenesis gbsp --target=esp32-s3-devkit --no-networking
python3 "$root/scripts/package-v1c.py" --retrogo "$retrogo" --output "$root/firmware/v1c/dist"
python3 "$root/scripts/check-v1c-image.py" "$root/firmware/v1c/dist"
