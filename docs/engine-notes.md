# Engine notes: Empire Earth 1.04 (`Empire Earth.exe`, image base 0x400000)

Verified addresses and layouts that the mod relies on. RTTI class names and source paths are intact in
the exe. Ghidra's function names (`Class::vfN`) come from the vtables. *thiscall* = `this` in ECX; the DLL
hooks them as `__thiscall` too (clang allows it on a C function).

## Loading, threads, globals

- `Low-Level Engine.dll` `LoadLibrary()`s every `*.dll` in the game folder (random-map plugin scan), which is
  how `ageofai.dll` gets in. It pins itself, because the engine may `FreeLibrary()` non-plugins.
- The simulation and AI run on the `RTSPhysics::Main` thread (0x5532FB), not the window thread. The control
  pipe executes commands from the hook on `call [0x8236B0]` (TSThread::Receive) at 0x553348.

| Address | Meaning |
|---|---|
| 0x918374 | player pointers [16], count at 0x9183CC, local player index 0x918E84 |
| 0x9183BC | map: +0x1816FC size (tiles), +0x181724 unit grid (3 tiles), +0x181720 grid (10 tiles) |
| 0x9183C0 | game speed (float, 0.5 to 2.5 in steps of 0.5 by the + and - keys, a new game 1.5; with the mod the keys go 0.25 to 40, above 2.5 by more steps a second and the same steps: voice/chat.c); notify vtable slot 11 of 0x918300 |
| [0x91977C]+0xD0 | game time (ms) |
| 0x918410 | game settings: +0x3E0/+0x3E4 start/end epoch, +0x3F0 unit limit, +0x409 scenario flag (= byte 0x918819) |
| 0x918BF4 | game type: 0 random map, 1 scenario, 2 saved game |
| 0x918EA2 | paused byte; pause action EEAUserPauseGame vtable 0x830E94, queued via 0x66192F on [0x91977C] |
| 0x918CD0 | EECameraControl: look-at +0x78/+0x7C; center via EEACenterCamera ctor 0x560179 + 0x401F3E(x, y) |
| 0x9418A0 | object type data [type] (see Units) |
| 0x918E20 | EEInfluenceTable (see Attacks) |

Game start: 0x52599B(state, setup). The setup has 16 slots of 0x38 bytes (+0 type 1 human/0 computer/4 closed,
+0x20 index, +0x24 color, +0x28 team, +0x2C citizens, +0x34 flags), +0x3A8 map name (UString), +0x3D8 mode
(0 random map, 1 scenario, 2 saved game, 3 editor test, 4 campaign), +0x3E0/+0x3E4 epochs, +0x3E8 map size,
+0x3F8 difficulty. The command line only knows `-loadgame "name.ees"` (parser 0x522A36).

## Players

| Offset | |
|---|---|
| +0x45C | index |
| +0x465 | explore all (no fog) |
| +0x4A8 | EEPlayerStatistics: 31 series at +0x18 + n*0x18 {?, begin, end} of 8-byte samples, latest = 0x55DCD3(n). Series n = Language.dll string 31201+n: 1 buildings lost, 2 buildings destroyed, 3 units killed, 4 units lost, 5 conversions, 6 calamities, 7..11 food, wood, gold, stone, iron, 12 epoch, 13 army, 14 citizens. Add 0x55DBCF(n, d) thiscall(stats). Kills: EEUnit::vf28 0x6172BC (damage) at 0 hit points calls it at 0x617780 on the attacker's player +0x4A8 with 3 (unit) / 2 (building), the dead unit in ESI - not for nature's units or one's own (diplo.c counts kills by pair there; matches the totals exactly). |
| +0x9D4 → +0x4E4 | current epoch (0 = Prehistoric) |
| +0x9E4 + i*4 | diplomacy towards player i: 0 allied, 1 enemy (setter EEPlayer::SetDiplomacy 0x55B8E1(i, stance, 0)) |
| +0xAF0 | int stock[7] (2 food, 3 wood, 4..6 stone, gold, iron) |
| +0xB46 | civilization chosen (civ dialog opens at the civ timer if 0) |
| +0xB50 | vector of resource zones (map-wide, shared by all players) |
| +0xB90 | EECPCivilizationManager (computer players) |
| +0xBA4 | difficulty 0 easy, 1 medium, 2 hard |
| +0xEF4.. | toggles: Angreifen EF4, Aktiv EF9, Cheat EFB, Bauen EFC, Erkunden EFD, Sammeln EFF, Verteidigen F00, Ignorieren F02 |

EEComputerPlayer vtable 0x8264C0: slot 18 AddResource (0x42F783), slot 27 AdjustCost (0x430FBD: price × pct/100 if
Cheat; pct easy +0xD48 int, medium +0xBB4 float, hard +0xD4C int). Update 0x43F91A (called at 0x42F3CD).

AI settings table `dbcpbehavior.dat`: 56-byte records at 0x8CFA80 + r*0x38 (+0x10 val1, +0x1C val2, +0x30 fval),
copied into player fields by 0x431697:

| Field | Meaning |
|---|---|
| +0xD2C/+0xD28 | first attack min/max (minutes) |
| +0xD00/+0xCFC | interval between attacks |
| +0xD30/+0xD34/+0xD38 | attack group % easy/medium/hard |
| +0xCD8/+0xCDC/+0xCE0 | instant attack chance on contact / for resources / revenge |
| +0xED8 | next attack time, scheduled by 0x43DD2F |
| +0xEF5 | the AI's first update done (0x43F91A schedules everything once, then sets it) |
| +0xF05 | first attack done: set when 0x43DD2F draws the next attack from the interval (airports wait for it) |
| +0xD5C/+0xD58 | epoch timer min/max (SetNextEpochAdvanceTime 0x46DE8C draws random(+0xD5C, +0xD58)) |

**Scenario bug:** the scenario branch of the game start sets 0x918819. Several AI routines (attack timing 0x431141,
0x472427, 0x49400D, ...) then skip their planning. The mod clears the byte only while EEComputerPlayer::Update runs.

## Computer player managers

EECPCivilizationManager `cm` = player+0xB90 (Update 0x46E2C7):
- +0x38 resource manager, +0x3C build manager (Update 0x468540), +0x40 research manager (0x486A74),
  +0x44 unit manager (Update 0x490AD6, training 0x49014F(req{type, count}, &trained), 5 call sites).
- Unit manager: 14 request lists (deques at +0xC + i*0x14, 16-byte entries {type, count, ..}), +0x13C units in
  production. Room for new units = cap (EEComputerPlayer vf31: own cap +0xCCC unless Ignorieren, else game
  unit limit [0x9183D4] + player +0xB1C/+0xB20) - in production - population (0x556E11). 0x49014F adds the
  requested count to +0x13C even when the building queue (0x5E8908, which re-checks affordability) refuses
  the unit; finished units (0x4905DF) and cancelled requests (0x48EB80) subtract. Anything that makes 0x5E8908
  refuse after the unit manager's own check (vf 0x80) leaks room until the AI trains nothing.
- AI requests include untrainable campaign heroes (e.g. 611 Golden Hind, 196 Court Jester, 33 Grigor II); they
  just fail (no producing building), and cost nothing.
- Unit price: object data +0x4E0 = tech id -> tech 0x4019A1(tech tree player+0x9D4, id) -> +8 data, costs +0x24..
  (food..iron); the object data itself has no prices at +0x24.
- +0x58 next epoch attempt time, +0x76 epoch requirement pending; AttemptEpochAdvance 0x46C966.
- Epoch techs: tech tree +8 + epoch*0x54 → +8 data: costs +0x24.. (food..iron), +0x40 needed / +0x48 researched
  requirement techs. Stone Age 850 food; Copper Age 750 food, 400 gold, 400 iron. Farms and granaries arrive in
  the Copper Age (epoch 2).
- **Epoch requirements** (2 per epoch in the suites): "new things" of the current epoch - EETechTree::vf4 (0x5BC4B6,
  a tech finished) calls 0x5BD9B8, which counts +0x48 of the next epoch's record for techs whose data +0x7D is set.
  Objects are techs too: data +0x7C set = a unit or building (type +0x6C), counted the first time it is made.
  - The AI's request 0x4860D6 thiscall(research manager cm+0x40, count): collects the candidates of all epochs up
    to the current one (0x5BBAF5 thiscall(tech tree, epoch, vector*); vector {?, begin, end, cap}, freed by
    0x61ABEC) with +0x7D/+0x7C set, +0x48 not 4/6, type not 0x23/0x29-0x2B/0x34 (Town Center, Capitol, Settlement,
    Granary), first those it can make now (0x485C8F), sorted (0x486C7F); then techs -> 0x485F57, units -> unit
    manager 0x48FB70(type, 1, 0, 0), buildings -> 0x46802D(type, ?, 0). Nothing makeable: falls back to every
    candidate; no candidate at all: credits the count itself (0x5BD9B8 x count).
  - The fallback picked the editor's decoration ("x Statue - Olmec" 400, "x Statue - Moai" 402; object name at
    object data +0x1C, "x " = decoration, "b  " = building): unplaceable, the request stayed pending for minutes.

EECPResourceManager `rm` (cm+0x38): +0xA4 7 unit lists (stride 0x14, count +0x10), +0x134 demand[7],
+0x150 targets[7]. Update 0x48D263: ComputeTargets 0x48D0A2 every 5 s, AssignCitizens 0x48A554 every 10 s.
- Food search 0x48BBA8.
- Mines 0x48C204.
- Leftover citizens 0x48A1AE: any free mine anywhere, which is the cause of citizens walking into enemy towers.
- Resource site (EEUnit): +0x38 type, +0x40 amount, +0x1C/+0x20 tile, +0x2C type data (+0x4B8 type id; 0x37 = forage).
- Gatherers per site: 0x52E5F7 on 0x918300, cap = table 0x917BB0 entry 0x16 (6).
- Enemy near: 0x4660B9 on the build manager. Region: 0x425F9F(0x917BC8, pos, 2).

## Units

Unit grid [[0x9183BC]+0x181724]: +4 cells of 16 bytes {?, begin, end, cap} holding `EEUnit*`, +8 cell size (3),
+0x10/+0x14 cells per axis. Big buildings appear in several cells.

| EEUnit | |
|---|---|
| +0x14 → +0xC | uint16 per player, low byte != 0 = seen by that player (0x404A8A) |
| +0x18 | owner player |
| +0x1C/+0x20 | tile x/y (int) |
| +0x2C | type data |
| +0x34 | live stats: +0x9C range, +0xD8 attack (floats) |
| +0x60 | unit id (lookup 0x4111F6) |

Type data (0x9418A0[type]): +0x4B4 class_id (2 building, 29 fortress, 5/6 units: the type data's class, CLS_), +0x4B8 type id, +0x420 range,
+0x460 line of sight, +0x510 attack, +0x55C hit points, +0x540 influence. Type names: `local/games/ee/data/db/converteroutput.log`.
Guard towers 47, 461..466; AA 145/147; town center 35; house 37; citizen 32.

Unit list (all units, projectiles and the PathPoint markers 223 of attack routes, sorted by tile x): unit +8 -> node
{next, prev} (8 bytes, new/delete), +0x2B mIsValid; the head is the RTSDummyUnit at 0x918314 (+4 = first). Unlink
0x628E29, insert after 0x628D34 (thiscall, the unit after which); a move re-sorts it (0x616F9D -> 0x5310B3), range
searches walk it both ways (0x62FE01). EEComplexUnit objects (0x348 bytes) come from a pool at 0x9413B0 (0x5F21F1
take, vf13 0x5ED71E release: vf12 -> 0x628BC6 deletes the node, asserting only through ESVerify that mIsValid is
0). Reset 0x628CDD (node pointer 0, mIsValid 0) on every reuse. Units are reference counted (+4, release 0x4FCAD3:
above 1 down by one, else vf13). Around the attack call-off (0x43033E, at the mod's safe point) the game frees a
subgroup's PathPoints still linked with mIsValid 0 and releases units already back in the pool (from 0x482028 and the
world's deferred deletions 0x53066A) - the memory handed out twice, the list loops (endless 0x5310B3/0x62FE01) or
breaks (crashes 0x628D6F, 0x53110D, 0x531131); guarded in attack.c (unit_node_free, hook_unit_release).
Another way in (2026-11-12, massed bombing of the strong anti-air's guns going up): a dying citizen's cleanup
(EEComplexUnit vf1 0x5E91C3, its held units at +0x58, count +0x68) gave the building back while builders' orders still
held it, and each order's end (EEUGBuildRepair's destructor 0x60BC04) released it again - with the count at 1, which
the last release leaves (0x4FCAD3 calls vf13 without counting down). The guard skips a release of memory back in the
pool (+0x2A set, no node) at any count since; 32 raid games after it, none broke (3 such releases caught).
The pool is a stack (the memory given back last is handed out next); +0x2A is set by vf12 and cleared on reuse, so it
marks a unit back in the pool. Where the stale units came from (2026-10-22): an attack subgroup's waiting units (queue
at subgroup +0x188, each entry holding a reference) are taken in by vf85 (0x45BD56; air 0x4426CC): front into EDI, pop
0x482028 (releases the queue's reference), then a member record for EDI (0x455331 -> record ctor 0x461551: record
+0x44 the unit, count + 1; the record's destructor 0x461712 releases it). A unit that died while waiting was held by
the queue alone: the pop freed it and the record was made for the pooled memory (count 1, +0x2A set). The call-off's
vf26 (0x45B4FB: per member one more reference, the record's release, its own release) then gave it to the pool a
second time - the guard above misses that (its count is 1, not 0). Fixed in dll/engine/asg_queue.c: a unit back in
the pool after the pop is not made a member. The call-off itself (0x454B90 per subgroup: vf71 send home, 0x455C90,
vf26 members and route released, vf12, the group's reference) frees nothing twice on its own.

A unit's tile changes through 0x616F9D (thiscall(unit, x, y, link), 10 calls; spec EEComplexUnit.set_tile): its map cell by y * size + x (map +0x1816D4; none past the square, no crash there), then - link set, x changed - EEWorld vf5 0x5310B3 places it again in the world's x-sorted unit list, walking from its old neighbours by its tile x; an x past every unit's ends it at the last one. A unit out of the list (its node {NULL, NULL}) has no neighbours to start from: the link 0x628D34 gets NULL and reads NULL+8 at 0x628D6F (the address of the double-freed unit above, by another way) - seen 2026-12-20 as an AI let soldiers out of a Fortress, dll/engine/offmap.c links such a unit in again first and tells it (`# notice:`). The player's game, 594.7 min: a holder letting its units out (EEUCTransport vf64 0x60A2ED -> 0x5EEAE8 -> the placing 0x5F043B -> 0x616F9D); not reproduced in three replays. dll/engine/offmap.c: a tile off the map (not (-10000, -10000), the game's own for a unit taken off it) is the nearest on it, the unit's position too, logged with the caller (tests/probes/offmap.eeai, the pipe's `offmap x y`).

### Ranged attacks and projectiles (dll/engine/aim.c)

- Firing: 0x61E11C (attacker class, thiscall(unit)). Aim point from 0x633413 (cdecl: attacker, &target out,
  float aim[3], 0): the target's model hit offset (type vf21 +0x26C) or its tile centre and tile height. With a
  projectile class (attacker class +0x3FC) 0x62028B / 0x623A53 create the projectile, turn it to the aim point
  and call projectile class vf42 (EEUCProjectile 0x607E2B). Without one the damage is applied directly
  (0x61DE61). The projectile itself also runs 0x61E11C when it arrives (half the calls).
- Arc: 0x62CBB3 (cdecl: attacker, attacker type, from[3], to[3], &pitch) - speed type +0xC0, gravity
  [[type+0x60]+0x3FC]+0x438; low arc unless class +0x5E9 (or type +0x15C, unit +0x342, unit +0x260 == 8); returns 0
  out of reach, then 45 degrees. EEPMProjectile::vf1 0x550695 flies that arc from the launch point +0x10C..
  (heading +0x188, pitch +0x18C, elapsed ms +0x28C) with no steering. The high solution (spec unit_type.high_arc,
  `stats types P` shows it): only 7 types in 1.04 - Catapult 104, Bombard 187, Artillery 143, Colossus Artillery
  101, Trench Mortar 152, Heavy Mortar 219, 88mm AA Gun 145; archers, trebuchets and the catapult ship aim low.
  The other way to the high arc - a wall in the way (the player 2026-11-07: "they first try a shot in a flat arc, if
  that hits a wall they switch to a high arc for their next shots; they don't switch back, even if the obstacle is
  cleared"): a projectile that hits an object of unit group 0x2A (0x61F6A4) sets its shooter's alt_attack (unit
  +0x342); with the stats' flag +0x15C the shooter then fires with animation 8, the high arc and 1.5 x its reload, its
  splash skipping victims - until a new goal (assign_goal 0x5F05BD clears it), the wall gone or not. The longbows over
  a wall below: 272 damage against 414 in the open, 0.66.
- Walls and fire (the player 2026-11-07: archers and siege fire over a wall, ships don't - a wall at the water's edge
  protects the economy against ships). Measured, Continental 101 epoch 5, 2 minutes a phase: a galleon or a catapult
  ship 4 tiles off a coast walled on its last land tile never attacks the houses 2 tiles behind the wall (no attack
  goal at all; the wall untouched too) - without the wall they raze them (tests/probes/wall_ships.eeai). It is the
  ship's target choice, not the flight: the catapult ship's arc would clear the wall. Land units outside a closed box
  of wall hit the houses inside: longbows 272 damage (open 414), catapults all three razed (open the same;
  tests/probes/wall_archers.eeai).
  The rule, from the game's data (so AoC's and modded types fit): a unit fires over a wall when its type has
  high_arc (+0x5E9, AoC +0x2E5) or its stats have lob (+0x15C, AoC +0x164); every other shooter is stopped by one -
  the AI's target choice (EECPAttackSubGroupUnit::vf4 0x4620DF) asks line_of_fire_game (0x637F5A, AoC 0x64DF23;
  from a tile 0x637D65 / 0x64DD2E) only for those and drops a target when another object stands on the line (why
  the ships never shot), and their shots meet the wall's box in flight (0x61F6A4: a wall passed only by a shooter
  with lob in its alt_attack). In 1.04 and AoC alike (`stats types P`, P1 in the Middle Ages): lob - Simple Bowman
  10, Cavalry Archer 11, Chariot Archer 12, Composite Bow 15, Long Bow 17, Pilum 96, Trebuchet 105, Slinger 207;
  high_arc - the 7 above; neither - the Crossbow 16, every ship and gun. Not yet tried: a wall inland of the
  shore, a target on the wall's own tile.
  `lob_each_shot` (engine/lob.c, the player's idea: look before every shot): at the start of each attack
  (EEUGAttackUnit::tick in state 2001, where the game picks animation 8 or 0 by alt_attack - AoC through 0x63C9D9,
  the same test) a lob unit gets alt_attack from line_of_fire_game: a wall in the way (its 0x637C09 takes only
  objects with is_wall, taller than the line from the launch height to the hit height) - lob, else flat. The byte
  keeps a hold count too (2 our lob, 3.. lobs held after the game's 1); the game only tests it for 0. tests/probes/
  wall_lob.eeai: over the box both ways the same (144 / 142 damage a minute, every shot lobbed - with the fix from
  the first one); the box's near side removed: 104 of 107 shots flat, 216 damage against 144 (AoC 261 / 186).
- Hit: on the target's footprint (tiles +0x1C/+0x20, size class +0x58C); EEUCProjectile vf55 0x6078F9 is
  mostly the miss path (it came down beside the target). Missiles (EEUCMissile 0x832E90, torpedoes 0x832CC0)
  steer on their own.
- Missiles: EEPMMissile::vf1 0x54E67D climbs while +0x28C (ms, counted down by vf45) > 0, then 0x54E790 steers
  every step towards 0x633413's point (call 0x54E850): turn rate type +0xB4, speed +0x238 -> top +0xAC (accel
  +0xA8), slower the more it turns. Hit: EEUCMissile vf55 0x605C01, squared distance <= 2.25 (0x831860); no fuel,
  it flies until it hits or meets the ground. Launch: EEUCMissile vf42 0x606109 thiscall(class, missile, aim)
  ret 8 (slot 42 always gets the aim; the missile ignores it). AA missile tower 147: missiles ~2.5 tiles/s;
  aircraft ~1.05.
- Damage (0x61DE61): attack = per-player type (thiscall 0x492969 on player +0x874, type id) +0xD8; x table
  0x8D2050[attacker class +0x4C0 + target class +0x4C0 x 6] x bonus 0x4D5F2C (thiscall on 0x917DE0: class +0x4C8,
  target class, both player indices +0x45C; ret 0x10); minus armour (target stats +0xE0 + attack class x 4); x the
  height factor 0x61E500 (land/building attackers only); rounded, at least 1; hit points -> target vf 0x70.
  Classes (type +0x4C0, also the armour index): 0 shock, 1 arrow, 2 pierce, 3 gun, 4 laser, 5 missile (the class
  attribute names 29120..). The table 0x8D2050 is filled at load; in 1.04 it is 1 everywhere but 1.5 for pierce at
  shock, shock at arrow and arrow at pierce. The hit factor carries the type bonuses (reference save: artillery 143
  at a WW1 tower x3, the tower at artillery x0.12, a Mk V at machine gunners x2, machine gunner at machine gunner
  x2.1). Stats record (per player and type, 0x492969 on player +0x874): +0xD8 attack, +0xE0.. armour (floats),
  +0x138 reload ms and +0x144 max hp (ints), +0x9C range, +0xA0 area. dll/ai/stats.c computes it (`stats` command).
  In fights a shot takes the reload plus about 2 s (duels, scripts/test/duels.sh: machine gunners with a 1 s reload
  fired every 3.3-5.1 s, Mk V tanks with 4 s every 4.6-7.1 s).
- Area damage (0x61DAE6, stats +0xA0 = radius in tiles): every unit within the radius of the hit (the tiles around,
  0x4039AC; alive, 0x631A09) takes the same formula as the target - full damage, no fall-off; own units only with the
  attacker type's +0x494 (friendly-fire factor) > 0. Artillery 143 has 1.7-1.96: a shell into a clump of machine
  gunners hits about three.
- Range per player: stats +0x9C (upgrades: machine gunners 6 on a fresh map, 7.2-8 on the reference save; a WW1
  tower 7), minimum range type +0x41C (artillery 143: 3), speed stats +0xAC (tiles/s; 0 for buildings).
- Fire calls (0x61E11C thiscall(class, unit)): 0x606067, 0x607D79 (attack actions), 0x60ABB0 (EEUGAttackGround),
  0x60B33C (EEUGAttackUnit).
- Math imports of the game's own DLL: UMCos 0x823304, UMArcTan2 0x82325C (cdecl). msvcrt rand 0x824648, srand
  0x824644.
- Unit movement: +0x238 current speed (tiles/s, 0 standing, set by 0x54A55B), +0x21C the same clamped to
  the type's minimum; facing = matrix +0x130 local y axis (+0x134, +0x144). +0x118/+0x11C is a waypoint, not
  the previous position.
- A unit's top speed, acceleration and turning come through getters on the unit (thiscall): 0x46123F max velocity
  (42 calls: every movement model - EEPhysicsModel, Land, Naval, Submerged, Helicopter, Airplane, SeaAnimal - and
  4 others), 0x54A4CA +0xA8, 0x54A4E7 +0xB4, 0x54A504 +0xB0 of its stats record (+0x34). With a group (unit +0x1C8,
  an EEActiveGroup) whose +0xB6 is set they return the group's +0x70 / +0x7C / +0x88 / +0x94 instead: vf19 0x5DCE49
  sets them to the members' average, at most the slowest one's x the settings table's 0x31 (so the slow ships go
  faster than their own speed, the fast ones slower). +0xB6 is set by the group's hand-out 0x5DD436 from the move
  goal's +5 == 1 and +0x33 - the move message's +0x1F (EEMPathTo, 0x4B9D7B; a plain click sends 0). Measured
  (tests/probes/fleet_move_together.eeai, 2026-10-24): one speed for all, but the arrivals are as spread as without
  (the last 184-214 s against 171-230 s): the blocking, not the speeds, keeps the fleet apart. A per-unit speed is
  a hook of 0x46123F's calls (patch_all_calls).

### Routes (dll/game/api/path.c, dll/engine/shiproute.c; 2026-10-24)

- **Waypoints:** a std::deque of 20-byte points at unit +0x7C (+0x80 block map, +0x84 map size, +0x88 the front's
  index, +0x8C the count left; 0xCC points a block): {x, y, z, the path's length there +0xC, at the one before +0x10}.
  The front is the current one, the last the destination. 0x5E8BAC thiscall(unit, float pt[3], mode) adds one at the
  end (mode 1 keeps a point on the map's edge lines, 0 drops it), 0x5EC69D reads the front (every movement model
  steers to it each tick; nothing to do without one), 0x5EDCF4 pops it (GetNextMoveWaypoint, EEUnitClass::vf50
  0x620C31), 0x5E9770 clears them. Arrival (unit +0x33F, EEUnitClass::vf34 0x6213D8): an intermediate point within the
  type's +0x474 AND the unit on the point's own tile; the last one within 0.05.
- **The request:** PrepareToMove (8000, EEUnitClass::vf52 0x6222A8) clears the waypoints, asks the goal (unit +0x1F0,
  vtable slot 2) for its target and calls 0x4A1AFF thiscall(path manager 0x917D00, unit, from tile, to tile, sync,
  node limit, use sectors, ctx; ret 0x1C - AoC 0x4A6E88 has an 8th argument). The manager (ticked at 0x546D56) runs a
  tile A* in the 8 directions (EEAIAStarMachine, expansion 0x4A5428) at once or queued in slices (about 32 nodes a
  step for the whole queue), then refines the first 10 points in a +-26-tile box (0x4A2B29) and writes the result
  through 0x5EE4E6. In an empty game and in a busy one (3 AIs, 115 soldiers re-routing every 15 s) a ship's piece
  came within one step: the queue doesn't stop ships.
- **The pieces:** a long order becomes a chain of auto-waypoint goals (EEUGLocation, +0x32 set) at the centres of the
  map's sectors (7-21 tiles by map size), made by 0x4A26E3 after a sector search. For a group's move the search is
  EEActiveGroup::vf16's (0x5DB4B8): for each cluster of its units group_sector_route 0x5F670A (call 0x5DB5C8) -
  not the request's own sector flag. The next leg is asked for when [0x917DC8] waypoints are left (8-18 by map size;
  10 on a small map; ShouldMoveToNextAutoWaypoint 0x5F0844). Each leg is its own 8-direction A*, so the legs alternate
  (tests/probes/ship_long.eeai: 45, 0, 45, 0 ... degrees, 12-21% longer than straight).
- **Which tiles:** the search's test 0x41D36A: not on the map diamond's edge lines (map +0x1816EC / +0x1816F0 for x +
  y, +0x1816F4 for y - x and x - y), the type's byte +0x5D6 + the tile's kind (+4) set, and every object on the tile
  (+8: nodes {object +4, next +8}) answering its vtable slot 18 (thiscall(object, unit)) true. No unit size anywhere.
  Ships add the sea modifier: the naval movement's step test (EEPMNaval::vf21 0x550300) refuses a tile whose signed
  byte +0x14 is below 0 unless the ship's +0x2E0 is 0, or above 0 when it is 3 (a guess: shallows and draught; AoC
  the ship's +0x2E4). A route over such a tile is refused at its edge (the ship slid along x = 53.025 for 10 s), then
  RepathAroundObstacle (entered on unit +0x20C or 3-5 s standing) rebuilds the list a few points ahead and drops the
  rest - with sparse points it dropped the destination. A ship's formation size +0x470 (dreadnought 4, cruiser 3;
  AoC +0x174) and its collision sphere +0x474 play no part in the step test: only the tile under its centre counts.
- **Speed in turns** (dll/game/api/movement.c): a movement model's tick (EEPMNaval::vf1 0x54EB00) reads the front
  waypoint (0x5EC69D), turns (vtable +0x1C) and sets the speed from EEPhysicsModel::vf8 0x54858E, which asks
  vf9 0x548645 (unit, distance, angle off the bow in radians): 2 hold, 3 faster (up to 0x46123F's top speed; on the
  last waypoint no faster than the distance), 4 slower (by acceleration x step a tick, 0 below 0.005), else 0. More
  than 45 degrees off (+-pi/4 at 0x82C5C0 / 0x82B668) it is 4 whatever the distance, within it 3 - unless the way
  left (0x5EC655 over the waypoints' lengths) is within the stopping distance. EEPMNaval (vtable 0x82CE30) and
  EEPMSubmergedNaval (0x82CDD4) share vf9 with the land units. A new order more than 45 degrees off: 0.6 -> 0.09 in
  1.7 s, a 100-degree turn 6-7 s, a U-turn 5 s nearly standing (tests/probes/ship_reorder.eeai). Top turn rate
  0x54A4E7 (stats +0xB4, a dreadnought about 0.44 rad/s), acceleration 0x54A4CA (+0xA8). A unit pressed against
  another creeps for ever: see "Collision".
- **Collision** (read from the decompilation 2026-10-24, the marked points checked in game with `fmove watch`,
  tests/probes/ship_collide.eeai):
  - Units never block a tile: lets-pass (EEUnit::vf18 0x6167C7, EEComplexUnit::vf18 0x5EC317) is 1 while type
    +0x600 is 0 - every ship and land unit (dbobjects.dat record +0x37C; buildings 1). The step test, the route
    search and 0x5EFF37's obstacle branch only ever meet buildings, walls and gates. Unit +0x345 is not "moving"
    (a foundation, under construction; 0 for every ship - checked).
  - A unit is on one tile (EEUnitClass::vf33 0x621259 into the list of the tile at unit +0x14; vf37 0x6225D3 out;
    0x616F9D on a tile change, from the position writers 0x5F043B / 0x5F0252, which also zero +0x248).
  - The only unit-unit collision is a contact list (unit +0xC4, count +0xC8 - checked: 0-2 for ships in the probe),
    rebuilt (0x5E8F0E) only on a tile change, from the tiles within the unit's own radius (type +0x474 x scale, unit
    +0x244). Each step (EEUCNaval::vf45 0x60686F -> 0x549F82 the movement mode +0x264 -> vf18 0x549E61, not in mode 2,
    nothing for a ship standing still, not turning and not pushed) vf14 0x5498C4 tests each contact: ships with both
    radii >= 1 by EEPMNaval::vf16 0x54F84C - each ship a line along its heading (no width), a hit when the lines
    cross within 0.75 of both lengths, or headings within 5 degrees with an offset <= 0.75 - else a circle test
    (vf15 0x549179, distance below the mean radius). The smaller ship (or the one whose partner moves on a goal)
    yields: its speed x 0.5, at 0.5 or less 0 and +0x248 += the step; a push velocity +0x230/+0x234 grows (checked:
    1.33, 0.29 after the speed fell 0.1 -> 0). Two ships standing: push 0.001, the partner's +0x320 = now + 5 s.
    Aligned and moving with +0x330 2: the ship drops its waypoints and goes Idle; against one standing, 0x5EFF37 sets
    the obstacle +0x20C.
  - The push moves the ship in EEPMNaval::vf3 0x54F05E ("Collision: Turning Unit"): position + step x push, the
    larger axis clamped to the top speed, under 0.02 ignored, the tile tested only for terrain and buildings, then
    written (0x5F0252) and the push zeroed - after the forward step, with no test against other ships (checked: the
    cruiser 0.09 tiles back in that step).
  - ObstacleDetected (0x61B677): +0x20C set, or +0x248 > 4000 x rnd(0.75..1.25) ms. +0x248 grows by a third of the
    step on every naval step test and is zeroed on every tile change and waypoint pop: a ship that creeps on, or is
    pushed across a tile line, never reaches it (checked: the cruiser's 283 -> 0 -> 283 -> 0 ...). CanIMove (0x1F4C)
    tests the top speed (0x46123F) > 0.1, not the speed, and the sea movement script doesn't use it.
  - So: phasing through - nothing blocks a ship, and line tests miss side-by-side and shallow-angle overlaps, contacts
    only come from tile changes within the mover's radius; jumping back - the push after the step, the speed halved
    per contact per step; stuck - halve, push back, speed up again, the obstacle timer zeroed by each tile change.
  - The models' slot 18 (AoC 19) is the step: EEPMNaval's holds a thunk 0x54CABF (AoC 0x55BE0E; the helicopters'
    too) to the base's 0x549E61, slot 14 likewise a thunk 0x54C191 to vf14; slot 3 the push (EEPMNaval::vf3, AoC
    0x55B9D1). The push moves by push x step x [0x8ABC84] (AoC 0x8C237C: an int, ceil(0x918DEC / 0x8ABC80), at least
    1). The unit's size +0x244 is the type's +0x474 (scale 1 in the probe: dreadnought 3.0, carrier 3.2, frigate 2.5,
    transport 2.3, cruiser 1.95, U-boat 1.5); +0x470 is larger (4, 5, 3, 4.5, 3, 2.5). `ship_collide`
    (dll/engine/collide.c) replaces the ships' slot 18: hulls as capsules (the size long, 0.35 of it wide) found
    through the unit grid, half the overlap undone a step by the push, shared by size with a moving partner, nudging a
    standing one of the same owner (its push applied at once: a standing ship's own step doesn't run), a ship heading
    into another turned off to starboard. EEPMSubmergedNaval's slot 18 holds the same thunk; its slot 14 (0x551FDC) scans
    the tiles within its size for objects whose class (type +0x4B4) is 10 or 27 - the submarines (Hammerhead and U-boat
    10; warships 4, the carrier 21, transports 18) - so submarines meet only submarines and pass under ships;
    `ship_collide` keeps that (sub against sub, ship against ship). A unit's model is its type's +0x40C (AoC +0x110;
    EEUCNaval::vf45 0x60686F calls the step on it): EEPMLand 0x82CFB0 and EEPMHovercraft 0x82CE8C (AoC 0x8427E8,
    0x8426B8) hold the same slot-18 thunk, their slot 14 the base's test and slot 3 the base's push 0x549A08. Fish
    (res_fish) move on EEPMNaval. The base test passes a partner at work (+0x347, AoC +0x353, on a goal of kind 6 or
    4) unless the unit is at the same work (the goals' +0x38 / +0x3C equal), and a gate (class 0x19) unless it is
    in state 15001. Its circle test (vf15) has a damage branch for a big unit running into a small enemy, only
    while [0x918E7C] & 2 - a counter EEMToggleCollisionDetection (0x4BF54B, a debug message) cycles, 0 in play.
    Land sizes (+0x244): citizen 0.3, infantry 0.5, war elephant 0.65, mechs 0.7, tanks 1.0 - a diameter in the
    circle test. `land_collide`: circles of it, resources left out, a unit at work (on its way
    to it too) and everyone else pass each other, also two at the same work (the game's test stops those: hunters at
    a carcass walled it off). Gatherers standing at their work part (uc_work_apart), within the game's reach: the
    gather goal's ResourceInRange (0xFA9: 0x6111BE, 0x6315B7) wants the distance to the resource's middle (a tree's
    and a mine's: its tile's, they have no position) under 0.71 x (0.071 + the larger of the two sizes, a tree's 1,
    + the citizen's size), a field (type 42) by the tile; beyond it GatherResource goes back to PrepareToMove.
    Builders and repairers part too, each within its own tile: the build goal's RepairSiteInRange (0xFAE, 0x60BC54)
    wants the unit's tile (+0x1C, +0x20) among the building's ring tiles (its type's vf 0x44 lists them); once at
    work (RepairBuilding) the script asks it no more, so the tile is the safe bound, not a need.
    PrepareToMove asks the gather goal's GetDestination (0x60F76D), and that a free place beside the resource
    (0x63286B): of an animal, its meat too, eight points round it (0x63234D), each taken while a living unit stands
    there. None free: the goal's site becomes the citizen's next resource (0x5FF50C) or NULL, and the citizen goes
    idle; a mine or a bush without a free place is kept. meat.c gives the meat back.
- **Circling a waypoint:** the tick steers straight at the front waypoint, with no look further on, and arrival wants
  it within the type's +0x474 on its own tile: a waypoint off to the side within the turning circle (radius v / w)
  can't be hit, the unit overshoots, steers back and circles it. The player's Hammerheads at 5.65 tiles/s (the
  data's 0.65) looped 1.5 times around one and once more at the end. 0x5EDCF4 (thiscall(unit)) pops the front as
  GetNextMoveWaypoint does (it also clears +0x248 and, with [0x941440] set, a tile mark); the deque's element i as
  the game's accessor 0x5E80BE finds it: block (front index + i) / 0xCC, less the map size when past it, then
  (front index + i) % 0xCC x 20 bytes into that block.
- **Steering at another point:** EEPMNaval::vf1 measures the arrival from the front waypoint itself, then turns with
  slot 7 (EEPhysicsModel::vf7 0x5484D9, AoC 0x554A25, the same slot) thiscall(model, unit, float pos[3], float
  target[3], out angle left, out turn rate, out heading, facing; ret 0x1C), whose angle left is the speed decision's
  angle: a hook of slot 7 can steer at any point while the waypoints, the arrival and the obstacle detour stay the
  game's (ship_turns steers at a point sliding along the route).
- **Orders and shift:** a unit's goals live in slots (unit +0x94, a vector of 0x28-byte slots; 0x5F3473 thiscall(unit,
  slot) gives the slot's +4: a deque of goal pointers, +4 block map, +8 its size, +0xC the front's index, +0x10 the
  count, 0x400 a block). Slot 0 holds the orders: the front is the current goal (unit +0x1F0), a shift-click (the move
  message's +0x1E, handed out by 0x5DD436) appends; each runs its own route request when it starts. A move goal's +5
  is 1. The arrival (EEUnitClass::vf34 0x6213D8) takes a leg's end as an in-between point (within the type's +0x474,
  on its tile) when the current order is a move (+5 1, or 10) and slot 0 holds 2 or more, else within 0.05. But the
  speed step (slot 8, EEPhysicsModel::vf8 0x54858E: the decision with the same distance; on the last waypoint no
  faster than the distance) and the decision's stopping distance brake for it as for a stop (a dreadnought 0.6 ->
  0.34 at each queued point), and the hand-over (9000 -> 9006 -> 5001 -> 8000 -> 2015, a step each) slows the unit by
  0.05 a step for the dreadnought (a Hammerhead 5.65 -> 3.9) without the speed step - from where not found yet.
- **The rotation:** the turn step 0x548266 (from vf7 0x5484D9, the tick's +0x1C) keeps a turn rate at unit +0x17C
  and asks slot 11 (0x54880E; thiscall(model, unit, rate, angle left)): 3 the rate up by the turn acceleration
  (0x54A504, stats +0xB0) x the step towards the angle (at most 0x54A4E7's top rate), 4 down towards 0, 2 hold; the
  angle step is then cut at the heading, the rate not. The 2017 decision takes both as sizes, from the rate now, with
  the steps to stop from the type's +0xC8 x the settings' +0x88: it brakes a step late, and a unit turning away is
  let turn on - it swings past the heading and back (a Hammerhead 7.5 -> 0 -> -6.1 degrees at the end of a move).
  AoC rewrote it (EEPhysicsModel::vf12 0x554F56, slot 12 - AoC's model vtables have a slot more before slot 7, its
  speed decision is slot 10): turning away brake; turn faster only when a step on at the higher rate the braking still
  ends within the angle left (`turn_fix`, dll/engine/turns.c). Nine models turn with vf7 and so with slot 11 - ships,
  submarines, helicopters and six others (aircraft, animals ...); two have their own turn (0x550F41, 0x54B132). Some
  hold 0x54880E in slot 10 too: the other axis's turn (EEPhysicsModel::vf6 0x5480A2, rate unit +0x180, its step not
  cut at the target), which AoC kept. Land units and hovercraft turn with vf7 too (EEPMLand::vf1 0x54D7AE calls the
  tick's +0x1C and keeps the rate at +0x17C - an earlier note here said otherwise): a Mark V 17 degrees a step, infantry
  and riders at once (their turn acceleration lets the rate jump to the top), so turn_fix and land_turns reach them.
- **Group moves** (read 2026-10-25): EEMPathTo::vf10 makes up to four EEActiveGroups (one per kind, FUN_005dd18b
  (selection, 0, k)), each handed a location goal at the clicked point (0x614D47; +0x33 the "together" flag) and set
  to 8000; the group's dispatch 0x5DB641 sets its formation's centre (group +0x34, an EEFormation - EEFShortLine
  by default, the selection's or EEMChangeFormation's) to the point and asks it for slots (EEFormation::vf1 0x4D7E0B,
  slot 1 of all 12 formation vtables, AoC 0x4DDDD5; vf2 per kind: EEFLine 0x4D79D9, EEFWedge 0x4D8079, EEFCircle
  0x4D7235): slots of 0x14 bytes {x, y, z, unit, facing}, a line's front row on the centre and the rows behind it,
  every row and column spaced by the group's largest type +0x470 (formation_size, larger than the size: a
  Mark V 1.0 size) x the kind's spacing (ShortLine 1.0, 5 columns; LongLine 10; LooseLine 2.0; Staggered 1.5), an
  empty row every 6th. Then units and slots are paired - the nearest when the target is near the group, else both
  sorted along the move (0x5DFC79); skipped with "together", all sizes below 1 and speed > 0.5 - and each unit gets
  its own EEUGLocation at its slot (0x5DC902) and goes to 8000; nothing recomputes them. Arrival is the unit's own
  (EEUnitClass::vf34: within its size on the target tile, or within 0.05) - nothing waits for the others or looks for
  a free spot. So one big unit spreads the whole army: tests/probes/army_move.eeai's 174 soldiers, riders and tanks
  sent 20 tiles stood half beyond 27 tiles of the click, all within 40, the last in after 108 s. `formations`
  (dll/engine/groupmove.c, default off) lays every formation out again by the units' sizes; the pairing stays the
  game's (that block also prepares the group's route - skipping it, at the je on +0xB6 before it, sent units on
  detours) and each unit's goal is set to its own spot at the goal loop's call (data_goal_call_slot_goal, goal_move_at_game 0x614D47).

## Orders, game end, splash

- Give a unit a goal (as EECPAttackSubGroup::vf57 0x45CBEA): alive (+0x3C > 0, +0x1C != -10000, +0x33B == 0),
  then unit 0x5F05BD(goal, append, 0), 0x5EFCF0(priority), typedata slot 29 (unit). EEUGAttackUnit: new 0x40,
  0x60AD45(attacker, target, 1). EEUGLocation: new 0x38, 0x614CE6(float xy[2], 1, 1, 0, 0.0, 0, 0).
- Game decided: player +0xA30 = 1 won, 2 lost. The end screen pauses the lockstep server (EEServer +0x2D), the
  physics gets ticks without steps.
- Build manager queues (cm+0x3C, +4 + epoch*0x14): 12-byte entries {type, x, y} (0,0 = it picks the place);
  Update 0x468540 every 3 s takes the first buildable entry of epochs 0..current (0x555710(type, 0x20, 0) = tech
  available and affordable), places it with 0x46580A or re-queues it with 0x468C37 (append).
- Training request for the unit manager: {type, count, building (0 = any), area (0)}.
- Loading splash: thread 0x5344FB (class "Loading Game Window"), started at 0x5343F8 (jne 0x534400) before the
  engine loads the DLLs; the stop 0x534433 waits for the thread without a time limit.

## Creating units

- In a running game: EEMHackANewUnit, the game's debug spawner (0x64C561): operator new 0x683718 (0x20 bytes),
  ctor 0x650B3C thiscall(int *type, float xy[2], char player), then lockstep server [0x91984C] slot 6
  (msg, 0xFF). Executed in a coming tick (vf10 0x4B7044): ground height via 0x4C0201, buildings checked against
  the map, then typedata slot 13.
- Typedata ([0x9418A0][type]) slot 13 (+0x34): thiscall(GETransformation *, player, 0, 0) -> object, +8 != 0 on
  success, +0x30 the EEUnit. GETransformation: 4x4 floats, position at +0xC/+0x1C/+0x2C. Called directly from
  outside the editor (z = 0, no further setup) the unit crashes the renderer (unit +0x130).
- Type ids and names: `local/games/ee/data/db/converteroutput.log`. Walls 467-472, gates 294/442-444/454/473, guard towers
  47/461-466.

## Simulation pacing

- RTSPhysics::Main 0x5532FB (simulation thread): each pass waits for a TMTimer event (TSEvent::Wait at
  0x5533C5, period thread+0x54 = 22 ms), takes the write lock and runs up to 2 steps (EEPhysics vf8 0x546C63).
- A step needs a grant: EEPhysics ([0x919774]) +0xB8 steps left. Grants come as "turn" messages (type 0x28,
  +0x10 steps) that EEServer::vf27 0x4C3839 makes from the lockstep server's communications ticks.
- EEServer ([0x91984C]) is a NESynchronousServer (low-level engine.dll): its Send thread (module+0x55D2E) sends a
  tick every SendInterval ms (+0x198, 350) with PTs-per-CT steps (+0x1F9, 15) = ~43 steps a second, the real
  limit even in single player. +0x190 ticks sent, +0x10 ticks processed in physics.
- Step length: EEPhysics vf3 0x5476C1: +0x98 = 1000 * speed / +0x58 (44) ms game time. The game speed only
  makes the steps longer.
- The pace is tuned to the machine: NESynchronousServer::TuneForSlowCPU (Low-Level Engine rva 0x55099, AoC 0x4907E)
  sets steps a second +0x1FB = 1000 / (the clients' measured time x +0x170), held within +0x1B8..+0x1B4 (15..125),
  and from it the steps a tick +0x1F9 = +0x1FB x interval / 1000. Each turn message carries both (+0x10 steps, +0x11
  ms a step); the physics takes the rate from it (0x547243 -> 0x553663: timer period +0x54, +0x58 steps a second) and
  the step length follows - the game runs as fast in real time, in more, shorter steps. The constructor's 120 is tuned
  to 44 before the first tick; in long test games (turbo, 8 at a time) it went to 124 at a moment of its own in each
  run - a different simulation from there (dll/test/autotest.c holds it at 44 in test runs).
- Between steps the loop calls EEPhysics vf7 (Idle, 0x546C3B, AoC 0x55305A): with the free camera on (0x91986C, the
  scenario editor) it drains the turn messages (0x5470B0) under the world's write lock even though no game runs, and
  bumps EEServer +0x10 without checking that the server exists. The quit (EEClearGame 0x535FCC, WinMain's after its loop)
  waits only for +0x2C (running, clear in the editor) before it deletes the server outside the lock: Alt+F4 in the
  editor crashed at 0x5471F8 reading NULL+0x10 (2026-12-26). engine/clear_game.c marks the quit under the lock after
  the call before the delete (0x53603E, the preloader's wait), and its Idle drains only while no quit is marked.

## Network messages

What one PC decides (a player's command, a chat line) goes to every PC as a message (spec/game/messages.cs EEMessage);
what every PC computes alike (the AI, the scenario's triggers, the mod's scripts) needs none. 2026-10-27:
- Sent through the lockstep server (EEServer slot 6, (msg, 0xFF)), a message is exported - vf7 its size, vf6 a buffer
  of it (the game's operator new): the 4-byte header (NEMessage::ExportHeader: +0xB, kind, for_slot, originating slot)
  and its payload - and made again from the bytes on every PC, the sender's too: NEMessage::ConvertMemoryToMessage
  (Low-Level Engine.dll) calls the factory of the kind (the header's second byte) in NEMessage::sConstructors, 256
  of them; the game puts its own (0x4B1B31, a switch over its classes) into kinds 0x41 .. 0xFD at the start
  (0x4B18A8); the DLL's own kinds are below 0x41. Then executed (vf10) at the step it is scheduled for.
- Kinds the game has none of: 0xAB .. 0xFD (AoC's go to 0xAE) - its factory asserts "Undefined message type" for them.
  The mod's own message (dll/game/api/messages.c, kind 0xAF) puts a factory of its own there and a vtable of its own
  (the chat's slots, EEMessage's destructor, its own export, size, import, execute, name). Its vtable slots: 0 the
  scalar deleting destructor, 1 GetIsAvailableToSend, 2 GetCanSendWhilePaused, 3 GetCountsTowardsPlayerInputThrottle,
  4 / 5 Get / SetSendToAllAndWaitMessageID, 6 export, 7 size, 8 import, 9 the same request as another (only the
  load-or-save message's says so), 10 execute, 11 a name for the debug output.
- The sender: every constructor sets the originating slot (+0xA) to 0xFF, the network the sending PC's - a message
  can't name another sender (the chat shows the player of it). In single player it arrives as 0xFE.
- About 512 bytes a turn from one PC (single player, turbo, `modmsg` - the header's 4 bytes counted): 16 + 100 bytes in
  one turn, 480 alone in the next, 64-byte ones 7 a turn; the rest waits for later turns, in order, none lost. Not the
  input throttle (vf3 0 changes nothing). A turn was ~2.56 s of game time apart in turbo.
- The game's own recipients: none in the message - the chat's execute reads its sender's chat mode (player +0x9E0:
  all, allies, enemies, chosen at +0xB2C) on each PC.

## Multiplayer lobby

How a game gets from the menu to a started multiplayer game - what the multiplayer test (dll/test/netgame.c,
docs/testing.md "Multiplayer test games") does by hand, 2026-10-27:
- Host and join are one UI action, EEAJoinOrHostAGame (spec/game/ui.cs; 0x38 bytes, mode +0xC: 0 host, 2 join by
  IP; the player's and the game's name or address). Its Execute checks the names, makes an EEServer (host) or an
  EEClient (join), copies the setup at 0x918EAC into the lobby's (0x91881C), sets 0x918C24 (a multiplayer setup),
  opens the game setup screen (form 0x1A) and sends the server a connection request (kind 0x22). The command line's
  `-hostgame "player" "game"` / `-joinbyip "player" "ip"` queue the same action, but the start then replaces the server
  it made with another client: the game hangs in the menus (both builds).
- The server's connection handler (0x4C26FF, through EEServer vf23 for its own PC, vf27 for the network's) seats a
  player who connects (the host first, from slot 0; a joiner from slot 1): with 0x918C24 set only in a human slot
  (type 1/2) of that player's name - the online lobby names them in advance - else, in a random-map setup, the first
  open slot (type 3); otherwise it refuses (reply code 3). A saved game's setup (game type 2: the test saves leave it
  there) seats only its players, by name. Seated, the slot's record goes to every PC as EEMPlayerInformation (kind
  0x5B) for the slot named in the record's +0x20 - a slot named in advance needs its own number there, or the record
  lands in another slot (0 by default: over the host's). The seats: EEServer +0x21C (a map seat -> network slot,
  0x4C37C4).
- Start (EEUIELEStart::vf1 0x5C9B91, stdcall(form, 0)) refuses fewer than two players, humans of one colour (+0x24,
  text 0x2720) and a human not ready (+0x35, the lobby's Ready box: text 0x2739); at the end it switches the Start
  button off (the form's element table +0xF8, element 10, its vtable slot 26). Then the start message (kind 0x5D:
  seed, the humans) reaches every PC, and each starts from its own copy of the lobby's setup - its own player is the
  slot flagged local (+0x34's low byte); on every PC the host's messages arrive from 0xFE.
- The game's error boxes (0x65C6A9, 87 calls) wait for a click: a headless test logs them (`# error box`).

## Text on surfaces

- DX7Surface (display DLLs, 0x60 bytes): +0x48 IDirectDrawSurface7, +0x54 text HDC, +0x5D text locked. TextLock
  = GetDC (vtable +0x44) into +0x54, TextUnlock = ReleaseDC (+0x68); GetTextDC returns +0x54. Vtable exported
  (??_7DX7Surface@@6B@), slot 0 = the (vector) deleting destructor.
- DX7Rasterizer::Draw(GEText*, GESurface*) / Draw(GEText*, const GERectangle&, GESurface*): SetBkColor,
  SelectObject(font), GetTextExtentPoint32A, ExtTextOutA on that DC; the only GDI text calls of the display DLLs.
  Fonts: CreateFontA in Low-Level Engine and the exe. The game's text goes onto the 3D back buffer (video memory).
- Bitmap fonts: GEFont +0x18 HFONT, +0x24 GEFontBitmap (SetFontBitmap adds a reference). DX7Rasterizer::Draw
  (GEText*, rect, GESurface*) uses GEFontBitmap::Draw (LLE +0x27C12) when the font has one - into the current
  render target, the surface argument is ignored; the variant without a rectangle has no such branch. The
  constructor (LLE +0x2724E, 0x24 bytes; GERasterizer*, GEFont*, screen) draws tmFirstChar..tmLastChar-1 with GDI
  into 256x256 surfaces (CreateNewFontTexture), green channel -> alpha (CreateSurfaceAlpha), one atlas cell per
  character cut out by its advance width; Draw reads characters with movsx (+0x27A46, +0x27C9A). The game makes
  bitmap fonts only for a few UI controls (0x6529C1, 0x652B26).
- With DDrawCompat v0.7.1 every ExtTextOutA on a surface DC leaves a 1472-byte font realization entry in
  gdi32full's width cache (LpkUseGDIWidthCache -> GdiRealizationInfo), never freed (see testing.md).

## Victory and chat

- 0x531913 (called every step from 0x546DE2) decides the game: players without units are resigned, and once only
  one alliance group is left (list at game state +0x9B4, 0x18 bytes per group) its members win (+0xA30 = 1, the
  others 2). Allied to everyone is not enough: two vassals allied to the player but at war with each other keep it
  running. 0x545D2A then sets +0xE6 and the simulation stops for good - there is no playing on after the end screen.
  EEPlayer vtable slot 29 (+0x74) = is human (EEHumanPlayer 0x4B129C returns 1).
- Standard victory: game state +0xB96 (from the settings +0x408 at the game start - the editor's flag). Only with it
  does 0x531913 end the game when one alliance group is left and take out players whose +0xB14 (object count) is
  below 1; without it only scenario triggers or no humans left end a game. The mod's auto_victory=0 clears it and
  sets it back when the player ends the game.
- Chat line from a player: EEMInGameChat::vf10 (0x4B78C7, vtable 0x82936C slot 10), sender = the player whose
  +0x464 equals msg+0xA (0x52E6EF on the game state), text = UWideString at msg+0x10. Every UWideString here keeps a
  narrow char * at +4 despite its name. The chat box (EEUIECESendMessage::vf1 0x5C28D6) checks cheat codes first,
  then sends 0x5C2A2F thiscall(new(0x24), UWideString *) through [0x91984C] vtable +0x18 (message, 0xFF = all).
- Leaving: the menu's Resign (EEUIEMGOEResign::vf1 0x5D0578, confirmed: 0x5D05CC) sends EEMResign (vtable 0x828820
  slot 10, 0x4BB906: the sender resigns, result 2); Exit Game (EEUIEMGOEExitGame::vf1 0x5D0AFB, confirmed: 0x5D0B4F,
  pushed at 0x5D0B2B) disconnects without a result. Both confirmation callbacks are plain cdecl void(void).
- System lines like "Spieler X wurde besiegt!" (0x55BCEA): 0x661E91 thiscall(ui [0x91977C], float colour[3] (white),
  sender UWideString = string 0x7C45 "- SPIEL -", text, ms, 0).

## Saved games

- Every save goes through 0x540ACA cdecl(UString *file, int, int, UString folder by value) -> 0 on success (else the
  error dialog 0x65C6A9); 4 call sites (save dialog EEASaveGame::vf1 0x405000 with file +0xC / folder +0x1C,
  autosave, quicksave, the network save message). The folder is "data\Saved Games\", relative to the game folder.
- The game saves its AI managers itself (EECP*Manager persist functions: build, civilization, research, resource,
  unit, wall). dll/persist.c keeps the mod's own state in <save>.ageofai next to it (only used while the .ees still
  has the size and write time recorded in it; format 2: each block with a layout hash of its definition,
  scripts/build/persist_layout.py -> dll/persist_layout.h at every build - a block of another layout is skipped, a
  format-1 file ignored).
- The exe flags all its sections as data (0xC0000040, copy protection): find code by the section name `.text`.

## Attacks

- **Launch:** 0x46F4FF, when 0x43121E says the attack time has come. It picks an enemy player via the
  intelligence files (EECPIntelligencePlayerFile: +0x44 player, +0x34..+0x40 known area).
- **The intelligence files see everything.** Their update (0x47CBCC, every 30 s; AoC 0x480F9B) walks the other
  player's whole unit list (player +0x450, every unit with hp > 0) - no fog, no explored test: unit types and counts
  (file +0x18, {count, type, family} 12 bytes), strength by domain, bounds, its armies (clusters), gathered resources.
  The unit selector's counter requirement (0x49352A; AoC's AllocateCounterUnits) weighs 3/2/1 the counter families
  (unit type +0x4D0/+0x4D4/+0x4D8) of every type in the target's file: the soldiers the game's attack groups request -
  and so the request lists the mod's army FILL trains from (army.c ap_type) - are counters to what the enemy really
  has, seen or not. Found 2026-11-11 after train_by_need (the mod's pick against what the AI had seen) showed no gain
  over FILL: honest knowledge against the game's full knowledge.
- **Subgroup:** EECPASGLand (vtable 0x826CA8).
  - Slot 80 (0x446CA1) starts a march: the subgroup's position (slot 53) and goal (target struct asg+0x100:
    +4/+8 tile, +0xC unit id, +0x10 kind, 1 = unit, +0x14 player).
  - Slot 94 (0x44BC57) requests the route (0x4A15E7, queued).
  - Slot 97 (0x44BDBF) receives it: waypoints in the deque at asg+0x60 ({x, y, ?}, 0x155 per block, +0x70 count),
    about 10 tiles apart.
  - asg+0x190 own player, asg+0x234/+0x238 current waypoint.
  - Slot 7 (0x446C80 -> EECPAttackSubGroup::vf7 0x459CA3): order one unit to attack a target: new EEUGAttackUnit
    (priority 0x7D4), then a move back to a position (8000).
- **Subgroup unit record:** EECPAttackSubGroupUnit (vtable 0x827844; heroes, priests, prophets, air and sea have
  their own vtables with the same slot 2). +0x44 unit, +0x48 current target, +0x4C subgroup.
  - vf5 0x46286F: pick a target (vf4); if it changed, store it in +0x48 and call the subgroup's slot 7. Returns
    "engaged" (+0x48 != 0); while units are engaged, the march waits.
  - vf4 0x4620DF: scores every enemy in the subgroup's lists (subgroup +0x30/+0x40) with vf2, keeps the best.
  - vf2 0x461854: `float thiscall(info)`, info+4 = the enemy unit; 0.0 = not a target.
  - Units fight enemies on the way this way (enemies waiting next to their towers draw the army in).
- **Attack groups:** combat manager (player +0xB8C) +0x48 = EECPAttackCommander (vtable 0x827530): a deque of
  EECPAttackGroup* at +4 (+8 block map, +0xC map size, +0x10 start, +0x14 count; 0x400 pointers per block), +0x18
  player, +0x1C unit pool. Update 0x4516C6 (round robin, from the combat manager update 0x4720D8).
  - EECPAttackGroup (vtable 0x8275A8, 0x6C bytes): +8/+0xC vector of subgroups, goal struct at +0x28 (target unit
    +0x1C, player +0x20), **+0x48 target player** (chosen once at the launch), +0x6A finished (deleted by 0x45113F).
  - Subgroup goal struct at sg+0xFC: +0x100 location (the target struct above), +0x118 target unit (refcounted,
    0x442246), +0x11C target player, +0x124 mission (7/12 attack the goal unit, 8 go home); +0x18C group, +0x1D0 state
    (0x1776 attack the goal, 0x1777 going home, 3000 combat, 0xBBC retreat).
  - Subgroup state +0x1D0, seen in traces (`asgtrace`): 0 pick the next goal, 1000 empty, 1001 starting, 1004
    forming, 2000 route requested, 2003/2001 marching (2001 between waypoints), 2004 arrived, 3000/3003 combat (the
    march waits while a member is engaged), 4001 air, 6002 waiting at the goal (1 to 3 minutes), 8000 a transport
    loading (EEUGLoadTransport). The state machine (0x4492xx..0x449C93) tests events with vf75 0x44C6DB (codes
    0x3E8.., 0xBC1.., 0xFA0..) and sets the state with vf59.
  - An attack on a player (mission 1) has no target unit or location at the group (+0x44 and +0x28.. are 0): each
    land subgroup walks its own legs - home, coast points, the player's outlying buildings - and waits at each.
    Reference save: P3's subgroups went 74,132 -> 43,114 -> 36,88 -> 44,76 -> home, or east through the
    player's camp to the player's outposts (136,78), where they died; their replacements followed in 3s and 4s.
  - Transports: each AI had one; a transport subgroup (EECPASGSeaTransport) loads (state 8000) for 8+ minutes
    while the land subgroups are elsewhere. Extra transports ordered through the unit manager are taken at once
    (spawned ones are not) and wait the same way.
  - Members chase enemy aircraft like any enemy (0x461854 scores them): AA tanks of an attack group ran after the
    player's planes over their own town and the group stayed in combat; `attack_ignore_air` drops aircraft out of
    reach.
  - EECPASGLand slot 90 (0x4491DD) is its update(now) (state machine, +0x1A4 next update time); skipping it leaves
    the members to whoever orders them (dll/ai/landing.c hook_asg_land_update: the landing's subgroups).
- **Continents:** EEAIContinentManager, a global object at 0x917BC8. 0x425F16 thiscall(mgr, int pt[2]) -> the
  area at a tile (vtable 0x825FB8); 0x425F9F thiscall(mgr, int pt[2], kind) -> its +0x84 (kind 1: ocean id) or +0x86
  (kind 2: land continent id), 16 bits. Some areas have neither (the player's camp on the reference save).
- **Visibility:** unit +0x14 -> +0xC: uint16 per vision slot (player +0x45C, = the player index), low byte = how many
  of that player's (and allies' - shared vision) units see it now (0x404A8A; +0x465 explore all). Reference save: every
  unit of the human player P1 carries 1 in the AIs' slots (and its own) everywhere and always - a lone rifleman spawned
  at the map edge, 17 tiles from any unit, stayed at 1 for 3 minutes; AI units seeing it add to that (1 -> 4 as they
  came). An AI unit in the same spot: 0 in P1's slot. So the AIs see all of P1's units; seen_by (low byte != 0) is
  always true for them. Lone units count themselves twice (2 in their own slot).
- **Bridgehead towers:** 0x62EF8A cdecl(player, type, x, y) lays the foundation anywhere it is told (the caller checks
  the spot: 0x46528A in the build manager; the landing checks 5x5 tiles of land and a free 3x3) and pays; builders get
  EEUGBuildRepair (new 0x5C, 0x60BAD0(goal, player, building, 0)) through 0x5F05BD and priority 0x1F51. Can it
  build and pay a type: 0x555710 thiscall(player, type, 0x20, 0).
- **Calling attacks off crashed** (0x43033E -> 0x46FD01): each unit of the attack is handed back and offered to the
  attack groups at once (0x483ADE -> 0x4824BF -> 0x450E07 -> 0x453E10), including groups the same call-off has just
  freed - a jump to 0. Reproducible on the reference save (P2's call-off at 86.6 min, with or without landings or
  honest_vision); the mod's call-offs now skip that offer (g_in_calloff): groups 5 -> 0 and 15 -> 0, no crash.
- **Idle loaded transports are unloaded** by the game's unit code (0x483E10: cargo, no order or a finished one,
  0x42C49A at 0x483E24 finds land next to it -> EEUGUnloadTransport at its own tile). A landing's transports are
  excluded (hook at 0x483E24) and wait on open water, so are those with the citizens of an AI without a town. Another unload source: 0x445AAD (attack subgroup code).
- **Building types** (local/games/ee/data/db/converteroutput.log, "Object(value):N ... Name:b  ..."): Barracks 34, Town Center 35, Dock 36,
  House 37, Temple 39, Capitol 41, Settlement 43, Archery Range 54, University 60, Hospital 62, Siege Factory 63,
  Stable 64, Navy Yard 65, Airport 66, Tank Factory 68, Cyber Factory 69, Fortress 672; towers 47, 461-466.
- **Unit fields named** (the game's out-of-sync dump EEComplexUnit::vf17 0x5EB579 prints them; type = unit +0x2C,
  stats = unit +0x34, physics = unit +0x30): type +0x50C base reload time (int, ms: machine gun 1000, tower and
  tank 4000, artillery 12000, aircraft 500 - the measured time between shots matches), +0x510 base attack, +0x55C
  base hit points, +0x420 base range, +0x41C min range, +0x424 area effect, +0x438 base accel, +0x448 turret max
  angular velocity, +0x4C8 ammo type (the hit table's weapon kind), +0x4BC combat reaction, +0x514 work rate, +0x554
  repair rate, +0x574 healing points, +0x570 carry amount, +0x53C max objects carried, +0x534 flight time, +0x588
  missile delay time, +0x5A0 ammunition, +0x5FC fire while moving, +0x5FF build on elevation, +0x60A/+0x60B convert
  buildings/priests, +0x470 formation size, +0x474 collision sphere; stats +0xA4 LOS, +0xAC max velocity, +0xB0 angular accel,
  +0xB4 max angular velocity, +0x8C convert %/s; physics +0x238 velocity, +0x2E4 ammunition, +0x28C flight time,
  +0x278 crew hit points, +0x210 cruise altitude.
- **Reload in play:** the stats record (unit +0x34) is the player's own record of the type (= 0x492969 on player
  +0x874); its +0x138 (int, ms) is the reload in use - starts as type +0x50C, the scenario editor's class attribute
  "reload time" (set/add/sub, whole ms) changes it (reloadtime.scn: class+1 12000 -> 12001). After a shot the unit's
  counter +0x2A0 is set from it (0x60AB08 and others); +0x2A0 is what counts down to the next shot (+0x2FC is the
  time an animation has been paused, with the flag +0x337: EEUnitClass::vf47 adds to it, 0x5EFD6D clears it). The unit attribute
  "reload time +" (set/add %) changes the unit's own +0x2A0: unit=1000% 1120 -> 117790 (about 10 x the class 12000),
  the artillery then fired less than 4 times in 84 s instead of every 12.3 s; small changes (+1, =10) show nothing.
  The game refills +0x2A0 from the class value (spawn, some attack states).
- **Who can hit whom:** 0x4D5F2C thiscall on 0x917DE0 (weapon kind = attacker type +0x4C8, target type, attacker
  player index, target player index) -> the factor from the table 0x8D200C [target family = type +0x4C4][weapon kind]
  (variants 0x8D2008/0x8D2010 by game mode); 0 = it cannot hit (the AI's attack subgroups test `!= 0`, 0x4504FD).
  Frigates (kind 1) hit submarines and ships, not aircraft; cruisers and fighters (12) and AA (7) only aircraft;
  battleships (34) not submarines; towers (44) hit submarines. Type +0x4C0 (the damage table's class) is 5 for
  almost every type.
- **Subgroup orders:** vf57 thiscall(sg, unit, goal, 0, priority) gives a member an order (0x45CBEA, air 0x442AD8;
  returns 0 = refused, the caller deletes the goal). The transport subgroup's event handler 0x445A0F (second vtable)
  gives its transports unload orders (0x445AAD) even while its update is skipped.
- **Transport capacity:** the type's +0x54C (int): 313 and 110 hold 10, 111 12, 112-114 14 (0 for soldiers; a 110
  given 53 soldiers to load held 10).
- **Transports:** load: `new(0x68)`, 0x61487F thiscall(goal, transport, std::vector<EEUnit*> *passengers (MSVC6:
  alloc, first, last, end - sorted in place), 1) = EEUGLoadTransport (vtable 0x831DC0) for the transport; each
  passenger gets the goal's vf4 product (the AI: 0x44AF68). Unload: `new(0x40)`, 0x615A1F thiscall(goal, transport,
  int x, int y, flag) = EEUGUnloadTransport (0x831F5C; the AI passes 1, the player's command EEMUnloadTransport 0);
  with cargo aboard the ctor asks the transport class (vf57) for its unload point (+0x34/+0x38). Aboard: unit
  tile -10000. A landing site on another continent (an island in the bay) strands the troops; on some coast
  stretches the unload ends at once (transport idle, cargo aboard) - other spots nearby work. The goal: +0x24/+0x2C
  water points (the transport goes there), +0x34 unload point, +0x3C reach squared (type +0x4AC, 4 tiles for 113);
  arrived (event 0x2EE2, 0x615FC4): more than reach from the point, or the unload itself (0x6092F3) failing - no room,
  another transport's soldiers just put there - ends it, soldiers aboard. 0x42E347 thiscall(transport): number aboard.
- Sea subgroups: EECPASGSea vtable 0x826F10 (slot 90 update 0x44ED11), EECPASGSeaTransport 0x8270F8 (slot 90
  0x44FB92; its second vtable 0x8272E4 at +484). Docks: type 36; transports 313/110/111/112/113/114 by epoch;
  fishing boats 108/109/365/211/332.
  - Nothing re-checks the stance of the target player: units only fight enemies (0x461854, vf112), but the goal
    stays until the target unit is dead - after peace the army keeps marching on the new ally. New launches
    (0x46F4FF) only pick enemies.
  - **Calling attacks off:** EEComputerPlayer::vf22 (0x43033E) thiscall(player, target EEPlayer*, 1) -> 0x46FD01
    (combat manager) -> 0x4510F2 (commander): every group aimed at that player orders its units home, releases them
    to the pool and is deleted (0x454B90). Flag 0 (the only use in the game: the scenario stance trigger 0x5AD29B
    after 0x52D5D7) only freezes the units. Deletes subgroups - never call it from a subgroup/commander callback.
    dll/ai/diplo.c queues it for the safe point between simulation steps.
- **EEUGAttackUnit** (vtable 0x831968, ctor 0x60AD45(attacker, target, ?), 0x40 bytes): +0x2C attacker,
  +0x30 target unit, +0x34/+0x38 target tile.
- Unit goal: unit+0x1EC (EEUGLocation = move, EEUGAttackUnit, EEUGExplore, ...; null = idle).
- **Step cost:** EEAIGPGModifierLandAttackSubGroupRoutePlanner (vtable 0x825CC4) slot 1 (0x4141E8) =
  10/14 per step + 750/3750 for owned territory + 1.85 × the target player's influence in the step's cell.
  - Influence table [0x918E20]: 9-tile cells, per player the sum of type data +0x540 of its units.
  - A tower counts 175, a house 90. Defences are hardly distinguished from any other base, so routes cross tower lines.

## Data files

- `Data\data.ssa`: "rass" archive. Each file is "PK01" + u32 size + 4 bytes, then a PKWARE DCL stream (decoder:
  `scripts/re/blast.py`, extractor: `scripts/re/extract_all.py`). Loose files under `Data\` override the archive.
  The search path (FSPath, [game.file_path]; Low-Level Engine.dll's FindFile) looks in every directory before any
  archive. AoC's has two roots - its own folder and the 2017 update's (the registry's: AoC's data.ssa holds only what
  it changed) - so a loose file in the 2017 update's `Data\` beat AoC's own archive: a tweaked `Data\DB\dbworld.dat`
  gave AoC the 2017 update's 84-row world table, AoC's code read its rows 84..94 past the end (the reload's random
  factor 0.8..1.2 at +0x984: a heap pointer's tiny float - units fired as fast as they could turn). `aoc_data_order`
  (engine/data_order.c) looks in AoC's directory and archive first, then the 2017 update's.
- `.scn`/`.ees` (one format: a save is a scenario further on; github.com EEScnEdit has the header's fields): u32 the
  size of the rest of the file, a header (names, players, settings) with the lump table - u32 count, then the lumps'
  types in file order (both the save and the scenario here: 1, 2, 4, 3, 6, 10, 12, 5, 7, 8, 11; 9 never) - then the
  lumps back to back to the end: u32 major, u32 minor version, u32 type, u32 size, size bytes (raw, or "PK01" +
  u32 size + u32 + a DCL stream - `scripts/re/unpack_save.py`; details and what each type is in "Scenario / save file
  format" below). 4 is the terrain, 5 the player data with the units (the big ones).
  Room for the mod's own (2026-10-22, the reference save at 75.8 min, played to 77): a lump of type 100 appended
  after the last one and not listed in the table is never read - the game plays exactly as from the unchanged copy,
  with or without the leading size updated, likewise 777 bytes of garbage appended; the same lump listed in the
  table crashes the load (read 0x0200001A at 0x4FCAD3): the loader walks the table and knows only its types.
  In use since 2026-11-07 (engine/map_file.c): the mod's block after the last lump - records {tag, u32 length,
  bytes}, then u32 the block's length and "AoAI" -, written by the lumps' writer 0x54086A (cdecl(objects, time,
  header file, file); its calls: the save to disk 0x540DA3 and the editor's quicksave 0x5952D3) and read at a load
  from a file (0x53DEE3, thiscall(?, FSFile *): the whole file into an FSMemoryFile first - its end holds the block).
- `dbcpbehavior.dat` (AI settings): u32 count + 56-byte records [name string id, index, min1, max1, val1, min2,
  max2, val2, ?, minF, maxF, scaleF, fval, flag] -> global 0x8CFA80 + index*0x38, copied into player fields by
  0x431697. Record names = Language.dll string 28000 + name id. Cheat percentage: record 96 val1 (easy) / val2
  (hard), record 67 fval (medium); the default is 1%.
  The community DB editor (github.com/EE-modders/Empire-Earth---DB-Editor, `EE.yml`) has the same 56-byte layout
  and names the two unknowns: the `?` is "Object", the flag is "Use In Scen Editor"; min/max are the scenario
  editor's limits ("Scen Min/Max"), scaleF the "Scen Float Divisor". Difficulties are not rows but values inside
  records, mostly easy/medium/hard triples (e.g. 28002/28007/28029 initial attack delay, attack frequency, epoch
  frequency; 28103/28104/28106 min military buildings per difficulty) - which explains why the attack timing
  measured on medium (every 20-25 min) differs from the 14-17 min noted in ai-analysis.md. Help texts: string
  28500 + id.
- Object/unit type names: `local/games/ee/data/db/converteroutput.log` (from the data files).
- Language.dll string table: `scripts/re/strtab.py`. The statistics names are 31201.., the AI settings names 28000..
  All 12 languages' sources: github.com/EE-modders/localized-text (`Game/<lang>/EE/Language.rc`).
- Globals used by community DLLs (EE-modders Reborn-DLL / Stats / Discord, same 1.04 build "2002.09.12.v2.00" at
  0x8A9030; AoC has its version string at 0x8BF570): game data loaded [0x917BB8] (unit limit at +0x2EC), map /
  game running [0x9183BC], in the lobby 0x944254, user name [0x91930C], resolution x/y/bpp 0x9193FC/F8/F4,
  camera pitch 0x9183C8, FOV 0x91328C. EE vs AoC: byte at 0x401000 is 0xE8 in EE, 0x55 in AoC
  (Empire-Earth-Library). Their hooks (version string 0x5D16F2, FPS 0x64E29E, game start entry 0x5360CA,
  resolution immediates 0x537523.., 0x538B38.., 0x65FAC9.., 0x6601E6..) don't overlap ours.
- `rmvparse.exe` in the game folder is Stainless's map-script checker ("%s (%d) : ERROR, ..." messages), but it
  prints nothing and exits 3 on the intact scripts as well, so it is of no use as it is. The game itself says nothing
  about a broken .rmv: a pasted path after `#define (Is2Players, ...)` in Common Conditions.rmv made every
  two-player random map end during map generation (exit 3).

## Game variants (Standard, Tournament, the mod's)

- **A variant is one record** of dbgamevariant.dat (3 of 0x114 bytes, the same file in both builds), in memory an
  EEGameVariant (spec/game/game.cs: its fields with both variants' values) in the vector game.game_variants; the
  setup's variant (+0x3E8) is its index: 0 Scenarios, 1 Tournament, 2 Standard. No code asks for the number: every
  reader takes the world's variant's record. Prices (epochs 0x5BD5D2, a set's types 0x5BE8B4), gathering, earthquakes
  and the Town Centers' morale read it as they need it; the hit points are worked out once, when the world is made or a
  save loaded (type HP x (1 + the set's factor)).
- **An index past the list** becomes 0 in the setup's copy (0x524B8F) and in the save's reader: a save or a kept setup
  of the mod's variant still opens without the mod, as Scenarios (every factor 1, the Standard earthquakes).
- **The mod's variant** (2026-12-19, engine/game_rules.c) is a fourth record, 3, its name a made-up string number the
  language hook answers (engine/game_strings.c), filled from [game_rules] before each game's start. The setup screen's
  list fills itself with every selectable record. One set of types has a price factor per record: the Wonders' here,
  the towers' goes through the price function's vtable slot. Checked 2026-12-19 by the sync trace, Plains, 3 AIs, seed
  and game_seed 101, 15 minutes: the default rules play Standard's game step for step, Tournament's rules Tournament's
  (runs of one and the same game part now and then: Standard's own at 145.6 s).
- **Units a rule leaves out** (2026-12-19, rule_priests, rule_prophets): the unit's tech and the ones only for it get
  EETechTreeNode.disabled in every player's tree (game_rules.c game_rules_step; the ids: spec/game/tech.cs holy_tech).
  vf1 refuses such a tech to everyone: no button in the panel, no order, none for the computer players. The Temple's
  range techs go with the prophets: its area keeps out calamities, conversions are the University's. The AI builds no
  Temple when neither unit is in the game, only a first one without prophets (priority.c type_in_game).
- **A tech effect's record** (dbeffects.dat, 2000) is 0x44 bytes in the 2017 update and 0x58 in Art of Conquest, the
  fields the mod reads at the same offsets. Until 2026-12-19 the mod stepped 0x44 in both: in AoC every effect but the
  first was read from the middle of another.

## Random maps

Read 2026-11-24 (spec/game/random_map.cs; the mod's own types: dll/engine/mapgen.c).

- **Three parts.** `Data\Random Map Scripts\<type>.rmv` (text, loose files: about 110 keywords behind a preprocessor -
  `#if` / `#define` / `#include`, `Between`, `PERCENT`, `$MapSize`, `$PlayerCount`; a file per type includes one per
  size, some 1500 lines, with branches per player count and start epoch), the generator plug-in the script names
  (`UseMapGenerator "Default"`: `Default.dll` in the game folder, plug-in type 'rmap', which also holds the scripts'
  parser - the keywords are its strings, the exe knows only `UseMapGenerator` and `StringTableID`), and the exe
  (`EERandomMap`, 0x410 bytes, vtable 0x835F2C).
- **What a script can say:** how much land, how rough, the players' and the neutral patches' size, flatness and trees,
  resources per player and in rings round the start, forests, herds, the textures by a noise value, the climate (one
  for the map: Map Climate.rmv's `PERCENT`), the start units (`PlaceUnit`). Not where land goes: it grows round each
  start and round neutral points. `RiverWidth` is the island scripts' (2 - 19 tiles there, 0 on the others) - the
  water between the players' lands, no river through a continent. `TeamGrowth` is false in all seven.
- **The types' list** (`EERandomMap::sRandomMapGenerators`, 0x943520 / AoC 0x965570): a vector of 0x38-byte entries
  - name +0 (the script's, what the setup's map_name holds), title +0x14 (the language file's string of
  StringTableID), generator +0x28 -, made once at the game's start (0x66D6AC, AoC 0x686804: a type per *.rmv, then
  sorted) and read by index by the setup screen, the lobby and the editor. A start finds its type by name.
- **A map made** (0x66D402, AoC 0x68655A; called by the game start for setup.mode 0 and by the editor's
  EESEACreateRandomMap): cdecl (setup, the playing players' vector with the world first, this PC's player's index in
  it, the type's name, the seed, the new map, float start[3] out). Up to 11 tries, each a new EERandomMap: the script
  read (plug-in `EERMPIMSetRandomMapValues`), then 0x66B434 - the plug-in's GeneratePlayerPositions,
  GenerateNeutralPositions, CreatePlayerLandWaterMap, CreateNeutralLandWaterMap, CreateFlatMap, CreateHeightMap,
  GenerateShallows and (a script's flag) FilterHeightMap, then the exe's own smoothing, the textures (0x66EB76
  "PaintTiles": EEMap.reset_tile per tile), the cliff pass, the plug-in's GenerateResources and CreateTrees, the
  start units (0x66B921: the type's vf15 at a point, set_built (1, 0, 0), paid_for) and the resources (0x66F0D5: vf14
  for the world player, the texture under them) - until every start position stands on land. Out: where this PC's
  view begins. Nothing after the call asks for the generator again.
- **The mod's biomes** (the player 2026-11-24: temperature and moisture layers as in Minecraft, "hot and dry is
  desert, moist and hot tropical"; unfair starts are fine - "a 4x flavour of the game, casual play with ai or online
  trying to build up their nations"). Temperature: cold in the far north to hot in the near south, a noise on it,
  colder on hills. Moisture: a noise of its own, wetter within 7 tiles of water (the sea's and the rivers'). Three
  bands each, nine biomes (mapgen.c k_mg_biome): ice desert, tundra, taiga; steppe, grassland, woodland; desert,
  savanna, tropics - each its five ground textures and their shares, its beach, the ground under mines and trees,
  its trees (dead trees where no timber grows; the desert has palms, few - the player 2026-11-24: the two cactus models look alike and poor), a forest's size and how much land there is to one (160
  tiles in the tropics, 1500 in the ice desert), its animals, and of 100 mines, forage patches and herds drawn for a
  place there how many are laid (a desert: gold and stone 100, forage 15; the tropics: forage 100, iron and stone
  40). Sand - Medium is the bed of the unfrozen rivers, lakes and ponds (water the sea does not reach through tiles
  with a corner that was water before the rivers were dug), on corners under the water; a corner at the water's edge
  or above has the biome's ground. Its own colour type is a grey ramp, the reset's on its corners above the water
  (the player 2026-11-27: "marshland clashes to much with beach and ice on transitions, i think sand medium with the
  builtin grayscale color ramp is a good fit"; before it Marsh down to a step and the beach's sand below - the player
  2026-11-24: marsh not as a border on the land, only under water). The coast's kind from a noise along it (the player: "some wide beaches, (maybe with a
  cliff behind) some just rocky coasts"): a wide beach nearly flat for 2 - 6 tiles with its sand on the land, some
  with a bluff of 1.8 steps behind; a rocky coast 1.8 steps up out of deep water at once (cliffs: a tile whose
  corners differ by 1.5 steps - the game's cliff pass gives them their texture and no way through); else the plain
  shore. Mountain ranges (mg_range): 2 + n/100 lines laid by turns on the continents, n/6 .. n/3 tiles long,
  off the shore and the starts; a crest up to 14 steps high (the player: "a lot higher to justify the snow" - the
  first ones had 5, in terraces), peaks along it, steep by the crest (cliffs) and gentle at its foot, 10 - 15 tiles
  to either side, a pass every 30 - 45 tiles - the crest down to a fifth for 6 tiles and up again over 7 more (a
  notch of 2 tiles was none: the peaks' flanks beside it and the cliff pass filled it). The height makes it colder (0.07 of the
  temperature a step above 2): the snow line is at some 6 steps in the mild middle, none in the hot south. The
  cliffs by the game's cliff pass, which lays the textures of the map's one cliff type (EEMap.cliff_type, its place
  in db\dbcliffterrain.dat: DefaultCliff, WinterCliff, RockyCliff): run a row's run of tiles at a time with the type
  set for it (map_cliffs_run). A range has one cliff type for the whole mountain (the player: "try to stick to a
  single cliff type" - winter's on top of the default looked patched): the winter's, but where its middle is in the
  hot south - the default's there, and no snow on it; the other cliffs (coasts) the winter's in the cold biomes,
  the default else. A mountain's walkable ground is its biome's (a rock texture beside the cliffs looked wrong to
  him). Rivers first from springs at the ranges' feet; a
  mine (gold, iron, stone by turns) per 360 tiles of those feet whatever the biome (90 until the player's
  "25% of what generates now would still be plenty", 2026-11-25: the land's too, a gold or iron mine per 2600 land
  tiles and a stone mine per 4000, were 650 and 1000; a start's own six stay) - at Many: the mines option's factor
  is half the others' since 2026-11-29 ("lets shift the mines few as the new normal"), Normal lays half that; nothing is placed higher up a
  mountain than its lowest 1.4 steps. A small map has 2 ranges (1 + n^2/12000 where that is less than 2 + n/100). Hill country (2026-11-25,
  the player's list: hills, lakes, terraces): a third slow layer, the land's roughness, and the 12 tiles round a
  range's foot have rolling hills of up to 3 steps without cliffs; the plain else swells by 0.8 at most. Lakes
  (mg_lake): one per 8800 tiles of land (MG_LAND_LAKE; 1 + n/110 until 2026-11-28) basins of 5 - 8 tiles' radius by turns on the continents, 2.2 steps deep (the game has one
  water plane: a lake is at the sea's level), Sand - Medium its bed (the
  Underwater texture only below 3 steps, sea or lake - the player: beach sand above that), a fish or two, its
  outflow a river ("The rivers' network" below), its valley rising 0.3 a tile from the banks (mountain flanks
  stay). Shallows (the player 2026-11-25: "water at -1 can be walked
  trough, so you can use that for fords"): a water tile whose lowest corner is no more than 0.75 height steps down
  has the kind 10 - land units walk through it, ships sail it - (EETile vf5 0x516E8C; spec map.kind_shallows), a
  deeper one kind 1. So a river's bed is 0.95 steps down along its middle (in the way) and comes up to 0.4 at a
  ford (a band across a stream or small river, 40 tiles apart at least), gravel under it and on its banks; its mouth is cut through the sea's
  shallows. The first maps' rivers (0.8 steps) were waded nearly anywhere, and the channel between the continents
  where both shores were beaches: the sea is 1.5 steps deep down the middle now whatever its shores, and in a
  ring 3 - 5 tiles off an offshore island (its bed: "The sea's bed" below; a coastal island is waded to on purpose). What the game then makes of the tiles is looked at (mg_afoot, by the tiles'
  kinds): the continents apart on foot, a continent's starts reached from one another - where one is cut off (a
  range and the rivers from its ends) fords are laid on the way to it that goes through the least river, and the
  ground is set again; the log's line says both. A swamp's pools are shallows. The rain shadow: a wind by the seed (one
  of the four screen directions); a mountain up the wind within 32 tiles dries a place, one down the wind wets it. Plateaus (mg_plateau):
  1 + n/120 by turns on the continents where there is room off the ranges, flat land 3.2 steps up, 7 - 12 tiles in radius, a cliff all round but for 2 or 3 ramps
  4 tiles wide; a gold mine on top; its cliffs one type (the red RockyCliff in the hot south, the winter's in the
  cold, the default's between). The coast's own shapes (mg_land, laid into f before the edge's and the channel's
  water): capes and bays (mg_tongue: 1 + n/200 each, 8 - 18 tiles long), islands
  (2 + n/80: 3 - 7 tiles in radius, 8 tiles of water to any other land, 6 tiles of shoal round each). Fjords
  (mg_fjords, 2026-11-29; until then 3 tiles of water cut into any land where it was cold, before the mountains:
  a cliff-walled ditch through lowland, and a climate option changed the coast): after the ranges, where one
  stands 6 steps high within 30 tiles of the shore, the sea up the lowest way towards it (each tile the lowest of
  three ways 4 tiles ahead, drawn to the range's top) until the range is 4.5 steps under its head, 16 - 34 tiles;
  7 tiles of water at the mouth to 3 four tiles from the head and to a point there, half with a side arm; on past
  its water 10 - 18 tiles more of its way, dug once the heights are made (mg_fjord_tails): a creek where that is
  low, then a gully notched into the slope, fading out up the mountain. The mountains stand up to its walls (their
  fade by the shore by the land before the fjords, g->f0; no higher than 0.8 steps a tile off its water, g->fd) on
  2.2 steps of high ground either side (mg_fjord_high: to 3 - 9 tiles off, down to the plain over 10 more; a river's
  valley leaves it standing as a mountain's flank). Its distances written 24 tiles round each point of its way (8,
  at first, left the high ground cut off at the box's edges: straight walls along the map's axes). 1 + n/150 times
  map_fjords ([random_map] Water). A CREEK (mg_creek_dig, 2026-11-29: "only one vertex wide ... could aslo
  benefit rivers"): along its way the corner nearest each point 0.45 steps under the water, the corners round it
  0.15 over it and the ground rising from there as steeply as the ground round it needs to be out of the dig 3 tiles
  past the bank (0.6 a tile at first: in a mountain its walls ended 5 tiles out, "very visible squares"; then 4 a
  tile everywhere: ravines in the plain too, "a bit to agressive") - a gentle valley in the plain, a ravine the
  spring vanishes into in a mountain - one corner wide, so the tiles along it have two corners
  under the water: the game's water kind (shallows, walked through), a line of water a tile wide where it runs
  diagonally, two where it runs along an axis (a single corner under the water makes no water tile: nothing shows).
  Above each river's spring a creek up the way that brings it the most water, 4 network ways (20 tiles) at most,
  while it gathers 2.5 points' rain (mg_rivers; a creek on every way with a share of a river's flow was a 5-tile stub
  in the river's own valley). A start's yard levels one within 10 tiles away. EROSION (mg_erosion, 2026-11-29: "you
  know these erosion lines real mountains have?"): gullies down the ranges' flanks - a start per 5-tile cell (narrower
  by map_erosion, Mountains) where a range is 2.5 steps high, the steepest way down corner by corner to its foot,
  dug as a creek is (dry: never under the water, never up) deeper the further down to 1.6 steps, fading over the
  foot; the starts' places from the seed's own lattice (mg_lattice), so the map's draws are as without them. About
  250 a 600-tile map at Normal, 10 - 15 tiles each; a hillshade showed the flanks combed with spurs between at
  Normal, fluted at Lots. THE MOUNTAINS' SIZE (map_mountain_size, 2026-11-29: "sound like mountain size itself also
  should become a setting"): the crest's height times 0.7 / 1 / 1.85 / 2.4 and the flanks' and foothills' width times
  0.85 / 1 / 1.4 / 1.7 (small .. huge), the crest lines' length (the ranges' count) by the width, the fjords' heights
  and the gullies' depth (^ 0.7) by the height. The ground's heights are floats in the game and in its saves
  (GETerrainMesh::Save / Load write and read the float); the editor's elevation brush holds its level in a signed
  byte of half steps (0.204 tiles) and its panel stops at 40 - 20 steps. Measured (600 tiles, seeds 1 and 2): the
  highest corner 10.6 - 12.6 / 14.1 - 14.4 / 24.4 - 25.4 / 30.9 - 32.8 steps, under mountains 15 - 18 / 15.5 - 17.5 /
  18 - 21 / 19 - 23 % of the land, the cliff tiles 5000 - 5400 / 7600 - 7800 / 12800 - 13300 / 13000 - 14600; a huge
  range's 28-step peak in the editor, the camera close over it: drawn, nothing cut. THE PLATEAUS (overhauled
  2026-11-29/30, the player: "they should be seperated from mountain generation ... make mountains and platues
  indpended layer that get mixed with max at the end", "from a small one to half a continent", "staking platus on
  platus", "count range height from the plateau, and allow start on it"): their own layer, made before the ranges;
  a range stands on the plateaus under its crest (g->mb, averaged 6 tiles along it), the ground the higher of the
  two. A plateau's radius drawn on a log scale from 5 tiles to map_plateau_size's share of the side (0.04 / 0.1 /
  0.18 / 0.3), its outline a noise at its own scale, 5 tiles off the shore, 2.5 - 4 steps high, 2 ramps and one per
  12 tiles of radius more; made until the land's share by the size (5 / 8 / 16 / 30 % times map_plateaus) is under
  them. Tiers (map_plateau_tiers, two by default): one from 12 tiles' radius three times in four, 0.4 - 0.65 of it, 6
  tiles inside the rim, 2 - 3.5 steps over it. Gold: one and one per 2500 tiles on a top. Starts may stand on a top
  (a range is no place, a plateau's top is); a start or land of 40 tiles and more cut off by cliffs (a range on a
  ramp, the shore, another plateau's rim) gets a ramp cut from the reached land (mg_ramp_way, after the fords: since
  2026-11-30 the cheapest way - a cliff by its corners' spread, ground over the target's by its height, so a gap is
  taken before a wall; the floor the ground where it rises no more than 0.7 a tile, lowered only where it does, on
  back onto the high ground as the drop needs; its sides as a creek's: the player, of the first ones' flat slot
  straight through a range: "pathfinding where it has to cut down the least ... also let it slope the terrain") - at huge with three tiers 5 - 13 a map of 600 tiles, the land not reached
  1614 -> 691 tiles. Their rims erode (2026-11-30, step 5): notches from 2 - 7 tiles inside the rim straight out
  across it, half the plateau's height deep at the lip, down the cliff to its foot (mg_erosion; a start per 8-tile cell
  at Normal by map_erosion - per 5 tiles they ran together and the rim was a slope all round). Canyons: a plateau
  weighs 0.2 of its height in the rivers' flood (a range 0.7) and is no rock to them - a river on its way over one
  digs down through it with a river's walls (water or low ground under a plateau 7 - 225 -> 70 - 1016 corners a map
  of 600 tiles). THE HILL LANDS (2026-11-30, the player: "the last feature needed woul be hilllands ... they would
  also mix with the 2 other terrain feature via max"; the plain's rolling hills stay as they were): a third layer
  (g->hl, mg_hill_lands), where a slow noise of its own is over the level that puts map_hills' share of the land under
  it (15 % at normal, 45 % at lots, by a histogram of the land 6 tiles in); raised a fifth of its height, the hills on
  it the rest - up to 8 steps, some 22 tiles apart, map_hill_size times 0.6 / 1 / 1.5 / 2 in height and width. No
  steeper than 0.65 a tile: a sweep each way lowers the layer where it is (the fade by the shore reads f, steep in
  places). A river or a creek through it takes the hills away smoothly (mg_hill_valley: all at the dig, none over
  1.5 / 0.65 of their height out - fitted walls made them canyons, 85 - 90 % of the cliffs in hill land by water; a
  V at 0.65 made the hillsides planes). Previews of 400 tiles, seeds 3 5 7: cliff tiles +1.5 - 5.5 % at normal, the
  rest of the cliffs in hill land rivers' banks and plateau rims half buried by hills as high. Found with it: a bay
  cut f off 6 tiles from its water (mg_tongue), a step in the ranges' fade there. The ground's scatter (mg_scatter): a texture of
  db\dbterrain.dat carries a list of unit types (ee_terrain.objects) and how many of 100 tiles get one
  (ee_terrain.objects_n - a rate, not a count: "Beach" 15 of seagrass and seaweed, "RM Ambients - Forest" 1 of
  ferns and bamboo, "Forest - Maple" 100 of its trees); the game's maker's fill (0x66EA64) lays them, map_reset_tile
  does not - the mod's maps had none. Its own sets by what a tile is: lily pads on unfrozen inland water, reeds on
  its banks, seagrass 2 - 5 steps down within 8 tiles of the land - up to a step deep it stood out of the water, the player: "most seaplants need a depth of atleast -4 editor steps" - (corals in the hot south; ice floes in the shallows and icebergs deeper in the cold north), shells
  on a wide beach, rocks at a range's foot, and each biome's stones and plants in patches (8 to 70 of 1000 tiles). The biomes' own places: an
  oasis (1 + n/150 where the land will be desert: a pond of 2 - 3 tiles, two stands of palms and a forage patch
  by it), a swamp (1 + n/250 where it will be hot and wet: 9 - 13 tiles in radius, the plain let down to the
  water's level and broken into pools (shallows, their bed the inland water's) and low ground with a tree on a quarter of it); a lake in the
  cold north is ice. A texture gives its tiles their kind (ee_terrain.kind,
  Grass 0; nearly every land texture has one of its own): only water's and a cliff's are kept off the land. Every
  start has, whatever its biome, 2 forage patches, six mines, a herd and timber trees near it (the land's counted,
  the rest its own: below) - with one forage patch a tundra start stood at 23 people after 38 minutes (the first
  epoch has no farms), with two the five AIs of that map at 78 - 146, a medium map's three at 104 - 159. Until
  2026-11-28 a start's own were laid only where a free tile 5 from every forest, mine and herd so far turned up in
  80 tries of its ring: on 30 previews (116 - 440 tiles, 4 players) 6 - 9 maps had a start short of its forage and
  126 - 153 of its mines went unlaid - an AI of a 116-tile map without forage near stood at 11 people. Since then a
  wider ring 2 from them, then anywhere free in it: no forage short, 2 - 4 mines (the log's "short of their own
  still"). How much of its own is an option since 2026-11-28 (map_start_resources, in a group "Resources" with the
  mines; the options' "every start keeps its own" line gone with it): first none / one / two, the same day
  the game's own levels (the player: "one and two is to simple i guess, and dosnt replicate what the game does") -
  Nothing, 1 Food, 2 Food 1 Gold & Iron, 2 Food 2 Gold & Iron 1 Stone (the default: the above with one stone mine
  less), 2 Food 3 Gold & Iron 2 Stone (the game's island start); food the forage patches, the grove, two more
  forests and the herd at every level but Nothing. On a 220-tile map of 4 starts (seed 5) the map's gold / iron /
  stone mines 4/5/2, 4/5/2, 6/7/2, 10/11/6, 14/15/10, none short. The dropdowns 140 units wide for the German
  "2 Nahrung, 2 Gold & Eisen, 1 Stein" (the dialog 450, 794 pixels at 9 points): game_dialog_points fits the font
  to the window's width too now (800 x 600; the dialog a game screen since 2026-12-18, game_dialog.c gone 2026-12-21). Since 2026-11-29 six rows of a group "Starting resources" instead (the
  player: "split starting resources into forages, gold, iron and stone rows, herds and starting trees too, it can
  go into its own group"): map_start_forage, _gold, _iron, _stone, _herds, _forests, each none - four (the values'
  words the digits, English for every language), default 2 2 2 1 1 3 - the maps of the default level, pixel for pixel
  at 220 and 600 tiles; 2 3 3 2 the island level's and all none Nothing's, pixel for pixel too. A herd more where
  fewer than 3 animals a herd are within 18; the fourth forest where fewer than 90 trees are within 16. All four on
  the 220-tile map: gold / iron / stone 18/19/18, none short. A forest of the grassland or the woodland
  is all spruce, mixed or all maple by the warmth at its seed (the player: the pure kinds too, spruce towards the
  cold): spruce only at the mild band's cold edge, maple only at its warm one, mixed most often between; the
  grassland leans to maple. The log's line counts the three. Mines in clumps (the player: "a low chance of 2 or
  even more near each other"; mg_clump): after a mine of the land 18 in 100 times, of a range's foot 30, of a
  plateau's top 50, 1 - 3 more 4 - 6 tiles from it (room for six miners each and a wall round them), mostly of
  another ore (gold with iron or stone, iron or stone with gold), not within 10 tiles of a start. The land's
  mines are drawn by turns and a clump's taken off the draws of their kind still to come: a map is no richer for
  them (huge seed 7: 135 mines, 132 without; gigantic 237 / 229 - a plateau's clump is its extra).
- **The starts on the land made** (2026-11-26, the player: "instead of deciding them first the map gets generated
  first independently, with the mod picking good starts after and adding the extra resource patches if needed").
  Until then the starts were placed first, evenly along each continent, and every range, plateau, hill, lake and
  river kept 11 - 24 tiles off them: each start in the same bare ring, and a small map had no room for the features
  (116 tiles, 4 players: no range and no lake whatever the options). Now the land, its mountains, water and hills
  are made whole, the ground set once (the tiles' kinds), and then each start - by turns on the two continents, in
  its share of its continent's length - takes the best place within reach of that share's middle, by turns on
  either side of the continent's middle line 0.6 of the way to its shore (the player the same day: "still placed
  too much on the vertical line through the center of the continent, they could spread way more horizontal"; going
  further across costs 0.15 of going along) (mg_starts): a yard of 7 tiles without water, cliff, mountain or plateau, no water within 9, 8 tiles inside the land; worth room
  to build 18 tiles round, smooth ground, water within 22 - 40 tiles (docks, fish), its biome's forage and herds
  (twice), less the further out. Not found: further out, then with a smaller yard (5, then 3), last forced (the place
  furthest from all of those). Read by the heights alone, not the tiles' kinds: the game's cliff pass makes a few
  more cliffs than a preview's, and a start placed by them parted a map from its preview. The yards are levelled to
  their own mean height (water, a mountain's flank and a plateau beyond 7 tiles left as they are) and the ground set
  again. The land's objects come next, none within 10 tiles of a start, and then each start's own topped up to the
  least above (mg_starts_own): forage within 12, the six mines within 20, 30 trees within 16 (a grove) and two more
  forests where it has under 60, a herd within 18 - a start on rich land gets less of its own. The log's line says
  how the starts were placed and what was topped up. Checked: large maps, 5 players, seeds 3 11 21 40 7 - every
  start at its first or second level, none forced, each map equal to its preview (land, ranges, lakes, rivers,
  mines, forests, the starts' levels and their own); 116-tile maps with 4 - 8 players have ranges now, a forced
  start now and then. The AIs' population at 8 minutes, 10 games each (large, 4 AIs, seeds 1 2 4 6 8; Art of
  Conquest normal, 3 AIs, the same seeds): 21.6 against 21.5 before, Art of Conquest 19.4 against 20.7 - within
  the noise: in both builds an AI or two in ten games stayed at 6 - 16 people, most of them with their citizens
  held back for the epoch's saving (the cit line's "blocked (... epoch N)"), on starts of any biome, or losing
  citizens to the hunt.
- **Who starts where** (2026-11-26, the player: "next the per team sorting, and then randomize the teams' positions
  in the list, so that team 1 (usually player 1) doesn't always start in the north west"; mapgen.c mg_seats): the
  starts are the map's places, seats - the same whoever sits there, so a preview is the game's map whatever the
  teams. The game makes a player for each slot of a computer, a human or an observer (types 0, 1, 2), in slot
  order, and allies a slot's team (+0x28; 0 none) at the start (0x52599B) - so player i is the i-th such slot. A
  team's players sit on one continent, side by side along it; one too large for the seats a continent has left is
  split over both (three pairs on 3 + 3 seats: one pair parted). The teams in an order drawn, the largest first, each
  to a continent where it fits whole; a continent's teams along it in an order drawn, from one end or the other -
  from a generator of its own seeded by the map's seed, the same on every PC. The made line lists each player's
  start and team (x,y/team). Checked: teams=pairs, 7 players on seeds 1 - 4 - each pair on one continent beside
  each other, the human (team 1) somewhere else each time; free-for-all the same; a multiplayer game's two PCs the
  same seats, in sync.
- **A map's flags** (EEMap.flags, the script's MapCharacteristics): 0 Continental, 1 the island types (IslandMap),
  2 Plains (WaterlessMap) - read after the game's own maker in test games.
- **The ground textures' names** are db\dbterrain.dat's ("Grass - Tufts", "Sand - Medium", "Snow - Dirt Patches",
  "Underwater", "Beach"); the scripts spell them without the blanks (Grass-Tufts). It also has textures that are
  object scatters ("RM Ambients - Forest / Beach / Desert / Aquatic / Marsh", "Forest - Maple" ...): the game's maker
  lays a texture's objects at random on a painted tile (0x66EA64) - the stones and plants of its maps.
- **The mod's own types** (the player 2026-11-24: the game's generator circumvented, our entries in the list): added
  to the list after the game's own, their maps made by the mod instead of 0x66D402 - no .rmv, no plug-in
  (dll/engine/mapgen.c). The first, flat with a Capitol each, proved the way in. **Age of AI** (language.eeai map_age_of_ai; "Two
  Continents" until 2026-11-25), at first one layout (four since, below): two landmasses left and right of a sea channel, the players by turns on them (more
  than two share); biomes (below); rivers (at first from a spring inland to the shore, 2 - 3 tiles of water - a network since 2026-11-27, below), banks without cliffs, so
  the land stays one piece; each start levelled, with forage, gold, iron, stone, forests and a herd round it,
  more of each over the land by its size, fish off the shores. Its steps: land (the layout's continents, each its shape within an ellipse: below),
  heights, rivers, the ground into the map (map_ground_set), biomes, textures, the game's cliff pass, the starts on
  it (the ground set again with their yards), the world's objects, the starts' own, the start units. Every number comes from the seed alone, without sine or cosine: the same map on
  every PC. Checked 2026-11-24: all six sizes with 2 - 8 players start (84 to 440 tiles a side; a tiny map has no
  room for a river), the same seed twice gives the same map, a 60 minute game of three AIs (population 161 - 230,
  docks, fishing boats, warships, transports landing across the channel, no notice), Art of Conquest 10 minutes,
  the setup screen's list. Not yet: hills steep enough for cliffs, the
  textures' scattered stones and plants, the numbers in an .eeai description, the editor's random map tried.
- **The continents' shapes** (2026-11-27, the player: "the continents are quite obviously using a circle as a base";
  each was an ellipse, its shore pushed some 3 tiles in and out by a noise): mapgen.c mg_shapes - in each continent's
  ellipse's box blobs joined smoothly, a spine of 4 - 5 along it (tapered ends: blunt ones made a box), 2 - 4 lobes
  out of it, 1 - 3 gulfs bitten into its sides; read through a slow warp of the place, a rough edge within 9 tiles of
  the shore; its land nine tenths of the ellipse's on every seed (a lift of the whole found by bisection). With all of
  it the ellipse's box - which the ellipse fills but for the corners - was too small for gulfs: the shapes were
  lifted a fifth of their width, the gulfs filled again and the land up against the channel and the map's side, cut
  straight there. The starts look first on the land as it came out: across it the longest stretch at their place
  along, round one continent 0.6 of the way out on its land that way. 8 seeds of each layout at 116 - 300 tiles
  with 2 - 8 players (144 previews against HEAD's): no forced start on two continents or one (HEAD one), Old and New
  World 16 (28) - more starts take a smaller yard (level 2 or 3: 220 tiles six players 9 of 48, HEAD 6). A thin
  continent (under 0.3 as wide as long: the Old World's strip) has no gulfs, half the warp and all its ellipse's land
  (mg_thin): with them, scaled by its width, the strip was pinched - 12 forced starts in 10 games (5 before), one cut
  off. 40 games of 8 minutes (EE large 5 players, AoC normal 4): no notice, the continents apart on foot; two
  continents no forced start, one continent one; Old and New World EE none, AoC (116 tiles, four on the strip) 7 and
  one start cut off - its player resigned at 3 minutes, the small map's cramped strip as before.
  The donut (map_layout donut, 2026-11-30, the player: "how about a donut layout?"): one continent 0.85 of the half
  each way round an inner sea of 0.45 of its radius (mg_hole, its rim warped by a quarter of that), the players round
  the ring (mg_ring_place, one player too: the middle is sea). The sea is a bound as the map's side is (mg_bounds:
  the shape bends away from it, the lift's land counted outside it), islands may come up in it. Its continent is a
  warped ellipse of its own, no spine of blobs: with the one continent's, the ring was a thick arc on one side and
  broken on the other (2 of 3 maps at 210 tiles open to the ocean); now now and then a strait. 12 previews 116 - 600
  tiles with 1 - 12 players, 6 games of 8 minutes (116 - 320 tiles, 2 - 6 players): no start forced or cut off, 98 -
  99.7 % of the land reached from the starts; the smaller maps' starts often with a smaller yard (the ring some 20
  tiles across on 116).
  The land's size (map_land, 2026-11-30, the player: "add tiny and huge options"): the continents' radii times 0.6,
  0.8, 1, 1.12, 1.3. At 210 tiles 4 players (seed 5) tiny 31 - 37 % of normal's land, huge 131 - 145 % (two
  continents, one, Old and New World) - the map's side and the channel cut the rest. The donut's sea keeps normal's
  size above normal and shrinks by the factor's square (grown with the ring, huge gave 5 % more land): large 136 %,
  huge 142 % - from large on the ring's outside is at the map's side. 4 games of 8 minutes: tiny on 116 tiles with 4
  players one start forced each (two continents, donut: some 1000 - 1300 land tiles for four), huge none; none cut off.
  The archipelago (map_layout archipelago, 2026-11-30, the player: "lest do Archipelago"): an island a player round a
  ring of 0.55 of the half (one: the middle), each a warped ellipse 0.46 of the way to its neighbour (0.42 of the half
  at most); a continent each - up to 16 (cont[], their middle along `al` too), the island a place is on its nearest
  middle and the strait half way between two the channel (mg_isle_of: mg_side, mg_chan) - deep in its middle, apart
  on foot; teams on neighbouring islands (mg_seats). The other layouts' sums unchanged (al 0). 12 previews 116 - 400
  tiles 1 - 12 players; 6 games of 8 minutes (116 - 320 tiles, 2 - 8 players): apart on foot, none cut off, 98 - 100 %
  of the land reached, one start forced in 3 of them (an island of some 20 tiles across holds one start's yard
  tightly). Then empty islands between the players' (the player: "every 1, 2, 3 etc empty islands sit between each
  player ... atleast 3 islands"; with two players it was "twin continents 2.0"): 0 - 3 between every two, as many as
  keep an island 12 tiles in radius by the map's size, the land's and the players' - and so many that there are 3
  islands at least. The empty islands are land as any (mg_wild: the New World's own rules - its mines, features,
  forests - only on A New World). Up to 64 islands (MG_CONTS); their places by a series' sine (mg_turn_of: the same on
  every PC). 2 players at 210 tiles: 8 islands; 1 at 116: 3; 8 at 400: 16. 6 games: apart on foot, none cut off, one
  start forced in 2.
  Landlocked (map_layout landlocked, 2026-12-01, the player: "the land map really has just no water features" - rivers
  kept for a lakes map): g->dry, f 12 tiles and more inside the land to the map's side (mg_land); no capes, bays,
  islands, fjords, lakes, oases, swamps, rivers, landings; the players round one continent of 0.85 of the half (the land
  option leaves the ring's places as they are). 8 previews 150 - 440 tiles, 2 - 6 players: every start reaches every
  other's and 99.5 - 100 % of the land.
  Lakeland (map_layout lakeland, 2026-12-01, the player: "now lets do the lakes map"): landlocked's land (g->dry) with
  g->lakeland: lakes of 6 - 20 tiles (the largest by the map's side), one per 3000 tiles of land and 3 at least, oases
  and swamps as anywhere, and a lake's deep water the rivers' end (mg_rivers' flood starts there - no sea - and no
  lake has an outflow). Twice the water a river as elsewhere: the ways to a lake run long, the rivers were a third of
  a 150-tile map's land with one or two lakes. 8 previews 150 - 440 tiles: 2 - 26 lakes, 8 - 11 rivers, every start
  reaches every other's and 99 - 100 % of the land.
- **A start's ground made sure of** (2026-11-30, the player's archipelago at 150 tiles, large hills and mountains:
  "one player has no trees and cant reach most mines on its island, the other is stuck on a plateu with no acces to
  the coast"; and, of keeping ranges off small islands: "its important that we can ensure playabilethy first ...
  elsewise such bug could reaper on larger islands"). Measured per start (mg_start_ground, a log line `# mapgen; the
  starts' ground: <reached> of <its continent's land> shore | NO SHORE`): 9 starts of 28 maps without a shore (an
  island's coast all cliff over deep water - rocky, bluffs), some reaching half their land; Twin Continents seed 3 at
  150 tiles 63 % (an inlet across its north). The repairs (mg_afoot's rounds, 8 since 2026-12-08):
  a start without a shore - a landing dug from its ground's nearest point (10 tiles off it where it can) to the sea,
  its floor a ramp's (the highest rising 0.7 a tile, nowhere over the ground: only dug), a beach's slope on into the
  water; land cut off - ford, ramp, then a wading bank across deep water (mg_bank_way: its own continent's, 8 off a
  channel, strait or the donut's sea, 10 tiles of deep water at most), cliffs crossed (a ramp joins them the round
  after). The repairs' ways are valleys (mg_pass_dig: sides 0.6 a corner - steeper ones met the ground 8 out as cliffs
  and cut off what they were to join, 216 tiles of one island). A forced start: its continent's mainland tile nearest
  where it looked (it stood on a range's top, cliffs all round). A start's own resources only where its walk reaches
  (g->reach: mg_near, mg_ring - forests behind a plateau's cliff had counted as near). After: 28 maps, every start a
  shore, 87 - 100 % of its land; the player's seed 527 of 543 and 383 of 442 (306 of 357 and 279 of 338, no shore,
  before); 8 games of all layouts: the same, apart on foot.
  The islands and lakes the same way (the player, next: "they are all just the same round uninteresting things"):
  mg_small_shape draws a kind - lumpy, long and bent, an island a crescent round a sheltered bay or a chain of three
  islets, a lake two basins joined by a waist or a middle with two arms -, up to 4 blobs turned any way (an island's
  2.5 tiles across at least: a long one of 3 tiles was a sliver), the outline's noise as before; their reach, not a
  radius, keeps them apart and off the shore. A lake's site is checked under its shape and 3 tiles round, not the
  square round its reach (that found 2 lakes in 60 maps for 38). Its middle is always deep: its fish and its
  outflow's spring are there. The shapes' draws are a generator of their own: the map's draws are as before.
- **A continent one land to the game** (2026-12-08, the player: "fix the continent numbers in the map generator" -
  the Teleporter and the Fortress take a unit only from their own continent number, and the planets' lands were
  several each). The game numbers land by a flood (EEAIContinentManager: the path areas' land mass) over land and
  shallows that stops at deep water, cliffs, space, the map's edge and a tile with a tree, mine or forage patch on
  it, and steps by a corner only where one of the two tiles beside it is open. Its numbers were right - the generator
  had walled land off, two ways. (1) Its own walk (mg_walk, mg_piece, LAND CUT OFF's flood) stepped by a corner
  between two cliff tiles, so land behind a diagonal ridge counted as reached and got no ramp (played: 3 Marines
  sent across one on planets seed 1 stopped at it for good) - mg_corner_shut now, the game's rule. With it a
  continent no start is on is walked too (its largest piece, the rest joined to it as land cut off), and the mending
  looks are 8. (2) The objects are put after the ways are looked at: a forest from a cliff to the water, a mine in
  a pass. mg_object puts none where the open ground at its tile's sides would fall apart (mg_shuts: the eight
  neighbours first, then a walk round the tile, mg_parts - the neighbours alone refused a quarter of the trees);
  a pocket of 6 open tiles at most may be shut; a refused object waits and is tried again when all stand (mg_late).
  The log: `# mapgen: the lands of 40 tiles and more as the ground lies: ... / with what stands on it: ... (N objects
  not put)`, and what the last look found no way to; the pipe's `lands [kind [x y]]` shows the game's numbers.
  Measured, 15 maps (five layouts, seeds 1 - 3, 116 tiles, Art of Conquest): every continent one number (planets 6
  lands each: two continents a planet and two moons; before e.g. one continent 1029 + 700 + 124, two continents
  981 + 535 + 413 for one of them), 0 - 30 objects not put a map (planets seed 1: 359 trees, 403 before). A cape
  beyond more than 10 tiles of deep water stays a land of its own (one continent, seed 1: 55 tiles).
- **The sea's bed** (2026-11-27, the player of an island: "remove that shallow ring of land around the island, some
  slope is fine, but it should join the seafloor height at some point, also varry the seafloor, most of it is flat at
  -10, when going to -24 for deep sea is possible" - the editor's unit is half a height step): mapgen.c mg_sea_bed,
  mg_sea_floor. Was: f times the coast's slope, at most 5 steps down - two thirds of the sea at exactly 5, and round an
  island (f holds its shape only 6 tiles out) a shallow shelf, then a step to the floor. Now a shelf to 1.5 steps
  (0.3 a tile, a beach 0.15, rocky 1.3), on at 0.6 a tile (rocky 1.2) down to a floor: 3.5 steps by the land, deeper
  further out (+3.5 from 6 to 40 tiles off), basins and rises some 50 tiles across (+4), trenches in the open sea
  (+2.5), a fine noise; at most 11.75 steps, met smoothly. The continents' bed (by g->fc: f before the islands) and
  each island's are their own, the shallower taken smoothly - a trough between; an island's shelf 0.4 a tile at
  least (no wading out to it). Seeds 3 and 5 at 210 tiles, many islands: the sea's corners spread from 3 to 11.75
  steps (HEAD: 64 % at 5), the shallows 8 % of them (8.5 %). On screen the depth shows only down to 4 steps: the
  colour under the water is the game's water colour set by depth, 8 colours over 0 - 4 steps (the mesh's water scale
  -0.612 a world unit, pipe `water`; past the last the last), [display] water_depth_tint_full only how strong.
- **The ground by its points** (2026-11-27, the player of a pond's sand reaching further on one side: "it can be seen
  all over the map that the depth/height reading has an bias to the left"; "the ground textures are vertex based, not
  tile"): a cell's texture is the point x + 1, y + 1 (render_ground.c, terrain_filter.c), and the game's reset of a
  tile (map_reset_tile, 0x512D13) gives the tile its kind and lays the texture on its four corners - the cells x - 1 ..
  x, y - 1 .. y. The generator resets every tile in order, so each corner keeps the texture of the tile it is the first
  corner of; mapgen.c mg_textures chose it by the tile's four corners: the water's ground lay half a tile toward -x, -y
  of the water. Now by that corner's own height (the coast's kind and the biome were read there already); a mine's or
  a tree's floor, one reset of its own tile, lies on the tile's four corners as it should - kept off the cliffs'
  rock at all four now (it looked at one). The tile's kind is the
  texture's (a land kind for all of them: Sand - Medium and Beach 11, Ice 5) unless the water's rules say water. The seed of the
  player's screenshot at 320 tiles, a scan of every cell's texture against its point's height (a debug pipe verb, not
  committed): points under the water with a land texture 755 -> 274 (those left the cliff pass's rock, as many before).
- **A cliff's foot out of the water** (2026-11-27, the player: "units can stand on cliffs, it has the texture but not
  the corect flag"; another session found a Dock standing on a rock coast's face): the game sorts a tile by water
  first - fewer than 3 corners at the water's level or above: water (deep below 0.75 steps, else shallows), however
  steep (EETile vf5 0x516E8C, the cliff pass's kind 9 refused) - and only then cliffs. A rock wall rising from the
  water, its lowest tile's foot corners just under it, was shallows: units waded up its face, a Dock fitted on it
  with the wall's flat top as its shore; out of deep water, a Dock still fitted against it. A shore tile may have
  corners both over and under the water - every beach does -, a cliff's may not: the setter makes a tile with a corner
  deeper than 0.75 steps deep water, one with fewer than 3 corners at the water's level or above shallows, and only
  else gives what is asked. mapgen.c mg_cliff_feet: a tile of water with its highest corner 1.5 steps up has its
  shallowest corners under the water raised to its level, as many as make 3 dry, and its last to 0.7 steps down if it
  was deeper - a cliff - before the ground is set (twice: a raised corner can make the next tile one); that last
  stays under the water (a river's middle past a mountain's flank flows on, deep at its other corners). The log's
  line: `N cliff tiles (F feet raised out of the water)`.
  Still: a tile 0.8 - 1.5 steps steep beside a cliff gets the rock of the pass's 2 x 2 block and stays walkable (917
  on a test map of 320 tiles with many mountains: their flanks) - the game's own maps do the same; taking the rock off it again (map_reset_tile)
  also takes it off the corners it shares with the cliff beside it (558 cliffs left bare), and a load lays it anew.
- **A map the same after a load** (2026-11-28, the player: "a maps shouldnt change on load!" - vanilla's load a
  question for later, an option if the mod's own maps lose too much by it). A load keeps no tile kind (EEMap::vf1
  0x51241D): each tile its saved texture's kind, one with a cliff's texture the map's default ground's, then the cliff
  pass over the whole map with the map's one cliff type (EEMap.cliff_type, saved). The Age of AI maps had their pass
  run by run of each range's type (snowed-on in the cold, red rock in the hot south) and their forests' floors after
  it, and the mod's load (terrain_cliffs.c TC_LOAD) laid the map's type over every other cliff texture: a map of 210
  tiles saved and loaded had 1996 kinds and 1108 textures changed (917 cliffs -> 1015). Now the load's pass lays no
  texture (hook_tc_cliff_texture) and a map made gets its kinds as a load gives them once all its textures are down
  (tc_kinds_as_loaded: mapgen.c sets the map's type to the default one, calls it after each cliff pass for the walks
  and last of all - the forests' floors give their texture to the corners of the tiles up and left, 216 kinds a load
  changed when it ran before them; the preview the same by its own arrays, mg_kinds_loaded). The pass's second rule
  counts rock of all three types: it compares a texture's set with those of the map's type's textures, which the
  others share (the preview counting the map's type alone had 851 cliffs where the map had 1015). Checked by a save and
  a load of a game (run_test.py -Save, the ground written to a file before the save and compared after the load): 0
  kinds, textures and colours changed on 210 and 116 tiles; the preview's cliffs 383 of 383 and 1040 of 1015 (942 of
  917 before). The load's pass laid a texture drawn anew from the type's range on every cliff before, vanilla's too:
  a cliff's look changed at each load.
- **The features by the land's area** (2026-11-28, the player: with many mountains Gigantic "fully covered in
  mountains (as it should) on titanic its just a few mountains strips here and there", and "rules based on map area
  is just the sane way to do this" - no rule of its own past one size). The counts grew with the side (2 + n/100
  ranges, 1 + n/120 plateaus, 1 + n/110 lakes, 1 + n/150 oases, 1 + n/250 swamps, 2 + n/80 islands) and stopped at
  15, 8, 12, 8, 4, 16; a range at 127 tiles. Now mapgen.c MG_LAND_*: the ranges are drawn until their crest lines
  reach a tile per 120 of land (HEAD had one per 103 on 116 - 440 tiles - side times side already - and the last range
  goes past it), each n/6 - n/3 long (up to 511) with a pass every 30 - 45 tiles; a plateau per 11000 tiles of land, a
  lake per 8800, an oasis per 14700, a swamp per 22000, an island per 25800 of the map - Gigantic's counts before -,
  the rest of a count a draw (mg_count). Capes, bays and fjords stay 1 + n/200, 1 + n/150: a coast grows with the
  side. Previews: Gigantic's ranges and plateaus as before; Titanic (1000 tiles) 13 ranges of 2350 - 2500 tiles of
  crest and 23 plateaus (12 of 127 at most and 8 before), 29 lakes, 39 islands; the cliffs 8 % of the land as on
  Gigantic (4.7 % before); a 220-tile map 2 islands, not 4.
- **The rivers' network** (2026-11-27, the player, of rivers each from a spring straight to the nearest shore:
  "maybe the should go longer, being able to windo more, merge into other rivers that than get biger, maybe ending
  them off in a proper spreading delta on bigger maps" - a graph before the ground is dug; ships up the big ones,
  his choice, and they sail shallows too): mapgen.c mg_rivers. Points 5 tiles apart over the map (pushed up to 1.5
  off the grid); a priority flood from the sea inland gives each its way down - the point it was reached from - by a
  height of 0.3 the ground's (mountains, plateaus, lakes: divides and basins) and a slow noise of 3 steps whose
  valleys scale with the map (80 tiles across on 440 tiles, 0.012 / (n / 440)) and a finer one: the ground alone
  near every coast is low, and the flood from all coasts at once drained only short basins (4 rivers on 220 tiles).
  Each point's rain (0.5 - 1.5 by the moisture, more in the mountains; a lake a river's worth: its outflow) added
  down the tree; a river where 22 points' worth gather (times (n / 440)^1.5, over the rivers option: a small map's
  from smaller basins), from a stream 2 tiles wide and 0.95 deep to 6.5 tiles and 1.6 steps by the flow - the big
  ones reach the sea wide enough for ships. The way a Catmull-Rom curve through the points, bent off it midway by up to
  1 + its half-width (meanders); nothing dug up a mountain or on a plateau. A DELTA (mg_delta) on maps of 300 tiles and
  more where 6 rivers' worth reach the sea: 2 arms more (3 from 12 times) from 3 points upstream fanning out to the
  coast 7 tiles apart, the land between let down to 0.15 - 0.4 steps. A ford at a river's point 12 tiles from every
  other one (none where two meet, by the sea or a lake), as wide as its river; land of a home continent no walker
  reaches (40 tiles and more, between two rivers by the sea) gets a way and fords as a start cut off does (mg_afoot).
  The same day, his look at maps past Gigantic: "sometimes instead of merging they just run in paralel, some rivers
  joining others end up being very short", and the fords "way to common, and look weired being just that blob of
  shallow gravel, they should be rarer, and maybe be fully dropped from wide rivers". Two flows down neighbouring
  points each took the flood's own way to the sea: a river's point beside a river with more flow than where it drains
  to turns into that one (the flow counted again down the new ways - every way still goes to more of the first count:
  no loop). A side river shorter than 3 points (15 tiles; times n / 440 past Gigantic) is left out with all above it,
  its water still counted below. Fords only on rivers of a half-width to 1.6 (streams, small rivers), 40 tiles apart, a
  band across the river by the curve's tangent - 2 tiles past its banks, 2.4 along - not a round patch. Previews of
  440 - 1000 tiles: springs about half (1000 tiles: 66 -> 32, 21 rivers joined, 36 side rivers left out), fords a
  third (160 -> 54; 440: 49 -> 16), the mending's 3 - 9 as before.
  Next day: "rivers sometimes are cut in half by mountain ranges, unable to cutt trough". Not the way's skipping of
  mountain ground (a river from low ground met rock 0 - 6 times a map, 3.5 tiles and more 3 times in 8 maps) but the
  bank: a mountain's flank and a plateau rose from the bank's first tile, so a tile with corners in the river was a
  wall 1.5 steps high, and "A cliff's foot out of the water" (below) raised its corners dry - the river filled where
  it passed a flank or went through a range's pass (10 - 38 such tiles inland a map of 440 - 1000 tiles). Their rock
  rises from 2.9 tiles off a river's middle now (fully at 4): a strip of bank under the wall, 0 - 4 such tiles a map
  (since 2026-11-29, "rivers could also use the new slope handeling": past that strip the river's walls as steep as
  the ground round it needs to be out of the dig 3 tiles further, as a creek's - no longer the valley 0.3 a tile out
  to 11.5 tiles with the mountain's own height on it from 2.9 to 4, a sheer wall in a gorge and an edge where the
  valley ended in high ground: 52 - 241 corners a map cut over a step 6 tiles or more off the middle, now none). And
  in the flood a mountain or plateau weighs 0.7 of its height more (the ways go round a range or through its passes);
  a river from low ground that still meets one cuts through between walls (a GORGE, 0 - 2 a map), one from a range
  still begins at its foot.
  Checked: previews 116 - 440 tiles (springs 7 / 17 - 22 / 32 - 34; a 440 map of seed 11 6 deltas, one of 3 arms
  looked at), 10 games of 8 minutes (EE large, AoC normal): cliffs as before or fewer, the land reached 97 - 100 %
  (before the mending 83 % on one), no start cut off, no notice. A small map's rivers (116 tiles) are mostly filled by
  the starts' levelled yards.
- **Coastal islands** (2026-11-27, the player: "some costal islands that are reachable by wadding trough shallows
  could be an intresting feature"): a third of the islands (drawn each) sit 3 - 8 tiles of water off their
  continent's shore - their middle out from a shore point (mg_shore_point) by most of their reach and 2 - 5 tiles more:
  points drawn anywhere hit that band a few times in 400 tries -, joined to it by a bank (mapgen.c mg_bank): a
  sandbar 0.3 - 0.55 steps under water from the island's shore corner nearest the land to the nearest corner of the
  shore, bent a little, 3 - 5 tiles wide - shallows, waded -, no rocky shore or bluff where it comes ashore; no deep
  ring round them. One not placed in its own 400 tries is made an offshore one (the offshore ones' tries as many as
  before). The channel's middle stays deep, so they keep the 5 tiles off it any island keeps; the bank goes to the
  island's own continent. mg_afoot walks each bank from its shore end, the log's line says how many are reached
  (`N islands (C coastal, W of them reached on foot from the shore)`). Starts are never on one. Previews of 8
  layouts and seeds at 220 tiles, many islands: 37 coastal of 64 islands, every bank walked; 20 games of 8 minutes
  (two continents; one continent with many islands; EE large, AoC normal): 18 coastal, all reached, no fault, the
  continents apart on foot, no start cut off. AoC's normal map (116 tiles) has no room for any island, as before.
- **Its options** ([random_map] of ageofai.ini, dll_cs/settings/random_map.cs; the player 2026-11-25: one entry,
  "Age of AI", its options in a dialog): the layout (two continents west and east, the sea between them north to
  south, or - 2026-11-26, the player: "Two Continents WE (West vs East, what we have now) and Two Continents NS" -
  north and south: mapgen.c's continents' frame, mg_along / mg_across, the map's u and v swapped for the land, the
  ranges', plateaus', lakes' and starts' continent; the weather keeps the map's north, so the northern continent is
  the colder; 2026-11-27, the player's pick of my list: one continent - one ellipse 0.8 of the half wide in the
  middle, no channel, the players round it at 0.6 of the way to its shore by a table of turns, flags 0 as the game's
  Continental - and old and new world - all players on the Old World, across the channel a New World with all the
  mines beyond the starts' own - the land's (at the Resources' density on its land), the plateaus' and the ranges'
  feet's; 2026-11-29: "giving the new worl just what the settings say adn the old one noting except the starting
  patches ... make the new vs old world only about the mines", 2.5 times the Old World's density before - and half
  again its forests (forage and herds on both as on any layout), nobody's at the start, two in three of the ranges, plateaus
  and lakes (the Old World's room is the players'). First a third larger than the Old World, "very similar to two
  continents still" (the player): now the Old World a strip 0.2 of the half wide along one side and the New World
  three quarters of the land on every size (116 tiles with four players: two starts in four forced - four starts 16
  tiles apart don't fit the strip; from 210 tiles with five none. The player: "not every map size has to work for
  every player count, the smallest size is small even for a 1v1" - a layout keeps its shape), the players along it as
  on two continents (round a strip two sat across from each other), a start only on its continent's mainland (the
  largest piece a walker crosses: the strip's tip left one apart) and no yard raised out of the channel (a forced
  start's joined the continents). The rotation (map_rotation, the same day, the
  player: "two continents are already 2 layouts, new and old world could be expanded into 4 to get every direction -
  maybe we need a layout rotation modifier?"): the layout turned by quarters clockwise, the first continent (seat
  0's, the Old World) west, north, east, south, or one of those from two bits of the seed - the frame north-south for
  90 and 270, the continents' places across negated for 180 and 270; two continents at 0 and 90 are the old
  west-east and north-south layouts bit for bit (12 previews each). mg_layout sets the continents, mg_side tells a place's, mg_chan the channel; the two continent layouts made
  bit for bit as before, 12 previews 116 - 440 tiles compared; a start never on an offshore island; round one
  continent the starts' shares in tiles and their distance at most 0.9 of the ring's closest places (forced starts
  were one in four on small maps). Checked in 40 games of 8 minutes (EE large 5 players, AoC normal 4): no notice, the
  continents apart on foot, no start cut off. Old and New World on a small map with four players is cramped by its
  nature - all on two fifths of the land, the starts 16 tiles apart: a neighbour's citizens fought one AI's down to 1
  person in 8 minutes), the land's size (the continents' ellipses
  and the starts' spread 0.8 / 1 / 1.12 times), the climate (-0.4 .. +0.4 on the temperature, whose bands are at
  -0.3 / 0.3), the climate zones (2026-11-26, the player: "north to south (what we have now), poles (north and
  south are cold with a warm equator), none (no bias based on position, noise only)"; named "mixed" at their next
  word) - mapgen.c mg_temp: north to south from -1 to 1 along the continents; poles 0.7 in the middle to -0.75 at the continents' ends, so cold, mild,
  hot, mild, cold along each (from 1 in the middle half of each continent was hot, mostly desert); mixed the noise
  alone, 2.5 times as strong), the rain (-0.2 .. +0.2 on the moisture, bands at 0.4 / 0.6), the climate's and the
  rain's range (2026-11-28, the player: "full (what we have now), half (when selecting cold it would only reach
  temperate), none (basically only the selected climate zone)"; renamed wide, narrow, uniform the same day, "none"
  read as no rain: the zones' and the noise's part times 1 / 0.5 / 0 - a mountain's cold, the water's and the rain
  shadow's wet stay whole -, the choice's shift the further into its band the narrower: mapgen.c mg_options.
  Measured on a map of 600 tiles: cold at narrow 82 % of the land cold, 18 temperate, none hot. Uniform first kept
  0.2 of the spread ("cool & uniform just replicates cold & narrow"), now none: one temperature and one moisture all
  over, cool and warm the temperate band's cool and warm side (its woods spruce or maple, the snow line 3.4 or 9
  steps against 6.3), the rain's five apart by the water's belts and the rain shadow. Wide: the maps as before, bit
  for bit), the biome size
  (2026-11-26, the player: "biome size, which controls the scale of the noise pattern used for temperature and
  rain" - tiny, small, normal, large, huge: 4.4, 2.1, 1, 0.48, 0.228 times the two noises' frequency (0.0125 a tile
  for the temperature, 0.015 the moisture), a patch's area a twentieth, a quarter, once, four times, twenty times
  normal's; 2026-11-28 the player: "make huge the new normal and keep tiny as it is, extrapolate the remaining 3
  values" - until then normal was twice as fine, the others 2.2, 1.41, 0.71, 0.5 of it, huge the normal of now;
  the zones' bands stay, the textures' mix within a biome too), and how many mountains (ranges and
  plateaus), rivers (lakes' outflows too), lakes, islands, fjords, forests and mines (land, mountain feet, plateaus) - none,
  very few (2026-11-29), few, normal, many, lots: 0, 0.25, 0.5, 1, 2, 3 times the count the map's size gives. "normal" leaves the map as it is, bit
  for bit (a factor of exactly 1 leaves a count alone, a shift of 0 a number) - all but the biome size's, the old huge.
  The forests and the rain (2026-11-28, the player: "we should go back on dry having nearly no trees ... or make how
  much rain influences trees another setting"; moderate the default, even with the band's middle trees, his picks):
  strong the biomes' own forest sizes and land per forest (1 - 2 % of the dry biomes' land under trees, 13 - 20 % of
  the wet ones'), even each its temperature band's mean (8 - 14 % everywhere, the dry biomes' forests of the band's
  middle's trees - no dead woods; 10 % of all land against 7), moderate half way between (3 - 5 % against 10 - 14 %, 7.5 %
  of all): mapgen.c mg_forest_rain. The forests' size (map_forest_size, the same day): small, normal, large - a
  forest's tiles and the land per forest times 0.5 / 1 / 2, the draws for forests 1 / that as many (the chance of a
  draw is capped: halving the land per forest alone left the wet biomes no more forests) - 551, 292, 155 forests on a
  map of 600 tiles, 7.0, 7.5, 7.6 % of the land under trees. In the options' dialog the three under a heading
  "Forests" (Amount, Rain influence, Size - a group's rows touching, the player's ask);
  then "Climate" over Temperature, Temperature range, Temperature zones, Rain, Rain range, Biome size (the player:
  climate the overall topic, its own row temperature) and "Water" over Rivers, Lakes, Islands; the labels 80 units
  wide (French's "Étendue des températures"). Since 2026-11-29 the groups are random_map.cs's classes (the player:
  "the setting app understands the settings cs sections automaticly, maybe the map window should do the same?"):
  rows.h SETTING_GROUPS gives a group's first and last row and its name (the heading's word map_group_<name>), and
  SETTING_SPANS a section's first and last row - the options are every key of [random_map] (mapgen.c MG_OPT_FIRST ..
  MG_OPT_LAST, which were map_layout .. a key named by hand). A group ends at its class's } since (before, a key
  after a group was the group's): Mountains stands between Climate and Water outside any, in the dialog and in
  ageofai_config.exe alike; no other section had a key after a group. The dialog drew the same picture as with its
  own table. The same day the options scroll and the headings fold (the player: "build it now, with the folding
  headings too, than we can split stuff like the starting resources up witout worry"): the dialog as high as its
  rows where the game's window has room, else the window's height at the full font (it shrank to 8 points at 800 x
  600 before) - the options in a band that scrolls by whole rows (the game's scrollbar in the gap before the
  preview, 2 units narrower for it; the wheel anywhere, over a closed dropdown too: its own wheel changed the choice),
  a row the band's edge cuts hidden (the focus off it onto the first shown). A click on a heading folds the group
  (a triangle right / down, as ageofai_config.exe's; kept while the game runs); the dialog keeps its height. The
  game's bar hides itself while its field isn't visible - the dialog in WM_INITDIALOG: synced again when it shows.
  At 800 x 600 in German the 18 rows needed one stop of scroll (Starting resources under the band). Later that day
  (the player: "right now the scrollbar only does full step, is it possible to allow smoth scrolling?") by pixels:
  the ball dragged follows the mouse, the wheel as far as it turned, the knots a row's height; a row the band's
  edge cuts shown cut (a window region of the part within it, md_cut) - PrintWindow draws a child whole whatever
  its region, so a capture shows it uncut: GetWindowRgnBox says what the screen shows. The dialog at most 85 % of
  the game's window high (the player: "in the games menu its taking the whole screen height alredy"). Since
  2026-12-17 the options are a screen of the game's own interface instead of that dialog (dll/screens/map_options.c over
  options.c, of the diplomacy screen's parts), the groups and the folding kept. The menus draw only what changed, over the last
  picture (a game draws the world under its interface each frame): the screen marks all it has as changed every
  frame, its ground opaque. The scenario editor's Create Map with the type chosen opens it
  first (dll/engine/mapgen_ask.c, from the hook of EESEACreateRandomMap.run - its map_type +0x10 the type's index):
  no map then, OK queues the same action again, which makes it, and writes the choices into ageofai.ini (a test: its
  own ini's [autotest]), Cancel makes none. A
  multiplayer game plays the host's (below). The log: `# mapgen: "Age of
  AI" options: ...` before each map, `# mapgen: the options' screen ...` after the screen.
- **Its preview** (the player 2026-11-25): the screen shows the map beside the options, made anew at each change
  (dll/engine/mapgen.c mapgen_preview: 15 ms on 150 tiles a side, 95 ms on 440). The generator's steps run with no
  game's map (g->map NULL): heights, textures, objects into its own arrays, no units, no ground scatter - and the
  game's tile kinds by its own rules, since the walks, the fords and the free tiles depend on them: water deep below
  0.75 steps under, shallows above (with fewer than 3 corners at the water's level), and the cliff pass (0x512FB0)
  as the game runs it, once per run of one cliff type in a row: a tile whose highest corner is a step up and whose
  corners differ by 1.5 steps (less 0.0001) is a cliff and gives its 2 x 2 block (x - 1 .. x, y - 1 .. y) the type's
  textures; then a tile of the run with 3 of its block off the map or of that type's textures so far is one too. In
  the editor the screen has the map's size from the Create Map action (its map_scale +0xC), the seed it will use
  (the ui's seed, drawn by the panel before; New seed draws another, which the map then takes) and the scenario's
  players (editor.world_player_count, 0x918E8C: the Players screen's count + 1 - before Create Map runs the game's 17
  slots all look alike). Checked on four maps of 150 - 440 tiles: every lake, river, mine and forest as the preview
  had it; the game counted fewer cliff tiles (620 against 901) - until 2026-11-27 the preview didn't know that the
  tile's kind setter (EETile vf5 0x516E8C) gives a tile with fewer than 3 corners at the water's level or above its
  water kind whatever is asked, the cliff pass's 9 too: now 5131 against 5080 (320 tiles, many mountains and rivers). The picture: the far end (north) up, the biomes'
  ground, forests darker, the sea by its depth, mountains toward rock, lit from the north-west, mines as dots, starts
  white.
- **On the game setup screen** (2026-11-26, dll/engine/mapgen_button.c): with "Age of AI" chosen in the map type
  list an "Options" button shows beside it - the list narrower, its text box too (the list's SetLocation keeps the
  box's width) - and opens the options for the setup's map size and players; its seed an example, "play this map" keeps
  it for the next game's map (mapgen.c g_mg_keep; the game's own seed for everything else). Hidden on a PC that
  joined a multiplayer game: the host's options are the game's. The screen is built from the UI database, which taught how a control of
  one's own gets onto it: a form keeps its controls in an array by index (UIForm.controls, as long as the database
  makes it - the setup screen 275, its last slots empty; AddControl fills a control's slot only when it is empty) and
  draws those of a second array (controls_drawn, both controls_n long); the mouse finds a control through the form's
  groups. So the button gets both arrays made one longer (copies; the old ones left, the drawing may be in them) and
  its slot at the new end, the list's id (the form finds a control's group by its id) and the list's group. A
  UIButton with the Cancel button's pictures drew a white box (they render only on what the form loaded): it is a
  black box with yellow text. The list has its event only after setup_screen_refresh (0x5CACB8, on the serving PC):
  the button is made there, after the game's own; during the activation's event the form's arrays are still being
  filled. In Art of Conquest the same (its addresses by port_addrs.py).
- **The setup screen's players** (2026-12-16, dll/engine/setup_rows.c; the player: "the skirmish setup screen doesn't
  remember players, citizen count or selected color, also, can you extend it from 8 to 16 possible players?"). The
  screen's form (26, from dbuicontrols.dat) has the controls of 16 rows, 30 pixels apart (type list 30 + i, its text
  46 + i, team 62 + i, colour button 78 + i, citizens 126 + i); the code that brings a row up to date hides each
  control from row 8 on by a `cmp eax, 8` of its own (11 places: spec setup.site_row_*). A single-player setup has
  them patched to 16 (spec setup.slots), a multiplayer lobby back to 8: its chat lies over the rows from the 12th on.
  The game's player numbers start at 1 (0 is nature), so the 16th player is number 16, and the game's own tables by
  player hold 17. The mod's held 16 (0 .. 15, `& 15` the index) until 2026-12-18, so the setup stopped at 15 at first;
  now they are PLAYER_SLOTS long (dll/base/players.h: PLAYERS_MAX 16 + nature, `pslot(i)` the index, `player_set` a
  set of them) and a save of before has its blocks copied over (persist_layout.py ERAS). Remembered: at Start the
  game writes the map and the options into its settings (0x52BC48), never the slots; a new setup's seating (the
  server's connection handler 0x4C26FF) gives each slot its default colour, citizens and team and closes all from the
  third on. So Start writes the slots of a single-player random map into `ageofai\skirmish.ini` and the next setup's
  first refresh after the seating puts them back. A row's type text is picked only when its list is made anew
  (spec setup.row_lists: cleared for each row put back, else it went on saying Closed). The game's map scripts have
  numbers for 2 to 8 players: on the island types' Tiny and Small maps (Medium with 15) a ninth start found no land,
  all 11 tries failed, and the game played the bare map - everybody had lost at once. Now from the third try on the
  water between the islands and the starts' distances from the edge and the middle shrink (map_sizes.c ms_more_room;
  more than 8 players only, so a seed's map for up to 8 stays), and a map all 11 tries failed on is asked for again
  with the next seed (mapgen.c hook_random_map_create).
- **The preview's map is the game's**: a map's corners are the diamond with u and v within half the side and one
  more (read from a game's map: row 0 of 150 tiles has 74 .. 76); with half alone the editor's previews matched by
  luck of their deep water, a game's map parted from its preview now and then.
- **In multiplayer** (2026-11-26): every PC makes the map itself, so all must make it from the host's options. The
  host's Start sends them - [random_map]'s choices, "play this map" and the preview's seed - to every PC as the mod's
  own message (subject MOD_MSG_MAP_OPTIONS) from the Start button's check (setup_functions.lobby_check, 0x5C9D54:
  passed, on the host, with more than one human in the lobby and the mod's type chosen); the button's code sends the
  start message right after, through the same server: the lobby's messages go through the server's
  ProcessGuaranteedLocalUserInput, which calls its ProcessLocalUserInput (the slot the mod sends through) - one queue,
  the options carried out first on every PC, the host's own too. Each PC's map of that game is made from what came
  (`# mapgen: "Age of AI" options (a multiplayer game: the host's)`), then it is forgotten (also when a setup screen is
  set up); a multiplayer game without them (a host without this) plays the defaults. For a message in the lobby the
  mod's kind has to be in the game's table before any game: it goes in right after the game fills the table at the
  program's start (messages_functions.messages_register, its one call 0x53807C - hooked). Checked with
  scripts/test/mp.sh, the host alone with other options (HOST_KEYS): both PCs made the same map from the host's, in
  sync for the 3 minutes; with "play this map" (`mapkeep`) both from its seed.

## Unit AI scripts (.tai)

Each unit type's behaviour is a state machine from `Data\Unit AI Scripts\<name>.tai` (extracted copies:
`local/games/ee/data/unit ai scripts/`, git-ignored). Read from the code (2026-10-23), not yet tried in a game; the name tables (241
conditions, 162 states with their ids) were dumped by a helper, not kept in the repo.
- Which file: dbobjects.dat's record +0xEC (e.g. "Sea Transport"), copied by the EEUnitClass ctor 0x61C35B to class+8;
  0x61D37B -> 0x619AC0 parses it into class+0x370 (Idle, 5000, always added). Parsed once per process, cached by
  name in the map 0x941878. Found through FSPath::FindFile on [0x91978C] ("Unit AI Scripts\<name>.tai"), the path
  every data file takes, so a loose file should override the archive (not tried). 0x5381A3 checksums the .tai files
  with Db\*.dat, Models and the DLLs - most likely the multiplayer version check: changed .tai files probably split
  a multiplayer game.
- Parser 0x619B9D (tokens 0x617AD1, comments 0x617B42): `#include("X.tai")` parses X at that point into the same
  map (no guard: a circular include never ends); `State { line... }`, a line `Cond` / `anyof(a,b)` / `allof(a,b)`
  followed by `true(S)`, `false(S)` or `remove()`. A single `/` starts a comment to the end of the line, the newline
  with it - a comment right after a token joins it to the next line. Nothing is ever reported: an unknown condition
  is id 0 (always false), an unknown state state 0 (no action), a missing file or include skipped, and **a space
  after a comma inside anyof(/allof( silently ends the whole file** (an empty token stops the loop, 0x619CF3; the
  shipped files have none).
- A state defined twice is merged (0x618ED9): lines are appended in file order, except that a line of one bare
  condition (or anyof(X)) replaces an earlier one-condition line of the same condition in its place, and `X remove()`
  deletes it; lines of several conditions and allof(X) always append. Hence fishing boat.tai's allof line before
  the include: the first matching line wins.
- Running: tick 0x5F0F7E (from 0x547E1A), the current state at unit+0x1E8. State evaluate 0x619FF5 takes the first
  line that returns nonzero (line 0x618CCB: allof/anyof short-circuit, a missing branch is 0 - a `true(X)` line whose
  condition is false falls through); no line taken = the state again next tick (Idle every 350 ms); one transition a
  tick. States are actions: entering one runs it once (class vf+0x74, base 0x61AD41, else the goal's vf+0x40).
  Conditions ask the unit's goal first (vf+0x64), then the class switch 0x61B677, else false; a goal that answers
  while +0x1EC != +0x1F0 pops (0x5EE965). SetState 0x5EFCF0 with an id the script lacks leaves a NULL state: the unit
  freezes.
- Idle (0x61B05B) keeps the unit's goal; without one it tells the path manager 0x917D00 (not an idle list: "Routes"). PrepareToMove goes
  Idle after the goal's retries. UnderAttack (2018) is entered from EEUnit::TakeDamage 0x617423 only from Idle and
  only if the script has it; CheckRange from outside only when an EEUGAttackUnit is retargeted (0x62CD12).
  ObstacleDetected: unit+0x20C set, or +0x248 above 4000 x rnd(0.75, 1.25) ms ("Collision"). CanIMove: the top
  speed (0x46123F) > 0.1. MovePreparationComplete: unit+0x33E (path ready, set 0x4A2BA0) and waypoints +0x8C > 0.
- Transports (transport.tai, load container.tai, sea transport.tai): NoMoreLoadableUnitsToPickUp (EEUGLoadContainer
  vf64 0x613C20) = full or the pending passengers (goal+0x20) none; HaveReachedRendezvousPoint distance <= 1.0 to
  goal+0x54 (transport) / +0x5C (passenger); WaitForPassengers (0x6137C7) only idles, no time limit. The pending
  passengers are a std::vector in the load goal at +0x20 (begin +0x28, end +0x2C; vf33 sums their types' +0x558, vf34
  the transport's +0x2A4). A passenger leaves the pending set by loading, by CannotReachContainer (0x6137B8, only when
  both it and the transport have no waypoints left) or by the load goal's vf19 0x613992(unit) (AoC 0x626229, the same
  slot): if the unit is in nothing (+0x1D8 = 0) and the holder's current goal is a load goal, it is erased there.
  State ids (the table 0x618E11, 162 names; unit+0x1E8 -> +0x24, the same in AoC): Idle 5000, ReacquireGoal 5001,
  PrepareToMove 8000, GetNextMoveWaypoint 9000, RepathAroundObstacle 9002, TurnToUnitFacing 9006, Advance 10003,
  LoadIntoContainer 12000, UnloadTransport 12001, PickedUpLoadableUnits 12003, WaitForPassengers 12010,
  WaitForTransport 12011, CannotReachContainer 12012. SetState 0x5EFCF0 (`unit_set_state`) is what every order
  ends with (8000; the mod had it as "unit_say").
  Two ways a transport hangs, read from the code; logged (dll/ai/transports.c, `transport_log=1`, scripts/results/transports.py)
  in 72 island games (2026-10-23, Small Islands large, Copper Age, 3-4 AIs, 45 min): the first is common, the second
  never happened. (1) WaitForPassengers for ever while no pending passenger is coming: in 24 games 106 such waits,
  13322 s together (about 9 minutes of transport time a game), the longest 664 s, some until the game's end or until
  the transport sank. The passengers were mostly the game's own crossings' (not the landing's: it gives its load goals
  again every 30 s), standing Idle *without any goal* (not with their board goal, as guessed from the code), or off
  on another order (an attack, a move) - the vf19 erase did not happen for them. (2) RepathAroundObstacle false(Idle)
  leaving a blocked transport Idle with its unload goal and passengers aboard: 0 in 72 games. Damage doesn't stop a
  transport (no UnderAttack state), and Advance's NoMoreLoadableUnitsToPickUp line doesn't cut an unload trip short
  (the unload goal doesn't answer it).
  The mod's watchdog (always on since 2026-11-28; it was `transport_watchdog`): after 30 s in WaitForPassengers the pending passengers that
  aren't coming (dead, inside something, no goal, another order, idle with the board goal) are let go through vf19;
  a transport Idle 20 s with its unload and passengers aboard gets PrepareToMove (at most 3 times). Measured: the
  waits for nobody fell from 13322 to 3511 s (24 games, the same seeds), the transports let go sail on within
  25-140 s; head-to-head (48 games, 4 AIs, two with it, `v_transport_watchdog`): those waits 10224 s (A) vs 3821 s
  (B), but soldiers +0.35 (se 1.76), kills -1.68 (se 1.30), losses +0.32 (se 1.28), razed -0.15 (se 0.15) - no gain
  in the games' outcome, so it stays off. No .tai edit needed for it (an edited .tai probably breaks the multiplayer
  checksum, 0x5381A3).
- The player's load command, EEMLoadTransport (vtable 0x824E00, made by the UI at 0x404xxx: type 0x67, +0x10 the
  clicked transport's id = its object's +0x24, +0x14 a unit's id or -1), Execute 0x4B9446: the player by the
  message's sender byte (0x52E6EF), -1 = the player's selection (player +0x9BC, EEGroup: slot 6 count, slot 5 the i-th
  unit), the transport's type vf63 0x60A1FE splits them into those it may carry (each unit alone: +0x335, +0x250
  flags, not inside anything (+0x1D8), not on water, the class's vf60 0x609095: its class +0x4B4 against the unit
  type's flags +0x601..+0x604) and the rest; a new load goal (0x61487F) for the transport, or the units added to the
  one under way (0x613277 -> 0x61321D each); each unit its part (goal vf4), state 8000; the rest walk to the meeting
  point in groups. No room check: every unit goes to the one transport, those beyond its room are turned back at its
  side (ContainerIsFull -> BumpExtraLoadableUnits; the room left is the transport's +0x2A4, a unit takes its type's
  +0x558). The meeting point (goal +0x54 the transport's tile, +0x5C the units'; HaveReachedRendezvousPoint) comes
  from the transport class's vf56 (EEUCNavalTransport 0x6072E3) toward the first of the units; when the region map
  (0x412F4C) gives the transport's tile and that unit's the same value it is the transport's own tile for both - a
  transport 2-4 tiles off the beach then waits there, the units can't reach it and drop out (seen: 0 of 10 aboard).
  The unload command EEMUnloadTransport (0x828AC4, Execute 0x4BF756; +0x14/+0x18 the tile) gives the selected group one
  unload goal at that tile. The mod's transport_split / transport_unload_spread (dll/ai/transports.c) hook both
  Executes. The unit id (+0x24, player in bits 24..31) finds the unit back through 0x53B889 on data_game_game_state (its
  handle's +0x30). The sender byte (+0xA) is the player's +0x464, not its index.
- A command's markers are graphical effects (ids: game/api/ui.c's enum gfx_kind; 0x404C83 maps an id to its record):
  - The click confirmation: the mouse click (EEAMouseClick::vf3, 0x403CF1) draws it itself on the clicking PC, before
    the message runs, at 0x404A26 - 0xD3 on the unit clicked or 0xD1 on the ground - through 0x4FB6D4 on the graphical
    effects [0x918E1C] (thiscall(unit or 0, float pos[3], kind, int *handle, 0); its result is no success flag, the
    handle tells), then the effect (0x4FBE3E by handle) +0x2D = 1, +0x20 = the player who sees it (+0x45C), +0x2E = 0.
    0x663138 (pos, unit or 0) draws the same for the player on this PC. An effect goes by its handle through 0x4FBEB2
    (the area effects end theirs so); 0x4FBE3E gives NULL once it is gone (it fades).
  - The yellow circles: 0x4B12A2 (cdecl(group, 0, owner, how, 0), in the simulation on every PC, seen by the owner) at
    the group's units' goals - 0xB8 one with each unit at its goal, 0xBA one at the goal without a unit, 0xB9 the
    attack-ground's. Called by the orders' Executes and by the group's hand-out of its goal (0x5DD463); the unload's
    (state 12001, 0x5DB641) calls it last with how 0xBB at 0x5DCDBD: a 0xB8 at each transport's goal - the "3 circles
    where one ship goes" with one goal for all. The unload Execute's own call (0x4BF997) is in its move branch only.
  - The mod's split and spread (transports.c) take the click confirmation away and give each transport its own
    yellow circle: the unload's spread runs in that 0x5DCDBD call before the circles are drawn; the load draws a 0xBA
    at each transport's meeting point (the split bypasses the load Execute): drawn without a unit (with the transport it
    was drawn on the transport), then given the size vf12 gives a transport (below).
  - These circles are EEE3DCommandConfirmation (type 0x41 of 0x4FB6D4; vf12 0x4E2855): its record's +0x60 picks the
    colour - 0 by the unit's order (its goal there a location: by the tile; else the unit's goal +0x1EC an unload: the
    yellow 0x8D2380, otherwise 0x8D2360 - purple, seen with a load), 1-4 a fixed one (0xBA: yellow) - and its size and
    time (+0x74, +0x78 from the record's +0x1C, +0x18) are scaled by the unit's type +0x464; without a unit they stay
    the record's, and a 0xBA ended before it had grown (seen). vf12 runs once, in 0x4FB6D4 (its slot 12 call). EEEffect::vf9 ends an effect at once whose +0x2D is set
    and whose +0x20 isn't this PC's player index.

## Resource manager details

- Update 0x48D263: ComputeTargets 0x48D0A2 every 5 s (call site 0x48D347), AssignCitizens 0x48A554 every 10 s
  (call site 0x48D36A). Timers at +0x16C..+0x17C, serializer 0x48C5B2.
- ComputeTargets: targets proportional to each resource's share of the demand, times all citizens. A negative
  minimum shift permanently rewrites the demand, and the mine cap counter isn't reset per type (bugs).
- AssignCitizens: fills deficits per type. Mines go via 0x48C204 (free slot, no enemy near, same continent),
  leftovers via 0x48A1AE (mines, then wood 0x48C060). Surplus workers are never taken back.
- Demand: added by 0x48B9E9 (costs via AdjustCost), subtracted by 0x48D050 / 0x48B6E8 and by AddResource.
- Unit type table 0x9418A0 has 0x300 slots (the game loops to 0x9424A0; type ids 0..723 used, dll type_data()); typedata +0x4B4 class_id: 5 land units (siege
  included), 4 ships, 2 buildings. 0x555710(type, 0x20, 0) thiscall on the player: can train/build one now
  (available, affordable, building/builder, pop room) - true for campaign heroes too.
- Damage effect EEEDamagedEffect::vf19 0x4F8048: model = unit vtable +0x54; 0x4D291F(index, state) looks up
  model+0x14C[state] -> map [model+0x234 + index*4]. A model with an inner map without head crashed (0x4D3BD3)
  twice; guarded at 0x4F80A4.
- Building plan: cm 0x46CD18 (attention flag 4) works through a list of {type, wanted count}; 0x2F = "the tower
  of the epoch". Spot finder 0x467B1E: towers (47, 461-466, 328) 0x466ED4 (samples along paths from the base);
  walls have no spot. Placement test 0x62E940 cdecl char(player, type, x, y, w, h, 0), w = h = typedata +0x58C.
  A build queue entry with a position skips the spot finder.
- Wall manager cm+0x48 (EECPWallManager, main 0x499E20, from the Copper Age): plans a ring around the base and
  builds it segment by segment with 0x497C3F thiscall(wm, int from[2], int to[2], type, char register) - picks
  citizens near `from` (0x48F463) and sends them an EEMBuildWall command like a player's; `register` = 1 puts
  the new pieces into the ring plan (0x499C34).
- Research manager (cm+0x40, Update 0x486A74): +8 vector = pool of candidate techs; +0x18 + e*0x10 = scheduled
  lists per epoch (vector begin/end), researched by 0x4865D3 one per tick; +0x114 epoch. Random planner 0x4858D9
  (every player+0xE04 s x random) only while +0x11A is set; schedules with 0x485F57(tech) (requests the building,
  adds demand). Tech record (tech tree lookup 0x4019A1): +4 researched, +6 available, +8 data (+0x24.. cost,
  +0x50 effect list index: 0x93B1B8 + i*0x10, +4 ids, +8 count; effect 0x919E70 + id*0x44: +0x14 unit type
  (-1 all), +0x20 kind (2 = attribute), +0x2C attribute (0x1A.. gathering rates)).
- Attention 0x42F912: per period only player+0xE20 + 1 (4+1) activities are enabled, ordered by strategy +0xA28:
  0 cm+0x7A (request epoch requirement techs), 1 rm+0x188, 2 rs+0x11A (random research), 3 um+0x140, 4 cm+0x7B
  (build manager pass in 0x46CD18), 5 cm+0x7C, 6 [b8c+0x4C]+0x48, 7 b98+0x2D, 8 b8c+0x62.
- AI population cap 0x42F7A5 (every minute; callers 0x4311E5, 0x43FA9B, 0x474AF0) -> player +0xCCC: (2.4 x the
  largest human population (0x556E11, capped at the limit) + 0.6 x the game limit (EEPlayer vf31 0x556EBC)) / 3
  (dbcpbehavior records 92/93 fval) x difficulty % (record 98: easy 70, medium 90, hard 140 - +0xDF0/+0xDF4/+0xDF8,
  x 0.01) - not clamped to the limit. The game limit instead with Ignorieren (+0xF02) or 0x431141 (setting 0x9187FC
  = 4, not a scenario). Mod: pop_follow_human=0 sets +0xCCC to the game limit after it.
- Citizens wanted = citizen share (player+0xBDC, 0.45 by default) x population cap (0x48EDDB); trained in
  batches of up to 10. Military slots = (1 - share) x cap (0x47049E); set by 0x43F42E (scenario trigger).
- Mine search 0x48C204 thiscall(rm, type, unit, reverse): first site in zone order (reverse = from the last zone)
  with a free slot (gatherers 0x52E5F7 < table 0x48E817(0x16) = 6), amount > 0, explored, no enemy near, the unit's
  continent - distance plays no part. Mines hold 300000.
- Assign to site 0x48C81C thiscall(rm, unit, site, 0): new gather target (EEUGGather), moves the unit between the
  resource lists (0x48B662 remove, 0x48A4EC add). AssignCitizens only hands out idle citizens (no goal, or a
  finished gather goal).
- Farms (type 0x2A, 8 around a granary): unit manager (cm+0x44) per-type list 0x48F8AF thiscall(um, type) -> deque
  (+0xC first, +0x10 count). [field+0x30]+0x340 = finished. AssignCitizens: food shortfall left after wild food
  -> finished fields without gatherer 0x48BFD0 -> unfinished ones 0x48BF4F, builders only while player +0xEFA = 0
  (order at 0x48B118: new(0x5C), EEUGBuildRepair ctor 0x60BAD0(goal, player, building, 1) - target at goal+0x3C,
  resolved via +0x30/+0x1CC -, 0x5F05BD(unit, goal, 0, 0), 0x5EFCF0(unit, 0x1F51), type vf 0x74(unit)); with
  +0xEFA set it trains/sends fishing boats instead (0x48FB05, 0x48C424). +0xEFA is set by 0x4307A7: water map
  (world +0x181730 bit 0) and >= 10 fish (type 0x13B, 0x4312E3). A field takes 50 wood when construction starts
  (not through vf45); without it the builder stops. 0x52E5F7 counts only gatherers at the field. New
  foundation: 0x62EF8A cdecl(player, type, x, y) (the build manager's building creation; pays the cost except
  for fields). The placement 0x46580A with type 0x2A only orders builders to an existing foundation - without
  one it constructs EEUGBuildRepair for a null building and crashes (0x60BB19). The building plan (cm+8: list,
  node +0xC type, +0x10 wanted; console `plan P`) holds only houses on random maps.
- Research: EETechTreeNode::vf6 0x5BF335 (vtable slot 0x830874) marks a tech researched (+4) and applies its effects
  (available +6, ids 1000..14999, data +0x48 not 3/5) - every research ends there; the cost is paid when it is
  queued (production queue 0x5E8908, also EEMResearchTechnology::vf10). 0x5BDDBD(cat) thiscall(node): vf6 on every
  child (node +0x24 vector, 0x20-byte nodes) of that category - EEComputerPlayer::vf41 (epoch reached, 0x43D330, call
  0x43D365) does it with 7 on the epoch's node: the line upgrades (effect kind 0x13 = upgrade unit type +0x14) free.
- Line upgrades (effect kind 0x13, 0x5BA59D): the player's finished objects of the old type (0x6363CD) are converted
  by 0x62F192 cdecl(unit, player index, 0x9418A0[new type]) - hit points in proportion - and the old type can no
  longer be built (0x555710). Nothing converts what is finished later: an AI build queue entry naming the old type
  (its queue holds {type, x, y}) is laid out as the old type. defence.c: upgraded_type (placement) and
  upgrade_stragglers (every 30 s). Tower line 47, 461-466; walls 467-472; gates 473, 454, 444, 443, 442, 294.
- Spending: EEComputerPlayer::vf45 0x43F53D (pay a unit/building/tech; skips record +0x4C epoch 0..13: a computer player's
  epochs are free, its check vf32 0x431502 passes them whatever the stock is; the mod's AIs pay since 2026-12-19, econ.c
  hook_pay THE EPOCHS ARE PAID; an epoch's research time, EETechTreeEpoch::vf4 0x5BD685, is half the data's for a computer
  player - the mod's get a human's, econ.c hook_epoch_time) -> vf46
  0x43F526 (stock[type] -= amount). Units and research are paid from the production queue 0x5E8908, buildings
  from 0x62EF8A. AddResource (vf18) is income only.
- Resource zones (player+0xB50, map-wide, shared by all players, 0x28 bytes, +0x18 active for this AI, +8 vector
  of sites). 0x4886F2(zone, 2) returns a site.

## Civilization manager details

- cm (player+0xB90, Update 0x46E2C7): +0x4C player, +0x50 current build project, timers +0x58 next epoch attempt,
  +0x5C, +0x60 military buildings (31 s), +0x64 build, +0x68, +0x6C (59 s), +0x75 one-time setup done,
  +0x76 epoch requirement pending.
- Epoch: SetNextEpochAdvanceTime 0x46DE8C = random(record 28 min..max) minutes x difficulty factor, x2 when
  ahead of / /2 when behind the highest human epoch (0x46D436; only with Ignorieren +0xF02 clear); AttemptEpochAdvance
  0x46C966 asks the research manager once for the required techs (0x4860D6), and with +0xF02 clear waits a minute
  while its current epoch is above the highest human's (one epoch ahead at most).
- Catch-up, whatever +0xF02 says: a human reaching a new epoch (EEPlayer::vf41 0x55A569, its vf29 = human) makes
  every computer player behind it redraw its attempt (0x431533) to now + random(+0xD68..+0xD6C minutes, the
  behaviour table, x the difficulty's factor; 1-2 minutes in epoch 9) - unless it already lies in that window. Test
  2026-10-21 (`epochup` on the idle human, Continental e3): the AIs followed 5.7-6.3 minutes later in every pacing
  mode; without the human's advance they stayed (timer 53 min). The mod skips it for epoch_pacing=timer (its one
  call 0x55A5B5 / AoC 0x569633; AoC's 0x42F064 is the same function). The tech tree's epoch: 0x5BC893 sets it (event 0xC,
  availability), 0x5BC15D the next one (the cheat EEMIncrementEpic); the epoch tech isn't grantable (vf6 refuses
  category 3).
- Build manager (cm+0x3C): init 0x465E4F (placement area at +0x11C, per-epoch build lists at +4 + i*0x14);
  the lists are 14 deques of {type, x, y} (0x155 per block, front 0x44CD5E, pop 0x44CAAF, append 0x468C37);
  Update 0x468540 every 3 s: the first list whose front 0x555710 (available, affordable, a builder) passes is
  placed with 0x46580A(type, x, y) (one call site, 0x468629) and the round ends - a failed placement goes back
  into its list, so an unplaceable front blocks every later list (type 395 "Single Player Settlement" on random
  maps). 0x465A8E re-plans missing buildings every 120 s.
  base position +0x12C/+0x130; enemy near 0x4660B9(x, y).
- Research manager (cm+0x40): +0x110 next research, +0x118 initialised.

- Attack subgroup stats: 0x4504FD sums the member records (subgroup +0x50 vector, record +0x44 = unit) through
  0x450554 without a null check. One crash (giga_tst.ees, 289.8 min, `read 00000034` at 0x450559): in the AI step
  right after P4 and P5 surrendered and P2 called off its attacks on P5 (0x43033E with 1 -> 0x454B90: each subgroup
  hands its units back, 0x455C90, and is released). Stack 0x483ADE -> 0x4824BF -> 0x450E07 (unit into an attack
  group) -> 0x453E10 -> subgroup vf96 -> vf 0x14C 0x45AA2F -> 0x4504FD. Not reproduced (the replay's diplomacy
  differed); the call at 0x450546 now skips a record without its unit and logs it ("# engine guard: attack subgroup").

## Selection

- Double-click (EEUICSelectUnits::vf15 0x643583: all units of the clicked type on screen) and the box (vf14) call
  0x40337D(rect, ..., type or 0x2FF, ...), which builds EEMSelectUnits (0x4BD072, 0x138 bytes, ids 0x4E/0x4F/0x50):
  units found by 0x50F589 (thiscall 0x9125D8), packed by 0x4BD15A (cdecl: list, player +0x45C, out +0x34) into
  256 bytes, length byte at +0x134; 0x4BD2C4 (cdecl: buf, len, vector) unpacks (constructor, deserialize 0x4BD436).
  vf10 0x4BD35E -> 0x55B3FB on the player adds them to the selected group (player +0x9BC, EEGroup: vf 0x18 count) -
  no limit there. The packer's budget was 63 units (0x3F). Format: byte 0 the ids' bits 24..31, then runs: header
  0x00|n, 0x40|n + bits 8..15, or 0x80|n + bits 8..23 (n <= 63), n bytes of bits 0..7; empty = 0xFF.
  `[general] big_selection` packs the same format up to the 255 bytes (about 240 units; 236 tested), and the rest
  goes after it when the lasso (EEALasso, 0x40337D makes the message by the modifiers) sends it (its slot 1,
  0x40335C: [game.server]'s send): messages of kind 0x4F, the shift box's EEMAddUnitsToSelectedGroup (vtable
  0x824CB4, Execute 0x4B353E -> EEPlayer 0x554887: adds what select would take), or after a control box's 0x50
  (EEMAddAndRemoveUnitsFromSelectedGroup 0x824CE8 -> 0x554640: toggles each) more 0x50 - each made by the same
  constructor and vtable, so an unmodded game reads them. The local player's executes run inside the send (the client
  and server both carry a selection out at once, then give it a new fast-selection number; a later command carries
  the last one's), so the adds' selection sounds (0x53BB1D at 0x554924 / 0x5546E7) are left out while they are sent.
  A plain list (EEMSelectTheseUnits 0x96, 4 bytes an id, no limit) exists too, but its Execute takes each id's unit
  without a check - a unit dead by the time it is carried out on another PC would crash it.

## User interface (spec/game/ui.cs, ui_forms.cs, ui_events.cs, editor.cs, ui_imports.cs; 2026-11-01)

Menus and the game screen are data, not code: `Low-Level Engine.dll`'s UIManager loads the UI database from data.ssa's
db/ - dbuiforms.dat (40 rows of 268 bytes: name +0, music +100, the form id +0xCC = the row, its design resolution
+0xE8 / +0xEC, 800x600 or 1024x768), dbuicontrols.dat (each control's form, rectangle and type +0x110), dbuiback,
dbuifonts, dbuicontrolevents.dat (252 rows of 116 bytes: name +0, id +0x68) and dbuiformevents.dat (21 rows, the form
+0x6C), dbuihotkey. Moving or hiding a menu's button is a change of dbuicontrols.dat or, at run time, of the control
(UIForm::GetControlById, then the control's set_rectangle / set_display_mode slots). The exe adds three things through
EEUIManager ([game.ui_manager]): create_form makes form 11 an EEUIFMainGame, create_user_defined_control the controls of
types 1000..1019 (the minimap, the status buttons, the unit bars, the portrait, the WON.net lists, the post-game graph),
and its 17 event creators turn an event id into the exe's UIEvent - the handler of a button (execute: thiscall(event,
form, ?), ret 8). `scripts/re/ui_classes.py --events` runs each creator for every id under unicorn: 232 ids map to a
class, the same in both builds (EEUIEPCECampaign4, id 89, only in the 2017 update); the creator 0x65A1A5 answers the
form events 1..10 (its classes match dbuiformevents.dat's names), the others control events. The scenario editor is
the exception: its form (EEUIFScenarioEditor) and panels are built in code with their coordinates as immediates
(dll/game/api/editor_layout.h patches them per screen size). The spec now holds the exe's 560 UI classes (the
lobby's WONAPI dialogs and the trigger model EESM* aside) with their vtables, constructors and sizes, their own
functions in the DLL classes' slots, and 455 more of the DLL's UI functions the exe imports: the load-time check grew
from about 660 to 3516 checks (AoC 3474), all hold.

A control of the mod's own in an editor panel (2026-11-03, engine/editor_search.c): the editor's form builds its
panels by a factory (EEUIFScenarioEditor 0x58EB4B, AoC 0x59EF5A: n -> the panel's constructor - 3 the units panel
EESEUnit), each constructor taking the form's running control index (a pointer: every control takes the next one) and
making its controls with the DLL's constructors through their import slots (UITextLabel 0x823D50, UIRadioButton
0x823DA8, UILBString 0x823F54, UIEditBox 0x823D48 - the exe's import table holds them, the spec's ui_imports.cs
leaves the constructors out), then the exe's vtable of the class written over the DLL's, then UIForm::AddControl(control,
group) - the group is the panel's (units 6, the player screen's diplomacy page 8, the trigger screen 0xD), shown
while the panel is. A control's rectangle is at +0x18 as {bottom, left, right, top}. A panel's destructor deletes
its controls one by one (vf0 with 1); UIControl::~UIControl doesn't take a control out of its form - the panels go
only with the form. UIEditBox's slots (the DLL's export names): 24 SetBgOpacity (the editor's 0.4), 26
SetDisplayMode, 28 SetRectangle, 31 UpdateKeyboard (the control with the keyboard, every UI pass), 32
UpdateTranslatedKey (a typed character: WM_CHAR), 35 ProcessEnterKey; the exe's vtable has 36 slots, jumps into the
DLL but for vf0. The units list (EEUIFSELBUnitList) keeps its type ids in a vector at +0x140 beside its lines; its
add (0x5899BC) inserts a type by the list's sort (+0x14C: 0 name, 1 epoch, 2 family; its comparer +0x150), the name
the language file's string of the type's +0x560 (AoC +0x260). The panel's refill (0x58C2F5) runs on the panel's
opening and the sort and category switches' event (EEUIFSEESortUnitList) and builds the list only when the category,
sort or units (scenario's / all) differ from those it built for (+0x12C / +0x130 / +0x134).

## Drawing

- EEROUnits::vf0 0x503B83 (each frame) collects what is on screen into the global block 0x8D2CB8 (static ctor
  0x506333, dtor 0x5000CA): draw lists +0 (0xC each), 512 records of 0x148 at +0x78 = 0x8D2D30 (ctor 0x506442) for
  units, buildings and missiles, 1536 records of 0x3C at +0x29078 = 0x8FBD30 for small objects (type +0x619: trees,
  decorations), counts 0x912538 / 0x91253C. Room checks: 0x5008B8 (`cmp [0x912538], 0x200` at 0x500996, `< 0x600`),
  0x5035AD gets the cap as an argument (push 0x200 at 0x504157). The render thread draws them in 0x50BD9D(records,
  count). Every reference to the unit records (disassembly scan of .text): 0x5007B1/0x5007CA (game-start init loop,
  start and end), 0x503C68, 0x503ECF, 0x503FCB (+0xFC), 0x5043B4, 0x50DC59. Measured (360 longbows fighting): up to 445
  objects; 600: the original list stays at 512 (full), `[display] draw_limit` 4096: up to 727.
- The collection goes tile by tile (the map's tiles, MAP +0x1816D4) and asks each tile first: 0x404A8A (unit_vis_explored)
  false - left out with everything on it; 0x44E46E false (explored, not in sight) - only the remembered objects. Both
  read the tile's sight count for the viewed player (+0xC: a uint16 per player slot, player +0x45C, two to a dword):
  0 unexplored, 1 explored, 2 + n while n of the player's units see it - but only its low byte. The count changes in
  three RTSTile methods only (a scan of every function for writes through the slot's shift): 0x519F4F +1 (a low byte
  of 0 -> set to 2, else +1 on the whole 16 bits), 0x519E26 -1 (while the low byte > 1), 0x51979C set (0 / 1 / 2:
  the fog's reset 0x517E3A, the explore-all paths); its 19 readers all take the low byte (unit_vis_explored, 0x44E46E,
  0x40F478, the fog's, the minimap's, the viewed player's copy 0x55BC4E into MAP +0x17B598), one its size: the
  minimap's rebuild 0x5150F2 -> 0x514A8A adds count - 1 to its pixel's own count (+0x1015C, 64 x 64 shorts, kept
  +1 / -1 by 0x51426E / 0x5141E9 after that). So at 256 units a tile read unexplored (not drawn), at 257 explored
  only (no units drawn), and the next add restarted the count at 2 - below the units still seeing it, so it reached
  1 (fog) while they stood there. The player's 5600 archers: along a row 3, 43, 67, 102, 127, 151, 167 rising
  with the crowd, on another 224, 250, 16, 24 - wrapped. `[patches] sight_counts` (dll/engine/sight.c) replaces the add and remove and gives the minimap's
  rebuild the rest. AoC: the same code (port_addrs 100%).
- The minimap (RTSMiniMap, global 0x9428A8, 0x12188 bytes) keeps per cell of a 64 x 64 grid two dot lists (+0x15C:
  {first, count}, 16-byte nodes, next +0xC; +0x815C: 24-byte nodes, next +0x14) and a uint16 sight count (+0x1015C);
  a tile's cell comes from its GETransformation at +0xA4 (the imported Apply, IAT 0x8231C4) and is used unchecked. A
  unit in the corners of the tile square outside the map's diamond (MAP_EDGE_SUM/_2/DIFF) gets a cell outside the
  grid (tile 40,40 of a 210-tile map: -7,32; 100,90 of a small one: 65,33), its dot added at 0x515F27 lands in the
  neighbouring memory, and the game crashed a minute later in the lists (0x516079 read via 0x514305, 0x516235 write
  via 0x515D68 from EEWorld::vf10). The game never puts a unit there; the test command `spawn` did (2026-10-24, found
  with a diagnostic build hooking that Apply and walking the lists after every step: broken in the step after the
  first out-of-grid dot).
- A second sight count, for the viewed player only: the map's view table (MAP_VIEW_ROWS, map +0x17B598, AoC
  +0x18F49C: a row of {first x, length, data} per y, 4 bytes an x - its uint16 the count, bytes 2 and 3 other uses).
  Kept in 16 bits beside the tiles' (0x55EA8B: 0 -> 2, else +1; 0x55E904 / 0x5F896F: -1 with no floor), so in the
  original it stays right where the tile's own wrapped (304 against the tile's 49) - until its refill from the
  tiles (0x55BC4E, AoC 0x56AEC0: a load, a change of the viewed player) takes their low byte: 304 -> 49, and the
  plain -1 then runs it to 0 and below while units stand there. `sight_counts` refills it with the whole count.
- The small objects' list (1536 records of 0x3C at 0x8FBD30, count 0x91253C): referenced only by the room check
  0x5008B8 (`cmp [0x91253C], 0x600`), the collection (records +0, +0x24), the sub-objects' call 0x502224 (push 0x600)
  and the frame's start and end (0x500CE6: each record's +0xC handle released); the static constructor zeroes each
  record's first 3 dwords. `draw_limit` moves it to three times the main list's size (patch_draw_small).
- The graphics thread: RTSGraphics starts it (TSScheduler::CreateThread, thread function 0x50FE16; AoC's Sleep call 0x51A4A7).
  Its loop: TSThread::Receive; unless 0x67E7CC says no or the object's +0x56 / +0x59 are set, ISMouse::RefreshXY,
  mouse_update (0x50FEC8, the only one of its four calls on this path), its vtable slot 4 (1, 1) - a frame; then
  `push 1; call [Sleep]` (0x50FEE6) after every pass, drawn or not. At Windows' default timer resolution Sleep(1) is
  ~15 ms; DDrawCompat's issue 251 (narzoul: "wastes 1-2 milliseconds from the next frame time") made it Sleep(0)
  (tweaks.dll's SetSleepToZero). The simulation is RTSPhysics' thread: the frame rate doesn't pace it. `[display]
  frame_wait` (engine/display.c): auto yields until 100 ms after the last pass through that mouse_update call. The
  thread's messages (RTSGraphics::vf2 0x50FF22): 0x401 sets +0x59 (the end), 0x402 holds the drawing (+0x57 = 0,
  +0x56 = 1), 0x403 goes on (+0x58 = 0, +0x56 = 0). Headless, 7.5x, Continental, 25 game minutes: Sleep(1) ~290 fps
  at 0.58 cores, Sleep(0) 500-740 fps at ~1 core (the spread: other test games beside it), the same real time; auto
  ~525 passes a second, none of them a Sleep(1), while the game ran.
- The display DLLs' vertex buffers (D3DVERTEXBUFFERDESC on the stack, then IDirect3D7::CreateVertexBuffer, vtable +0x14):
  DX7HRDisplay.dll one (0xA22A: caps 0x10800 = write-only + system memory, FVF 0x152, 2442 vertices), DX7HRTnLDisplay.dll
  two - 0xA2BF the same, 0xF46B per rasterizer state with caps 0x10000 (video memory). Each lock of the video memory one
  waits for the graphics card (issue 251: T&L 105 -> 315 fps natively, 18 -> 170 with DDrawCompat, on a big map);
  `[display] vertex_sysmem` adds the system memory flag (0xF475, AoC 0x103CE). AoC's three have 2400 vertices (0x960),
  the 2017 update's 2442 - a model part over the count crashes (issue 251), more makes no frames.

## Sound

- gSoundManager 0x919848 (Low-Level Engine.dll SESoundManager, constructed 0x530000 area with (path, mixer, 50, 0)),
  mixer +0x70 (SEMixer: the Miles mixer plugin's SPIM* functions as fields, e.g. +0xB0 GetMaximumChannelCount,
  +0xD8 SetChannelSample, +0xD0 PlayChannel - cdecl), channels +0x88, channel slots +0x20 vector.
- "Max Number Of Sounds (percent)" (registry HKCU\Software\SSSI\Empire Earth): channels = round(percent x mixer
  maximum), at least 8 (SetMaxChannels, at start and in 0x5C0000 area). The Miles Sound System Mixer.dll maximum is
  DirectSound's dwFreeHwMixingAllBuffers when 1..64, else 16 - Windows since Vista reports 0, so 16: 0-53% = 8 channels,
  100% = 16. Miles itself allows 64 samples (DIG_MIXER_CHANNELS set to 64), 22 kHz 16-bit stereo, DirectSound.
- Play (0x1005B575, relative to the DLL's base 0x10000000): volume 0 without the queue flag returns at once (sounds out
  of earshot). Each sound has a fixed number of copies (0x1005ABDD); with all copies on a channel (0x1005AC64) the play
  is dropped silently unless one copy is under 1% from its end (0x1005BA08). Then categories (all 50 at 100% of the
  channels), then a free channel (0x1005AA1F) or a finished one (0x1005A992, never a looping one) or a lower-priority
  one (0x1005A7E9 - looping sounds go first, to the paused queue). The paused queue resumes without checking results.
- Measured (`sound_log`, aitest.ees 25 -> 33 min, same game): 1251 audible plays; 16 channels dropped 557 (all for
  busy copies), 8 channels 665 (421 copies + 244 no channel). Ten subs moving on Large Islands: 6 of 10 "move"
  loops dropped for busy copies at 8 and 16 channels alike. The mixer never refused a sample.
- The options slider goes to 200% (registry value 0..200): 200% asks SetMaxChannels for 32, the mixer creates 16
  (CreateChannels clamps to its maximum) but the manager keeps 32 slots. On slots 16..31 SetChannelSample returns 10
  (channel out of range), nothing plays, and the node stays there (IsChannelBusyPlaying is never 6 for it, so
  DumpNonPlayingChannels never frees it): a looping sound keeps its copy for good. SetMaxChannels in a running game
  pauses every looping sound, and the paused queue resumes from the highest channel down - straight onto the dead
  ones (seen: ambience id 56 on channel 31 after 8 -> 32). `[sound] sound_clamp_channels` holds SetMaxChannels to
  GetMaximumChannelCount (IAT 0x823AD4).
- `[sound] sound_channels` writes the mixer maximum (the global behind SPIMGetMaximumChannelCount `mov eax, [addr]; ret`)
  before the game's first SetMaxChannels and recomputes the count from 0x9193B8 (slider, 1.0 = 100%). 63 Miles
  handles allocate fine (DIG_MIXER_CHANNELS 64, one kept by the plugin). aitest.ees 25 -> 33 min at 100%: 16 channels
  lost 3 audible sounds for want of a channel, 32 none; ~955 more were dropped for busy copies either way.
- The mixer plugin's startup (Miles Sound System Mixer.dll +0x1238 .. +0x1266: AIL_set_redist_directory, AIL_startup,
  AIL_set_preference) opens the driver with `AIL_open_digital_driver(22050, 16, 2, 1)` (the push of 22050 at +0x1261,
  the same in AoC's build of the plugin) and keeps the handle at +0x5318. The engine loads the plugin after
  ageofai.dll (the folder's DLLs by name) and loads it twice; `[sound] sound_sample_rate` (engine/sound.c) changes the push
  at each load (LdrRegisterDllNotification: before its DllMain), before the startup runs.

## Misc

- Civ selection: the civ timer (EEMCivTimerExpired 0x4B4F9C) opens the civ dialog when the local player
  has +0xB46 == 0 and +0x467 == 0. The dialog freezes game time (not the pause flag).
- Command line: only `hostgame`, `joinbyip`, `update_saved_games` and `-loadgame "name.ees"` (no space after
  the name, no '-' or '/' in it; parser 0x522A36, loader 0x521F94).
- Intro movies: AddMovie calls at 0x538909/0x53892A/0x538945.
- Saving: EEASaveGame (vtable 0x825084, 0x30 bytes, ctor 0x404FA1(const UString &file, bool, UString folder
  by value)), queued like the pause action; the folder is relative to the game folder ("data\Saved Games\").
- Chat line: 0x661E91 thiscall(ui [0x91977C], const int colour[3] (player +0x438), UWideString *name (player
  +0x24), UWideString *text, display ms, 0; ret 0x14) posts message 0x418 to the UI thread - callable from any
  thread. Shows "name text" top left in the player's colour. UWideString through EE.exe's imports: ctor
  [0x8231A4], operator=(const char *) [0x823224], dtor [0x823AEC].
- The AI's own chat: EECPPlayerInteractionManager 0x484EB3 thiscall(pim, base string id, ms) shows string
  base + 0..9 (not the variant used last). Bases: 12000 wonder threatened, 12100/12200 help for an ally's wonder
  / none, 12300/12330/12360 land/air/naval help on a flare, 12400 no help, 12500 war declared on the AI
  (0x46FFB7). Nothing else in the AI talks; dll/voice/chat.c adds the mod's own lines.
- AI diplomacy does not exist: EECPDiplomacyManager (ctor 0x47AB80, vtable 0x8279E0) has only its destructor -
  no update, no reaction. Stances are one-way (+0x9E4[i] = this player's stance towards i): a human declaring
  war on an AI (EEMSetDiplomaticStance::vf10 0x4BDDCC -> 0x52D5D7(from, to, stance) -> SetDiplomacy 0x55B8E1)
  changes only the human's side; the AI stays allied. 0x46FFB7 (revenge attack + 12500 taunt) runs only from
  EEMAttackPlayers (0x4B3851 -> 0x5346E4) and only if the AI already counts the player as enemy.
  0x52D5D7 is thiscall(game state 0x918300 - players at +0x74, count +0xCC, teams +0x9B4); 0x46FFB7 is
  thiscall(combat manager = player +0xB8C, declaring player): target = his most attractive object (0x470FF5, none ->
  nothing), attack on it (0x472427), taunt through the interaction manager (player +0xB9C). dll/ai/diplo.c answers war.
- Locked teams: byte 0x918E9F (the diplomacy screen disables its stance boxes, its OK button sends no stance).
- The native AI lines are called at 0x470040 (12500), 0x4715F8, 0x47166E, 0x47280E, 0x472B9D (rel32 calls).
- Tribute: EEMPayTribute::vf10 0x4BA6BE (vtable 0x8289C0 slot 10): sender id +0xA (player by id 0x52E6EF on the
  game state, compares +0x464), receiver index +0x24, amounts +0x10 food, +0x14 gold, +0x18 iron, +0x1C stone,
  +0x20 wood; paid through player vtable +0x48(resource, amount).
- Player name: +0x24 UWideString (char data at +0x28); assigning it renames the player everywhere (chat, scores).
  Localized epoch names: strings 30145 + epoch (Vorzeit ... Nano-Zeitalter).
- Player colours: table at 0x8CFA74/0x8CFA78 (vector of pointers to {?, float r, g, b}); 0x526B85(index) cdecl ->
  rgb (fallback 0x8CFA60), 0x526B3A thiscall(player, rgb) sets +0x438 rgb and +0x444 a darker copy. Entries 0-16
  are player colours (0 blue, 1 red, 2 yellow, 3 magenta, 4 orange, 5 green, 6 cyan, 7 dark red, 8 dark grey,
  9 purple, 10 grey, 11 silver, 12 light yellow, 13 lime, 14 light blue, 15 pink, 16 a mid grey .45 - players.c's
  "darkgrey2"). The game start (random map / test play) gives humans their slot's colour (+0x24) and every other
  player the next colour no human has, in slot order - a computer slot's colour is ignored (call 0x5262E4, player in
  edi). In the game everything reads the player's rgb, no index is kept.
  The table is data.ssa's db\dbcolortable.dat: 69 records of 168 bytes (a 100-byte name, two ids, two rgb triples -
  the second brighter for yellow, magenta, green, cyan): 0-16 "Player 1 (Blue)" .. "Player 17" (entry 8 is named
  "Lt. Brown" but is a dark grey), 17-31 "Player 18".."32" all white and unused, then the UI's (selected unit,
  battle flash), the minimap's terrain, trees, light (daylight, moon, ambient), resources, "Nocolor". The lobby's
  colour arrows (EEUIELEInc/DecChangeColor) cycle 0-15; the editor's player dialog (0x56AB3F) and a player added in
  the game (0x52E329: the first of 0-16 no player's rgb matches) set the rgb from an index too.
  An rgb of no table entry works (2026-10-22, poked into a running game and set by the colour hook at the start):
  the 3D view reads the player's rgb every frame, a save keeps the rgb itself, chat and diplomacy show it. The
  minimap stores each dot's 16-bit colour when the dot is added (0x513EEA / 0x514305, from +0x438 / +0x444):
  a colour changed mid-game shows there only for new dots - 0x515404 rebuilds them all (its only caller the
  editor's player dialog, 0x5665A4). 0x4D063F maps an rgb back to an index, 0 (blue) when none matches - only
  0x52E7C8 uses it, refilling the setup slots after a load.
  Entries 17-31 hold the players' own colours since 2026-12-21 (game/players.c OWN COLOURS): a setup slot's colour
  may be one of them, the setup screen's square (the row's update, 0x5CC14A: game_color_rgb of the slot's colour)
  and the game start show it with no other change; the lobby's arrows (EEUIELEInc/DecChangeColor +0xC: the colour
  stepped from) take any index, the server too - the mod's OK sets one by the Dec event from one past it.

## Exe builds

The mod's addresses are those of the 1.04 exe with the 2017 "Difficulty Setting & Multiplayer Lobby" update (build
timestamp 0x594D0000). game/api/exe.c `game_build` checks the exe file before installing anything: an FNV-1a hash over every
section but `.rsrc` (`k_exe_builds`, game/api/builds.h); another file plays a column whose checks all hold in it, else gets no hooks and one message (`build_unknown`; below, "An exe of no known file"). All addresses are
in `spec/game/` (gen/ their C), each with a value per known build (the hash's index picks the column): supporting
another build means its hash and its column there - the generated editor layout (`editor_layout.h`) and the two
Low-Level Engine.dll operands of display.c are that build's own as well. Compared on
2026-10-19 (the community setups unpacked with innoextract, nothing run):

| Build | Hash | Code |
|---|---|---|
| GOG 1.04 (this install) | 4FB6A479 | the reference |
| empireearth.eu "Vanilla" setup v1.7.2 (`EE_Setup.exe`, SHA1 134dcacf...) | 4FB6A479 | identical; only `.rsrc` and a signature differ |
| Steam Gold Edition | not checked here | README: the same code + a signature and a DPI manifest |
| NeoEE (`NeoEE_Setup.exe` v1.7.2, game 2.0.0.5) | 3F62B3FB | the same compile (timestamp 0x3D8F43F9, 2002-09-23) with a packer, see below |
| NeoEE, installed 2026-10-27 (`%LOCALAPPDATA%\Programs\Neo Empire Earth`) | 62BC693E | the same again, two code patches more (below); its AoC `EE-AOC.exe` A4FF1307 |

The "2017" exe is evidently the 2002 retail 1.04 code with the copy protection stripped and the import table rebuilt.
NeoEE's exe keeps the protection's layout: section names shuffled, the code at the same RVA and size as ours, an
encrypted 3.4 MB blob at RVA 0x7C1000 (it fills `.cms_t`/`.cms_d`, 0x946000-0x9F2000, zeros in the file, at startup)
and a `.neoee` section. Of its code differences all 32320 but 39 are `call [import]` operands (its import table at RVA
0x72F000, in another order); game globals (`.data`) are identical. The 39: imports routed through `nop; call stub`,
patches at 0x4B98EA, 0x535CDA (the single-instance check, below), 0x67937A..0x6793C3. None of the mod's addresses is
near them; the mod's 23 fixed import-table slots (0x82319C..0x824648) would have to be looked up by name instead.
NeoEE's `Low-Level Engine.dll` changes two network timeouts (0x10052D5B 10000 -> 5000, 0x10053127 75000 -> 25000).
Our (GOG) `Low-Level Engine.dll` differs from the community's in 4 spots, 0x1005E81D-0x1005E8DA: two divisions nopped,
`xor eax,eax` for `inc al`, `jmp` for `je` - apparently a fix for a division by zero (the community's is original
there); the mod's own engine patches are elsewhere.

The installed NeoEE (2026-10-27, compared file against file with the GOG install, nothing run): the exe is the
TryMedia ActiveMARK wrapper with its debugger checks cracked (strings in its second `.rdata`), the game code again
the GOG code but for 32320 import operands and 41 places (the 39 above, 0x7A3A1A / 0x7A3A67 a jump into a stub, 0x7A5ABC
1999 -> 2999). What they are: the lobby's game options allow a population of 4000 instead of 1200 (0x67B002, the
defaults at 0x6793C3 / 0x943700), WON's registry key under HKCU instead of HKLM (0x69F6E1), the registry root
`Software\Neo\Empire Earth` (`.data` strings; engine/game_settings.c already knows it). Every one of the mod's spec
addresses is at least 40 bytes from them, none is in a section the wrapper fills, `.data` and the vtables are the
same; the mod's 29 import-table slots all map by name onto NeoEE's (each of their code references pairs with one
NeoEE slot) - a column of its own would be the `ee` column with those 29 values. Art of Conquest the same: 42 places,
the same patches at AoC's addresses, its 30 slots all found by name. Not large-address-aware (the GOG exe here is,
by 4gb_patch). `Low-Level Engine.dll` as above (none of the mod's 6 RVAs among its changes); `TCP Protocol.dll` has 7
patched places and a `.neoee` section (hole punching), one at the UDP port's `push 0x8236` (0x100019E7) - the test
slots' port patch (slot_ports) would not find all its places. data.ssa's db/ and civilizations/ are vanilla
(decompressed, byte for byte); four loose files in Data/db override them: dbworld.dat (the population limit 1200 ->
4000 and three small values), dbgamevariant.dat, dbstartingresources.dat (more variants and start levels),
dbuicontrols.dat. Beside the exe: dreXmod 3.4 (3.7 MB, much more than the 2021 build here: HUD, lobby, CheatDetector,
TnL vertex buffer, pause rules, autosave on a crash), neoee.dll (loaded by the `.neoee` stub: punch_hole, get_peer),
EEDiscord.dll, DX7HRGame.dll (a resolution limit remover), dgVoodoo 2.82's DDraw.dll / D3DImm.dll.

At the main menu (memory against the file, 2026-10-27): the wrapper runs in the one process (no child) and leaves the
code as the file has it; dreXmod 3.4 patches 116 places, nearly all a 5-byte jmp at a function's start (into
dreXmod.dll), a few operands (the menu's resolution pushes 0x300 / 0x400 -> the game's, 0x65F2F9 / 0x65F304 /
0x65FAC9, beside the mod's other_resolution call sites; a byte 08 -> 0A in the lobby's code). None shares a byte
with a place the mod patches; one is a function the mod calls (player_out 0x52E2B7, dreXmod's jmp at its start:
the call goes through dreXmod as the game's own do). `Low-Level Engine.dll` in memory: 3 changes, none of the mod's.
dreXmod's FixTnLVertexBuffer does what [display] vertex_sysmem does (the caps operand is no longer the original
when the mod looks: "NOT patched", the buffer in system memory all the same).

**dreXmod's camera** (the 2021 build beside the 2017 update, dreXmod.config's `<Camera>`; 2026-11-09: the same save in a copy of
the game folder with it on and off, and the player's running game). What it changes in the normal view (the camera's view,
+0xF4, 0): the eye's distance at full zoom out (.rdata 0x82C700) -20.5 -> -24.75, the far depth (0x82C704) 35 -> 49.5, the map
viewport's field of view (GEViewport 0x919470, +0x25C) 0.5236 -> 0.8415 - each 0.99 x its setting (MaxZ 25, Fog 50, FOV 0.85).
Pitch 35 is the game's own (0x9183C8 -0.6109 with the camera off too). One operand of the code: 0x51568B, in 0x515611, a fixed
-30 degrees (0x82C5C4) -> the camera's pitch (0x9183C8; what that function draws not looked at). Two jumps more into dreXmod
with the camera on, both in the scenario editor's form (0x58E271, 0x58F4E7, not looked at). Where it writes the field of view
is not known: no other code of the exe, the engine or the display DLLs differs. Its Style 3 starts a game in the game's own view
3: the eye 42 back at full zoom out (0x82C708), the far depth 58 (0x82C70C), the camera's lowest height 0.1 instead of 0.4
(0x82C6D0 / 0x82C6D4). The first turn of the wheel puts the view back to 0 (EEUIEWheelZoom), the pipe's `camera zoom` does not:
a test game stays in view 3 with eye 42 and far 58, while the player's plays in view 0 with 24.75 and 49.5 - the renderer's
measurements through the pipe are of a camera the player leaves at the first turn of the wheel.

The mod does this itself since 2026-11-09 ([camera] camera_distance, camera_distance_max, camera_view_distance, camera_fov;
engine/camera.c; dreXmod's camera off in the player's dreXmod.config). The field of view is a global after all: 0x91328C
(AoC 0x929A34), what the camera's step gives SetFieldOfView each time. Past the game's zoom 1 the game's zoom stays at 1,
so the pitch does (0x51DA2D goes NaN above 1), and the eye's distance at 1 and the far depth grow; the eye rides there and the
far depth doesn't, so going in it waits for the ride's end (else the ground is cut off behind the eye). The ride goes 50 tiles a
second with a shortest time of 0.12 s (0x51E79C: 15 x (1 / 0.3) over the distance, at most 2.5 / 0.3 a second), and a camera
move ends it (it snaps): the mod gives every zoom the shortest time. The wheel zooms at the mouse (camera_zoom_at_mouse): the
point of the terrain under the cursor is kept and every frame of the ride the difference is taken off the look-at's two ends (+0x40, +0x78), which leaves the ride running. In full past zoom 1, fading out from there to 0.5: the pitch turns with the zoom below 1, toward the horizon. The fog follows by itself:
its range is the far depth less 8 to the far depth (41.5 .. 49.5, at the furthest 56.9 .. 64.9; `ddinfo` with diag_hooks=1). At
42 tiles back the 8000-unit save's region is 85 x 85 tiles (of the mesh's 101) with the sides' margin 1.49, the top's none.

**The mod on NeoEE (since 2026-10-27):** the `ee` column (builds.h: an exe row names its column), its import slots
found by name in the exe file ([import_slot] - the file: NeoEE's name thunks are the slots themselves, so in memory
they hold the functions); the start's log says `# build: NeoEE (ee's code)` and `# spec: 30 import slots elsewhere
than the spec's`. Two things that took the section's name had to go by BaseOfCode: the copy protection's layout
calls the game's code `.data` and has two `.text` sections (the game's data and its own stub) - image_ranges and
patching.c's scans; and display.c's patch_iat on the exe finds a slot by the function it holds where the name thunks
are the slots. Checked: 15-minute test games, GOG and NeoEE side by side (Continental seed 101, game_seed 1) - all
598 checks hold on both, every hook the same, the economy at 15 minutes within a few citizens (NeoEE's dbworld.dat
differs). AoC's NeoEE exe is a row too, not ready yet (AoC itself is since 2026-11-05). Test runs there: EE_GAME_DIR=<NeoEE's game folder>
(its single-instance check is NeoEE's own nop, run_test.py warns that it found no je to nop), the mod's
ageofai.dll in that folder, and newgame.ees in its Saved Games.

**An exe of no known file (since 2026-10-27):** NeoEE showed that the 1.04 code is one compile in every wrapper - the
retail CD's copy protection, TryMedia's, the 2017 update's with none - so the retail game's no-CD exes (each crack a
file of its own: the protection taken off, the import table rebuilt in its own order, the CD check patched its own
way) should be that code too. exe.c's game_build plays an exe of no row in builds.h in the first ready column whose
checks all hold (build_try: its import slots by name, then the 598), else nothing and the message. The checks are no
byte compare, but 147 of them are pairs the code must hold in itself - 97 calls of a function at the spec's address,
39 vtables by their RTTI names, 11 vtable slots - spread over every part the mod patches, and patch_call /
patch_code32 check their own bytes; another compile fails hundreds (the code range by the wrong section failed 378).
A crack's patch at a place the mod uses fails its check by name. The start's log: `# build: an exe of no known file
(code X) - ee's code by the checks below`; one that fails logs each column's count and the closest one's names.
SafeDisc still on can't pass (its stubs instead of the imports; Windows 10 and 11 don't load its driver). Checked:
the GOG and NeoEE exes with one byte of padding changed (0x683630) play, all 598 hold (NeoEE's 30 slots by name); the
GOG exe with one call site pointed 5 bytes on (0x468629) stays off: `1 of 598 checks of ee's code fail, 147 of 598
of aoc's` (a test run tries every column). Seen meanwhile: a GOG test game without the mod in a slot (its exe
refused) crashes the GOG test games starting beside it (0x53538C / 0x53573F, from 0x538B46 at the start), with the
installed DLL as well - only a test runner's problem.

**Single instance:** `0x53883F` creates the mutex "StainlessSteelStudiosPresentsEmpireEarth" (handle to 0x919860) and
returns false when it already exists; its caller quits with the `je` at 0x535CDA (`0F 84 BE 02 00 00`; NeoEE nops these
6 bytes). This runs before `Low-Level Engine.dll` loads the folder's DLLs - only a suspended start can patch it.

**Settings (registry):** HKCU\Software\SSSI\Empire Earth (60 values) and its subkey `Game Options` (16: the last
game's setup). The exe imports no registry function; all of it goes through the engine's `URegistry`
(`GetRegistryValue` / `SetRegistryValue` for DWORD and string, `Create/DeleteRegistryKey/Value`), which calls the 7
ADVAPI32 imports of `Low-Level Engine.dll` (RegOpenKeyExA, RegCreateKeyExA, RegQueryValueExA, RegSetValueExA,
RegDeleteValueA, RegDeleteKeyA, RegCloseKey; RegQueryValueExA at 0x1007F0CC/F1D5 in the two Get, 0x1007F2EB/F421 in the
two Set). Traced 2026-10-19 by hooking those imports from our DLL: after the engine has loaded it the game queries
no value at all - every setting is read before - and at exit it writes all of them back (also `Game Options`). So a
redirect of the settings (to an ini next to the game) needs code that runs before the engine reads: a DLL the
loader brings in with the engine. First (2026-10-19) a stand-in for one of its imports, DINPUT.dll (no KnownDLL: the
game folder's came first) - another program's file name, which other mods use too; since 2026-11-02 ageofai.dll itself,
an import ageofai_config.exe adds to `Low-Level Engine.dll` (tool/engine_import.c: a section `.ageofai` with the import
table copied and one entry more, the header pointed at it - the engine's code and data stay where they are; the file
kept as `.original`). Windows then loads ageofai.dll before the engine's code runs - its DllMain's lpReserved set, a
static load - and `dll/engine/game_settings.c` points the engine's 7 registry imports at `eesettings.ini` (all 7 or
none); the rest of the mod waits for the engine's DLL scan, whose LoadLibraryA/ExA of the same file it watches
(eeaimod.c early_start: Windows hands back the module loaded, its DllMain doesn't run again). The engine opens HKCU with no subkey first, then the game's key below
that handle - the redirect follows handle paths. Two values were REG_SZ of 0 bytes (WonNet Password, Last Quick Save).

## Art of Conquest (EE-AOC.exe) - first overview

Notes from the port (ready since 2026-11-05). Steam and GOG `EE-AOC.exe` have identical code (build hash 0x0644BA54,
game/api/builds.h). AoC's `Low-Level Engine.dll` also loads every `*.dll` in its folder, so the mod gets in the
same way; all its engine DLLs (Low-Level Engine, DX7HRDisplay, Default, Language ...) differ from the base's.

- RTTI: 1741 classes (base 1717), 1696 shared. New: the Space Age (EECPASGSpace*, EEUCSpaceship..., carriers),
  civ powers (EECivPowersManager, EECCCloaking/MindControl/MeteorStorm...), an A* continent graph. Gone: WON lobby.
- Vtables: same slot counts for all classes we hook (EEComputerPlayer 56, EEPlayer 55, route planner 4, ...);
  EECPASGLand has 148 slots instead of 147 (the extra one lies behind slot 97).
- Most hooked functions have the same code with other addresses and struct offsets; some AoC rewrote (below).
  Player fields shift by region: +0x34 around 0xBA4 (difficulty 0xBA4 -> 0xBD8), +0x38 around 0xCCC (AI cap ->
  0xD04), +0x50 around the toggles (0xEF9/0xEFB/0xF02 -> 0xF49/0xF4B/0xF52). The type data moved more (the
  projectile's family check reads +0x4B4 in the base, +0x1B8 in AoC). An offset table can be generated by pairing
  matched functions.

### The addresses (scripts/re/port_addrs.py, 2026-10-21)

All of the address table's 403 addresses (rows and list entries) have an AoC value - its second column. The script pairs the
exes' functions: 11222 by the same code with the addresses masked, then their callees (most callers agreeing), the
vtables' slots by RTTI class, the code with every number masked (moved struct offsets), the place between paired
neighbours; an address inside a function by the aligned instruction - a call in a changed function by the order of
the calls of its callee (the alignment had put two calls on one); 9 by hand (its HAND table, each with its reason).
Each row is checked another way (the same instruction, the callers agreeing, the vtable slot). Found on the way:
- AoC's linker folded functions with the same code into one: EE's attack task SetTarget 0x442246 and 0x4A09B4 are
  AoC's 0x441912 - a pairing has to allow several base functions on one.
- Virtual functions inserted: EEUCMissile and EEUCProjectile have 58 slots (base 57), the missile's launch is slot 43
  (base 42), the projectile's coming down slot 56 (base 55); EECPASGLand's extra slot lies behind 97. Vtable slots
  are per build in the address table (SLOT_ rows).
- Rewritten - compared with the 2017 update's in meaning (most of the difference is offsets and the Space Age):
  - ComputeTargets 0x491B78: both bugs above kept; gatherers per site from player +0xAE4 (game data, a tech effect
    can raise it) instead of the table's 6; no food target from the Space Age on.
  - AssignCitizens 0x48EECF: the overseas mine ferry (0x48F3F5-0x48F458) fixed - only citizens land-connected to home
    and not to the mine go on the boat list; the 2017 update's takes every home citizen, also to a mine they could
    walk to (and runs with no deficit once the overseas timer is due) - backported as `overseas_mines` (on: a find_mine filter
    at data_ai_managers_mine_sites[5], only mines in another region than the base; measured in dll/ai/sites.c). The searches test connectivity through AoC's own
    area graph (0x422872) instead of region(pos, 2); the leftover pass, boats, fish and the ferry unchanged.
  - The citizen orders 0x493B97 (spreading a producer type's queue over its producers): unchanged. The unit orders
    0x494F42: a carrier's fighters are queued only at carriers with room (+0x2A8, the 2017 update's +0x2A4).
  - The tech requests 0x48A91E: a candidate must pass the build manager's site finder (0x46A228 - buildings only: no
    statues, but no units as requirements either), Dock 36 and Naval Yard 65 are skipped on a map without water (world
    flag &2) - the 2017 update can ask for a dock it can't place: a backport candidate, measure first.
  - Fire 0x631312: AoC's specials only (Missile Base, the capital ships' and the legionnaire's special shot); the
    damage 0x630FD2 skips a missing stats record. The attack goal's new byte (+0x40) is the Crusaders' special attack
    (the AI sets it at 35%); its ctor also spares rams (family 0x1E) the retargeting to the nearest wall piece.
  - The epoch upgrades 0x5CE8C5: below. EEAScroll::Execute 0x40478E: the velocity ramp (camera.c has both).
- The player name (playername.c): AoC's campaign, civ campaign and main menu buttons copy the name field into the
  player name first (0x5E8ACC) - not saved, not on Load Game / Random Map; the mod's hook still saves it.
- Object sizes the mod allocates: the same but the attack goal (EEUGAttackUnit 0x40 -> 0x44); vtable slots called
  from the code (player vf31 unit limit, type data vf29, goal vf0/vf4, tech vf1, server vf6) the same.
- Scrolling: the same EEAScroll object (+0x40 ticks, +0x44..+0x47 directions; a byte +0x48 = 1 for the ramp), the
  timer `push 0xA` at 0x404733; the velocities are globals 0x8E5BE4 / 0x8E5BE0. camera.c does either build's way
  in either build ([camera] scroll = game | ee | aoc).

### The objects' fields (scripts/re/port_fields.py, 2026-10-21)

The mod reads ~3600 fields: 442 (kind, offset) pairs, then in dll/game/api/raw/fields.h, now spec/game/'s classes, with AoC's values. Found per class: in its
methods (vtable slots and what they call with `this` in ecx) aligned with every number masked, [this + X] in the base
reads [this + Y] in AoC (the AI's save/load serializer, EEComputerPlayer::vf6, names most player fields); then the
offsets of all paired code (any object) for structures without methods, accepted only where they agree with a
neighbouring field's shift. 98 fields moved (the engine DLLs' objects none, below).
That wasn't enough: the first AoC test games (below) crashed on fields of objects with few virtual functions, taken as
kept for lack of a vote, or voted by other objects' reads. scripts/re/port_check.py checks every row in its object's own
code instead: the source file's (bounded by the static initializers Ghidra names `<Class>_persist_`), or through the
pointer that reaches it (a unit's +0x34, a player's +0xB98), or the type data's constructors - 311 of the 442 rows
now rest on that. It found the build manager +0x24 from 0x12C (the owner 0x138 -> 0x15C: the placement hook read a
player from a wrong field), the unit manager +0x14 from 0x134, the civilization manager +4 from 0x74 (its flags), and
the game data's unit limits unchanged (0x2E8, 0x2EC, not +4). The shifts:
- Player: 0..~0x9B0 the same; the tech tree -8 (0x9D4 -> 0x9CC, 0x9BC -> 0x9AC ...); 0xAF0..0xB2C +4 (the stock
  0xAF0 -> 0xAF4); 0xB50..0xBB4 +0x34 (combat manager 0xB8C -> 0xBC0, civilization manager 0xB90 -> 0xBC4,
  difficulty 0xBA4 -> 0xBD8); 0xBDC..0xD5C +0x38; 0xE10..0xE20 +0x3C; 0xED8..0xF02 +0x50 (the AI switches).
- Unit type data moved down: 0x3FC -> 0xF8, 0x4B4 (family) -> 0x1B8, 0x4B8 (type id) -> 0x1BC, -0x2FC up to 0x510,
  -0x300 from 0x54C, -0x302 / -0x304 around 0x5F4..0x624 - AoC's type data has its fields in another order or
  fewer before them.
- Units: the same up to ~0x250, then +4 (0x25C, 0x28C, 0x2A0), +0xC around 0x33B..0x346.
- Map: the unit grid 0x181724 -> 0x195640, the size 0x1816FC -> 0x195618 (a bigger map array).
- Attack subgroups +4 from between 0x12C and 0x160 (0x160 -> 0x164, the player 0x190 -> 0x194, state 0x1D0 -> 0x1D4: the spec's fields); the research manager +0x10 from
  0xF4; the build manager +0x24 from 0x12C, the unit manager +0x14 from 0x134, the civilization manager +4 from
  0x74; the UI form's 0x5D8 -> 0x5E8.
- The same: goals, the subgroups' unit records, the resource manager, the civilization manager up to 0x70, the game
  setup and game data, the scenario manager, the camera, the scroll action, messages.

### The first test games (2026-10-21)

Test runs play in AoC's folder (docs/testing.md "Art of Conquest"); the mod stays off there in normal play. The first
games crashed at once, then after 4 minutes; what AoC had changed beyond addresses and offsets:
- The epoch upgrades (0x5CE8C5): thiscall(node, category, standard only) - `ret 8`; the computer player passes 1, and
  then only a tech whose data has +0x81 set is granted (dbtechtree byte 0xF7: set on AoC's 150 line upgrades, clear on
  the 8 civ power and special unit ones - 1039, 1046, 3059, 4080, 5081, 6078, 6079, 6094; 0 on all of the 2017
  update's 145, which grants them all). A tech node's children are a map (head +0x28, the child at an entry's
  +0x10) instead of a vector of 0x20-byte nodes (game/tech.c walks either). EETechTreeNode::vf6 takes an argument.
- The attack goal's constructor (0x61D337) takes a fourth argument, a byte at the goal's new +0x40 - the AI's calls
  pass 0; called with three, every attack order the mod gave left 4 bytes on the stack. `port_check.py rets` compares
  the stack arguments (ret N) of every FN_ row: these three differ, the rest match.
- AoC checks for the 2017 update's install ("needs the original game") through the HKCU\Software\SSSI\Empire Earth
  values "Installed From Volume" / "Directory" - read through Low-Level Engine's registry imports, so through the
  settings file when the mod is loaded with the engine; a test slot's copy gets them from the registry.
- Its single-instance check's je is at 0x540DA6 (the base's 0x535CDA); TCP Protocol.dll's port immediates moved
  (data_tcp_protocol_ports); Low-Level Engine's NESynchronousServer::Send wait (turbo) is value_hooks_rva_lle_send_wait.
Then: 20- and 30-minute games on Continental and Small Islands, two at once, ran to their end - the AIs grew 44-52
citizens by minute 20-30 and trained armies, about as in the 2017 update's game from the same command.

| | base | AoC |
|---|---|---|
| EEComputerPlayer vtable / AddResource / AdjustCost / cap | 0x8264C0 / 0x42F783 / 0x430FBD / 0x4311B9 | 0x83A57C / 0x42D1A5 / 0x42EACE / 0x42ECCA |
| EECPASGLand vtable / route / route done | 0x826CA8 / 0x44BC57 / 0x44BDBF | 0x83AD7C / 0x44B3C7 / 0x44B53D |
| land route planner vtable / step cost | 0x825CC4 / 0x4141E8 | 0x839C70 / 0x410074 |
| EEASaveGame / EEAUserPauseGame vtable | 0x825084 / 0x830E94 | 0x839060 / 0x846790 |

`scripts/re/vtables.py` (with `EE_EXE=<exe>`) prints vtables and slots for any class.

### The engine DLLs (scripts/re/port_dll.py, 2026-10-21)

AoC ships its own builds of the DLLs the mod reaches into: Low-Level Engine (AoC's is the older, Aug 2002; the base's
Sep 2002), DX7HRDisplay / DX7HRTnLDisplay (the base's from 2001) and the Miles mixer. They export their C++ classes by
name (Low-Level Engine 4427 names in both), so the script pairs functions by name first (Ghidra's lists of each build:
local/games/ee/decomp/dll/, local/games/aoc/decomp/dll/), then like the exes. Found:
- The objects' fields are the same in both: GEWindow, ISMouse, GEText, GEFont, SESoundManager and its nodes have
  byte-identical code (only placed elsewhere); DX7Rasterizer (+0x20 per-screen state, +0x6C), DX7Screen, DX7Surface
  and the per-screen state (+0x2A8 .. +0x338) read the same offsets in every paired function of both display DLLs.
- The code moved: Low-Level Engine's functions are 0xAE00 .. 0x11E00 lower (ISMouse::Resume 0x4C82F -> 0x3B9FC,
  SESoundManager::Play 0x5B50B -> 0x506DF). The mod's patch sites there are RVA_ rows of the address table; the sound
  manager's queries it called by address are exports, now taken by name. The mixer's functions moved 3 bytes, its
  data (channels +0x52AC, maximum +0x5320) not.
- What the mod had filed as the input device's (E_MOUSE +4/+8/+0xA4) is partly the exe's game cursor (RTSMouse,
  [data_game_mouse]: position floats +4/+8, frozen +0xA4) - the kind MOUSE now; the same in AoC (mouse_clamp and
  mouse_update have the same code).

### What AoC changed in the code (scripts/re/diff_exes.py)

Of the 6030 functions both exes name via RTTI (`Class::vfN`), 5654 (94%) have the same size; 376 changed.
By subsystem (same/changed): computer player EECP 408/70, AI framework/pathfinding EEAI 127/13, units EEU 336/73,
physics/movement models EEP 107/49, interface EEUI 819/31, scenario EES 611/12, effects EEE 389/20.
- EEComputerPlayer::vf6 is the AI's save/load serializer: +7 KB = more AI state (matches the field shifts).
- Attack subgroups (EECPASGLand 19, EECPASGAir 10, EECPAttackSubGroup 10 changed): the samples read so far add
  checks for new unit types (e.g. types 0x2D6/0x2D9/0x2DD) and continent-chain routing (the new A* continent graph,
  EEAIAStarGraphContinentalChainGoal) - mostly support for the new content and multi-continent paths.
- Movement models (EEPMNaval/Helicopter/Land/Airplane/SubmergedNaval) and unit classes changed most outside the AI.
  Caution: where a base class gained virtual functions the vfN numbering shifts, so EEUnitClass/EEComplexUnit
  "changes" are partly numbering artifacts and need matching by code, not by name.
- Comparing the two decompilations as text misses code (2026-10-23, the save format's diff): stream calls inside
  long wrapped if-chains drop out - EEComputerPlayer::vf9 looked unchanged, its machine code has 7 more stream calls
  (157 vs 162 in the text). Compare the machine code's calls instead (`call [reg+0x74/0x7C/0x90/0x94/0x8C]`, the
  constants, `cmp [ebp+0xC], 0xNN` version tests): `scripts/re/stream_diff.py` (side by side, or --tree: a
  save tree through port_addrs' pairs). AoC's decompilation shows import calls as `(*(code *)&LAB_xxxxxxxx_N)`
  (GE3DPoint::Save [0x837374], GETransformation::Save [0x837704], GE3DLine::Save [0x837738]), and
  EEComputerPlayer::vf6 0x42FD50 (52 KB) doesn't decompile - read it as machine code.

### Space (AoC's planets; 2026-11-11 to 2026-11-23)

What is known of AoC's space tiles, from its Low-Level Engine.dll (addresses there, 0x10000000 based), the display
DLLs and the exe; the own renderer draws them from this (dll/engine/render_ground.c ART OF CONQUEST'S SPACE MAPS).
- **The tile's byte** (the mesh's per-tile record +3, GetWaterInfo reads it whole): bit 0x80 space (SetIsSpace
  0x1002D2A6, GetIsSpaceTile); bits 0-6 the water - bit 0 water, bits 1-4 the corners at a shore (GetIsWaterTile: any
  of 0x7F). On a space map bits 1-4 hold the space edge's pattern instead. The mesh counts its space tiles
  (+0x18F484, GetIsSpaceMap: any): the first space tile turns the whole map into a space map, the last one back.
- **Space map vs water**: there SetIsWater (0x10012959) does nothing and ComputeShorelines (0x1002795F) clears a land
  tile's byte to its space bit and gives a space tile the pattern of its non-space neighbours (the neighbour table at
  0x10097B98: 8 neighbours, each a bit set). So the mesh forgets which tiles are water, and UpdateVisibleTerrain makes
  no water at all. The simulation's water is the map's own all along (a tile whose lowest corner is under the level:
  EEMap 0x5225FA hands SetIsWater exactly that) - ships can float on a planet's lake the game doesn't draw. The own
  renderer draws it by that rule (rg_water_bits).
- **Drawing** (UpdateVisibleTerrain 0x1002C299, AddTilePolys 0x1002BD08, AddCliffPolys 0x1002B8E8): a space tile is a
  quad of no texture (alpha -1: nothing). One with a pattern (bits 1-4 >> 1, 1-15) lays a space texture on itself:
  the table at 0x10097BF8, 16 records of 0x38 bytes - the texture (8 + n of the mesh's space textures), the four
  corners' texture places, a face kind and a line across the tile. The face (kinds 1-6: texture x, y, 2x, 2x + 1, 2y
  or 2y + 1, of 8) hangs from that line 8 down, its lower edge jagged by a 16 x 16 table at 0x100D9760 (times 0.5),
  not on the map's left and right edges; its top at the height of the corner the line's points are cut down to (less
  0.02 / 0.05) - on a slope off the tile's own surface, and from a low camera a slit under the ground into space
  even on flat ground (the own renderer: the surface's height there, nothing less). The own renderer gave a
  face its top corner's normal, the ground's, until 2026-11-23 - as bright turned from the sun as toward it; now its
  own, level and out into space, and in the hills' shadows the space lies as deep as the faces drop. A land corner whose cell has a
  pattern tile among its 3 neighbours (0x10097F98) takes texture 12, at the tile's own places (0 to 1 across it) -
  the engine asks for bits 1-4 alone, and a lake's shore keeps those after the map turns into a space map (below):
  the own renderer asks for the space bit too. No water, and the black round the map only along its bottom edges and
  their two corners - the front, out to the horizon at the level: from a camera far back everything under the map
  black (the own renderer: none, the stars all round; land at the map's edge a black wall the faces' drop down).
  The stars are a box round the map (0x5126CE, textures\stars; drawn at 0x5133xx through DrawSky): 10000 tiles out,
  its top 5000 up, its bottom 4500 down (the corners' heights at 0x841AB8).
- **Editing**: SetIsSpace (0x1002D2A6) sets or clears the bit, counts it and runs ComputeShorelines on the 3 x 3
  round the tile alone - the first space tile turns the whole map into a space map, but every other tile keeps its
  byte: the lakes' shores their bits 1-4 until something computes them again.
- **The space textures**: SetSpaceCliffTextures, a vector at the mesh's +0x1955A4 (spec engine_display
  of_mesh_space_cliffs): 0-7 faces (textures\spacecliff_1-8), 8-11 edge patterns, 12 the land's edge
  (textures\cliffedge_1-5; their clear texels black). Not there before the map is a space map: the exe's world draw
  (0x50E8D1) loads them once (0x50EA27, the names at 0x8BE37C) and hands them over when the mesh is a space map with
  NumSpaceCliffTextures 0 - in the frame after the editor's first space tile. The display DLLs' Draw (DX7Rasterizer::
  Draw) binds faces 1-8 of the material list first, then everything else; each SetTexture (0x1000BF2D) sets stage 0
  from the texture's own fields - the space textures POINT filtered (the ground's LINEAR), blocky up close in the game.
- **The original game's install** (not space, but AoC's other dependency): AoC's data search path, music folder and
  "needs the original game" check come from the 2017 update's registry values - engine/data_order.c.
- **The tile kind** (2026-11-23, the exe): kind 12 is space - EETile vf5 (0x5214BF) calls the mesh's SetIsSpace(x, y,
  kind == 12) (its only call, 0x521502); then the 2017 update's rule (0x516E8C): a tile under the water level becomes
  kind 1 or 10 whatever it was given (10, shallows, down to 0.75 height steps and with fewer than 3 corners at
  the water's level; 1 deeper), so space painted over low ground is sea to the simulation. "A space map" in
  the exe: the map's +0x18F4A0 (the mesh's count) not 0 (0x50E94A).
- **The areas** (the continent manager, EEAIPathArea 0x8C bytes, vtable 0x839FAC): region() 0x422B86 (EE 0x425F9F)
  knows four kinds - 1 water (+0x86; EE +0x84), 2 land (+0x88; EE +0x86), 3 space (+0x8A, new), 4 planet (+0x84,
  new); the 2017 update answers 0 for any but 1 and 2 (the mod's map_area(p, 1) / (p, 2) mean the same in both). The
  build 0x424A24: the sectors (0x4208CC), then 0x4204EA(map, mode) for modes 1-4 (EE 0x427D42: 0x423E3F for 1 and 2).
  Seeds: water kinds 1 and 10; land any but 1 and 12 (cliffs 9 and shallows 10 seed land); space kind 12; planet
  any but 12, the map's diamond edge out. The spread (AoC 0x4176C7, EE 0x41B627): land over tiles not 1, 9, 12 or the
  edge and free of a blocking object; a planet over all but 12 and the edge (land, water and cliffs bounded by
  space); water over 1 and 10 and through Docks (36) and Navy Yards (65); space over 12 and through the Space Dock
  728, the Space Turret 770 and the Orbital Space Station 799. Region counts on the manager, likely: +0x128 water,
  +0x124 land, +0x12C space, +0x130 planet (EE +0x118 water, +0x114 land). The sector's class byte (+0x11A, id
  +0x11C): AoC 1 land, 2 water, 3 cliff, 4 space, 5 the edge; EE 1 land, 2 water, 4 the edge (a cliff is given 9 and
  never matches its own case 3).
- **Movement**: the physics models are singletons at 0x931D58 + 4i (made at 0x5543B7): ... 4 naval, 5 submerged, ...
  11 EEPMSpaceship (vtable 0x8423A8). Classes: 31 spaceship (EEUCSpaceship 0x847ED4) and 32 (EEUCSpaceBuilding
  0x847CDC - the Space Carrier, a ship: the spec's name "space_building" misleads, as class 21's carriers) move with
  it; 33 (EEUCSpaceTransport 0x847DC8) with the transport's constructor and model 11; 34 (EEUCPlanetSpaceship
  0x847BF4 - the Space Fighter) with the airplane's. The step test of both EEPMSpaceship vf22 0x55F21D and EEPMNaval
  vf22 0x55CC7F: 0x634AD8(unit, kind) - the type's table +0x2D2[kind] (a unit: that bit of its player's stats +0x160,
  built from the type's at 0x63B891). From the data (dbobjects.dat raw: records of 1960 bytes, id +0x74, class +0x120,
  the terrain bytes from +0x2DC): ships, Docks and Navy Yards kinds 1 and 10 only - no ship enters space; the Capital
  Ship 730, Space Corvette 757, Capital Ship Yamato 828 (31), Space Carrier 755 (32), Space Transport 756 (33) kind
  12 only - none enters water or land; the Space Fighter 758 (34) kinds 0-12, the Planetary Fighter 816 (class 3) too;
  the Colony Ship 847 (class 17, a helicopter transport) 0-11 and 14, no space; the Spy Satellite 735 (7) all.
  Reachability: GetCanPath 0x421FFF (its string at 0x8B6F58) - type +0x2D0 bit 2 (ship) the water regions, bit 3
  without 2 the space regions, class 34 always; on a space map an aircraft (bit 0) or the Airport (66) that can't
  enter kind 12 the planet regions (its planet cached at unit +0x35C, 0x63D5FB; a move's spot search 0x6216xx alike).
- **The Space Dock** (728, class 2; terrain 0, 2-8, 11, 12: land and space): the preview 0x603DD6 sends 36 / 65 to the
  shore check 0x603A8C, 728 / 770 / 799 to 0x60370A; for 728 0x63D1F1 wants its footprint part land, part space (3 + 1
  or 1 + 3 of its inner tiles, 2 + 2 refused, a further test 0x63D4BA <= 4 not decoded), every ring tile on the map;
  0x63D008 turns it to its space side; the game AI's site search 0x468C90 asks 0x63D1F1 too. The Space Turret 770
  and the Orbital Space Station 799 stand on space (12 only) with 2 land tiles in their ring at least. What trains the
  spaceships: not confirmed from the data (the Space Dock by name).
- **Space transports** unload as ships do: EEUCSpaceTransport vf62 0x61A8AA is EEUCNavalTransport vf62 0x618C48 with
  the sector class 4 for 2 - a drop tile not 1, 9 or 12 (shallows 10 do), its land sector beside the transport's space
  sector (the adjacency table 0x930CEC, rows 0x930D30 long).
- **Water and space on one map**: nothing in the simulation switches water off on a space map - the kinds come from
  the heights, the water fill seeds 1 and 10 on any map, ships move on them, docks find their shore, naval transports
  unload by water sectors and space transports by space ones. Only the mesh's drawing loses the water (the own
  renderer draws both). The one space-map switch of movement: aircraft that can't fly over space stay on their
  planet.
- **The game's AI** (a hint only): EECPASGSpaceship (0x83B3F4) is EECPASGSea with 8 slots its own,
  EECPASGSpaceTransport EECPASGSeaTransport alike, EECPASGSpaceFighter the Spaceship's slots; vf60 0x44FABF takes a
  waypoint whose sector is space; the route through EEAIGPGModifierSpaceRoutePlanner (0x839CE0). Likely a bug of AoC's:
  vf50 0x44F5B7 (the target reachable) compares region(target, 1) with region(first member, 3) - a water id with a
  space id (the pushes 1 and 3 in the machine code; Sea's 0x44DF9A 1 and 1). 0x46F7B8 counts Docks, Airports and
  Space Docks.
- **The types' table** is 0x367 long in AoC (0x300 in the 2017 update; the same loops: EE 0x4B7..., AoC 0x4C1...): the
  space units and the rest of AoC's new types from 768 on (the Space Turret 770, the Orbital Space Station 799, the
  Yamato 828, the Colony Ship 847 ...) - spec game.types_count.
- Not looked at: the editor's space painting (only its effect, SetIsSpace and ComputeShorelines, is above), what
  places space on a random map (the Planets scripts' kWaterBorder), what height space tiles get, the Space Dock's
  train list, the 0x63D4BA test, the other writers of a player's stats +0x160.

### Civilization powers (AoC; 2026-11-23)

- **What they are**: db\dbcivpowers.dat, 23 records of 0x98 bytes - a name (100 bytes), then ints: an index (1-26),
  the power's id (+0x68: 38-60, Flaming Arrows ... Just In Time Manufacturing), a float (its strength: 0.25, 0.1 ...),
  a type, the tech it grants (+0x74: Crusaders 1049, Emissaries 1041 ...; -1 none), ... a chance (+0x7C: Flaming
  Arrows' 50 %), an effect (+0x94). EECivPowersManager (0x92A310) is only the table (0x683124 reads it; by id
  0x6831D0, its record 0x683235).
- **How a civilization has one**: a civilization is a list of attributes, shorts (level << 6) | id (0x681DC7 splits
  them) - ids 1-37 the 2017 update's bonuses, 38-60 the powers. The player's copy: player + 0x468, a vector at +4 / +8
  (spec player.of_player_civ_attributes). dbpremadecivs.dat names the 23 premade civilizations; a custom one picks.
- **How it takes effect**: applied - 0x681E4D (spec apply_civ_attribute: one attribute to the player's unit types;
  a power's 0x681ED3 -> 0x6832A3 grants its tech, and does its own for some: 0x2C, 0x26, 0x27, 0x28, 0x29, 0x2F,
  0x31, 0x32, 0x3A) from a civilization file's load (0x6806E7 -> 0x52C847 each), the start's pass (EEPlayer::vf8
  0x5690CA -> 0x52C916), a re-application (0x569990 -> 0x52C898) and Adaptation's steal on a conversion (0x64E7DA);
  and asked - 0x683248 (spec has_civ_power: thiscall on the table, (player, id)), some 45 call sites. A new game's
  players get their civilizations over its first steps, after the game's start returns.
- The mod's switch: engine/civ_powers.c ([general] skirmish_civ_powers).

### Space walls' energy fields (AoC; 2026-11-26)

- **What the field is**: an effect hung on each Wall - Space piece (type 766): EEE3DEnergyWall (vtable 0x8406DC),
  graphic 0x113 through the effect factory 0x50562C, its handle in the piece's +0x310 (spec unit effect). It links
  to the owner's pieces beside it (0x4EE00C: the tiles (-1,0), (-1,-1), (0,-1), (1,-1), mask at +0x118) and draws a
  quad between the posts in the owner's colour.
- **Where the game makes it**: 0x64F8C0 (spec make_energy_wall) from the construction's end (0x61E4E1), the in-game
  placing (0x63EE61) and the placing of a finished wall (0x645015) - each when the piece is no foundation and the
  owner's tree has tech 15013 (Wall - Space's object tech) available. Not in the scenario editor (its placing skips
  it), and a scenario's walls come from the file without one: they stood bare in every scenario and test play. A
  saved game's walls get theirs back at the load.
- **The fire shares the slot**: EEFireFunctor::vf10 (0x4B6D2C) hangs a damaged building's fire there only while it is
  0, vf11 (0x4B6DEC) deletes the effect in it at the fire's end - a repaired space wall lost its field.
- **Where a quad reaches**: its own point is the piece's position (0x4ED784, once), a neighbour's point that + the
  tile step as floats (0x8BD800 / 0x8BD824) - the link (0x4EE00C, every 500 ms) stores only the neighbour's height
  (0x4EE183). The posts of a sloped wall stand off that grid (the game's staircase, the mod's fit), so each quad ended
  beside the next post and overlapped the next quad: a sawtooth on every sloped wall, triangles where a piece also
  reached a diagonal neighbour round the corner.
- The quads are drawn through the sprite batch, never as a lit model: they cast no shadow in the own renderer; the
  posts do (their shadows show through the field).
- The mod's fix: engine/energy_walls.c - each second the pieces without one given it by the game's own test and
  maker; the link's store hooked to put the neighbour's x, y into the point too, and a diagonal link dropped where
  the two pieces meet round the corner (a tile map of the pieces, made with each second's look).

### The Teleporter (AoC; 2026-12-08)

Read from AoC's data (db\dbobjects.dat, db\dbtechtree.dat) and its code (the addresses EE-AOC.exe's; the matching
decompilation's EEUCFortress.cpp, EEUGUnloadTransport.cpp, EEComplexUnit.cpp, EEPlayer.cpp). The 2017 update has no
such type: its data ends before it.

- **What it is**: the building `b  Teleporter` (type 787, name string 5532), of the Fortress's class (EEUCFortress,
  class_id 29 - the same class as type 672, told apart by the type's number in six places of the code): a building
  that holds units as a transport does. 2000 hit points, 2 x 2 tiles.
- **Getting it**: object tech 15026, from the Space Age (epoch 14) on, built by citizens; 1000 wood, 500 stone, 250
  gold, 125 iron, 55 s. **One a player**: the player counts its Teleporters (+0xB7C: +1 when one is placed - a
  foundation too, 0x56B88F -, -1 when it goes, counted anew after a load), and the test of what may be made (0x563A25,
  EEPlayer's "can produce") refuses the type while the count is 1 - string 23001, "You have already built the maximum
  number of Teleporters." A destroyed one may be built again.
- **Who goes in**: what a Fortress takes - the unit type's flag "may enter fortresses" (record +0x2E3, EEUCTransport's
  test 0x61B5AB by the holder's category): every unit of the land - infantry, archers, citizens, priests, prophets,
  heroes, medics, cavalry, tanks, guns, siege weapons, rams, anti-air vehicles, Cybers. Not aircraft, ships and
  space ships (nor siege towers). The land transports' own flag (+0x1E8: units on foot only) is not asked. They walk
  to it and enter within its load range (2 tiles) like passengers of any transport (the load goal).
  **Only from its own land**: the land holders' test on top (EEUCLandTransport's, 0x616F17) wants the unit on the map
  and its tile's continent number (the map's areas of kind 2) the same as the building's - a unit that could walk to
  it but stands in another numbered area is refused, with no word. The game's own random maps number a whole land as
  one; the mod's own map generator left a land in several numbered areas until 2026-12-08 (land walled off by
  diagonal cliff ridges and by forests - "A continent one land to the game" above), one a continent since.
- **How many**: capacity 15 (record +0x1B0), each unit taking its type's transport size (+0x1AC): 1 the units on
  foot, the anti-tank guns, the anti-air tanks and the rams; 2 cavalry, tanks, siege weapons and artillery, Cybers;
  5 the Prophet - 15 infantry, or 7 tanks. The Fortress: 40.
- **Inside**: as in a Fortress the units are off the map and off the population count (CargoAdded 0x6101B5 takes
  their population cost off the player's count, CargoRemoved gives it back) - and come out only while the
  population limit has room for them (HasRoom 0x6101F8): a player at the limit who trained replacements meanwhile
  keeps them inside.
- **Where it puts them**: the unload order's tile (the unload command of any transport - the Teleporter itself stays,
  its order is "in reach" at once, EEUGUnloadTransport 0x628683), no distance limit, another land or planet too (a
  Fortress and a land transport unload only on their own land; the Teleporter's test leaves that out). The tile
  (CanUnloadAt 0x610235) must be
  - **explored by the player** - the tile's count for the player above 0 (1 explored, 2 and up in sight: the same
    low byte the fog reads), not "in sight" as the game's text has it; or the player sees everything (a revealed map),
  - no cliff, no space, not on the map's edge. Water is not refused by this test; each unit is then set down by the
    game's placement search for it (0x5FCC91: round the tile, up to the type's unload range of 99 rings out, at a
    place its kind can stand), so a tile at sea lands them on the nearest shore.
  Each unit arrives with the teleport effect (graphic effect "Teleportation (in)") and the space unload sound, idle.
  A unit the search finds no place for stays inside (the "unload failed" event).
- **Its price - the recharge**: the building has power (the priests' and prophets' bar): 100 at most (+0x388), 2 more
  every 5 s once it is built (+0x38C, EEUnitClass::RegeneratePower 0x639AC7: the timer restarts at 5000 ms) - **250 s
  from empty to full**, and **a new one starts empty** (4 ten seconds after it was placed finished). An unload needs the **full 100** (UnloadAt 0x610391: below it nothing happens, the owner gets
  the event 0x274E, "Insufficient Power"; the unload button is grey), and takes what left as a share of the capacity:
  (transport size unloaded / 15) x 100, rounded down - 15 soldiers 100 (the next jump 250 s later), one soldier 6
  (15 s), 5 soldiers 33 (85 s).
- **Nothing brings them back**: the units arrive where they are put, on foot; the Teleporter has no second end.
- **What the game's computer player does with it**: nothing - no build order, no use (as with the Fortress).
- **Played** (tests/probes/teleporter.eeai, AoC, Small Planets from the Space Age; a Teleporter, 12 Marines, 2 tanks
  and the 5 starting citizens by it): the load order to 19 units fills it - 14 inside, room 0; the unload order at
  power 28 and at 62 puts nobody out; at 100 all 14 stand by the ordered tile on the other player's planet (a Marine
  at 24,56 for 23,56) and the power is 6 (14 of 15 spent: 93). Not shown by play: the explored rule - the test's
  player got its units out at the other planet with `reveal_map=0` and its map not revealed too (the tile may have
  been explored; read from the code only).
- **The mod** (dll/ai/teleporter.c, `[ai_base] teleporter`, off): the AI builds its one by its base once it has a use
  for it and flies missions with it - a load of soldiers to a territory of its under attack, into the middle of its
  own push, to a land short of them. Its header has the rules.

## Scenario / save file format (.scn / .ees)

The author's C# project EEScnEdit (GitHub; the library `EEScnLib/Headers`, `EEScnLib/Data`, the WinForms editor `EEScnEdit`) reads and writes every part of
the 2017 update's format 0.231, each class naming the game function it mirrors - the field-by-field reference;
these notes give the layout, what is known of the fields and how it was checked. Strings are length-prefixed.

- Header: u32 size (of the rest of the file), name, description, u32 major + u32 minor **version** (0.231 in the
  2017 update's files, 0.248-0.250 in Art of Conquest's; the reader 0x53F496 refuses major 0 with minor < 0xC5,
  0x5414D4 a file newer than the exe's own [0x82C90C]/[0x82C910]), player names, date, u32 +0x4E4, the game setup
  (EEGameOptions, load 0x52501A, save 0x525538), campaign name, scenario name, u32 setup +0x3FC, u8 setup +0x409 (1
  in campaign scenarios; set, it turns the civilization timer off, 0x524EBB), forced name, u32 +0x4E8 (the players
  in the game with the world, [0x918E8C]), u32 n + n x u32 lump types, scenario texts, u32 +0x4EC system uptime.
- The setup: 16 slots of 0x38 bytes, each u32 +0 type (1 human, 0 computer, 4 closed; 2, 3 occur), name, float
  +0x1C, u32 +0x20 index, +0x24 colour, +0x28 team, +0x2C citizens, u8 +0x34 +0x35 +0x36 (+0x36 1 at reset); then
  in stream order u32 game speed, mode (0 random map, 1 scenario, 2 saved game, 3 editor test, 4 campaign), game
  variant (0 / 2 in the samples), map size (0..2), start epoch (0, 9), end epoch (13 = the default), resources, unit
  limit, wonders for victory, AI difficulty, bools victory allowed, lock teams, lock speed, reveal map, cheats,
  record game, custom civs, u8 - the stream isn't the memory order: in the setup speed +0x3D4, mode +0x3D8, map size
  +0x3DC, epochs +0x3E0 / +0x3E4, variant +0x3E8, resources +0x3EC, unit limit +0x3F0, wonders +0x3F4, difficulty
  +0x3F8, the bools +0x400..+0x406 (by the registry options loader 0x52A19A, whose object sits 4 bytes off the
  setup; fields.h's SETUP_* rows named so since 3bc195a; the stream order by the sample values). The old EEScnEdit header (and these notes before 2026-10-23) cut the slots 3 bytes off - each
  "PlayerHeader" began with the previous slot's +0x34..+0x36, so its "shared line of sight" was the previous
  slot's +0x36.
- Lumps are LowLevelEngine.dll's FSChunk (local/games/ee/decomp/dll/LowLevelEngine/10020000.c:1435 LoadChunkHeader /
  SaveChunkHeader): u32 major, u32 minor version (the file's), i32 type - the FSPersistent class id, the object
  made by FSPersistentList::CreateDefaultPersistent (an unknown one: error 3) - u32 size (< 0x80000000), then size
  bytes. 0x54020B makes the save's objects, one per type in file order, 0x54075F writes them; the load 0x5414D4
  wants exactly one each of 1-7, 10 and 11 in the table (else error 0x1BF4 / 0x1BF5) - 8 and 12 aren't checked.
- Compression (UDataCompression, 10060000.c:1485 Compress, 1555 Decompress): "PK01", u32 the uncompressed size,
  u32 0 (never read), then a PKWARE DCL implode stream - binary literals, 4096-byte dictionary - and the lump size
  counts the 12 bytes. Data under 13 bytes, or that doesn't shrink below its length - 12, is stored raw. The
  loader takes data as compressed when it starts with "PK01" and is longer than 12 bytes, and fails (error 9)
  unless the explode gives exactly the stated size. No CRC anywhere.
- Types (the class from its constructor's type id): 1 EEPChecksum, 2 seed
  (world +0x54), 3 camera, 4 terrain ([0x9183BC]), 5 EEPPlayerHelper (player data, all 17 players), 6 triggers
  ([0x918E24]), 7 EEPWorldHelper ("misc": its persist names list teams, teams locked, game speed, time of day,
  water level, zoom, population limit, victory, unit improvements, cheat codes, town and herd id counters),
  8 EEPMultiplayerHelper, 10 gfx effects ([0x918E1C]), 11 EEPCalamityHelper, 12 EEEnvironmentManager.
- 1, EEPChecksum (14 bytes): u8 verbose mode, i32 count, per entry a name and a u32 - a checksum of the game state
  (EEWorld::vf3 0x52E5AC adds the map seed under "EEWorld"); saves hold one entry with an empty name. Not checked
  when a single-player game loads (2026-10-22: an autosave with the value changed played its 2 minutes exactly as
  the original - logs the same but for pointers, the slot lines and the clock-seeded setup seed).
- 8, EEPMultiplayerHelper (140 bytes, vf3 0x53EAD5 / vf1 0x53E982): EEPhysics [0x919774] - the simulation's clock and
  random generator - saves itself first (RTSPhysics::vf2 0x553593, 31 bytes: u32 +0x18 the random state, different
  in every save, u32 +0x28, u8 +0x2C, float +0x50, u32 +0x54 +0x58 +0x5C +0x64, u8 +0x68 +0x69; then EEPhysics::vf2
  0x54744B, 77 bytes: u32 +0x80 steps since the start, floats +0x84, +0x88 steps a second, +0x8C seconds a step,
  +0x90, +0x98 ms a step, i32 +0xA8 +0xAC the system clock in ms at the save, u32 +0xB4 (= +0x80), +0xB8 steps left
  of the last grant, +0xBC +0xC0 +0xC4 +0xC8, float +0x94 the game time in ms (+0xD0 is computed from it on load),
  u32 +0xD8 +0xDC, u8 +0xE0, float +0x9C (cycles 0..~1800), u8 +0xE3 +0xE4 +0xE5 +0xE6), then 8 u32 of the
  network session [0x91984C] (EEServer / EEClient turn counters); the load restores only the 3rd (client +0xBC)
  and the 8th (server +0x178, the step count).
- 12, EEEnvironmentManager [0x918E28] (56 bytes, vf3 0x5243AD / vf1 0x524223; on/off by the Ambient-Weather effect,
  0x5244A9 +0x58 - not saved): u32 n records of 0x74 bytes (0x523120's, layout open; 0 in every file here), i32
  +0x30, floats +0x34 +0x38 +0x3C, u32 +0x48, i32 +0x54 (5000), two colours of 3 floats (1, 1, 1), u32 +0x50 - never
  set by the constructor 0x523FFC, so whatever the heap held (constant within a session, different between them).
- EEScnEdit (2026-10-22) decompresses every lump of the 37 saves and 10 scenarios here, recompresses them by these
  rules (output 3-5% larger than the game's) and writes files that load: the autosave rewritten by it played its 2
  minutes exactly as the original.
- 5, EEPPlayerHelper (vf3 0x53F1B4 / vf1 0x53EFC5): u32 n players (17 in scenarios and new games, the real
  count in later saves), u32 +0x1C (the players in the game), u32 +0x18 (1 everywhere; probably the local player's
  index), then per player i32 kind (0 EEHumanPlayer 0xB60 bytes - also the world, player 0 -, 1 EEComputerPlayer
  0xF08; 3, both flags +0x9B4/+0x9B8 set, asserts) and the player's own vf9. No sizes anywhere: a reader has to
  know every field down to the units. EEPlayer::vf9 0x55AAA8 starts: 10 u32 +0xA44; u32 count of the non-empty
  entries of the vector +0x878, u32 16, per entry u32 index + 0x62769B's record (a string - empty in every file -,
  64 bytes - sixteen u32 1s everywhere -, i32 +0x44): 574 entries, ids 1..723 in every file (the old "PlayerEnabler"
  - one per object type, probably); then RTSPlayer::vf9 0x55FDC0: u8 +0x466, u8 +0x465, u32 +0x458, u32 +0x45C,
  colour (3 floats), name ("World" for player 0), u32 +0x460 (+0x458 / +0x460 grow with the game: 0 on an empty
  map, 17400 / 14969 in giga.ees), then the units: 0x55FE79, 128 buckets of the player +0x38 {head, count}, each
  u32 count + its units through EEPlayer::vf15 0x55B25C: u32 type id (type data +0x4B8), u8 saved (0 for type
  0xDF - then nothing more), u8 (+0x30 != 0), the unit's own persist (vtable +0x2C, by class); then u8 +0x467, and
  EEPlayer's rest: tech tree (if +0x9D4), queued improvements, ...; EEComputerPlayer::vf9 0x43DED9 (844 lines) adds
  the AI's state. Checked 2026-10-23: this framing reads all 37 saves and 10 scenarios up to the first unit (always
  at 0xAD0E of the lump, player 0's name "World"), the first unit's type ids plausible (337, 301, 338).
- The player lump decoded to the end (2026-10-23; the field-by-field layout with every function's address is
  EEScnLib's `Data/Player/*.cs`): units come in two classes only - the u8 after the type id picks it on load
  (EEPlayer::vf12 0x558CDD; the type data's vf14 0x61E7BA would build the class of type +0x4B0, a mismatch is read
  into a thrown-away object): 0 EEUnit (EEUnit::vf11 0x616EBF: RTSUnit 0x628E8E's tile x, y, id +0x24, u8 +0x28, 0,
  u8 +0x2B valid, then +0x38 resource type, hit points / the type's maximum, +0x40 amount, 0 - 31 bytes; families
  0 ambient and 1 resource), 1 EEComplexUnit (0x5E6C29, load 0x5E5047: 530 fixed bytes - position +0x10C,
  transformation +0x130, path +0x7C, unit references as ids, -1 none - plus count-prefixed lists and the goal queues
  (0x5F5D0C): u32 n, per goal u8 tag + the goal (factory 0x62841C: 1 location, 2 attack unit, 3 attack ground, 4
  build/repair, 6 gather, 7 load transport, 8 unload, 9 patrol, 10 explore, 11 cast calamity, 12 load garrison, 15
  heal - only 15 lacks EEUnitGoal's 14-byte start); every other family). The AI's state: the combat manager
  (personnel, attack groups with sub groups by kind 0-8 and waypoints, defense entries), the civilization manager
  (resource, build, research, unit and wall managers; lists per epoch), the exploration manager, then ~170 4-byte
  settings (+0xBA0..+0xF05); times saved as "- game time". Strings are UWideString / UString::Save: u32 length
  with the NUL, then the bytes. Checked: all 37 saves and 10 scenarios read to the lump's last byte and write back
  byte for byte - 447 players (351 computer), 63977 simple and 30093 complex units, every goal tag but 11, sub
  group kinds 0-6.
- The other lumps (2026-10-23; layouts with addresses in EEScnLib's `Data/*Lump.cs`, `Data/Triggers`, `Data/Terrain`):
  2 seed u32 (world +0x54); 3 camera: a GE3DPoint, the focus (its z is a height, not the zoom); 4 terrain, EEMap::vf3
  0x5138C9: i32 width, i32 height, u32 player slots, the tiles in diamond rows (N = w + h rows; row r covers x from
  lo to hi of an N-wide grid, lo counting down from h - 1 to 0 and hi up from h to N - 1, each staying one row, then
  turning back - 2wh + w + h tiles), each {float, 2 bytes per player slot rounded up to 4, u32 n doppelgangers (u8
  complex, u32 unit id, i32 player, complex: transformation, type id and 29 more bytes)}, then GETerrainMesh::Save
  (width, height, per tile cell u8 texture + u8, per point - one row more, held two rows - float height + u8, u32
  seed) and EEMap's +0x181734, +0x181730, +0x181740; 6 triggers, EEScenarioManager vf3 0x5A4ACA: triggers (name,
  description, flags, condition bindings {bool not, u32 join, u32 id}, effect bindings {u32 delay, u32 kind, u32
  id}), conditions and effects - one class each (EESMCondition 0x5AB0E4, EESMEffect 0x5AF9EC: the kind is a field,
  no tags) -, objects, areas (index 0 / 0-1 built in, not saved), queued and start effects, id counters, the time,
  7 scenario texts, dialogs, the language file and the chat buffer; 7 EEPWorldHelper vf3 0x53FEB8: teams, wonders,
  time of day, water level, zoom, population limit, game speed, 4 flags, town / herd id counters, the chat lines
  {kind, sender, colour, text, ms} and 2 interface bytes; 10 EEEffectManager vf3 0x4FC803: next id, effects by
  class tag on EEEffect + a 2D or 3D base (16 classes in the samples, ~45 in the code), a u32 list; 11
  EEPCalamityHelper: calamities and EEContagionManager's spreads (empty in every sample). Checked: every lump of all
  37 saves and 10 scenarios reads to its last byte and writes back byte for byte; in test slots an autosave
  rewritten from the parsed lumps played its 2 minutes exactly as the original (same log), and triggertst.scn with
  the trigger renamed and off, the camera moved and P1's stance to P2 set to enemy loaded with exactly that (`trig
  list`, `camera`, `diplo`).
- Pipe pitfall (2026-10-23, fixed): `camera` sent while a game was still loading crashed the game in the mod (its
  readout took the map size from [map]+0x1816FC with no map yet, ageofai.dll +0xAB04E; the load then returned to the
  main menu). It answers `error: no map` now, in the menus too.
- Art of Conquest's files (2026-10-23): AoC writes 0.250; its loaders test every minor from 0xE8 to 0xFA, so it went
  through 0.232 .. 0.250 (its campaign scenarios are 0.248, 0.249 and 0.250, its tutorials still 0.231). Only lumps
  5, 7, 8 and 10 changed (AoC addresses): EEPlayer::vf9 0x569C46 adds after the rest u32 +0xAE8 (0.233+), 5 i32
  +0xB50 (0.241+), 5 i32 +0xB64 (0.242+), i32 +0xB78 (0.245+), u32 +0xAEC (0.246+), and writes 4 air traffic
  controls and a 15-epoch tech tree (both counted in the stream); EEComplexUnit::vf11 0x5F417E adds a u32 to each
  production queue entry (0.248+) and at the end u32 +0x328 (0.232+), u8 +0x355 and u32 +0x358 (0.235+), u16 +0x35C
  (0.243+), float +0x250 (0.244+), u32 +0x32C (0.245+); EEUGAttackUnit a u8 +0x40, the Crusaders' special attack
  (0.238+); EEComputerPlayer: the build, research and unit managers' per-epoch lists become 15 (0.234+), the defence
  manager adds u32 +0x48 (0.237+) and +0x4C (0.240+), the settings 4 i32 +0xF14 +0xF1C +0xF18 +0xF20 (0.232+), i32
  +0xEB8 +0xDFC (0.236+), u32 +0xBE8 (0.237+); attack sub group kinds 9 spaceship, 10 space transport, 11 space
  fighter (EECPAttackGroup::vf1 0x456CC8); EEPWorldHelper a u8 +0x3B after the herd counter (0.239+); EEPhysics a u8
  +0xE8 before the network values (0.250); effects 50 EEE2DBattlefieldAmbient, 51 EEE3DCitizenBeam, 52
  EEE3DEnergyWall (rewritten in 0.250), 53 EEE3DDamageVent, 70 EEE3DScreenFlash, 71 EEE3DEnergyWave, and a field
  more at the end of 6/7 EEE2DImpact (0.245+), 62 EEEDamagedEffect (0.249+), 64 EEE3DTracerBeam (0.250). EEScnEdit
  reads both (each lump's version picks the fields). Checked: every lump and the header of 86 2017-update files and
  41 AoC files (26 campaign scenarios, the AoC install's saves and scenarios) round-trip byte for byte; an AoC
  autosave (0.250, 7 players, 1595 units) rewritten from the parsed lumps played its 2 minutes in an AoC test slot
  exactly as the original (same log). Not in any file, from the code alone: the production queue's second value,
  sub group kinds 9-11, effects 51, 53, 64, 70, 71 and the energy wall's older layout.
- Naming the fields (2026-10-23, EEScnEdit's field names and comments say which source for each): the exe's
  out-of-sync dumps print most fields with an English label ("OUT OF SYNCH DUMP"; EEComplexUnit::vf17 0x5EB579, each
  EEUG* goal's vf5, EECalamity vf5 0x4A7DD3, ...), and many persist calls carry a save label (16 for EEPlayer, e.g.
  "EEPlayer-PopLimit", "EEPlayer-SharedLOSFlag"; RTSPlayer, EETechTree, EECivilization, EEGroup) - the cheapest
  source. Unit states register their names with their ids at 0x6110xx (`0x618E11(name, id)`, 151 states: 2013
  CheckRange, 2015 LookForEnemies, 2021 WaitForReload, 2024 ShouldIFollowEnemyUnit, 4002 RepairBuilding, 4004
  GatherResource, 4005 AddResourceToStorage, 6002 UnitRotting, 8000 PrepareToMove, 9000 GetNextMoveWaypoint ...).
  Every trigger, condition, effect and object has a serial Id (not its index; the scenario manager's +0x220..+0x22C
  hold the highest given); a trigger's +0x54 is one.
- What the fields are, beyond fields.h (unit offsets): references +0x1C0 / +0x1E0 a projectile's shooter type and
  shooter, +0x1CC / +0x1D0 chain parent / child (gate pieces, an airport's runways), +0x1D4 home airport, +0x1D8 / +0x70
  container / contained units (+0x1D8 saved only if the container's type has +0x54C), +0x1DC attacker, +0x1E4 / +0xB8
  leader / followers (herd animals), +0x1E8 the action (its +0x24), +0x1F8 gather site, +0x200 herd; lists +0x4C
  production queue, +0x58 a citizen's build queue (count +0x68), +0xD0 the trigger's unit variables 1-3; +0x174
  scale, +0x178 frame, +0x17C angular velocity, +0x188 orientation, +0x118..+0x120 / +0x214 an anchor point and
  heading (follow-enemy state, auto-target search 0x61AC11; a projectile's launch point), +0x1A4/+0x1A8 collision
  tile, +0x220 bob phase (ships rock, helicopters hover), +0x238 velocity, +0x260 animation, +0x264 / +0x268 physics
  action / order; counters +0x274 builders, +0x318 attackers on it, +0x332 kills; timers +0x27C production left,
  +0x2A8 rotting, +0x2AC auto-target scan (reset to type +0x564), +0x2B8 a citizen's work timer, +0x240 / +0x310 /
  +0x314 a herd animal's growth, next wander, next growth; +0x2A4 free capacity (type +0x54C minus the passengers'
  +0x558); +0x284 garrison level; cloaking +0x339 cloakable (type +0x60E), +0x33A cloaked (no enemy within type
  +0x590), +0x218 opacity; gates +0x270 direction 1..4, +0x228 opening 0..1, +0x33C locked, +0x33D tint with the
  colour +0x1AC. A path waypoint is 20 bytes: point, path length there and at the previous one. 0x4A156E finds a
  unit's queued path request - the load re-queues one that isn't saved as done. Goal base: +0x8 state id (5000 by
  default), +0x14 serial (the global 0x9424D8, saved with every player), +0x10 created, +0xC started.
- Players: +0x458 next unit id (id = index << 24 + it), +0x460 unit count (recounted on load), +0x466 has a vision
  map (0 only for the world), +0xA44 the 10 trigger variables, +0xB0C a vestigial pop limit (house / town center 50,
  hero 5 by type +0x594; kept, never read), +0xB10 population, +0xB14 objects, +0xB18 citizen-training buildings
  (toggles techs 1028 / 1053), +0xB3F shared line of sight (both players' flags needed), +0x7AC the civilization's
  name from the setup, +0x868 EEPPatrolGroups, +0x468 EECivilization (purchased upgrades, points, max points),
  +0x7E0 EEHerd (world only: kind, leader, herd id = the misc lump's counter, members, size; update 0x49E158 from
  EEPlayer::vf37, births 0x49EB14; +0xF4 its area - the joiner's at each join, the first member's at a load -, and the
  join test takes an animal, a newborn too, only in it: a herd whose area isn't its animals' makes a new herd of each
  birth, [patches] herd_area sets it to theirs before each update), +0x7C0 EEWUnitsOffMapInfo (units in airports / fortresses / transports with the
  time they left the map), +0x8AC walls and towers, +0x900 wonders, +0x928 minimap alerts (EEPPlayerEvent, at most
  15: 1 attacked / converted, 2 text, 3 flare), +0xAB8 / +0xACC tribute sent / received, +0xA3C height attack bonus,
  +0xA40 the heal wonder's timer, +0xB44 left the game, +0xB47 civ upgrades purchased. EEPlayerStatistics +0x300
  the end time; only series 12-16 keep a history ({value, game time}). Tech tree: +0x4E4 current, +0x4E8 start,
  +0x4EC end epoch, +0x4F0 epochs after the start before wonder techs; per epoch +0x48 researches counted towards
  the advance; entries {id, researched, obsolete, scenario-editor obsoleted}. EEAirTrafficControl +0x18 / +0x1C max
  / used cargo.
- Computer players: each setting's dbcpbehavior record (0x38 bytes at 0x8CFA84 + n x 0x38: +0xC val1, +0x18 val2,
  +0x2C fval) is in EEScnEdit's ComputerAI comment table (171 saved entries). 0x431141 is the deathmatch test (game
  type 4) - many settings come as pairs. First attack = random(+0xD2C..+0xD28) + +0xD04 x players, times a
  difficulty factor (+0xD08 / +0xD0C, deathmatch +0xC80..), clamped +0xD24..+0xD20; interval = random(+0xD00..
  +0xCFC) + +0xBC4 x players, times +0xCEC / +0xCF0, clamped +0xCF8..+0xCF4; group size random between +0xCE8 and
  +0xCE4 % (defence +0xD54 / +0xD50 %, 0x495569; deathmatch scaled by +0xBE0 until game time +0xEEC). +0xE2C..
  +0xE4C per-activity minimum stocks (0x43F66F), +0xE24 / +0xE28 lead times before the next attack / epoch
  attempt. Defence manager (combat manager +0x4C, ctor 0x474556): +0x38 next update every 8 s (staggered by player),
  +0x3C unit refresh, +0x40 naval check every +0xCBC min, +0x48 active; a defence entry refills after +0xE98..
  (deathmatch +0xEA4.., a human ally's place +0xCC0..), so records 114+ are misnamed in dbcpbehavior; record 121
  (+0xEC8..) is the overseas expansion interval (0x4311F0 -> +0xEF0). Combat manager +0x58 / +0x5C next group /
  sub group id, +0x60 attack now; personnel requests expire after 10 min (+0x34), their ids (+0x3C) are what sub
  groups (+0x188) and the exploration manager store; a sub group's id +0x1A0, state +0x1D0 (1000 / 2001 / 3000 /
  6002). Hit by a player (EEComputerPlayer::vf33): +0xEE0 time, +0xEF8 / +0xEF7 enable the defence for 60 s;
  EEPlayer::vf33 adds the damage per attacker at +0xA70[i] and sets strategy +0xA28 = 2. The air favourite pick
  0x4305BD logs +0xBA8 (the land type) into +0xB70 - a game bug. Saved oddly: +0xEDC absolute, +0xEF6 cleared;
  not saved at all (0x431697 refills them): +0xC70, +0xC74..C88, +0xD10..D1C, +0xD68/D6C, +0xD98/+0xE50,
  +0xDD0/+0xE88, +0xE14, +0xE1C, +0xE90, +0xEC8..ED0. All 351 sample computer players play medium.
- The other lumps: EEPhysics +0x2C timer running (messages 0x404 on, 0x402/0x403 off; the loop steps only then),
  +0x50 / +0x54 / +0x58 step interval s / ms / rate (0x553663), +0x5C steps counted, +0x68 stop the thread (0x401),
  +0x90 day/night timer (with +0xE0 on, 0x547B6B advances the time of day), +0xBC..+0xC8 sums and counts giving
  +0xD8 / +0xDC the average ms of work per step / between steps (sent to the lockstep server, TuneForSlowCPU),
  +0xE3..+0xE5 the multiplayer civilization timer (warnings at 240 / 270 s, EEMCivTimerExpired at 300 s; off in
  scenarios and with setup +0x409), +0xE6 game over; the 8 network values are named by their persist strings
  (NemmMessage, NescCt, NescPt, NescommCt, NescommLast, sNessLastCt, NessCt, NessPt). Scenario manager: +0x214 the
  500 ms trigger timer (0x5A1ED2), +0x208 / +0x20C / +0x235 a scripted camera move (0x5A4F23), +0x236 the editor's
  show-IDs switch; effect +0x14 / +0x28 name / description, +0x16C saved only past minor 0x29, +0x193 past 0x13;
  EESMArea's rectangle is a GERectangle {top, left, right, bottom}, +0x68 / +0x69 rectangle / point given, +0x5C
  type (0 rectangle, 1 region, 2 player shape), +0x60 a tile cache step stamp (rebuilt every 3000 steps), +0x64 its
  EEAIArea. Terrain mesh: cell byte +3 water info (non-zero water), point byte +8 colour table index; EEMap
  +0x181734 the base terrain. Doppelgangers keep hit points (a resource's amount | bit 31), animation, scale and
  tile as last seen. EEEffect +0x1C id, +0x24 / +0x28 grid cell; the manager's +0x14 list = effect ids to delete.
  Clouds drift at a randomly wandering speed (environment +0x34..+0x3C), updated every 5000 ms x game speed; up to
  3 storms. Misc lump: the main game screen's +0x5E2 lights the scenario information button (Change Text sets it).

## Display

- SetResolution 0x65F314(width, height, force, flag): stdcall, ECX unused. Menus use 1024x768; games use
  [0x9193FC] x [0x9193F8].
- The scenario editor is fixed at 800x600 in both entries: main menu 0x6601D9 (call 0x6601F1) and return
  from test play 0x65FD21 (call 0x65FD6D). AoC uses 1024x768 in both. The mod redirects both calls
  (ageofai.ini [editor] editor_resolution).
- Camera scrolling: see dll/engine/camera.c (EEAScroll, AoC smooth scrolling).
  The scroll action runs on the game thread, the frames are presented on another thread; with a 1 ms
  timer the game thread makes exactly one scroll step per frame (camtrace).
- Editor at 1024x768 (done, dll/game/api/editor_layout.h generated from the AoC diff): AoC also moved the whole editor layout (constructor 0x58D3E1 ->
  AoC 0x59D615: bounds 599/799 -> 767/1023, minimap 587-795 x 454-662 -> 854-1023 x 598-767, buttons
  625-644 x 580-599 -> 849-868 x 718-737; layout 0x58E400 -> 0x59E80F: map view bottom 438 -> 606) and the
  panel code (~0x58E000-0x5B1000, many hard-coded positions), and ships a 1024x768 background
  (textures\scenfull_R_C.tga, 4x3 tiles of 256x256 32-bit; base: .sst 800x600). The editor background is a
  UIFullBackground("textures\Scenfull", 4, 3, parent, 800, 600) from Low-Level Engine.dll.
- .sst textures = 15-byte header (00 01 01 00 | 00 00 00 01 | 00 00 00 01 | 00 00 00) + a plain 24-bit TGA.
  The base Low-Level Engine.dll only loads .sst; AoC's also loads .tga.

### Windowed mode (dll/engine/display.c)

The engine keeps the windowed path SSSI used during development; the byte 0x91945A (1 = fullscreen)
selects it. It is already 1 when the DLLs load and nothing writes it later. Windowed (0), the game:

- creates a titled, resizable window: DX7Screen::CreateAWindow mode 1 (WS_OVERLAPPEDWINDOW), the window is
  resized to each video mode (GEWindow::Resize);
- takes DirectDraw with DDSCL_NORMAL (DX7Screen::Capture flags 0x408 instead of 0x413) and never changes the
  display mode (DX7Screen::SetMode only acts when the screen's fullscreen byte +0x3D is set);
- renders into an offscreen back buffer of window size with an attached z-buffer (ActivateScreen) and
  presents it with a Blt to the primary at the window's client origin (DX7Rasterizer::ShowScene, vtable
  slot 66; fullscreen: Flip);
- hides/restores the window on deactivation instead of releasing surfaces (0x67DE3E / 0x67E542).

What breaks on current Windows and what the mod does (all hooks are installed by replacing every pointer
to the function in the read-only data of DX7HRDisplay.dll / DX7HRTnLDisplay.dll, because the live objects
are subclasses with their own vtables):

| Problem | Cause | Fix |
|---|---|---|
| black window | the DDSCL_NORMAL primary is an emulated 1024x768 16-bit surface (Windows and dgVoodoo pass-through alike); the Blt to it fails with DDERR_INVALIDRECT. GetDC on the 3D back buffer also reads black | present by Lock + StretchDIBits into the window; the original ShowScene is not called windowed |
| editor crash | at 1024x768 that Blt only overhangs by the title bar and copies past the end of the surface (DDRAW.dll) | as above: original ShowScene skipped |
| intermittent crashes at start | SetMode skips recording the mode index (+0x38) when windowed: GetCurrentMode reads garbage (0x535958), ActivateScreen builds the primary with a garbage pixel format (CreateSurface) | SetMode only records the index; GetCurrentMode/Index clamp it |
| land terrain invisible (water, models fine) | the z-buffer of a new windowed back buffer starts out unusable for the terrain | one Lock/Unlock of the attached z-buffer per new back buffer |
| editor: scanlines where the mouse moved | the UI's copy-dirty rectangles restore regions from the front surface (page-flip logic); windowed that is the emulated primary | copies from/to the front surface skipped (the back buffer is never flipped) |
| loading splash stays | started (0x5343F8) while the flag is still 1, its stop (0x534433) checks the flag again | jne at 0x53443D removed when windowed |
| no Windows cursor, title bar not clickable | the mouse is a DirectInput device in exclusive mode (ISMouse::Resume, LLE +0x4C837 `push 5` = EXCLUSIVE\|FOREGROUND): no cursor, no mouse messages. The window procedure 0x6622DD also answers every WM_SETCURSOR with SetCursor(NULL), even over the title bar and in the background | non-exclusive (`push 6`, also in ISInitialize +0x4A76E); the window is subclassed: game cursor only in the client area while in front, Windows' cursor elsewhere |
| mouse speed feels wrong | the game cursor (RTSMouse [0x9197A8], +4/+8 position, x range +0x18..+0x1C, y +0x20..+0x14) moves by raw DirectInput deltas scaled by the desktop size and divided by the smallest delta seen so far (0x510E5D, "MinXValue"): no Windows pointer speed/acceleration | windowed it follows the real cursor (client position mapped to the game resolution, GEWindow +0xC/+0x10, then clamped to the range - which the game narrows to the map area while dragging in the 3D view; the 4 calls of 0x510E5D hooked, the original still reads the wheel). On the title bar it holds; outside the window it clamps to the edge (edge scrolling) |
| clicks on the title bar / other windows reach the game | non-exclusive, the device sees every click while the window is in front | unacquired while the cursor is outside the client area and no button is held; Acquire + RecomputeCurrentButtonState on re-entry |
| window minimizes on focus loss | WM_ACTIVATEAPP(0) calls CloseWindow (0x662670) | the je at 0x662666 made a jmp |
| clicking into the window doesn't give it input | WM_ACTIVATEAPP/WM_ACTIVATE resume the devices, but Acquire (FOREGROUND) fails before the window is foreground; the intro sequence (0x538xxx) also ends with Suspend. WM_ACTIVATE returns without DefWindowProc (no keyboard focus) | in front, a suspended device (+4) is resumed (vtable +0x10, every 50 ms at most); SetFocus after WM_ACTIVATE |
| keys typed into another window still reach the game after Alt+Tab / the Windows key (the player, 2026-11-02) | the game suspends keyboard and mouse only in WM_ACTIVATEAPP(0), on the window's thread: late while it is busy, and the buffered DirectInput keyboard reads on until then | every mouse update (drawing thread, mouse thread) checks the foreground window itself: not in front, both devices suspended at once (vtable +0x18); the log says `# focus: ... still on - suspended` when the mod was first |
| the click that brings the window back is lost | the press comes before the mouse is acquired again; Resume's RecomputeCurrentButtonState sets the counters (+0x18) and the frame before's (+0x1C) alike - held, never a press; a short click is gone before the resume | WM_MOUSEACTIVATE notes the button; the first update in front with the mouse resumed, after the position, makes it a press (held: +0x1C one less; let go: a whole click, up 100 ms later) |
| the game cursor stands while the window is in the background | windowed, the cursor followed Windows' only in front; WM_ACTIVATEAPP(0) also centres it and holds the mouse thread (0x5110FE, TSThread::Post 0x402 to [0x919780]; 0x404 resumes it): no hover picks in the background | over the uncovered client area the cursor follows in the background too (the drawing thread's update), Windows' cursor hidden there meanwhile; hover picks still wait for the focus |
| crash in DDRAW.dll+2B133 (dgVoodoo) at a resolution as big as the screen | the window (client + frame) is larger than the desktop; Windows cuts it and dgVoodoo then reads past a surface in the UI's CopyTo | LLE's SetWindowPos (GEWindow::Resize) wrapped: the window always fits the work area, the client scaled down with the aspect kept |

Editor minimap: EEUIMiniMap (0x65DF30..) sizes its picture as screen width * 1/800 and height * 1/600
(0x8358A8 / 0x82CBCC, also for mapping clicks) - right for the in-game frame, which scales with the screen,
too big for the editor's fixed AoC frame at resolutions above 1024x768. The 6 operands read the mod's factors:
1.28 / width and 1.28 / height while the editor is active (set by its SetResolution hooks), the originals after
every other SetResolution call (7 sites).

Borderless (`mode=borderless`) and Alt+Enter: the window is subclassed; borderless swaps
WS_OVERLAPPEDWINDOW for WS_POPUP and covers the monitor. The game sizes the window itself (GEWindow::Resize,
LLE +0x49E0D: AdjustWindowRect(0xCF0000) + SetWindowPos with SWP_NOMOVE, stores the game size at GEWindow
+0xC/+0x10), so WM_WINDOWPOSCHANGING sets the size on every change: monitor rect when borderless, client =
game size otherwise (not while the user drags the frame or when maximized). The display DLLs never read the
client size - the back buffer follows the game resolution - so present scales it into the client area
(aspect kept, bars filled black) and the mouse maps through the same rectangle. DPI: CreateWindowExA in both
display DLLs' import tables runs in a per-monitor-aware thread context, so the window isn't bitmap-stretched
by Windows; present and the mouse code switch their (unaware) threads to the window's context for geometry calls.

Presenting (dll/engine/present_d3d.c): by default the locked frame is uploaded to a Direct3D 11 texture and drawn
by a flip-model swap chain on the game window (GPU scaling, tearing allowed when vsync=0); `present=gdi`
keeps the CPU path (StretchDIBits, or for `smooth=1` a multithreaded bilinear scaler - GDI's HALFTONE took
~35 ms per frame at 2560x1440). The GDI path into a visible window held 60 fps on a 120 Hz screen; headless
measurements: game ~10 ms per frame at 2560x1440, Direct3D present ~1.3 ms, GDI ~2.4 ms (ddinfo "present
timing", ddpoke bench).

## The statistics screen's graphs

The way out of a game (UI message 0x412, 0x65FB7C, then 0x65FA2F) builds the statistics screen (EEUIEPGSEOpen::vf1 0x5D342A, 0x5D3D70: the graphs). Low-Level Engine's UGraphSeries::AddDataPoint sorts the whole line and goes over all of it for each point; UGraph::PruneGraph and CombineGraph look through whole lines for each point and add their results by AddDataPoint. On a 770-minute save that was 21 s of the frames standing (2026-11-08). dll/engine/stat_graphs.c does the three through the exe's imports in one pass per line. One oddity kept: the lookup CombineGraph uses (0x100625E6) gives, for an x from one point up to the next, the NEXT point's y, past the last the last's, 0 before the first.

dreXmod.dll briefly hooks 0x534433 while the DLLs load (a JMP at the function start, restored later).
Plain Windows ddraw.dll crashed EE at startup here; with dgVoodoo's ddraw.dll in the folder (even in
pass-through) it starts.
