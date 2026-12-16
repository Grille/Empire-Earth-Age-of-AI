# What the game's own computer player still decides for the mod's players

Made 2026-11-10 to decide what to switch off (the player, 2026-11-09: "should we just disable the ingame ai fully when our is
active?"). Read from the decompilation of the 2017 update, spec/, the mod's hooks and the shipped defaults: no game was run for
it and Art of Conquest's routines were not compared. "The mod's players" are those with `is_vanilla(pl)` false.

- **REPLACED**: the game's decision doesn't run for them or its result is overwritten whole.
- **FILTERED**: the game still originates the decision; the mod vets, reorders, adds to or changes its inputs or outputs.
- **ALONE**: no hook on it and nothing of the mod feeds it. **ALONE (gate)**: the decision is the game's and unvetted, only
  `hook_place` or `hook_train_units`, which everything passes, can refuse it afterwards.

76 rows: 9 REPLACED, 37 FILTERED (4 of them ALONE (gate) below), 29 ALONE, 1 unknown. A count of rows, not of importance.

## Economy and the player

| routine |cadence | what it decides | status | how the mod touches it | if switched off for the mod's players / replacement |
|---|---|---|---|---|---|
| 0x43F91A first-update block (+0xEF5), EEComputerPlayer::update | once, first AI update | Runs the setups below; first attention and expansion timers (0x43DCF4, 0x43DE7C, 0x43DEB4); the stock gets extra_gold_iron; with 0x431141 also 0x46CD18 and 0x474A6F x3 | ALONE | none (no hook, no write); `settings_apply` runs later at the first resource-manager tick | The timers, the gold/iron bonus and the 0x431141 start-up go; replacement: none, and the timers are needed by the rest of this list. 0x5190AE (map/explore loop) and 0x474A6F (attack groups) are the other agent's |
| 0x4307A7 resource zones and boats_for_food (+0xEFA) | first update when the player has no zones (in the block above); also 2 calls from vf55 0x43D74B (when: not read) | Builds the player's resource zones (+0xB50), marks those within radius (+0xE10) active, sets +0xEFA (water map, 10+ fish) | ALONE | none; read everywhere (`player_get_zones_*`, `player_get_boats_for_food`) | No zones: every site search, sites.c `select_mine_near_drop`, citizens.c `cz_mine_cap`, mines.c find nothing. Replacement: none |
| 0x43D3AB nation name list | once, game_type 0 only | Random pick of a name from a by-epoch list (`Babylon`, `Carthage` ...) | ALONE | none | No economy effect found; replacement not needed (0x668465's effect not verified) |
| 0x42F912 attention (with 0x43DCF4) | at +0xEDC, redrawn each pass from +0xC5C | Which of 9 activities are on this period (+0xE20 + 1 of them, ordered by strategy +0xA28): cm+0x7A epoch techs, rm+0x188, rs+0x11A random research, um+0x140 citizens, cm+0x7B plan, cm+0x7C 59 s round, combat and explore flags | ALONE | econ.c `attention_note`, citizens.c `cz_sample`: read only | The flags stay 0: no citizen requests (0x490AD6 tests um+0x140), no plan (0x46CD18), no 59 s round, no requirement requests, no random research. Replacement: none |
| 0x42F7A5 population cap | 60 s (+next_pop_cap), 3 call sites | The AI's cap +0xCCC from the humans' population | REPLACED | `hook_pop_cap` (econ.c, patch_pop_cap): the game's value overwritten with `game_unit_limit` (pop_follow_human=0). [ai_easy] keeps the game's. With the game's computer player off its update runs once, so `pop_cap_tick` (econ.c, from cp_update_own) plays the minute step itself (issue 17: a load left the cap 0) | Already none of its result is used for medium/hard. Replacement: yes (the game limit). For [ai_easy] the game's formula is the only one |
| 0x430B98 expansion | at +0xEE8 (difficulty's seconds +0xD70/74/78, 0x43DE7C) | Activates the next inactive zone (on water maps not one on a continent with an enemy's Capitol, type 41) | ALONE | none; the zone's active flag is read (sites.c `select_mine_near_drop`) | Only the zones active at setup stay worked, mine searches lose the rest. Replacement: none (expand.c and towns.c build their own sites but don't activate zones) |
| 0x46E2C7 once-only setup (+0x75) | once | Schedules/requests tech id 14020 (0x36C4) and adds the citizens' cost to the demand (0x48B9E9) | ALONE (gate) | none on the routine; a building or unit it asks for passes the gates | The demand starts without the citizens' cost; the guards below probably lose their standing entry (see not verified). Replacement: none |
| 0x490AD6 unit manager: citizen request | every tick, while room > 0, um+0x140 on, no citizen pending or in production | How many citizens to order: wanted - have, at most 10 (5 on water maps), put in via 0x48FB70 | FILTERED | `hook_cit_wanted` at 0x490BC2 (citizens.c): citizen_plan's goal if higher (mine_slots, food_pays), bunker.c `shelf_wanted`, `cz_mine_cap`; then the train gate | No citizens ordered. Replacement: none found (no mod routine orders citizens for the home workforce) |
| 0x490AD6 unit manager: request walk | every tick | Which of the 14 request lists' entries is trained now (a pass for the transport type from 0x46D0EF, then everything up to the room) | FILTERED | 4 of 5 `train_units` sites inside it, `hook_train_units` (econ.c): budget (`train_budget`), reserves (priority.c `prio_hold`), `navy_pick`, soldier substitution, train_queue=3, train_room | Every queued request dies: attack groups', requirement units', research prerequisites', lost-building replacements. Replacement: partial, only what the mod orders itself through the same hook: army.c FILL (from epoch army_plan_epoch 5 and with a land enemy), home_guard, muster, counter_siege, anti_air, navy fleet. Nothing for the attack groups' orders |
| 0x48D0A2 ComputeTargets, epochs 0-1 | 5 s (call site 0x48D347) | Gatherers per resource (share of demand) | REPLACED | `hook_compute_targets` (eeaimod.c) -> econ.c `econ_targets` pre-farm branch: all of `target[]` rewritten by need (copper_plan=on); only its total kept. When no need exists or total < 6 the game's numbers stand | Replacement: yes for the split; the mod still takes the total from the sum of the game's targets (0 if the routine stops: its `total < 6` guard then returns and no target is set) |
| 0x48D0A2 ComputeTargets, Copper Age on | 5 s | Same | FILTERED | same hook: `econ_targets` late branch (wood floor, metals overflow, late_targets), `cz_targets` (citizen_plan FEED, mine slots), navy.c `navy_mines`; recovering AIs: 2/3 on food. mine_fill, `wf_targets`, `ap_targets` are no-ops by default | The late branch edits the game's numbers: without them no targets. Replacement: none |
| 0x48A554 AssignCitizens with 0x48A1AE leftover pass | 10 s (call site 0x48D36A), gather flag on | Who goes where: fills each resource's shortfall with idle citizens; never takes one back; leftovers to any free mine, then wood | FILTERED | `hook_assign_citizens` (eeaimod.c): econ.c `econ_fields` and attack.c `citizens_safety` before; econ.c `econ_rebalance` (`mine_crowds`) and food.c `food_pull` after. `food_hunt` and `town_idle` are no-ops by default | Idle citizens get no work (the mod's passes only move gatherers, and hunt with food_plan hunt_near, off). Field work has its own pass. Replacement: partial, fields only |
| 0x48C204 mine search (from the above and 0x48A1AE) | inside the pass | Which mine | FILTERED | `hook_find_mine` (sites.c): mine_choice=1 takes the free mine nearest a drop site for stone/gold/iron; the game's search runs only when none is found; then `refuse_danger`, mine_crowds | Citizens get mines only from `select_mine_near_drop`, which already is the usual path. Replacement: yes for the mod's normal case; `hook_find_mine` calls the game's search as a fallback |
| 0x48BBA8 food, 0x48C060 wood, lists 0x48BFD0 / 0x48BF4F / 0x48BA3B | inside the pass | Which bush, tree, field, unbuilt field, animal | FILTERED | `hook_find_food`, `hook_find_wood`, `hook_farms`, `hook_unbuilt_farms`, `hook_hunt` (sites.c): the game's result, dangerous ones refused (`refuse_danger`, `list_filter`) | No wood or food sites. Replacement: none (food.c's bush and animal pickers exist behind food_plan bits that are off) |
| 0x48FB05 fishing boat order (0x46D0EF's fish_type) | 30 s while food short, from the pass | Whether a boat is ordered, of which type | FILTERED | `hook_fish_type` (navy.c, 2 sites): the newest available boat instead of the game's pick | No fishing boats on water maps (+0xEFA turns off field building there). Replacement: none. Whether a fleet (navy.c) orders fishing boats itself: not found |
| 0x468540 build manager update | 3 s, build flag on | Picks the first entry of epochs 0..current whose front 0x555710 passes; places it; one per round | FILTERED | `hook_place` (patch_place at 0x468629): farm guard, `prio_refuses` (the savings), `upgraded_type`, re-sites entries that no longer fit, `defence_spot`, `tb_spot`, drops after 3 fails (`retry_dropped`). The mod reads the queues and adds entries (defence.c, early.c, airstrike.c, armies.c, attack.c, fleet.c) | No building is placed, the mod's queue entries included. Replacement: none (only `retry_dropped` and the Granary pass at econ.c:1599 call the placement directly) |
| 0x467B1E / 0x466ED4 / 0x4874F6 spot search | when an entry has no position | Where a building goes | FILTERED | `hook_place` supplies the spot first: towers from `defence_spot`, production buildings from `tb_spot` (tight_build=1); the rest stays the game's | Everything without a mod spot fails to place. Replacement: partial (towers, 6 production types) |
| 0x465E4F build manager init (placement area +0x11C) | once (+0x148) | The tiles the game's search may use around the base | ALONE | none (citizens_home moves the base later: not this area) | No placement region for the game's search. Replacement: none |
| 0x465C9F blocked foundations | every 3 s round | A builder stuck at a blocked foundation: remove it, refund, re-queue, send the builder to the base | ALONE (gate) | none; the re-queue passes `hook_place` (which re-sites it) | Builders stay stuck at blocked sites, no refund. Replacement: build.c `bd_step_off` (a builder waiting inside its foundation's own tiles steps off), econ.c `citizens_home` takes up stacks of unfinished buildings |
| 0x465A8E next_repair: builders for foundations | 120 s | Foundations (vf22, spec [guess]) nobody works on get the nearest citizen and a build goal | ALONE | none: comments only | Foundations whose builders died wait for ever, unless a mod pass covers them: `econ_fields` (fields), early.c towers, bunker.c, towns.c, expand.c, landing.c their own sites. Replacement: partial (those site kinds) |
| 0x46CD18 building plan | up to every 30 s, build flag and cm+0x7B on, once at setup with 0x431141 | From the plan list (cm+8: type, wanted): how many of each to request; farms via granaries; military types up to +0xDD8.. per difficulty | ALONE (gate) | none on the routine (`plan` pipe command reads the list); requests pass `hook_place` | The plan's entries stop. engine-notes says the list holds only houses on random maps (see not verified). Replacement: partial: houses none at home (towns.c only in its towns), docks navy.c, production army_plan BUILD (from epoch 5), fields farm_plan and more_granaries |
| 0x46D06B 59 s round | 59 s, cm+0x7C on | A zone with a site whose 0x4882EC value is below a constant: queue a House (type 37) at a spot from 0x4874F6 | ALONE (gate) | none on the routine; packing.c leaves House spots alone; the entry passes `hook_place` | The zones' houses aren't built. Replacement: none (towns.c builds houses only in its towns) |
| 0x46D77D repair round | 31 s (timer 2), build flag on | Which damaged building gets which free citizen (EEUGBuildRepair, ordered at 0x46DA88) | FILTERED | `hook_repair_goal` (attack.c, patch_repair_goal at 0x46DA88): refused with raiders near, or one walker already; repair_safe_way (gone 2026-11-29: dead with the game's computer player off) off | No repairs of damaged buildings. Replacement: none found (the mod's `goal_build_alloc` uses are for fields, bunkers, outposts and towns, their own sites) |
| 0x46E51E garrison round: Settlement to Town Center | every +0xE1C minutes (timer 3) | Fill a Settlement with idle citizens when no citizen is pending and it can pay | FILTERED | garrison.c `garrison_tick`: holds the timer back (within GU_HOLD) while food can't keep the producers training (`idle_spare`, committed ca8afae) | garrison_tick does the same job on its own rules (garrison_upgrades=1; Settlements with metal mines in reach, no enemy near). Replacement: yes, but not for Settlements without mines in reach; 0x46CA7E's water-map case (trains the citizens) has none |
| 0x46E817 garrison round: Town Center to Capitol | every +0xE90 minutes (timer 4) | The same for a Town Center | FILTERED | same (`civ_mgr_set_timer(cm, 4, ...)`) | As above |
| 0x486A74 research manager update | every tick; 0x4858D9 at +0x110 | Works the per-epoch research lists one tech at a time (0x4865D3) | FILTERED | the mod adds to the lists (econ.c `gather_research`, `epoch_upgrades`, `upgrades_retry` via `research_mgr_schedule`) and takes from the pool | No research at all, the epoch tech included. Replacement: none |
| 0x4858D9 random research planner | every +0xE04 s x random, only with rs+0x11A on | Which pool tech to schedule (gathering upgrades first) | FILTERED | `gather_research` (econ.c) every 15 s schedules a gathering tech and removes it from the pool, so this has fewer to pick | Techs that aren't gathering or line upgrades are never researched. Replacement: partial (gather_research, paid_upgrades, upgrades_retry) |
| 0x46C966 AttemptEpochAdvance | timer 0, called while one guard below holds and cm+0x78 clear | Asks for requirements, drops stale entries (0x468386, 0x48FEB9), schedules the epoch tech | FILTERED | settings.c `settings_apply`: +0xF02=1 (no waiting for humans), epoch_min/max 50/70, first attempt redrawn; econ.c `econ_tick`: pulls timer 0 forward once affordable in epochs 0-1, re-arms cm+0x76; `early_requirements` | No epoch advance. Replacement: none (the mod only moves the timer) |
| 0x467FF5, 0x485EF7, 0x48FA7D, 0x46D485 guards of the attempt | every tick while cm+0x78 clear | Build / research / unit lists hold an entry for a later epoch, or a human is ahead: the attempt may run | ALONE | none; no hook. Their inputs include lists the mod adds to, at or below the current epoch (build_mgr_queue_add) | No attempt runs unless one is true. Replacement: none |
| 0x4860D6 requirements request | at the attempt, and whenever the mod asks | Which "new things" (techs, units, buildings) to order for the next epoch | FILTERED | `early_requirements` (econ.c) calls it earlier and renews it; `decoration_fix` clears the counting flag on decorations | No epoch requirements get ordered. Replacement: none |
| 0x431533 epoch catch-up (from 0x55A5B5, outside the update) | when a human reaches an epoch | Redraws the attempt of AIs behind him | FILTERED | `hook_epoch_catch_up` (econ.c): passes through under epoch_pacing=independent; `catch_up_ais` adds the same call for an AI behind another AI | Epochs lag humans. Replacement: partial (the AI-behind-AI call only) |
| 0x499E20 wall manager update | every tick | Its ring around the base, piece by piece | REPLACED | `hook_wall_update` (defence.c) returns at once for the mod's players (game_walls=0) | Already off. Replacement: yes, the town ring and the border walls (`base_ring`; ai/ringfit.c, territories.c BORDER WALLS) through 0x497C3F |
| 0x5BDDBD free epoch upgrades (from 0x43D365, outside the update) | when the AI reaches an epoch | Grants every category 7 child tech of the epoch for free | REPLACED | `hook_epoch_upgrades` (econ.c; paid_upgrades=1): the grant isn't made, each is scheduled for research instead | Replacement: yes (`upgrades_retry` retries lost ones) |

## War

- `ar_on(pl)` (armies.c:269) = not vanilla, `mod_armies` (default on), `navy_land` (navy.c:282: map kind known and not NV_ISLANDS, navy_detect fixes it once at 10 s or later, up to 180 s while an enemy has no buildings). "Islands" = NV_ISLANDS (every enemy across water): ar_on false, the commander keeps the land soldiers.
- Land soldier = mass.c ms_land_soldier: is_soldier and not airplane, helicopter, naval, submarine, naval transport, carrier, naval citizen. Siege counts when is_soldier says so.
- The hold (armies.c armies_tick, every 2 s): `player_hold_unit` sets ai_held (+0x341) and takes the soldier out of the commander's pool (unregister_unit 0x471F8E). `hook_unit_to_group` refuses offers of those soldiers. This is one effect on the whole combat manager. ALONE below means nothing in the mod touches that routine, its arguments or its result; on ar_on players it may simply find no land soldiers in its groups (noted where that matters).
- The intelligence files (EECPIntelligencePlayerFile, update 0x47CBCC every 30 s or forced; docs/engine-notes.md "The intelligence files see everything"): the game fills them from the other player's whole unit list. They feed the target pick of 0x46F4FF (rows 2-3), the unit selector's counter vote 0x49352A (what attack and defence groups request: row 26's lists, which army.c FILL trains from) and the groups' strength comparisons. FILTERED by `honest_intel` (intel.c, default on since 2026-11-11, needs honest_vision): for the mod's players a file on an enemy holds only the units the AI sees or remembers; its known area is seeded by the first unit counted. Left: a remembered unit's place is where it is now.
- `hook_cp_update` (engine/scenario_ai.c) clears the scenario flag during the whole update for mod players (`scenario_ai` default on). It only matters in scenarios (0x431141 and other readers); not counted as influence below.
- Shipped defaults relied on: mod_armies, army_stage, attack_commit, avoid_towers, attack_weak_spots, attack_leash, attack_breach, attack_ignore_air, attack_siege, danger_routes, avoid_lost_fights, fight_memory, honest_vision, outdated_attack, landing, navy (navy_fleet=big), muster, counter_siege, counter_fire, citizen_militia, ai_diplomacy, answer_war, surrender, resign_spoils, fishing_boat: on. fall_back = hospital, tower_cover, fleet_cover. citizen_attacks, wave_focus, front_army (gone 2026-11-30: level four times), attack_retarget (gone 2026-11-29: dead with the game's computer player off), hold_town: off. army_mass empty, expand_islands empty, towns = resource_towns, spread. AS_ON 1 (air force), SK_ON 0 (skirmish). attack_interval 20-25, first_attack left (0), attack_on_contact 0, attack_for_resources 0, attack_revenge -0.01 (= leave the game's value).

| # | routine |cadence | what it decides | status | how the mod touches it | if switched off for the mod's players; replacement? |
|---|---|---|---|---|---|---|
| 1 | 0x43DD2F schedule_attack | first update; then only from the end of 0x46F4FF | when the next attack is due (+0xED8): random minutes + per-epoch minutes, floor and ceiling | FILTERED | settings.c settings_apply writes attack_min/max 20-25 (game 14-17); armies.c ar_at_home reads next_attack as the force's push time (once per value: `a->wait_due != due`). mass.c WAIT (army_mass) and cover.c END, the other writers, are off by default | next_attack stops moving: the force pushes at most once more; if 0x46F4FF stays it fires every tick. No replacement clock (AR_PRESS and mine_raids' site asks are off): the mod needs its own attack time first |
| 2 | 0x46F4FF launch, land soldiers on ar_on players | every computer player tick until due | whom they attack, with what | REPLACED | not hooked: the soldiers are held out of its pool. armies.c ar_at_home: ar_route / ar_target, ar_judge (AR_GO_PCT 130), ar_go. Its enemy pick and task are unused for them | nothing changes for those soldiers. Replacement in place (armies.c). Caution: 0x46F4FF is the only runtime caller of schedule_attack |
| 3 | 0x46F4FF launch, everything else in the pool (islands' land soldiers, non-fleet ships, non-bomber aircraft) | as 2; gate 0x43121E (+0xEF4 and +0xED8) or combat +0x60 | fires a group at an enemy player: random pick among "contact", "resources" and most-damage candidates (the last from player +0xA70), or the +0x60 special pick; calls 0x450F36, then schedule_attack | FILTERED | settings_apply writes attack_on_contact=0 and attack_for_resources=0, which weight this pick. Not hooked | no game attacks at all from those units. Fleet (fleet.c) covers warships where `strength > 0`, airstrike.c covers bombers on ar_on players from epoch 10; nothing for islands' land soldiers (landing.c ld_phase_plan takes its target from the game's land groups: "no attack on"), fighters, helicopters, carriers |
| 4 | 0x450F36 and 0x456077: group fill, 0x494F0D unit picks, 0x455251, 0x45720D; EECPCombatStrategy 0x473CE2 air/sea/land split | each launch and each new_group 0x45106C | how many and which units; the mix by unit requirement | FILTERED | pool without held soldiers (all land soldiers on ar_on; bombers via airstrike.c hold). Not hooked; attack_group_percent 150% scales size | no group forms anywhere (attack, defence, deathmatch). `ag_launch` (attack.c, the outdated sortie) uses new_group 0x45106C: keep if that stays |
| 5 | 0x450E07 unit_to_group and 0x453E10 | event: vf48 / vf50 / 0x48A382 → 0x471F29 → 0x483C59 → call site 0x4824BF | a freshly free unit joins a same-land group with under 10 of its kind or founds a group or subgroup and draws its target player and goal | FILTERED | attack.c hook_unit_to_group: `g_in_calloff` skips all; armies_refuses_offer returns no for ar_on land soldiers and af_takes bombers | free ships, aircraft and islands' land soldiers stop joining groups between launches. No replacement except the two refused classes |
| 6 | 0x472BC1 (vf53, slot address 0x826594) | EEPlayer::vf26 0x555CE7, to every other player, for a building of tech category 4 (a Wonder), while the byte at 0x918E96 is set (probably the Wonder victory option, not confirmed) | own or allied unit: 0x47283E defend. Enemy unit: 0x472427 attack and set +0x60 (launch now) | REPLACED | attack.c hook_wonder at the call in EEComputerPlayer::vf53 (`wonder_reactions`, default off since 2026-11-10, the player: "it just baits the ai to its death"): the mod's players don't answer | no game reaction to the event. The mod's own since 2026-12-16: ai/wonders.c |
| 7 | 0x472427 attack a unit | event: 0x472BC1, revenge, 0x472120, 0x47562C | mission 12 at that unit; if a Wonder (tech category 4) reaches the target count DAT_00918e88 or the unit isn't one: every subgroup found by 0x453A9B and 5 groups, flag +0x61; else 1 group and a random share of the subgroups by difficulty | ALONE | none (chat line 12000 goes through row 44) | the game's Wonder attacks stop. Replaced by ai/wonders.c (an attack target one Wonder short of the win, the whole force with the countdown on) |
| 8 | 0x47283E defend a unit | event: 0x472BC1, 0x4700E9 | mission 11 at own or allied unit, a share of subgroups, 1 group, chat | ALONE | none | no help for a threatened own or allied Wonder. Replaced for Wonders by ai/wonders.c (its own side's, one short or counting, are defend targets) |
| 9 | 0x472120 (combat +0x61 mode) | each combat tick while +0x61 | picks enemy Wonder players, attacks a Wonder every 150 s | ALONE | none | no Wonder race response. Replaced by ai/wonders.c |
| 10 | 0x46FFB7 revenge | event: 0x5346E4 (game), diplo.c answer_war | attacks the player's most attractive object (0x470FF5), halves defence timers, chat | FILTERED | diplo.c:1479 adds a call on a war declaration; hook_native_chat swaps the line | no revenge attack on declaration; diplo.c answer_war still sets the stance back and talks, but launches through this routine: no replacement for the attack itself |
| 11 | 0x4700E9 | event 0x5346E4, flag | defends the same 0x470FF5 pick via 0x47283E, halves defence timers | ALONE | none | as 10. No replacement |
| 12 | 0x47111D EECPCombatManager vf1 (flare answer) | event EEMSendFlare via vf38 | sends subgroups or a group (mission 10) to an ally's or own flare, by distance; chat by kind | ALONE | none (chat only: row 44) | AI ignores flares. No replacement (armies.c's raid answer sees only enemies near its own buildings) |
| 13 | 0x470E16 from 0x43D330 | on tech research (param 9) | a group for tech 9, and under further conditions (DAT_00917CE4 > 0xF9) a 1-4 unit group of type 0xA3 | ALONE | none | not established (conditions not decoded). No replacement |
| 14 | 0x46F289, 0x46F3A6 → 0x472DDF | scenario triggers | attack task from a trigger | ALONE | none | scenario attack triggers stop. Scenario layer is separate |
| 15 | 0x474A6F deathmatch defence groups | first update ×3 if 0x431141 | up to 20 units per group at a point | ALONE | none | deathmatch start has no defence groups. Runs before ar_on can be true (10 s), no replacement |
| 16 | 0x4491DD land subgroup update, ar_on land soldiers | +0x1A8 per subgroup | march, gather, fight, wait, next leg, home | REPLACED | not in subgroups (hold). armies.c ar_out, ar_way_home, ar_at_home; cover.c, stage.c act only on subgroups | nothing for those soldiers. Replacement in place |
| 17 | 0x4491DD, other land subgroups (islands, soldiers in groups before ar_on, outdated sortie) | as 16 | as 16 | FILTERED | landing.c hook_asg_land_update skips while landing_leads; every order via hook_asg_give_goal (landing, fleet, mass, expand, cover, shore gun vetoes; stage_leg, cover_hold_leg rewrite the destination) | islands land war stops; no replacement. Landing boards "whole land subgroups" and needs them to exist |
| 18 | 0x44ED11 sea_update (EECPASGSea, vt 0x826F10) | as 16 | sea subgroup mission, target, go home | FILTERED | hook_asg_sea_update skips when landing_leads, fleet_leads or expand_leads; hook_asg_give_goal refuses fleet ships | warships on maps with `strength > 0` already led by fleet.c; carriers and land-map warships lose all orders. Partial replacement |
| 19 | 0x44FB92 sea_transport_update | as 16 | load, sail, unload for a land subgroup | FILTERED | hook_asg_sea_transport_update skips when landing_leads or expand_leads; unload orders vetoed by hook_asg_give_goal and hook_unload_ctor | game crossings stop; landing.c covers only its own landing (expand_islands off). No replacement for general crossings |
| 20 | 0x442DBA air_update (EECPASGAir) | as 16 | patrol, attack, rearm | FILTERED | hook_asg_air_update skips when landing_leads; hook_asg_air_give_goal refuses af_takes bombers and landing's | fighters and non-bomber planes get no orders. airstrike.c replaces bombers only (ar_on players, epoch 10+) |
| 21 | Same updates through vtables the patches miss: submarine (vt 0x827318, update 0x44ED11), helicopter (vt 0x826A44, update 0x4491DD, route 0x4466BB), air transport (vt 0x826818, update 0x4455EF) | as 16 | as 18, 16, 19 | ALONE | none: patch_asg_* patch only vt_asg_land, sea, sea_transport, air. So fleet_leads and fleet_refuses never apply to a kind-6 (submarine) subgroup although fleet.c leads submarines | subs in such groups would have no game orders (fleet keeps them); helicopters and air transports get none. No replacement for the latter two |
| 22 | 0x461854 score, 0x4620DF, 0x46286F land target choice | each subgroup update | which enemy a member fights | FILTERED | attack.c hook_asgu_score (land only) zeroes guarded buildings for rams, aircraft out of reach, stage_skip targets, lost-fight targets; breach targets scored 1000/500; attack_leash skips enemies in tower reach | members fight nothing automatically. No replacement for subgroups (force members use the game's attack-move, not this) |
| 23 | Same scorers, sea and air members | as 22 | as 22 | ALONE | hook returns the score unchanged for non-land subgroups | ships and aircraft in subgroups stop choosing targets. Fleet picks its own targets; no replacement for the rest |
| 24 | 0x44BC57 plan_route, 0x4141E8 route cost, 0x44BDBF route_done (land vtable only) | when a leg starts | where a land subgroup walks | FILTERED | hook_asg_route replaces the destination with a weak spot or breach; calls off citizen-heavy or no-longer-enemy attacks (diplo queue). hook_route_cost adds tower threat. hook_asg_route_done only logs and draws | land subgroups get no route. Armies have ar_route. Islands: no replacement |
| 25 | 0x4516C6, 0x45717D, 0x4562C0 group update and events | every combat tick, round robin | which subgroup updates, merge, split, remove | ALONE | none (guards only: hook_group_stat, hook_asg_stats on members; citizen_attack_scan and diplo call-offs delete groups from outside) | groups freeze. No replacement for non-armies units |
| 26 | Subgroup mission and split: vf5 0x459B93, vf81/82, vf91 0x45CCC3, vf37 0x45BFC9 | group and subgroup events | mission, random route danger weight, split kinds, who leaves | ALONE | none | as 25 |
| 27 | Subgroup retreat: state 3000 → 0xBBC → 0x1777 in 0x4491DD, 0x44ED11, 0x442DBA | each subgroup update | when a subgroup breaks off and goes home | ALONE | none (cover.c acts per unit; give_up is off; mass.c's retreat removed). ar_on land soldiers: row 16 | retreat conditions unknown (below). Armies have ar_out's judge; others none |
| 28 | EECPAttackFormation (vt functions 0x451DB0..) | not traced | group formation data | UNKNOWN | none found | not established |
| 29 | 0x476428 EECPDefenseCommander update, 0x47793A aid records (0x480C7F states) | up to every 8-30 s, only while activity 6 and player +0xF00 | runs defence; expires or advances aid and guard records | ALONE | none | no town guards, ally aid or reinforcements. armies.c raid answer covers land raids near home on ar_on; defence.c muster, militia, counter_siege are the mod's own |
| 30 | 0x4751F1, 0x4746AD, 0x4777EA, 0x4753A9 town guards | each defence pass | guard groups per own town, strength 0x47A686 | ALONE | none (pool without land soldiers on ar_on) | no town guards. No replacement: bunker.c town_guards is gone (2026-11-30: its reserve runs only with the game's computer player on), towns.c fort is off (not in default towns); none needed so far (Measured) |
| 31 | 0x474E85 aid to allies | each defence pass | whether another player's or ally's town gets a package (threat > +0xC48) | ALONE | none on the routine (pool without land soldiers on ar_on); armies.c ALLY AID ([ai_base] ally_aid, off): the force answers a raid on an ally's buildings within that reach of home as one on its own | allies get no help. diplo.c has no military help. Replacement: ally_aid, off (Measured) |
| 32 | 0x474CC8 reinforcement | +0x3C timer (defence_update_ms) | random vs town_guard_pct +0xBD8: attack group 0x47462A, or reinforce a town | ALONE | none | no extra defence group or defenders' attack. No replacement |
| 33 | 0x475120, 0x47562C Bonzai attack | 80 s (300 s after one) | buildings left under +0xD3C: last all-out attack and every citizen sent directly | REPLACED | `last_stand_buildings` = 0 (default since 2026-11-10): settings_apply writes +0xD3C, the count is never under 0 | off. diplo.c surrender is the mod's alternative (lost all citizens; resign) |
| 34 | 0x4779FA naval maintenance | +0x40 (naval_check_min) | ships to maintain: opens a Defend group, may delete units for room | FILTERED | fleet.c hook_nv_maint_delete skips the deletion while fleet_on | no Defend group of ships. fleet.c on water maps; none on land maps |
| 35 | 0x48294D EECPPersonnel update (combat +0x54): requests 0x484D94, trim 0x482E8A | 30 s | serves personnel requests from the pool, trims population | ALONE | none (0x483D97 below) | unit requests by groups stall. No replacement |
| 36 | 0x483D97 idle loaded transport unload | 30 s, inside 35 | where an idle loaded transport unloads | FILTERED | landing.c hook_idle_unload_shore returns 0 for landing and ferry ships (call site 0x483E24) | transports with cargo stay loaded. No replacement |
| 37 | 0x48A382 → 0x48CC10 transport manager crossings | resource manager passes | takes a free transport, load, unload point | FILTERED | hook_unload_ctor returns NULL for landing transports (landing_keep_transports); hook_unload_retry_give | game citizen/soldier crossings stop. landing.c only its own. The economy agent covers the rest of 0x48A382 |
| 38 | Auto-target search 0x62E99D candidate test 0x639993 | unit AI | what a unit attacks on its own | FILTERED | game/world.c hook_target_ok with rules: spoils.c sp_target_skip, units of out players take no building; groupmove.c ff_target_skip, a unit of an attack-move formation on its march takes no building that can't hurt it | not a computer-player routine; leave it. Without the hook, units of out players hit buildings again |
| 39 | .tai unit state machines (0x5F0F7E): idle, UnderAttack | each unit tick | a unit's own reactions, not computer-player specific | ALONE | none (hook_goalset_ask is a crash guard). Force members rely on them | not switchable per player without new code |
| 41 | 0x43F91A strategy reset, vf33 0x43163C hit flags | each tick; every hit | +0xA28 back to 1 after 60 s without hits; +0xEF7, +0xEF8 turn on activity 6 | ALONE | none | attention order stays at attack |
| 43 | 0x47B395 EECPExplorationManager update (b98) | 30 s, activity 7, +0xEFD, not explore_all | how many land, sea, air explorers to request, gives them explore goals | ALONE | none | no explorers. armies.c SCOUTING (`scouting`, on since 2026-11-11): a soldier of the force looks at the land near the enemy's buildings when no enemy land army is in memory for 3 min (land only); ar_look under mine_raids (off); fleet FT_SCOUT is the fleet's only |
| 44 | 0x484EB3 native chat say | each call site (5 in spec) | which line; mute times | FILTERED | persona.c hook_native_chat swaps lines the personality has; no line, the game's | switching off the game's would silence lines the personality lacks; persona covers the rest |
| 45 | 0x46D209 fish_type | unit manager calls 0x48F823, 0x48FB16 | fishing boat type to train | REPLACED | navy.c hook_fish_type: game's answer computed then overwritten by the newest boat allowed (fishing_boat default on) | no effect; replacement in place. The boat count stays economy-side |

On ar_on players (land and mixed maps, ~10 s or more in) land soldiers are held within 2 s of being free and their offers refused, so the game's land subgroups normally have none. Paths that still put one in a group, from the code: soldiers already in a group before ar_on turned true; a launch fill or offer inside the 2 s window before the first hold; the outdated sortie (army.c, needs units still free); landing and expand's released units. armies_tick counts them (`kept_group`), which is the "kept out of the force" line of the idle bug; it does not hold or order them, it only skips them.

On Islands the attack commander still runs every land soldier, and landing.c depends on it.

## Routines without a decision of their own

| routine | what it is |
|---|---|
| 0x43DCF4 | next_attention = now + period × factor |
| 0x43DE7C | next_expansion by difficulty |
| 0x43DEB4 | next_island_expansion |
| 0x431141, 0x431156 | game mode predicates |
| 0x43D3AB | first update, game_type 0: picks a civilization from a list by epoch |
| 0x43FB96 | rebuilds zones after a load |
| EEAEManager::vf1 at the b94 call | empty `ret 4` (0x6048AB); +0xB94 is EECPDiplomacyManager, an 8-byte object |
| 0x46FCF9 → 0x4511CE | when the player is out: frees groups |
| 0x4720D8 | combat update: calls rows 25, 29, 35, 3, 9 |

## Decisions the game's AI doesn't have (the mod's only)

- Diplomacy: the game's AI has none (0x6048AB). diplo.c: answer_war, peace, alliances, blocks, capitulation. Stance changes through 0x52D5D7.
- Resign: no EECP* caller of 0x55BCEA found (callers 0x4B9AD1, 0x4BB970, 0x531A79, 0x531CB1, 0x531CEE, 0x545D8B, 0x5AE3F7). diplo.c surrender; spoils.c after a resign.
- Tribute: no computer player code found (only EEMPayTribute and scenario). diplo.c hook_tribute and its capitulation pay.

## What a replacement keeps using

Economy:

- `0x49014F` train (5 call sites, one is 0x46CCE6 in the garrison round), `0x48FB70` unit request, `0x46802D` / `0x468189` build request, `0x46580A` place (hook_place), `0x62EF8A` foundation, `0x48C81C` assign to site, `0x485F57` research schedule, `0x4865D3` a tech to a building (asks for the building if missing), `0x5E8908` production queue, `0x497C3F` build wall, `0x46CA7E` the garrison order, `0x48F43F` / `0x48F463` nearest citizen, `0x48D050` / `0x48B9E9` demand.
- `0x46E2C7` itself and `0x48D263` are dispatchers: if a routine is switched off, the dispatcher stays and `hook_rm_update` has to go on wrapping 0x48D263.

War:

- Give a goal: `unit_goal` (attack.c), subgroup vf57 0x45CBEA, air 0x442AD8 (hook_asg_give_goal, hook_asg_air_give_goal veto or rewrite there; the mod's own armies go through unit_goal).
- Make a group: new_group 0x45106C, attack_plan_ok 0x47067A, ag_launch (attack.c).
- Hold or free a unit: player_hold_unit 0x4301CD, register_unit 0x471F29, unregister_unit 0x471F8E, unit_free 0x4707D8.
- Load and unload: EEUGLoadTransport 0x61487F, EEUGUnloadTransport 0x615A1F (landing.c uses them).
- Call-off: 0x43033E → 0x46FD01 → 0x4510F2, 0x454B90 (diplo.c, at the safe point).
- Task and location: EECPAGTask init/set_target, EECPILocation set.

## Not verified

Economy:

- What fills the plan list cm+8, and with what on each map type. engine-notes: only houses on random maps; docs/navy.md and the code's own branches imply docks, navy yards and military buildings too.
- Tech id 14020 at setup: its list (id / 1000 - 1 = 13 by the arithmetic in 0x48FB70 / 0x468189) would make the guards true for the whole game; the tech's content was not read.
- 0x4882EC's constant `_DAT_008254dc` and the meaning of the ratio in 0x46D06B.
- 0x43D3AB: what 0x668465 does with the picked name. 0x43DEB4's use of +0xEF0.
- The intervals at +0xE1C and +0xE90 (garrison.c's comment: 5 and 60 minutes); +0xC5C's value for the attention period.
- 0x465A8E: vf22 (spec [guess]) as "foundation"; the second search 0x4692EB (a citizen building it) not read. Its comments in docs/engine-notes.md and econ.c ("re-queues missing buildings") do not match the decompilation, which queues nothing.
- Whether any mod-queued entry ends up in a list above the current epoch (and so feeds the guards).
- 0x43FB96 (after a load): only the first part read; not classified.
- Art of Conquest's versions of these routines were not compared.

War:

- The conditions for subgroup retreat (event codes 0xBC1.. in vf75 0x44C6DB) are not decoded; row 27 says when it runs, not on what.
- "Contact" candidate in 0x46F4FF (0x473774, 0x469440): criteria not decoded. Which candidate wins under the shipped weights is read from the decompilation only; not observed in a log.
- attack_on_contact, attack_for_resources, attack_revenge are read in 0x46F4FF only as weights of the target pick (0xCD8, 0xCDC); 0xCE0 has no reader besides init 0x431697 and persist 0x43DED9. The settings' text ("chance of an extra, immediate attack") does not match the code. By grep of the decompilation, not by xrefs of the disassembly.
- 0x918E96, the byte that lets a Wonder reach vf53 0x472BC1: which option it is, and that vf26 means the Wonder is finished rather than begun.
- Submarine, helicopter and air-transport vtables not being patched is from the code; whether fleet ships really sit in such subgroups in play was not observed.
- Landing on mixed maps: ld_phase_plan needs land subgroups with members, which the hold removes on ar_on. Played 2026-11-10: on land maps (Mediterranean, 4 AIs) every landing pass says "no attack on", so the game's groups are empty there as read; no mixed map came up (Large Islands with 4 AIs: each AI on an island of its own, islands; Mediterranean: land; none of the 1500 logs before), so a mixed map's landings are still untested - a custom map would be needed.
- Whether outdated_attack (needs combat_mgr_unit_free, i.e. not held) still finds 8 units on ar_on players: not measured.
- Whether a defence group with no land soldiers in the pool still forms from what is left (0x4753A9 → new_group): not traced to its end.
- 0x470E16 exact conditions; EECPAttackFormation's decisions (row 28: unknown).
- Whether land explorers (0x47AC74) can be caught by the armies_tick hold; whether vf50 0x43F7CD's `this[0xb].selected` clear is ai_held.
- Cause of the idle soldiers in the memory note (the group path above is what the code offers; which one it was is unknown).
- AoC addresses not checked for this list.

## Measured

Attention (0x42F912), 2026-11-10: `attention_activities` (default 0, the game's own 5), Continental huge and Small Islands, 90 min,
10 games a cell against the non-cheating game AI. The pick isn't random: the activities in a fixed order by strategy, those that
pass their stock checks, up to the count. 5 / 9 / 9 with the stock checks removed (`min_stock` zeroed, not kept), land: soldiers at
the end 132 / 147 / 131, losses 69 / 60 / 68, razed 31 / 32 / 36, the AI won 7 / 8 / 5 of 10, workers at minute 40 98 / 94 / 96;
islands: soldiers 126 / 127 / 130, losses 55 / 37 / 40, razed 13.5 / 17 / 11, won 6 / 7 / 5, workers at minute 40 88 / 80 / 77.
The building plan's flag stood at 2% at 5 and at 9 and 99% only without the stock checks, which played no better. Off.

Last stand (0x475120), 2026-11-10: `tests/scenarios/last_stand.eeai` (Continental huge, 2 AIs, P2 cut to 5 buildings and no towers at
minute 45, 30 minutes more), 10 games each, the game's level 9 / `last_stand_buildings=0`: P2's citizens 6 minutes later 127 / 143, 10
minutes later 82 / 144, 15 later 67 / 120; its buildings 15 minutes later 34 / 60; P2 out of the game before the end in 5 of 10 / 0 of
10. Soldiers about the same at every reading (15 minutes later 43 / 41). On.

The commander on island maps (`mod_armies_sea`, armies.c OVER THE SEA, landing.c THE FORCE'S LANDINGS), 2026-11-10: Small Islands
large from epoch 5, 90 min, 10 games each against the non-cheating game AI, the commander / the force with landings asked only at
the attack times / asked all along (mod - game AI per game, standard error): landings 1.7 / 0.5 / 1.1, kills +4 (28) / +5 (35) /
+33 (35), losses +23 (47) / -13 (54) / -23 (50), the mod's buildings lost 10.2 / 16.8 / 8.2, razed -3.1 / -6.3 / -3.1, soldiers
+12 (23) / +26 (30) / +29 (20), workers +4 (12) / +6 (22) / +15 (13), ships lost 61 / 32 / 44. Asked all along: level or a little
better everywhere, nothing beyond the noise. On since 2026-11-11, the player's call ("one of the last big map specific cases"); mixed maps still unplayed.

Town guards and aid to allies (rows 29-31), 2026-11-11. Town guards: in the 10 land games of the attention runs (Continental huge
1v1, 90 min) the mod's towns away from home were never lost - 22 founded, 0 lost - so nothing to replace. Aid (`ally_aid` (gone 2026-11-29: dead with the game's computer player off), the
force's raid answer also for an ally's buildings within that many tiles of home), Continental large, 4 AIs in pairs, 90 min, 10
games a cell against the non-cheating game AI, off / 100 / 200: the mod's pair against the game AI's - the mod's team won 10 / 9 / 8,
the ally never in need (buildings lost 0.7 a player in every cell), 3-10 raids on the ally answered a game; the mod and a game-AI
ally against two game AIs - the ally's buildings lost 2.0 / 2.6 / 4.0, its units lost 98 / 87 / 93, the team won 6 / 8 / 5 and
never lost, 0-24 raids on the ally answered a game. Nothing beyond the noise: the game AI never presses the ally hard enough to
show it. Off; a switch for games with an ally under real pressure (a human's).

Who decides in play (econ.c WHO DECIDES, the log's `# who decides:` lines in tests), 2026-11-13: 4 mod AIs, 60 min, 3 games
each on Continental from the start, Continental from epoch 9 and Small Islands; a mod AI's counts at minute 55 (the game's /
the mod's). Citizens trained: 143 / 0 on land, 148 / 0 from epoch 9, 165 / 1 on islands - the game's request (row 25) orders
every one. Soldiers: 29 / 54, 32 / 103, 18 / 37 - a third still from the game's request lists (row 26, sites 0x490E12 and
0x490F1F nearly all), the types the game's groups ask for (Sampsons, Spearmen, Incan Warriors; Machine Guns, German
Infantry, Gotha Bombers from epoch 9). Ships on islands 4 / 20. Buildings placed from the build lists: 19 / 9, 20 / 13,
19 / 21 - Houses most, then Barracks, Temples, Docks, Primitive Towers, Copper Walls; from epoch 9 Naval Yards and Tank
Factories (2 a game each, on Continental). Orders the game's subgroups gave: on land 160 a game (0 - 725), from epoch 9
the same, on islands 51; to Sampsons, Howitzers, Trench Mortars, Incan Warriors, Macemen, Spearmen and German Infantry,
and to the Frigates and Battleships of Continental's seas (the fleet leads only where `strength > 0`). The land soldiers
most likely come from its own requests (a unit trained for a group's request joining that group: not traced), and armies_tick never takes
a member of a game subgroup (`kept_group`) - the force's hold covers only free soldiers.

The warships since (own_ships, fleet.c EVERY WARSHIP THE MOD'S, 2026-11-13; 18 games as above with 6 seeds a cell, before /
after): orders of the game's subgroups to Frigates and Battleships a player 47 / 4.3 on Small Islands, 6.5 / 0 on Continental
from epoch 9, Copper Age ships 7 / 0 from the start; warships trained at the game's requests 8.5 / 0, 5 / 0, 3.7 / 0 - the
fleet's own orders 44 / 51.5 on the islands, none on Continental while no enemy warship shows in its sea. Still the game's at
sea: transports (2.4 a player trained at its requests on the islands, 2.3 orders), fishing boats (its citizen request: 26 a
player), carriers. The 4 orders left: most likely to ships a landing has just let go, before the fleet's next scan (not traced).

The fishing boats since (own_citizens, fleet.c THE FISHING BOATS THE MOD'S, 2026-11-13): the game's order (0x48FB05 from the
citizen assignment, every 30 s while food gatherers are under their target and fewer than 8 boats idle) no longer comes - the
resource manager's timer for it is held - and the mod orders one by its own rule. Small Islands from epoch 9, a player in 60
minutes: 43 boats trained at the game's standing request (tried every tick, paid only when the stock topped every wood
saving: the first at minute 28.7 in a 40-minute game) against 4 by the mod's orders (the first at minute 5.5), 4.6 against
1.9 of them sunk.

The transports (2026-11-13, for tests: `v_own_transports=1`, econ.c THE TRANSPORTS THE MOD'S - not on): what the game's
transports do is its island expansion, the transport manager's citizen crossings. Without them (the game trains none,
orders none, no crossings; landings go on) a standard Small Islands game from epoch 9 goes better - losses -16, kills +7,
razed +2, twice - and a large one with free islands worse: soldiers -20 (the game's 25 gatherers on 1.7 other islands).
The mod's outposts in its place (`expand_islands=57`): level on the large map, a loss on the standard one (soldiers -15).
Without `early` and with a transport they can pay and an outpost that stays when a rival settles beside it: level on the
standard map (soldiers +2, -11, +7 in three runs), behind on the large one (-10, -3, -17) - the game's ferrying keeps 20-23
gatherers on other islands there, the outposts 7-9; an outpost that stands is worth 10-25 soldiers, one lost costs as
much, and half are lost. The transports stay the game's.

Outposts that hold (2026-11-13, `expand_islands` now outposts, extra_citizens, more_islands, fort): what kills an outpost
is enemy land soldiers, 5-11 near each citizen killed against its own 1-3. With the game's ferrying kept and the
fortified outpost on top (its transport paid as the economy's) soldiers +9 to +19 from epoch 9 on both island maps, two
seed sets, and 44 of 61 outposts stood at minute 55. Citizens still die there in numbers (57-347 a 12 games).

Air transport (`air_transport`, landing.c AIR TRANSPORT, 2026-11-13, on): a landing and an outpost use transport
helicopters before ships where an Airport stands, and want one otherwise. A landing by helicopter is ashore in seconds
and flies a wave every 1.5 minutes. Against ships only, from the Atomic Age - Modern: level on Small Islands, soldiers
+18 on a large one.

## The mod's own picture of the map

Territories (game/territory.c, 2026-11-13, read only so far - the player: "its hard to make the ai decide based on the
whole map ... what about spliting the map into teretories?"): land and water split at their narrow places (passes, fords,
gaps between cliffs or woods, straits), what is still larger than 40 x 40 tiles halved at the shortest cut near its
middle; a mine and the ground 5 steps round it stay in one territory (the player: "mines end up on borders sometimes" -
5-21 of some 50 a map lay within 3 steps of a border, none after); each territory knows its tiles, neighbours, the length of every border, its coast, its resource sites and who
has built there. Nothing of the AI asks it yet: `overlay territory_borders,territory_fill,territory_labels` draws it, the pipe's `territories` lists and
resizes it (docs/testing.md). Meant to replace the separate map scans of expand.c (islands), fronts.c (cells) and the
garrisons, one user at a time.

The first user (ai/territories.c, `territory_shelter`, 2026-11-14, off): each AI rates its territories from what it
sees - enemy land soldiers in or within 8 tiles of one against its own soldiers and defences there - and where the
guard loses, the citizens there go into a Fortress on that land or to a drop site in a safe territory, and no site
there is given out. Measured over 192 games on island maps: citizens killed -19% (at the outposts up to -46%), the
army at 60 minutes no larger (a few soldiers fewer, within the noise). A Fortress at the outposts (the test level 2)
costs workers and comes too late: most outpost citizens die within minutes of the landing, before anything stands.

The landing as the player does it (`expand_islands` beachhead, expand.c THE LANDING AS THE PLAYER DOES IT, 2026-11-14,
in the default since then by the player's call): citizens and guard land together, a tower by the landing first with every citizen on it, the
guard on to the mines, then the site's tower and the Settlement; the transport waits by the shore and takes them off
again when enemies there win before a tower stands. 24 games on island maps: level with the landing without it
(soldiers +5 and 0), 2 of 22 outposts lost against 5 of 23, 8 of 22 landings taken off again; as many islands held
at minute 55. Expansion is judged by what is held and worked at the end first, the army at minute 60 last.

The same on land (`towns` party, towns.c THE PARTY, 2026-11-14, on by the player's call): a town's citizens walk with an escort of 3; a
tower first where they cross into the site's territory, the escort on to the site, then the site's tower and the drop
site; home again when enemies by them win before a tower stands. 24 games on Continental maps: as many towns standing
(15 against 17 on a huge map), 3 lost against 2, the drop site 1.5 minutes later - AI towns are hardly ever lost while
founded, so there was nothing for it to save.

The territory system (2026-11-14, all on by the player's call): `territory_shelter` (citizens leave a territory whose
guard loses), `raid_held_ground` (the force answers a raid in any territory it holds on its land), `force_at_front` (its
station is the land front with the heaviest open border), `front_guards` (a held island that is a front gets soldiers
by boat), `fleet_station` (the fleet stands in the sea with the longest shore along held land), `harbours` (a dock and
towers on every sea territory by held land) and `border_towers` (towers along the outside borders from idle stone and
wood). A territory is a front when it borders ground or water nobody of its side holds, backland otherwise; a sea is
held with 2 warships there and more than twice the enemy's seen. Built whole before it was measured, then all on
against all off over 90 minutes: more ground held on islands and a fifth to a half fewer citizens killed without the
harbours, the army level; harbours and border towers are on for what the AI against AI games cannot show (a landing
from behind). ai/territories.c THE SYSTEM has the numbers. Also: `idle_transports` (no game order for a transport
while 2 stand idle - an AI had 40).

Border walls (2026-11-14, on by the player's call the same day; with `base_ring` since 2026-11-27, their own key `border_walls` gone): every walled border has an opening - its gate, or where none can be a gap of one tile with two towers beside it (THE GAP); with 1500 stone in the bank the AI walls the
border between a territory it holds and land nobody of its side holds, the shortest border first - the territories
meet at the land's necks, so that is the shortest wall that closes a side -, a gate in the middle (two on a long one),
from the stone above 1000. The laying is the town ring's (ai/defence.c encl_lay, with its guard against shutting
anything in); ai/territories.c BORDER WALLS. Seen in test games with stone given: 5 to 22 borders walled in an hour,
gates in them. With it: a wall's pieces no longer count as a territory's buildings (three of a front wall across a
border had made the land behind held), and a border tower is not queued for the same place again before it stands.

The territory system one part out at a time (2026-11-14, 168 games; ai/territories.c ONE PART OUT has the numbers):
`territory_shelter` earns its place (citizens killed on Continental more than halved), `harbours` cost on both maps
(fewer territories held, the sea war lost on islands, docks without ships or fishing boats on Continental - on by the
player's call), `front_guards` lean against it on islands, the other four are not told from noise at 12 games a map.

The seas by territory (2026-11-14, ai/territories.c THE SEAS): each AI's waters are the sea territories along land it
holds. `sea_fishing` (on): a fishing boat while its food workers are short and it knows fish in its waters, trained at
a dock on the sea with the most - on any map, not only where the game calls it a water map. `sea_fleet` (300, on by the player's call; a
warship per that many tiles of its waters that lead somewhere, all of the navy's share while its land has no border
with land of others): the fleet's size and the navy's share of the income by its waters instead of by navy_detect's
map kind; measured at 300 - level on islands, 10 warships a player on Continental for 40 more units lost. The game's
training hands an order to the docks of one region only (the one with the most docks): both rules name the region
(the request's fourth value; spec ee_region.number).

## The game's computer player off (2026-11-14, `[ai_base] aoai_enabled = 1`, the default)

The player, 2026-11-14: "can we disabel the ingame ai flat now? even if many thing wont work directly, i wnat a clean slate, we
have neough systems in place to rebuild now". With `aoai_enabled = 1` EEComputerPlayer::update runs once for a mod player (the first
update's setups: resource zones, the managers' own) and never again; the mod's ticks run from its place (eeaimod.c
cp_update_own). `aoai_enabled = 0` is everything above as it was; `[autotest] v_game_ai` sets it for the variant players.

What that leaves, measured (2 games, 45 min, Continental from epoch 5, two of four AIs without it): citizens idle (2.8 working
against 152), the stock as at the start, 3 soldiers, no building, half of them dead by minute 45. In the tables' terms:

- **Gone with it** - every ALONE row, and every FILTERED row's decision with the mod's part of it (the mod's code sits in hooks
  inside the game's routines): the gatherers' targets and who works where (compute_targets, assign_citizens, the site searches,
  fields, safety, mine_crowds), the build manager (placing what is queued - the mod's own queue entries too: towers, docks,
  outposts' buildings -, the building plan, repairs, blocked foundations), research and the epochs, the request walk, the
  attack commander and its groups (landings and island crossings ride on them), the defence commander, explorers, garrison rounds.
- **Still the mod's own** (needs no game routine to decide, only its functions as services): the orders for citizens, fishing
  boats, soldiers and warships (hook_train_units called by the mod), the force and its marches (armies.c), the fleet (fleet.c),
  air strikes, the territory view, intel, diplomacy and talk, walls laid through the wall manager's function, the budget
  and the priority list. All of it waits on an economy that does not run.
- **Written so far**: the citizens' work by territory (ai/work.c, 2026-11-14) - who works what, at which site, by the territory
  view: worked where the AI has a building and is not being lost, backland first for wood and food, 6 a mine. With it an AI
  without the game's stands at a population of about 100 with 35-48 soldiers at minute 40; food is its limit (no fields yet).
  Building by territory (ai/build.c, the same day): builders for its foundations, a granary and its fields in backland first, a
  Settlement and a tower by every mine of a worked territory or a neighbour; and the shares by what it needs (work.c WHAT IT
  NEEDS: the last 10 minutes' income, spending and a citizen's yield). 16-22 Settlements and 14-21 towers an AI in 45 minutes,
  populations 70-116; nothing spends the bank yet (no production building, no research).
  Research by rank (ai/research.c, the same day, the player's ranks): 1 what a Town Center, Capitol, University, Hospital or
  granary researches that is no unit's upgrade (the walls' and towers' line upgrades among it), 2 the line upgrades of
  the lines it fields (5 units or more), 3 the next epoch when its time has come (the civilization manager's time,
  drawn anew by the mod at each epoch; epoch_pacing as before) and its 2 requirements are there, 4 every other line
  upgrade and the temple's other techs; the temple's range techs are of rank 1 (they keep prophets' disasters off); no hero's upgrade. A rank buys with what the ranks above it don't wait for; the row
  "research" of the priority list holds that from everybody else. Handed to a building's own queue (0x5E8908), paid as
  a player's. build.c lays one University, one Hospital and one Temple for it. The units' improvements (attack, hit points ... per
  type) are not in the tech tree and not bought yet.
  Production by territory (ai/produce.c, the same day, the player's design): the territories deal in shares of the whole
  force, not in soldiers - an attack first (the enemy soldiers in a territory, converted into the share of the force
  needed against them), the rest divided by weight (a front's guard, a scout, attack beside enemy buildings); a
  neighbour's share beyond its own counts for one that is short; the share still missing, times the way to its nearest
  production beyond the first step, makes a territory build its own (a hub next door is used); its very first
  production building right after the University, a kind it has nowhere and one more of a busy kind in the hub that
  wants the most. 
  The force by territory (ai/stations.c, the same day; armies.c's one force does not run with the game's computer player
  off): every land soldier has a station, a territory; a territory's share of the main force in soldiers (a share worth
  fewer than 3 goes to the neighbour with the largest), siege among the territories planning an attack that have a
  share of the main force; one short of its share is given soldiers of the nearest with more (those under attack
  first); a territory with 6 or more, three quarters of them there, beside enemy buildings pushes on its own when the
  comparison at the nearest building says 1.5 or better and comes back under 0.8 (no attack time); up to 3 of the
  fastest scout the territories it never stood in and are the main force's again after. Open: anti-air, aircraft and
  ships by role, siege on a shoreline.
  What rode on the one force is off with it (2026-11-15, armies.c ar_on): its landings, skirmish.c's parties,
  airstrike.c's bombers; so is the home guard (defence.c: a count of soldiers near the base, which the stations
  emptied - it trained without end). One trainer instead, army.c FILL from the first epoch: the type that adds most
  against the enemy where the territories' force meets it next (armies.c ar_need_pick at stations.c sn_need_at: a
  push's building, the enemy soldiers in a territory of its, the nearest enemy building), among the types an idle
  building of its trains; nothing known there, the strongest such it pays, else the cheapest (refused and saved for).
  One more production building of FILL's kind when that kind is busy (the build manager's queue is not asked: nobody
  works it), and production past the first building once it is fed: 2 granaries, or the food income its citizen
  producers use without a pause. Still running beside the stations: cover.c's falling back, counter-siege, muster
  (a soldier idle 30 s away from its station is sent back), the siege and anti-air trainers.
- **To write, in the order the rest depends on it**: (1) the citizens' work - how many on what, who goes to which site, drop
  sites, fields (done); (2) building - what, where, which citizen builds (done for the food base, the mines and the
  research buildings and the land production; open: houses, docks, repairs); (3) research and the epochs (done but the
  units' improvements); (4) the armies as
  several forces (the player the same day: the force's point gets stuck on itself, "the single main force isnt the way
  anymore"); (5) crossings and landings without the game's groups; (6) scouting, the rest.
