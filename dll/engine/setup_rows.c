// THE SKIRMISH SETUP'S PLAYERS (the player 2026-12-16: "the skirmish setup screen doesn't remember players, citizen
// count or selected color, also, can you extend it from 8 to 16 possible players?").
// FIFTEEN OF THEM: the game is made for 16 players - the setup's slots, the player colours, a scenario's players -, and
// its setup screen (form 26) has the controls of 16 rows, laid out down the screen's left half in the UI database; the
// code that brings a row up to date shows the first 8 only (patch_setup_rows). A single-player setup shows 15: the
// game's player numbers start at 1 (0 is nature), and the mod's tables hold the numbers 0 .. 15 (players.c g_players
// and every other per-player table, `& 15` their index) - a 16th AI started (tried 2026-12-16: its name in the status
// P0) but was nobody to the others (player_at(16) is none) and wrote over nature's. A multiplayer lobby has its chat
// where the rows from the 12th on are and keeps the game's 8 (sr_open: which it is, on the UI's thread, whose code
// reads the number).
// THE LAST ONE'S PLAYERS: the game keeps the setup's map and options in its settings when a game starts, not who plays:
// the seating of the player at a new setup (the server's connection handler, ee 0x4C26FF) gives every slot its default
// colour, citizens and team and closes all from the third on. So the Start of a single-player random map writes the
// slots into skirmish.ini in the mod's folder (g_sr_path), and the next such setup gets them back - at its first
// refresh after the seating: the connection's answer posts it behind the slots' own records, so nothing overwrites them.
internal char g_sr_path[MAX_PATH];   // set with the log's path (eeaimod.c)
internal unsigned g_sr_rows;         // the rows the screen's code shows now, 0 the game's own
internal int g_sr_wanted;            // a single-player setup opened, its players not put back yet
#define SR_SLOTS 15      // the players a skirmish can have (above)
#define SR_COLORS 16     // the player colours the button steps through
#define SR_CITIZENS 20   // the citizens' list: 1 .. 20
#define SR_TEAMS 4       // the team's: none, 1 .. 4

// the setup screen about to be set up, for a single-player game or a multiplayer one
internal void sr_open(int single) {
    unsigned was = g_sr_rows ? g_sr_rows : setup_rows(), n = single ? SR_SLOTS : setup_rows();
    g_sr_wanted = single;
    if (n == was) return;
    int k = patch_setup_rows(was, n);
    g_sr_rows = n;
    if (g_log) log_locked("# setup: the screen's rows for %u players - %d/%d places%s\n", n, k, SETUP_ROW_SITES, k == SETUP_ROW_SITES ? "" : " (FAILED)");
}

// a line of the file: slot3 = computer, colour 2, team 0, citizens 5 - 0: none, or not one
struct sr_slot { int type, color, team, citizens; };
internal int sr_read(int i, struct sr_slot *s) {
    char key[16], v[96], type[16];
    snprintf(key, sizeof key, "slot%d", i + 1);
    os_ini_get("players", key, "", v, sizeof v, g_sr_path);
    if (!v[0]) return 0;
    int n = sscanf(v, "%15[a-z], colour %d, team %d, citizens %d", type, &s->color, &s->team, &s->citizens);
    s->type = n < 1 ? -1 : !strcmp(type, "human") ? 1 : !strcmp(type, "computer") ? 0 : !strcmp(type, "closed") ? 4 : -1;
    if (n == 4 && s->type >= 0 && (unsigned)s->color < SR_COLORS && (unsigned)s->team <= SR_TEAMS && s->citizens >= 1 && s->citizens <= SR_CITIZENS) return 1;
    if (g_log) log_locked("# setup: skirmish.ini's %s = %s is no player - left as the game has it\n", key, v);
    return 0;
}

// the screen brought up to date (hook_mb_refresh): a single-player setup just opened and seated gets the last one's
// players. The human stays the one the game seated in the first slot (its name the player's), no other slot a human's
internal void sr_refreshed(void) {
    ee_setup *s = setup_lobby_at();
    if (!g_sr_wanted || setup_multiplayer(s) || !net_hosting() || !server_get_seated(game_server())) return;
    g_sr_wanted = 0;
    if (setup_get_mode(s) != 0) return;   // (a scenario's or a saved game's players are its own)
    int n = 0;
    for (int i = 0; i < SR_SLOTS; i++) {
        struct sr_slot r;
        ee_setup_slot *t = setup_slot_at(s, i);
        if (!sr_read(i, &r) || (i == 0) != (r.type == 1)) continue;
        if (i) setup_slot_set_type(t, r.type), setup_row_list_stale(i);
        setup_slot_set_color(t, r.color);
        setup_slot_set_team(t, r.team);
        setup_slot_set_citizens(t, r.citizens);
        n += r.type != 4;
    }
    if (!n) return;
    setup_screen_show();
    if (g_log) log_locked("# setup: the last skirmish's %d players again\n", n);
}

// a game starts from the setup (hook_lobby_check, the Start button's check passed)
internal void sr_save(const ee_setup *s) {
    if (setup_multiplayer(s) || setup_get_mode(s) != 0) return;
    FILE *f = os_fopen(g_sr_path, "w");
    if (!f) { if (g_log) log_locked("# setup: %s can't be written - the players not kept\n", g_sr_path); return; }
    fputs("; The last skirmish's players, for the next one's setup. Written when a game starts; delete it for the game's own.\n[players]\n", f);
    for (int i = 0; i < SR_SLOTS; i++) {
        const ee_setup_slot *t = setup_slot_at(s, i);
        int type = setup_slot_get_type(t);
        fprintf(f, "slot%d = %s, colour %d, team %d, citizens %d\n", i + 1, type == 1 ? "human" : type == 0 ? "computer" : "closed",
                setup_slot_get_color(t), setup_slot_get_team(t), setup_slot_get_citizens(t));
    }
    fclose(f);
}
