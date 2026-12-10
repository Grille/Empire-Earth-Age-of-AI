#!/bin/sh
# Builds the project: the checks and generators of scripts/build/ (spec/, dll_cs/ -> C and config/ageofai.ini), then
# dll/ageofai.dll (32-bit), dll/ageofai_config.exe and dll/ageofai_check.exe with llvm-mingw (local/tools/llvm-mingw, or set
# CC to another i686 mingw compiler). Run through the root's build.sh (the one script to know); it works in dll/.
# usage: sh build.sh [install]   - "install" also copies the DLL into the game folder (scripts/game_dir.sh).
# -mstackrealign: the game calls our hooks with a 4-byte aligned stack; vectorized code (movdqa to the stack)
# would crash without it.
# -fno-strict-aliasing: the mod reads the game's memory through whatever type a field has (FIELD: an int, then a
# float or a pointer of another kind at the same place) - the optimizer must not assume two pointer types never meet
# (clang tells even pointer types apart: ee_player * from uint8_t *).
# -Wformat=2 (the printf-like functions marked PRINTF_LIKE: their calls checked), -Wstrict-prototypes (f() takes any
# arguments before C23 - f(void) none), -Wimplicit-fallthrough (a case running into the next), -Wvla (an array
# sized at run time on the stack), -Wshadow (an inner variable hiding an outer one of the same name - the outer one
# looks changed but is not): C's legacy traps the code has none of, kept out
# --exclude-all-symbols: the DLL exports only what it marks (without that mingw exports every name without static -
# dxguid's 1370 GUIDs and a few hooks; nothing looks them up: the hooks are reached by patched addresses) - one function,
# ageofai_settings: the engine's import of it when the game's settings are in a file (engine/game_settings.c)
cd "$(dirname "$0")/../../dll"   # the paths below are dll/'s: the sources, the outputs beside them, ../ the root
CC=${CC:-../local/tools/llvm-mingw/bin/i686-w64-mingw32-clang}
# the layout hashes of the saved-game blocks (persist.c): persist_layout.h, kept in git for a build without Python
PY=${PY:-../local/venv/Scripts/python.exe}   # install.sh: the repository's, for its clean copy
[ -x "$PY" ] || PY=$(command -v python3 || command -v python)
# the folders' rules (which part may use which: scripts/build/layers.py) - a use across them fails the build
# and the C style the compiler leaves open (scripts/build/style.py: int* a, b - only a is a pointer); the editor's view of
# the one translation unit (scripts/build/gen_editor_context.py: what each part sees before it, for VS Code's C/C++); the
# spec's rules the C# compiler leaves open (scripts/build/spec_check.py: spec/) and its C (scripts/build/gen_api.py:
# dll/game/api/gen/); the language's objects' tables (scripts/build/gen_lang.py: dll_cs/lang/ -> dll/game_script/lang.h);
# the settings (scripts/build/gen_settings.py: dll_cs/settings/ -> dll/settings/rows.h and config/ageofai.ini - one of
# them changed by hand stops the build)
# and basic things in one place (scripts/build/dup_check.py: no function another file has too; a tile, a finished flag,
# the building classes, a player's units only through game/api/'s functions)
if [ -n "$PY" ]; then "$PY" ../scripts/build/persist_layout.py && "$PY" ../scripts/build/gen_cmd_verbs.py && "$PY" ../scripts/build/gen_api.py && "$PY" ../scripts/build/gen_lang.py && "$PY" ../scripts/build/gen_settings.py && "$PY" ../scripts/build/layers.py --quiet && "$PY" ../scripts/build/settings_check.py && "$PY" ../scripts/build/spec_check.py && "$PY" ../scripts/build/style.py && "$PY" ../scripts/build/dup_check.py && "$PY" ../scripts/build/gen_editor_context.py || exit 1
else echo "no Python: persist_layout.h and cmd_verbs.h left as they are, the folders' rules unchecked (scripts/build/persist_layout.py after changing a saved variable, gen_cmd_verbs.py after a new pipe command)"; fi
# its resources: the manifest of its dialogs (ageofai.rc); comctl32, uxtheme, dwmapi and msimg32 for them (ui/theme.c)
WINDRES=${WINDRES:-${CC%clang}windres}
# the same source builds the same bytes (a release's SHA256SUMS.txt can be checked by building its commit): no
# time in the files - the linker's (the header's and the debug directory's; the build id is a hash of the rest)
REPRO=-Wl,--no-insert-timestamp
"$WINDRES" -I. ageofai.rc -O coff -o ageofai_res.o || exit 1
"$CC" -O2 -mstackrealign -fno-strict-aliasing -Wall -Wextra -Wformat=2 -Wstrict-prototypes -Wimplicit-fallthrough -Wvla -Wshadow -shared -static -I. -o ageofai.dll eeaimod.c ageofai_res.o -lgdi32 -ldxguid -lwinmm -lwinhttp -lcomctl32 -luxtheme -ldwmapi -lmsimg32 -Wl,--image-base,0x6E000000 -Wl,--exclude-all-symbols $REPRO || { rm -f ageofai_res.o; exit 1; }
rm -f ageofai_res.o
# ageofai_config.exe: the settings in a window (tool/ageofai_config.c), a program of its own from base/, ui/, script/
# and settings/ - the DLL's rows and checks; its resources the shipped config/ageofai.ini (the help) and a manifest.
# -Wno-unused-function: it takes those files whole and calls only part of them
"$WINDRES" -I. tool/ageofai_config.rc -O coff -o ageofai_config_res.o || exit 1
"$CC" -O2 -Wall -Wextra -Wformat=2 -Wstrict-prototypes -Wimplicit-fallthrough -Wvla -Wshadow -Wno-unused-function -mwindows -static -I. -o ageofai_config.exe tool/ageofai_config.c ageofai_config_res.o -lcomctl32 -lgdi32 -limagehlp -luxtheme -ldwmapi -lmsimg32 $REPRO || { rm -f ageofai_config_res.o; exit 1; }
rm -f ageofai_config_res.o
# ageofai_check.exe: the DLL's code as a program that checks .eeai files without the game (check/ageofai_check.c) - its
# image above the game's addresses, fixed (no ASLR): a stray read of the game's memory fails instead of reading its own.
# Then the shipped personalities and every test script through it (the bench scripts too: tests/bench, its --bench runs
# them - docs/testing.md "The engine's speed"): a mistake in them stops the build
"$CC" -O2 -mstackrealign -fno-strict-aliasing -Wall -Wextra -Wformat=2 -Wstrict-prototypes -Wimplicit-fallthrough -Wvla -Wshadow -static -I. -o ageofai_check.exe check/ageofai_check.c -lgdi32 -ldxguid -lwinmm -lwinhttp -lcomctl32 -luxtheme -ldwmapi -lmsimg32 -Wl,--image-base,0x10000000 -Wl,--disable-dynamicbase $REPRO || exit 1
./ageofai_check.exe ../config/personalities ../config/texfix.eeai ../config/setup.eeai ../tests/scenarios ../tests/probes ../tests/bench ../tests/bench/game ../tests/lang > ageofai_check.log || { grep -v "^ageofai_check: [0-9]* unit" ageofai_check.log; exit 1; }
rm -f ageofai_check.log
# the language's own tests (tests/lang/*.eeai: structs, refs): each run dry (--bench: no game, a cmd only tells its
# text) and what it worked out compared with its .expect - a line that differs stops the build
for t in ../tests/lang/*.eeai; do
    ./ageofai_check.exe --bench "$t" 1 > /dev/null 2>&1
    # (the lines' ends aside: a checkout may give the .expect CR LF, the checker writes LF)
    diff -q --strip-trailing-cr "$t.out" "${t%.eeai}.expect" > /dev/null || { echo "$t: not what ${t%.eeai}.expect says"; diff --strip-trailing-cr "$t.out" "${t%.eeai}.expect" | head -20; exit 1; }
    rm -f "$t.out"
done
# mistakes on purpose (tests/mistakes/*.eeai): each checked alone, what the checker says - the files' folders cut off,
# the count of unit names left for the game's data aside - compared with its .expect. A test with files of its own
# (<name>.files/, for the tests <name>_... too: namespaces the shipped files don't have) is checked with a copy of the
# shipped personality folder, those files in it
for t in ../tests/mistakes/*.eeai; do
    ai=""
    for d in ../tests/mistakes/*.files; do
        [ -d "$d" ] || continue
        case "${t%.eeai}" in "${d%.files}"|"${d%.files}"_*) ;; *) continue ;; esac
        rm -rf mistakes_cfg && mkdir mistakes_cfg && cp -r ../config/personalities ../config/language.eeai mistakes_cfg/ &&
            cp "$d"/*.eeai mistakes_cfg/personalities/ || exit 1
        ai="--ai mistakes_cfg/personalities"
    done
    ./ageofai_check.exe $ai "$t" 2>&1 | sed -e 's#^.*[\\/]tests[\\/]mistakes[\\/]##' -e 's#^.*[\\/]mistakes_cfg[\\/]personalities[\\/]##' | grep -v "unit.<identifier> name" > "$t.out"
    rm -rf mistakes_cfg
    diff -q --strip-trailing-cr "$t.out" "${t%.eeai}.expect" > /dev/null || { echo "$t: not what ${t%.eeai}.expect says"; diff --strip-trailing-cr "$t.out" "${t%.eeai}.expect" | head -20; exit 1; }
    rm -f "$t.out"
done
if [ "$1" = install ]; then   # the working tree's build (scripts/build/install.sh: the committed one) into the game folder
    REPO="$(cd .. && pwd)"; . ../scripts/game_dir.sh   # GAME
    . ../scripts/build/mod_dir.sh
    mod_dir_move "$GAME"   # the mod's files into <game>\ageofai\, once
    cp ageofai.dll "$GAME/ageofai.dll" && echo "installed to $GAME/ageofai.dll" && mod_old_remove "$GAME"
    cp ageofai_config.exe "$GAME/ageofai_config.exe" && echo "installed to $GAME/ageofai_config.exe" || echo "ageofai_config.exe is open - not replaced"
    cp ageofai_check.exe "$GAME/ageofai_check.exe" && echo "installed to $GAME/ageofai_check.exe" || echo "ageofai_check.exe is running - not replaced"
fi
