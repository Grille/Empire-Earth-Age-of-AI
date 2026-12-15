# The mod on OpenEE64

OpenEE64 is Empire Earth rebuilt from source as a 64-bit program, with mods as folders that a player switches on and
off. On it the mod is such a folder, `Age of AI`. Its native module, `ageofai.dll`, is the mod's C code as the retail
DLL has it. Under it lies a layer that gives his game API the same names over OpenEE64's classes, where retail has
addresses. Switched off, the folder changes nothing: OpenEE64 loads no module of a mod that is off.

This is a first test build. What works and what does not is found by playing it (below, "Without a body").

## Layout

- `openee64/`: the mod folder's source. OpenEE64's native module step builds every .c/.cpp below it into one module,
  and copies the other files into the built mod.
  - `mod.ini`: the mod's name and kind, and `Native = ageofai`.
  - `module.build`: how the module is built. It has these keys:
    - `Access = all`: the layer reaches the classes' private members.
    - `Include = ../dll`: his headers and sources.
    - `CFlags`: his compiler's leniencies, for the C unit only.
    - `Libs.windows`: the Windows libraries his build links besides the game's.
  - `ageofai.c`: the one C translation unit, as `dll/eeaimod.c` is retail's (it includes that file whole). Before it come
    the x64 names of the registers and window slots his diagnostics use. After it comes `api/gen/missing.h`.
  - `api/main.cpp`: the module's entry, `EEModMain`, which hands the mod's folder to `ageofai_start` (eeaimod.c).
  - `api/layer.h`: the layer's helpers (an object's class, a value's type), and his C types for the C++ side.
  - `api/<file>.cpp`: the layer's names that are written by hand, grouped by his API file (`unit.cpp` for
    `dll/game/api/unit.c` ...). Each is one of these:
    - an adapter: a function of his API, as OpenEE64's code does it;
    - an override: one of OpenEE64's functions that are open for override, which calls his hook where retail
      patched the call;
    - `hooks_render.cpp`: FillUnit's override, in a unit of its own for the renderer's headers.
  - `api/gen/`: what `scripts/build/gen_openee64.py` makes, never edited by hand (git-ignored, as `dll/game/api/gen/` is
    not: it depends on OpenEE64's tree).
- `scripts/build/gen_openee64.py`: the generator. Its tables are in `scripts/build/openee64/`:
  - `names.tsv`: his class.member against OpenEE64's member or function.
  - `fields.tsv`: more fields, by path.
  - `marks.tsv`: OpenEE64's overridable functions, and the installer each one serves.
  - `dropped.tsv`: names not made, with the reason.
  - `keep.txt`: his API's plain C, which keeps its bodies.
  - `apart.tsv`: headers that cannot share a unit.
- `scripts/build/openee64.sh`: the build. See the next section.

## Building

```
sh scripts/build/openee64.sh
```

The script finds OpenEE64's tree from env `OPENEE64`, else from the line in `local/openee64_dir.txt`. Its build folder
is env `OPENEE64_BUILD`, default `build/clang-ee`, and needs an exe built in it first: the module links against the
exe's exports. The script:

1. runs the generators (the layer's names, the Mods page's settings);
2. runs OpenEE64's `tools/build.py --native-mod openee64`;
3. moves the built folder to `mods\Age of AI`, then lays out `ageofai\` there as a release does: ageofai.ini without
   the page's keys (below, "Settings"), the .eeai files and the personalities.

For Linux, `OPENEE64_TARGET=linux-x86_64 sh scripts/build/openee64.sh` builds `ageofai.so` against OpenEE64's
cross-built game (`build/xbuild/linux-x86_64/game`, from `tools/xbuild.py game --game ee --target linux-x86_64`):
`scripts/build/openee64_posix.py` calls OpenEE64's xbuild for the module. macOS goes the same way on a Mac
(`macos-arm64`), not tried yet.

**Which OpenEE64.** Its `develop` from 2c0c792 (2026-12-06) on: the first public one with what the module needs - the
84 functions opened for override and their `$next` slots, synced files (`ee/EEModSync.h`), C units and
`module.build`'s `Access`, `Include`, `CFlags` and `Libs.windows`. The game's `LobbyCheckStart` is declared in its own
unit only, so `api/layer.h` declares it. LLVM (clang-cl, lld-link) is named by env `EE_LLVM`; on the player's PC the
OpenEE64 tree is `local/openee64`, a worktree of their OpenEE64 repository, and LLVM is in `local/tools/llvm-msvc`.

To play it: OpenEE64's `tools/make_play_dir.py OUT --exe "build/clang-ee/exe/Empire Earth.exe"` (the game data
converted from the installs; docs/PLAY_FROM_SOURCE.md there), the built `mods\Age of AI` copied into `OUT\Mods`, and
the mod turned on in the Mods page.

The mod finds its `ageofai\` in its own folder, as the retail DLL finds `<game>\ageofai\` (eeaimod.c install). The
settings, the log and the dumps are there too.

The retail build (`sh build.sh`) knows none of this. On retail `EE_MOD_NATIVE` is not defined, and every change below
is the retail code as before.

## Settings

OpenEE64 shows a mod's settings on its Mods page from a `config.ini` beside `mod.ini`, keeps the player's values in
`Mods\Age of AI.ini`, and sends the host's to the players of a multiplayer game. `scripts/build/gen_openee64_settings.py`
splits ageofai.ini's keys between that page and the ini:

- On the page (`openee64/config.ini`, git-ignored): the keys of [ai_base], [random_map] and [patches] that a toggle, a
  slider or a choice can show, each section and group under a heading, the advanced keys after the others. Shares and
  factors are sliders in percent. A number without a range gets bounds made from its default (the generator's
  docstring).
- Every one is `Startup = 1`: the module reads its settings once, as it starts, so a change takes effect at the
  game's next start. A startup setting counts in the mods' checksum, so a player whose values differ from the host's
  cannot join: the players of a game play the same AI and fixes.
- In the mod's `ageofai\ageofai.ini`: everything else. That is [ai_base]'s word lists (FLAGS), Art of Conquest's keys,
  this PC's sections (display, camera, sound, general, editor, llm), and [ai_easy] / [ai_hard]. A key there for one
  difficulty still wins over the page's value.

`dll/settings/settings.c` asks the page first, through `g_set_mod` (set by eeaimod.c ageofai_start, answered by
`api/main.cpp` from the host's `mGetSetting`), and the log names "the Mods page" as the value's source.

## His code on OpenEE64

The changes to `dll/` are kept to the places where retail and OpenEE64 must differ, each under
`#ifdef EE_MOD_NATIVE`.

- `dll/game/api/api.c` includes `api/gen/game_api.h` in place of its files. That header is the same files in the same
  order, with every function's body taken away, so the declarations stay and the layer defines the functions. The
  functions of `keep.txt` keep their bodies, as plain definitions: one copy in the C unit, which the C++ side may call
  too (C99's `inline` alone gives none to call where it is not inlined). A variable that the C++ side defines becomes
  `extern`.
- `dll/eeaimod.c` starts through `ageofai_start(mod folder)` (from `EEModMain`), in place of DllMain's start (early_start,
  mod_start, game_build). It sets `g_exe_build = 0` (the 2017 update's names) and calls `install`, which takes the mod's
  folder where retail takes the exe's.
- `X86_THUNK(...)` (`dll/base/lang.h`): his 15 asm thunks (a hook with no C type) are the asm on retail and a trap
  (`ud2`, ARM's `brk`) on OpenEE64. Their installers are left out (below), so none is reached.
- The game's containers and strings, where his code reads them itself, are the native exe's on OpenEE64
  (`EE_MOD_NATIVE`), read one way on Windows, Linux and macOS alike: the layer indexes them in C++, so the Microsoft
  STL, libstdc++ and libc++ give the same entries.
  - `game/world.c`:
    - `deque_count_sized` and `deque_slot` count and index a deque in C++ (`api/world.cpp`); `deque_count` is a deque
      of pointers;
    - the deques of records are read by entry, copied into ints: `build_queue_entry` (type, x, y), `um_request`
      (class, count, town, continent), `route_point` (x, y) - on retail the same functions read the 32-bit layout;
    - `VECTOR_FIRST` and `VECTOR_LAST` are a vector's fields;
    - `string_text` gives a UString's or UWideString's characters, which follow the virtual table's pointer;
    - `STAT_POINT_BYTES`: a statistics series record, two longs.
  - The research manager's pools and the epochs' lists by index (`research_mgr_pool_count` / `_at` / `_remove`,
    `research_mgr_epoch_count` / `_id`), a material's levels of detail by index (`material_lod_first` / `_count`), on
    both builds.
  - OpenEE64's `long` arrays (a player's stock, the resource manager's targets and demand, the civilization manager's
    timers) through their get and set by index, on both builds: a `long` is 8 bytes on Linux and macOS, so a pointer to
    them as ints would read the wrong numbers. The generator stops the build where his code uses an `_at` pointer
    whose numbers are not his type's.
  - `struct ustring` and `struct wstring` are 32 bytes on Windows, 40 on Linux and macOS (`long` is 8 bytes there);
    `GAME_STRING_ROOM` is the room for one (`game/api/types.h`).
  - `rtti_name` reads the 64-bit locator (offsets from the image's start) on Windows, the Itanium type_info's name
    on Linux and macOS, both given as retail's `Name@@`.
  - `OBJ_DELETE(p)` (`base/os.h`): an object's deleting destructor, slot 0 with a flag on Microsoft's ABI, slot 1 on
    Itanium's.
- On OpenEE64 only (`EE_MOD_NATIVE`):
  - the display's windowing is off (the game owns its window);
  - build.c and econ.c call the type's slot 29 by its name, `unit_type_goal_assigned`;
  - `wstring_format` is a function the layer defines.

## Left out

An installer that neither the generator nor a hand file serves installs nothing and returns 0
(`api/gen/left_out.cpp`). His code already handles a failed patch: on retail an installer returns 0 when the code
differs from what it expects. Most of these are hooks that OpenEE64 has not opened for override yet: a function it would
have to split first. The user's decision (2026-12-05) was to list them and see what breaks in the first test.

Adapters left out by hand, which get a body from missing.h:

- `energy_wall_*` (5): Art of Conquest's energy walls. Its classes are the AoC mod's, not the exe's.
- `map_types_add`: needs `EERandomMap::sRandomMapGenerators`, which the exe does not export.
- `unit_reload_wait`, `unit_attack_anim` (dropped.tsv): call `EEComplexUnit::Fn1FEA22` and `EEGetAttackFrameSet`,
  which the exe does not export.

## The safe point and saved games

Retail's safe point is a pass of the simulation's loop between two ticks (`dll/test/control.c` `safe_point`: the
queued surrenders, upgrades for walls and towers finished after them, units that answer fire or shoot units before
buildings, citizens sent back to a site, a resigned player's spoils, `setup.eeai`'s triggers, a random map's start at
sea, the notices on the screen, the chat's console). OpenEE64 has no such loop to hook: the mod listens to its
`tick_end` event (`ee/EEModEvents.h`, after each tick's flush, on the simulation's thread), which calls the same
function (`api/main.cpp` `ageofai_on_tick_end`). Only while a game runs: the menus' and the editor's parts of it have
no pass there. The log's `# control: sim loop hook ok` says it is registered. Both run it under the world's write lock:
retail since 2026-12-15, once the steps have taken it (docs/renderer.md, the units' copy).

Retail keeps the mod's memory of a game (the AIs' opinions, armies, plans, the scripts ...: `dll/persist.c`) in a
`.ageofai` file beside the save. On OpenEE64 the same bytes go into the saved game itself, the game's place for a
module's own state (`ee/EEModSavedState.h`, `api/main.cpp` `ageofai_keep_saved_state`): written as the game is saved
(not in the scenario editor), read back as the game loads it, inside the mod's game start after its new-game resets,
as retail reads its file. The log: `# persist: ... the state in the save kept` at the start, `state kept in the save`
at a save, `state of the saved game restored: N blocks, 0 skipped` at a load.

## Without a body

Every function of his API that no unit defines gets a body from `api/gen/missing.h`. That body writes one line to his
log the first time it is called, then returns zeros:

```
# openee64: <name> has no body on OpenEE64 (zeros returned)
```

The first test's log lists which of these are reached. Those are the next to write, in `api/<file>.cpp` or as a name
for the generator.

## Not yet

- `ag_launch` (ai/attack.c: a group of the game's own, army.c's sortie of outdated units) builds the game's task,
  strategy and id list in C in the 32-bit layout. On OpenEE64 it launches no group and says so once in the log.
- defence.c's `rb_find` walks a std::map in the 32-bit layout. Its hook (damage points) is not installed here.
- The test pipe's commands (`dll/test/`, the control pipe off by default) still read some containers in the 32-bit
  layout (scen.c, trace.c).
- econ.c's census of who asks for a building (`g_on_build_ask`, test games only) is not told of the build manager's
  asks: the variable is internal to the C unit, and the layer's `build_mgr_request_one` / `build_mgr_queue_add` cannot
  reach it.
- Reached in a skirmish and still without a body: the attack subgroups' queue pop (`game_asg_queue_pop`), the
  move-goal and epoch-end statistics hooks, the game's operator delete, the attack alert, and the camera, display
  and selection-UI hooks (their installers report FAILED in the log). None crashed a test game.
- The pipe's `plan` (econ.c cmd_plan) walks the whole plan in type order; retail's walk followed the tree's left links
  and left it after the first entry.

- Linux and macOS (below, "Linux and macOS"): built for Linux, not yet run; not built for macOS.
- The engine's events game_started, game_loaded and game_saving (the mod has its own game start and save hooks), the
  speed cap, and Art of Conquest running beside it (`g_exe_build = 1`) are not wired yet.

## Linux and macOS

His code reaches the operating system through `dll/base/os.h`. On Windows every `os_` name is a macro for the Win32
call it replaced, so retail's machine code is the same (`code_same.py`). On Linux and macOS each is a function over
POSIX: locks, atomics, time, threads, events, files, the environment. A path his code gives is the game's form; the
layer turns it into the system's (`os_host_native_path`, OpenEE64's `PlatPathToNative`).

What is Windows only, with a stand-in on Linux and macOS:

- the own renderer (Direct3D 11), its water, the display diagnostics, the D3D probe, the music guard;
- the crash box, the watchpoints, the hold profile, the code patchers (OpenEE64 hooks through its overrides instead);
- his dialogs (game settings, terrain, the map generator, the colour picker): the map generator's opens as "go on";
- the control pipe: the chat console is the only way in;
- the LLM's WinHTTP transport (a socket one instead).

## The same game on every PC

A multiplayer game runs in lockstep: every PC computes every AI's decisions itself, so they must come out the same bit
for bit, whatever system each PC runs. The mod follows the usual rules for that, on every OpenEE64 build (Windows
included: one native path, no `_WIN32` split in what decides):

- Mods are matched by their id and version, and the Mods page's settings are the host's (OpenEE64's mods checksum). The
  mod hashes no file of its own: `mp_settings.c` is retail's check only (`mps_install` returns on OpenEE64).
- Maths: no library sine, cosine, arctangent, power, exponent or logarithm in what decides. `sim_sinf`, `sim_atan2f`,
  `sim_powf` ... (`base/detmath.h`) are the library's on retail and `det_*` on OpenEE64: +, -, *, / and sqrt only, in
  double, rounded once, the same bits on x86-64 and ARM. OpenEE64 builds the module's C with its own float rules
  (`-ffp-contract=off`, double evaluation: docs/BUILD.md there). sqrt, floor, ceil, fabs and fmod are exact everywhere.
  Drawing (render, wrecks, the camera) and the scenario editor keep the library's.
- Sorting: `sim_sort` is a stable merge sort and `sim_bsearch` finds the first equal entry (`base/simsort.h`; qsort and
  bsearch on retail), and every comparator in what decides ends on something unique (a unit's serial).
- No memory address decides anything: tables of units remember their serial (`unit_get_serial`), of attack groups and
  subgroups their id (`attack_group_get_id`, `attack_subgroup_get_id`, per player), and match the address and the id
  both. A heap gives and reuses addresses differently on each system, so a table by address alone took a new unit for
  a dead one on one PC and not on another (and in retail's multiplayer, between two Windows PCs too).
- Text: letters and case by fixed tables (`base/chars.h`: ASCII classes, Windows-1252's case pairs), never the C
  library's locale or Windows's; a personality's text is Windows-1252 on every system.
- Files: a folder is listed sorted, names past ASCII left out (each system spells them in other bytes), and ini files
  are read by the mod's own parser, which follows Windows's rules (`base/os.h`).
- Random numbers: the decisions' generator (`rnd_game`) is seeded from the game's start seed (`game_start_seed`), the
  same on every PC, in single player too; `game_rand` is one series (msvcrt's formula) from that seed on every system.
- A decision (a script's `decide`, priorities, an `on_<situation>()` handler, a field's first value) sees nothing of
  this PC: no local player (`human` is any human's player), no language (`language` is empty, colours and civilizations
  in English), no clock, no LLM key in multiplayer. A line shown on the screen is this PC's alone, so it can't set a
  field; an AI's fields are made at its first step. A number turned into an integer out of range gives x86's result on
  ARM too (`expr.c x_trunc`).

The personalities are the game's synced files (OpenEE64's `ee/EEModSync.h`; `Sync` in `mod.ini`): the host's in
multiplayer, sent to each player as they join, this PC's own otherwise. At every game's start they are mounted where
the mod reads its personalities (`base/os.h` MOUNTED FOLDERS: that folder lists them alone, its disk unread) and read
again, every game (`eeaimod.c game_synced_personalities`, `persona.c persona_reload`: everything made of the old
files goes first, the texts' compiled cache too - `expr.c x_compiled_drop` -, so a PC ends as one that read only
these). `ai_dir` and `folder.link` don't apply there: they are this PC's, and the game's files are the mod's own
folder's. A file left out (`# synced files:` in the log) or a set without the mod's own files is a notice. A
decision can't read `word.*` (this PC's `language.eeai` in its language): a mistake there on every PC alike. A
function called counts as a loop's round towards the limit of rounds without a wait (`expr.c x_step_call`): a
function that calls itself twice at every level ends there instead of holding the game.

A host's files run on every PC, so on OpenEE64 what they can work out is bounded, the same on every PC, a mistake
where a limit is passed (all under `EE_MOD_NATIVE`; the Win32 build is unchanged):

- One count of rounds (1,000,000 without a wait) for everything one evaluation works out: its `{placeholder}`s and
  the functions they call (`struct xctx` `steps`), each item a list is made of, copied or looked at (`x_step_n`,
  `x_step_deep`: `[s, s]`, `contains`, `==` of structs and long texts, a value returned), every unit `units()` looks
  at, a long text filled or looked up.
- 64 MB of values asked for by one evaluation at most (`X_REGION_ASKED`), records inside each other 64 deep at most
  (`X_VALUE_LEVELS`).
- A personality's dict is a field's only (`name = dict<K, V>()` at a class's top; one made in a handler or a function is a
  mistake here, not on the Win32 build - `ageofai_check` doesn't tell it), of 256 entries and texts of 256
  characters at most; a text field holds 4096 characters at most.
- 20000 texts worked out for the game's decisions and handlers (`X_XC_GAME`), counted where first used for them;
  the first 100 handler mistakes of a game are logged.

Still this PC's: the keys of `ageofai\ageofai.ini` that are not on the Mods page ([ai_easy] / [ai_hard], the word
lists, Art of Conquest's keys). The same version ships the same file; a player who edits one plays another AI.
