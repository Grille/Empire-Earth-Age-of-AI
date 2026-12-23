// THE PLAYERS: the computer players the mod drives (g_players, as their updates come by), the ones it leaves to the
// game (vanilla, tests), and what the game says about each one: index, stance, out of the game.
internal ee_player *g_players[PLAYER_SLOTS];   // EEComputerPlayer seen by the AI hooks, by player index (ctl_note_player)
internal void ctl_note_player(ee_player *pl) {
    g_players[pslot(player_get_index(pl))] = pl;
}
// A computer player deleted - the game's end (back in the menus), a new game's start or a load: out of g_players. The
// table was cleared only at the next game's start and on entering the editor, and the pipe's commands run in the menus
// too: the player's AoC game 2026-12-08, back in the menus after 72 minutes, died on another session's `status` reading
// a freed player from it (test/control.c cmd_status; no crash box)
internal void *__thiscall hook_cp_delete(ee_player *pl, uint32_t flags) {
    for (int i = 0; i < PLAYER_SLOTS; i++) if (g_players[i] == pl) g_players[i] = NULL;
    return ee_computer_player_destroy(pl, flags);
}
internal void players_install(void) {
    if (!patch_cp_delete(hook_cp_delete) && g_log) fprintf(g_log, "# players: the computer player's deletion not hooked - the mod's table keeps freed players\n");
}
// the player whose civilization manager's unit manager um is (the AI's managers know theirs only by it); NULL none
internal void *player_of_unit_mgr(void *um) {
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        ee_player *pl = g_players[i];
        void *cm = pl ? player_get_civ_mgr(pl) : NULL;
        if (cm && civ_mgr_get_unit_mgr(cm) == um) return pl;
    }
    return NULL;
}

// VANILLA PLAYERS (autotest only): [autotest] vanilla_players = the player numbers (e.g. 3, or 23) that play the
// game's own AI, unmodified - the benchmark "the mod's AI against the base game's (cheating) AI in one game". Every
// hook that acts for or on an AI player passes straight through to the game's original for them, every per-player
// tick of the mod skips them (only its log lines stay: battle statistics, army, gather, spending, attack times), the
// mod's diplomacy treats them as it treats a human (it never decides for them), and no setting, personality or cheat
// of the mod's touches them; they get the game's own difficulty and Cheat toggle instead (vanilla_difficulty,
// vanilla_cheat - randmap.c). What stays on for everyone: the engine guards (pure crash fixes: the unit list and
// double release, subgroup members without their unit, damage points, goal sets after a dropped goal, the field
// without foundation, no unit offered to groups during the mod's own call-off) and the test plumbing.
// a unit remembered with its serial, if it is still that unit: the game's lookup of the serial gives this address -
// never a read of the remembered memory, which may be freed, and a new unit at its address is another one (the heap
// reuses addresses differently on each system). A unit that changed hands is gone too: its player's table lost it
internal int unit_same(ee_unit *u, int id) { return u && id && unit_by_id((unsigned)id) == u; }
internal player_set g_vanilla_mask;
internal int is_vanilla_idx(int idx) { return (g_vanilla_mask >> pslot(idx)) & 1; }
internal int is_vanilla(const ee_player *pl) { return pl && g_vanilla_mask && is_vanilla_idx(player_get_index(pl)); }

// THE SPECTATOR: after a handover (test/takeover.c) the human that only watches - nobody to the AIs (the player 2026-12-03:
// "the ai should[n't] consider me at all after a handoff, im a only sepctator"): player_at has no such player, so no
// diplomacy, offer, opinion, alliance block or line counts it. What it stands for (the humans' epoch and population,
// its stand-in's) asks the game's own table.
internal int g_ho_human = -1;   // the player handed over (kept in), -1 none
internal int g_ho_ai = -1;      // the computer player it was handed to
internal int spectating(void) { return g_ho_human > 0; }
internal ee_player *player_at(int i) {
    unsigned n = game_player_count();
    if (i == g_ho_human) return NULL;
    return i > 0 && (unsigned)i < n && i < PLAYER_SLOTS ? game_players()[i] : NULL;
}
// the player at this PC that plays - 0 none: a spectator (godview makes the local player index the player looked at)
internal int own_player(void) { return spectating() ? 0 : (int)local_player_index(); }
internal int nplayers(void) { unsigned n = game_player_count(); return n > PLAYER_SLOTS ? PLAYER_SLOTS : (int)n; }
// the colour the player plays in (the game's: three floats 0..1, as its units are tinted - render_units.c) as 0xRRGGBB,
// each part at least 40 (not black on the overlay's dark plates and edges); 0: no player, or no colour set yet
internal uint32_t player_rgb(int i) {
    ee_player *pl = player_at(i);
    if (!pl) return 0;
    const float *c = (const float *)player_color_at(pl);
    uint32_t r = 0;
    for (int k = 0; k < 3; k++) {
        if (!(c[k] >= 0.0f && c[k] <= 1.0f)) return 0;
        uint32_t v = (uint32_t)(c[k] * 255.0f + 0.5f);
        r = r << 8 | (v < 40 ? 40 : v);
    }
    return r;
}
// the players the game counts as human (value_player_slot_player_human), as highest_human_epoch walks them: from index 1
internal int human_count(void) {
    int n = 0;
    for (int i = 1; i < nplayers(); i++) {
        ee_player *p = game_players()[i];
        if (p && player_is_human(p)) n++;
    }
    return n;
}
internal int stance_of(ee_player *a, int b) { return player_get_stance(a, b); }
internal int is_out(ee_player *p) { return !p || player_get_out(p); }

internal int is_enemy(ee_player *pl, ee_player *other) {
    if (!other || other == pl) return 0;
    unsigned oi = (unsigned)player_get_index(other);
    return oi < PLAYER_SLOTS && player_get_stance(pl, oi) != 0;
}

// Player colours: index into the game's colour table (0x8CFA74: pointers to {?, float r, g, b}); entries 0-16 are
// player colours, 17-31 unused white slots, then the UI's, terrain and resource colours (docs/engine-notes.md).
// Names: English, German, the German with its umlaut where it has one (cp1252 \xFC; written as such by color_name).
internal const char *const k_color_names[17][3] = {
    { "blue", "blau", "" }, { "red", "rot", "" }, { "yellow", "gelb", "" }, { "magenta", "lila", "" },
    { "orange", "orange", "" }, { "green", "gruen", "gr\xFCn" }, { "cyan", "tuerkis", "t\xFCrkis" },
    { "darkred", "dunkelrot", "" }, { "darkgrey", "dunkelgrau", "" }, { "purple", "violett", "" },
    { "grey", "grau", "" }, { "silver", "silber", "" }, { "lightyellow", "hellgelb", "" },
    { "lime", "hellgruen", "hellgr\xFCn" }, { "lightblue", "hellblau", "" }, { "pink", "rosa", "" },
    { "darkgrey2", "dunkelgrau2", "" },
};
internal int color_index(const char *s) {   // by its name; -1: none
    for (int c = 0; c < 17; c++)
        for (int k = 0; k < 3; k++)
            if (k_color_names[c][k][0] && !os_strcmpi(s, k_color_names[c][k])) return c;
    return -1;
}
internal int color_index_exact(const char *s) {   // the same, written as it is - a name of the text language (color.red)
    for (int c = 0; c < 17; c++)
        for (int k = 0; k < 3; k++)
            if (k_color_names[c][k][0] && !strcmp(s, k_color_names[c][k])) return c;
    return -1;
}
// the table's entry c: its rgb (0 .. 1 each), NULL none
internal const float *color_rgb(int c) {
    uint8_t **e, **b = color_table(&e);
    return b && c >= 0 && c < e - b && b[c] ? (const float *)(b[c] + 4) : NULL;
}
internal void color_bytes(int c, uint8_t out[3]) {   // ... as 0 .. 255 (black: none)
    const float *f = color_rgb(c);
    for (int k = 0; k < 3; k++) out[k] = f ? (uint8_t)(clamp01(f[k]) * 255.0f + 0.5f) : 0;
}

#define COLOR_CLOSE 0.08f    // two colours closer in OKLab than this are hard to tell apart on a unit
internal float color_apart(const float a[3], const float b[3]) {   // how far two colours are apart as seen (OKLab)
    uint8_t x[3], y[3];
    for (int k = 0; k < 3; k++) x[k] = (uint8_t)(clamp01(a[k]) * 255.0f + 0.5f), y[k] = (uint8_t)(clamp01(b[k]) * 255.0f + 0.5f);
    return oklab_distance(x, y);
}

// OWN COLOURS (the player 2026-12-21: a colour of one's own from the setup's colour square, screens/player_colour.c).
// The table's player colours are 0 .. 16 - the setup's arrows step through 0 .. 15 -, its 17 .. 31 ("Player 18" ..
// "Player 32") white and unused. A setup slot's colour is an index of it: the setup screen's square shows its entry,
// the game start copies its rgb into the player (ui_functions.game_color_rgb, then no index is kept - engine-notes.md
// "Player colours"). So an own colour is written into an unused entry and the slot given its index: nothing else of
// the game sees a difference, a save keeps the rgb. Single player only: another PC's table hasn't got it (a lobby
// keeps the 16). An entry is the mod's only if it was white when first asked (another build's data may use it)
#define COLOR_STEPS 16       // the colours the setup's arrows step through, 0 .. 15
#define COLOR_OWN_FIRST 17   // the unused entries, 17 ..
#define COLOR_OWN_END 32
internal unsigned g_color_own_ok;   // the unused entries found white (a bit each from COLOR_OWN_FIRST), once
internal int g_color_own_looked;
internal int color_is_own(int c) {
    if (!g_color_own_looked) {
        g_color_own_looked = 1;
        for (int i = COLOR_OWN_FIRST; i < COLOR_OWN_END; i++) {
            const float *f = color_rgb(i);
            if (f && f[0] == 1 && f[1] == 1 && f[2] == 1) g_color_own_ok |= 1u << (i - COLOR_OWN_FIRST);
        }
    }
    return c >= COLOR_OWN_FIRST && c < COLOR_OWN_END && (g_color_own_ok >> (c - COLOR_OWN_FIRST) & 1);
}
// the one of the 16 nearest to rgb (as seen: OKLab)
internal int color_nearest(const uint8_t rgb[3]) {
    int best = 0;
    float d = 1e9f;
    for (int c = 0; c < COLOR_STEPS; c++) {
        uint8_t b[3];
        color_bytes(c, b);
        float x = oklab_distance(b, rgb);
        if (x < d) d = x, best = c;
    }
    return best;
}
// the entry for rgb: one of the 16 if it is one, else an own entry - one a setup slot holds with this rgb already,
// else one no slot holds, written now; -1: none free
internal int color_own_index(const uint8_t rgb[3]) {
    for (int c = 0; c < COLOR_STEPS; c++) {
        uint8_t b[3];
        color_bytes(c, b);
        if (!memcmp(b, rgb, 3)) return c;
    }
    ee_setup *s = setup_lobby_at();
    unsigned held = 0;
    for (unsigned i = 0; i < setup_slots(); i++) {
        int c = setup_slot_get_color(setup_slot_at(s, (int)i));
        if (color_is_own(c)) held |= 1u << (c - COLOR_OWN_FIRST);
    }
    int pick = -1;
    for (int c = COLOR_OWN_FIRST; c < COLOR_OWN_END; c++) {
        if (!color_is_own(c)) continue;
        uint8_t b[3];
        color_bytes(c, b);
        if (held >> (c - COLOR_OWN_FIRST) & 1) { if (!memcmp(b, rgb, 3)) return c; }
        else if (pick < 0) pick = c;
    }
    float *f = pick >= 0 ? (float *)color_rgb(pick) : NULL;   // (the game's data, writable: its records on the heap)
    for (int k = 0; f && k < 3; k++) f[k] = (float)rgb[k] / 255.0f;
    return f ? pick : -1;
}
