#!/bin/sh
# Builds the mod for OpenEE64 (docs/openee64.md): the layer's generated files (gen_openee64.py), then OpenEE64's
# native module step over openee64/ (its tools/build.py --native-mod: the module is the mod's one C unit, ageofai.c,
# and the layer's C++ units), into OpenEE64's build folder as mods\Age of AI\ - ageofai.dll, mod.ini, and ageofai\
# laid out as a release lays it out (scripts/build/pack_release.py: the .eeai files, the personalities), with the
# settings the Mods page shows in config.ini and the rest in ageofai.ini (gen_openee64_settings.py). The mod finds
# that folder as the retail DLL finds <game>\ageofai\ (eeaimod.c install).
# OpenEE64's tree: env OPENEE64, else the line in local/openee64_dir.txt (git-ignored); its build folder: env
# OPENEE64_BUILD, else build/clang-ee there (an exe built first: the module links against its exports).
# Linux or macOS: env OPENEE64_TARGET (linux-x86_64, macos-arm64, macos-x86_64), the module built by OpenEE64's POSIX
# module step against the game built for it (scripts/build/openee64_posix.py), into build/xbuild/<target>/game/mods.
# usage: sh scripts/build/openee64.sh          (prints where the mod went, or the step that failed)
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
O="${OPENEE64:-$(tr -d '\r\n' < "$REPO/local/openee64_dir.txt")}"
OUT="${OPENEE64_BUILD:-build/clang-ee}"
PY="${PY:-python}"
"$PY" -I -B "$REPO/scripts/build/gen_openee64.py"
"$PY" -I -B "$REPO/scripts/build/gen_openee64_settings.py"
# the module step names the built folder after the source's (openee64): built there, then moved to the mod's name
if [ -n "$OPENEE64_TARGET" ]; then
    "$PY" -I -B "$REPO/scripts/build/openee64_posix.py" "$O" "$OPENEE64_TARGET" "${JOBS:-12}"
    M="$O/build/xbuild/$OPENEE64_TARGET/game/mods"
else
    (cd "$O" && "$PY" -I tools/build.py --out "$OUT" --game ee --native-mod "$REPO/openee64" -j "${JOBS:-12}")
    case "$OUT" in /*|[A-Za-z]:*) M="$OUT/mods" ;; *) M="$O/$OUT/mods" ;; esac
fi
rm -rf "$M/Age of AI"
mv "$M/openee64" "$M/Age of AI"
D="$M/Age of AI/ageofai"
mkdir -p "$D"
"$PY" -I -B "$REPO/scripts/build/gen_openee64_settings.py" --ini "$D/ageofai.ini"
for f in texfix.eeai language.eeai setup.eeai README.txt; do cp "$REPO/config/$f" "$D/"; done
cp "$REPO/LICENSE" "$D/LICENSE.txt"
cp "$REPO/LICENSE-EXCEPTION" "$D/LICENSE-EXCEPTION.txt"
cp -r "$REPO/config/personalities" "$D/"
echo "openee64: the mod in $M/Age of AI"
