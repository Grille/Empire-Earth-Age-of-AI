// Random-map test starts (autotest ini): turns a -loadgame start into a random-map start by rewriting the
// game setup handed to EEGameState::Start (0x52599B). Layout learned from a real menu start (2026-10-10):
//   16 player slots of 0x38 bytes: +0 type (1 human, 0 computer, 4 closed; 3 = unused in saved games),
//     +4 = 3, +8 UString name, +0x20 slot index, +0x24 colour, +0x28 team (0 = none), +0x2C starting
//     citizens, +0x34 flags (human 0x75010001, computer 0x77010000).
//   +0x3A8 UString map script name ("Continental"), +0x3D8 mode (0 random map), +0x3DC map size (0 Tiny, 1 Small,
//   2 Medium, 3 Large, 4 Huge, 5 Gigantic (6 - 8 the mod's: engine/map_sizes.c) - the setup copy 0x524B.. clamps it below 6, default 1; 0x524E1F turns it into
//   42/58/75/105/160/220 and the map script's IsLargeMap etc. pick "<map> Large.rmv"), +0x3E0 start epoch (14 = random),
//   +0x3E4 end epoch (13 = Nano), +0x3E8 the game mode (the registry's Game Variant, an index into the list at 0x8CF52C,
//   dbgamevariant.dat's records in their order - 0 Scenarios, 1 Tournament, 2 Standard, in both builds; read in a
//   running game 2026-11-30: entry 1 the only one with Tournament's negative factors, entry 2 Standard's), +0x3F0 unit limit, +0x3F4 wonders for victory, +0x3F8
//   difficulty (1 medium), +0x400 option bytes.
//   Map seed: world (0x91977C) +0x54.
// Ini keys: random_map=<script name>, map_scale (tiny|small|medium|large|huge|gigantic|enormous|colossal|titanic or 0..8, default small - the
//   real map size), game_mode (standard|tournament|scenarios|age_of_ai - the mod's, its rules [game_rules]'s keys -, default standard - what a skirmish is played in; the
//   player 2026-11-30, finding the hero tests in Tournament mode: "that you didnt know is a red flag for the test
//   setup". Until then the key map_size wrote the mode, its name a leftover of a misread field: a test without it
//   played Scenarios, map_size=1 Tournament - the test server refuses map_size now), ai_count (1..15), start_epoch, end_epoch (default 13), seed, teams=ffa|pairs,
//   citizens, unit_limit (shared by all players, the idle human too; default pop_per_player (300) x the players - the
//   player 2026-10-27: 200-400 a player is what to expect, some go to 1000, under 100 is rare; until then 500, a cap of
//   105 an AI with 4 of them), reveal_map (0/1, default 1: the setup's reveal map), difficulty (easy|medium|hard or 0..2: the setup's +0x3F8 and 0x918C14, every AI's +0xBA4 - the
//   menu's AI difficulty; default medium). AI toggles at their first update: ai_cheat (0/1), ai_ignore (Ignorieren 0/1).
// VANILLA PLAYERS (game/players.c is_vanilla): vanilla_players=<numbers apart by +>, and for them only vanilla_difficulty (as difficulty)
//   and vanilla_cheat (0/1, on top of ai_cheat). The game's cheat (EEComputerPlayer vf27 0x430FBD, AdjustCost): with
//   Cheat (+0xEFB) on, every price x pct / 100 - pct by difficulty, dbcpbehavior record 96 (easy +0xD48, hard +0xD4C) and
//   record 67 (medium +0xBB4). The difficulty itself scales the epoch timer (+0xD60/+0xD64), the attack times
//   (+0xD08/+0xD0C, +0xCEC/+0xCF0), the attack group size (+0xD30..) and the population cap (+0xDF0..), all read when
//   used - a player's +0xBA4 set at its first update counts from then on; its first epoch attempt and first attack,
//   drawn before with the setup's difficulty, are drawn again by the game's own code (0x46DE8C, 0x43DD2F). Logged per
//   AI at its first update: "# cheat: P3 (vanilla) difficulty 2, cheat 1: a price of 1000 costs 10".
// Included by eeaimod.c.

internal struct {
    char map[64];
    int mode, scale, ais, start_epoch, end_epoch, seed, pairs, citizens, unit_limit;
    int ai_cheat, ai_ignore;   // -1 = leave as the game sets them
    int epoch_min, epoch_max;  // test-only epoch timer in minutes (0 = game setting)
    int difficulty;            // the setup's (every AI), 0..2
    int v_difficulty, v_cheat; // the vanilla players' own (-1: as the others)
    int reveal;                // the setup's reveal map (+0x403: every player starts with the map explored; fog stays)
    int humans;                // the idle humans, players 1 .. humans (a multiplayer test's every PC's, alike on each)
} g_rm = { "", 2, 1, 3, 0, 13, 0, 0, 5, 500, -1, -1, 0, 0, 1, -1, -1, 1, 1 };
internal const char *const k_rm_mode[4] = { "scenarios", "tournament", "standard", "age_of_ai" };   // the game mode's index (+0x3E8)
internal const char *const k_rm_scale[9] = { "tiny", "small", "medium", "large", "huge", "gigantic", "enormous", "colossal", "titanic" };

internal unsigned sr_slots(void);   // engine/setup_rows.c: the players a skirmish can have

internal int difficulty_key(const char *ini, const char *key, int def) {   // easy|medium|hard or 0..2
    char v[16];
    os_ini_get("autotest", key, "", v, sizeof v, ini);
    if (!v[0]) return def;
    if (!os_strcmpi(v, "easy")) return 0;
    if (!os_strcmpi(v, "medium") || !os_strcmpi(v, "moderate")) return 1;
    if (!os_strcmpi(v, "hard")) return 2;
    int d = atoi(v);
    return d < 0 ? 0 : d > 2 ? 2 : d;
}


internal void randmap_load(const char *ini) {
    os_ini_get("autotest", "random_map", "", g_rm.map, sizeof g_rm.map, ini);
    char gm[16];
    os_ini_get("autotest", "game_mode", "standard", gm, sizeof gm, ini);
    g_rm.mode = -1;
    for (int k = 0; k < 4; k++) if (!os_strcmpi(gm, k_rm_mode[k])) g_rm.mode = k;
    if (g_rm.mode < 0) {   // the test server refuses it first (testd.py); a hand-written ini: told, and Standard
        if (g_log) log_locked("# random map: game_mode '%s' is none of standard, tournament, scenarios, age_of_ai - Standard played\n", gm);
        g_rm.mode = 2;
    }
    char sc[16];
    os_ini_get("autotest", "map_scale", "", sc, sizeof sc, ini);
    g_rm.scale = 1;
    for (int k = 0; k < 9; k++) if (!os_strcmpi(sc, k_rm_scale[k])) g_rm.scale = k;
    if (sc[0] >= '0' && sc[0] <= '8' && !sc[1]) g_rm.scale = sc[0] - '0';
    g_rm.reveal = ini_int("autotest", "reveal_map", 1, ini) != 0;
    g_rm.ais = ini_int("autotest", "ai_count", 3, ini);
    if (g_rm.ais < 1) g_rm.ais = 1;
    if (g_rm.ais > (int)sr_slots() - 1) g_rm.ais = (int)sr_slots() - 1;   // (one slot the human's: setup_rows.c)
    g_rm.start_epoch = ini_int("autotest", "start_epoch", 0, ini);
    g_rm.end_epoch = ini_int("autotest", "end_epoch", 13, ini);   // the last epoch (0 Prehistoric .. 13 Nano): a game held in an age
    g_rm.seed = ini_int("autotest", "seed", 0, ini);
    char t[16];
    os_ini_get("autotest", "teams", "ffa", t, sizeof t, ini);
    g_rm.pairs = !os_strcmpi(t, "pairs");
    g_rm.citizens = ini_int("autotest", "citizens", 5, ini);
    int humans = g_rm.humans = g_net.mode ? g_net.humans : 1;
    g_rm.unit_limit = ini_int("autotest", "unit_limit", ini_int("autotest", "pop_per_player", 300, ini) * (g_rm.ais + humans), ini);   // shared by all
    g_rm.ai_cheat = ini_int("autotest", "ai_cheat", -1, ini);
    g_rm.ai_ignore = ini_int("autotest", "ai_ignore", -1, ini);
    g_rm.epoch_min = ini_int("autotest", "epoch_min", 0, ini);
    g_rm.epoch_max = ini_int("autotest", "epoch_max", g_rm.epoch_min, ini);
    g_rm.difficulty = difficulty_key(ini, "difficulty", 1);
    char vp[32];
    os_ini_get("autotest", "vanilla_players", "", vp, sizeof vp, ini);
    const char *bad;
    g_vanilla_mask |= player_list(vp, &bad) & ~(player_set)1;   // (not nature)
    if (bad && g_log) fprintf(g_log, "# vanilla: vanilla_players=%s - \"%s\" is no player number (players apart by +: 2+3)\n", vp, bad);
    g_rm.v_difficulty = difficulty_key(ini, "vanilla_difficulty", -1);
    g_rm.v_cheat = ini_int("autotest", "vanilla_cheat", -1, ini);
}

// A multiplayer test's host before its Start (netgame.c mp_lobby): the test's map type (and the mod's game variant: its
// rules go with the Start - game_rules.c) in the lobby's setup, as the
// player's choice in the list puts it there - what the Start sees (the Age of AI options go with it: mapgen.c)
internal void randmap_lobby_map(ee_setup *lobby) {
    if (g_rm.map[0]) ustring_set(setup_map_name_at(lobby), g_rm.map);
    if (g_rm.mode == 3) setup_set_variant(lobby, g_rm.mode);
}

// Called from hook_game_start before the original runs. A multiplayer test (netgame.c): on every PC alike, whatever
// its copy of the lobby's setup holds - the humans in the first mp_humans slots, the AIs after them - but for which
// one is this PC's (its seat: the host 0, a joiner mp_seat).
internal void randmap_rewrite(ee_setup *setup) {
    ustring_set(setup_map_name_at(setup), g_rm.map);
    setup_set_mode(setup, 0);
    int ais = 0;
    for (int i = 0; i < (int)setup_slots(); i++) {
        ee_setup_slot *slot = setup_slot_at(setup, i);
        int human = i < (g_net.mode ? g_net.humans : 1);
        int ai = human ? -1 : ais < g_rm.ais ? ais++ : -1;   // the AI's number, from 0
        int type = human ? 1 : ai >= 0 ? 0 : 4;
        setup_slot_set_type(slot, type);
        setup_slot_set_unknown_4(slot, 3);
        setup_slot_set_unknown_1c(slot, 0);
        // +0x34 (the flags' low byte): this PC's player - the game start keeps it (+0x4E0) and the PC tells the server
        // in its start-loading answer, which binds every player to its PC; in a multiplayer test this PC's seat's only
        int local = human && i == (g_net.mode ? g_net.seat : 0);
        setup_slot_set_flags(slot, human ? 0x75010000u | (unsigned)local : 0x77010000u);
        setup_slot_set_index(slot, i);
        setup_slot_set_color(slot, i);
        // the humans on team 1; AIs free-for-all (team 0) or in pairs (2,2,3,3,...)
        setup_slot_set_team(slot, type == 4 ? 0 : human ? 1 : g_rm.pairs ? 2 + ai / 2 : 0);
        setup_slot_set_citizens(slot, g_rm.citizens);
        setup_slot_set_unknown_30(slot, 0);
    }
    setup_set_speed(setup, 1);
    setup_set_map_scale(setup, g_rm.scale);   // the map size (1 Small: what every test map was before map_scale)
    setup_set_start_epoch(setup, g_rm.start_epoch);
    setup_set_end_epoch(setup, g_rm.end_epoch);
    setup_set_variant(setup, g_rm.mode);
    setup_set_resources(setup, 3);
    // the game's most (the world table's: 1200 in both builds' archives) raised to the limit asked for - above it the
    // game took its default, 50: AoC's tests had run on the player's loose 2017 update dbworld.dat (13208) until
    // aoc_data_order gave AoC its own table, then had 10 a player
    ee_game_data *gd = game_data();
    if (gd && game_data_get_unit_limit_max(gd) < g_rm.unit_limit) game_data_set_unit_limit_max(gd, g_rm.unit_limit);
    setup_set_unit_limit(setup, g_rm.unit_limit);
    setup_set_wonders(setup, 3);
    setup_set_difficulty(setup, g_rm.difficulty);
    // the AIs' difficulty: their set-up (0x431697) copies the global 0x918C14 (set by the game options messages,
    // EEMFullGameOptions 0x4B642F, which a load-game start never sends - the setup's +0x3F8 alone left medium)
    *difficulty_var() = g_rm.difficulty;
    setup_set_unknown_3fc(setup, 0);
    setup_set_flag(setup, 0, 1); setup_set_flag(setup, 1, 0); setup_set_flag(setup, 2, 0); setup_set_flag(setup, 3, (uint8_t)g_rm.reveal);
    *game_type_var() = 0;   // game type: random map
    ee_ui *world = game_get_ui();
    if (world && g_rm.seed) ui_set_seed(world, (unsigned)g_rm.seed);
    if (g_log) {
        ee_game_data *lim = game_data();   // the game's unit limits: default +0x2E8, the most +0x2EC (more: the default)
        fprintf(g_log, "# random map: \"%s\" %s mode, map scale %s, %d AIs (%s), start epoch %d, end epoch %d, seed %d, difficulty %d, unit limit %d (game default %d, max %d)\n",
                g_rm.map, k_rm_mode[g_rm.mode], k_rm_scale[g_rm.scale], g_rm.ais, g_rm.pairs ? "pairs" : "ffa", g_rm.start_epoch, g_rm.end_epoch, world ? (int)ui_get_seed(world) : -1, g_rm.difficulty, g_rm.unit_limit,
                lim ? game_data_get_unit_limit(lim) : -1, lim ? game_data_get_unit_limit_max(lim) : -1);
        fflush(g_log);
    }
}

// EEPlayer::SetDiplomacy(other, stance, ?) 0x55B8E1, thiscall, ret 0xC;
// stance values: 0 = allied, 1 = enemy (verified: team mates have 0 toward each other, everyone else 1).
// Diplomacy array: player+0x9E4[index].

// Called once per AI player at its first update of a game.
internal void randmap_ai_toggles(ee_player *pl) {
    if (g_rm.ai_cheat >= 0) player_set_cheat(pl, (uint8_t)g_rm.ai_cheat);
    if (g_rm.ai_ignore >= 0) player_set_ignore(pl, (uint8_t)g_rm.ai_ignore);
    int vanilla = is_vanilla(pl), idx = player_get_index(pl);
    if (vanilla && g_rm.v_cheat >= 0) player_set_cheat(pl, (uint8_t)g_rm.v_cheat);
    if (vanilla && g_rm.v_difficulty >= 0 && g_rm.v_difficulty != player_get_difficulty(pl)) {
        player_set_difficulty(pl, g_rm.v_difficulty);
        ee_civ_mgr *cm = player_get_civ_mgr(pl);
        uint32_t now = game_time();
        if (cm) civ_mgr_set_epoch_time(cm, now, 0);   // the epoch attempt, drawn anew
        if (!player_get_first_attack_done(pl)) player_schedule_attack(pl, now);   // the first attack
        if (g_log) fprintf(g_log, "# vanilla: P%d difficulty %d - first epoch attempt at %.1f min, first attack at %.1f min\n", idx,
                           g_rm.v_difficulty, cm ? civ_mgr_get_timer(cm, 0) / 60000.0 : -1.0, player_get_next_attack(pl) / 60000.0);
    }
    if (g_log) {   // the cheat as the game will apply it: AdjustCost (vf27) on a price of 1000
        int cost = player_adjust_cost(pl, 1000);
        fprintf(g_log, "# cheat: P%d (%s) difficulty %d, cheat %d: a price of 1000 costs %d (pct easy %d, medium %.1f, hard %d)\n", idx,
                vanilla ? "vanilla" : "mod", player_get_difficulty(pl), player_get_cheat(pl), cost, player_get_cost_easy(pl),
                player_get_cost_medium(pl), player_get_cost_hard(pl));
    }
    if (g_rm.epoch_min > 0 && !vanilla) {   // the vanilla players keep the game's timer
        // Test-only: shorter epoch timer. SetNextEpochAdvanceTime (0x46DE8C) draws the delay between
        // player+0xD58 and +0xD5C minutes (x difficulty factor) into civ manager +0x58; the first one is
        // drawn before this hook runs, so reschedule it here (deterministic per player index).
        player_set_epoch_min(pl, g_rm.epoch_min);
        player_set_epoch_max(pl, g_rm.epoch_max);
        int span = g_rm.epoch_max - g_rm.epoch_min + 1;
        uint32_t delay = (uint32_t)(g_rm.epoch_min + (idx * 7) % (span > 0 ? span : 1)) * 60000u;
        ee_civ_mgr *cm = player_get_civ_mgr(pl);
        if (cm) civ_mgr_set_timer(cm, 0, game_time() + delay);
        if (g_log) fprintf(g_log, "# test epoch timer: P%d %d-%d min, first attempt at %.1f min\n", idx,
                           g_rm.epoch_min, g_rm.epoch_max, (game_time() + delay) / 60000.0);
    }
    if (!g_rm.map[0]) {
        // a save or a scenario: its idle human's civilization chosen too - else the civ-selection timer's dialog at
        // about 5 minutes stops the game time until the run's timeout: every test on the default aitest.ees did
        // (2026-11-18: at 6.1 min after 11 s, then 8 minutes still - the random maps mark it below)
        ee_player *me = local_player();
        if (me && me != pl && !player_get_civ_chosen(me)) {
            player_set_civ_chosen(me, 1);
            if (g_log) fprintf(g_log, "# test: human P%u's civilization counts as chosen (no civ dialog)\n", local_player_index());
        }
        return;
    }
    // The idle human slots, players 1 .. g_rm.humans (a multiplayer test's every PC's - never "the local player": it
    // differs per PC, and AIs allied with another human on each PC parted the game once they defeated the other):
    // civilization counts as chosen (else the civ-selection timer opens a dialog that freezes the game), and allied
    // with every AI so the AIs fight each other and the game can't end in a human's defeat.
    for (int h = 1; h <= g_rm.humans && h < (int)game_player_count(); h++) {
        ee_player *human = game_players()[h];
        if (!human || human == pl) continue;
        player_set_civ_chosen(human, 1);
        player_set_explore_all(human, 1);   // the watching human sees the whole map (the AIs know every map object anyway)
        set_diplomacy(human, pl, 0, 0);
        set_diplomacy(pl, human, 0, 0);
        if (g_log) fprintf(g_log, "# random map: P%d allied with human P%d\n", player_get_index(pl), player_get_index(human));
    }
}
