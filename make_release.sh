#!/bin/sh
set -e
nice -n 19 make -C buildroot-2026.11
rm -rf release
mkdir -p release
cp -a buildroot-2026.11/output/images/* release/
cp run.sh release/start-mobil-os.sh
sed -i 's|buildroot-2026.11/output/images|.|g' release/start-mobil-os.sh
chmod +x release/start-mobil-os.sh
echo "VEGLEGES RENDSZERKEP KESZ: ~/buildroot-mobil/release"
