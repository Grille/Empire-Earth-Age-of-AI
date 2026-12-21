// THE SKIRMISH SETUP'S PLAYERS (the player 2026-12-16: "the skirmish setup screen doesn't remember players, citizen
// count or selected color, also, can you extend it from 8 to 16 possible players?").
// ALL 16 OF THEM: the game is made for 16 players - the setup's slots, the player colours, a scenario's players -, and
// its setup screen (form 26) has the controls of 16 rows, laid out down the screen's left half in the UI database; the
// code that brings a row up to date shows the first 8 only (patch_setup_rows). A single-player setup shows them all, as
// many as the mod's tables hold too (base/players.h PLAYERS_MAX; 15 until 2026-12-18, when they held the numbers
// 0 .. 15 only). A multiplayer lobby has its chat where the rows from the 12th on are and keeps the game's 8 (sr_open:
// which it is, on the UI's thread, whose code reads the number).
// THE LAST ONE'S PLAYERS: the game keeps the setup's map and options in its settings when a game starts, not who plays:
// the seating of the player at a new setup (the server's connection handler, ee 0x4C26FF) gives every slot its default
// colour, citizens and team and closes all from the third on. So the Start of a single-player random map writes the
// slots into skirmish.ini in the mod's folder (g_sr_path), and the next such setup gets them back - at its first
// refresh after the seating: the connection's answer posts it behind the slots' own records, so nothing overwrites them.
internal char g_sr_path[MAX_PATH];   // set with the log's path (eeaimod.c)
internal unsigned g_sr_rows;         // the rows the screen's code shows now, 0 the game's own
internal int g_sr_wanted;            // a single-player setup opened, its players not put back yet
#define SR_COLORS 16     // the player colours the button steps through
#define SR_CITIZENS 20   // the citizens' list: 1 .. 20
#define SR_TEAMS 4       // the team's: none, 1 .. 4

// the players a skirmish can have: the setup's slots, as many as the mod's tables hold (above)
internal unsigned sr_slots(void) { return setup_slots() < PLAYERS_MAX ? setup_slots() : PLAYERS_MAX; }

// the setup screen about to be set up, for a single-player game or a multiplayer one
internal void sr_open(int single) {
    unsigned was = g_sr_rows ? g_sr_rows : setup_rows(), n = single ? sr_slots() : setup_rows();
    g_sr_wanted = single;
    if (n == was) return;
    int k = patch_setup_rows(was, n);
    g_sr_rows = n;
    if (g_log) log_locked("# setup: the screen's rows for %u players - %d/%d places%s\n", n, k, SETUP_ROW_SITES, k == SETUP_ROW_SITES ? "" : " (FAILED)");
}

// a line of the file: slot3 = computer, colour 2, team 0, citizens 5 - 0: none, or not one. An own colour (THE COLOUR
// SQUARE) is its rgb, colour #RRGGBB: its entry in the table is this run's
struct sr_slot { int type, color, team, citizens; };
internal int sr_read(int i, struct sr_slot *s) {
    char key[16], v[96], type[16], colour[16];
    snprintf(key, sizeof key, "slot%d", i + 1);
    os_ini_get("players", key, "", v, sizeof v, g_sr_path);
    if (!v[0]) return 0;
    int n = sscanf(v, "%15[a-z], colour %15[^,], team %d, citizens %d", type, colour, &s->team, &s->citizens);
    unsigned rgb;
    s->color = -1;
    if (n >= 2 && colour[0] == '#' && color_number_parse(colour, 1, &rgb)) {
        uint8_t c[3] = { (uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb };
        s->color = color_own_index(c);
        if (s->color < 0) s->color = color_nearest(c);   // (no entry free)
    } else if (n >= 2 && colour[0] >= '0' && colour[0] <= '9') s->color = atoi(colour);
    s->type = n < 1 ? -1 : !strcmp(type, "human") ? 1 : !strcmp(type, "computer") ? 0 : !strcmp(type, "closed") ? 4 : -1;
    if (n == 4 && s->type >= 0 && ((unsigned)s->color < SR_COLORS || color_is_own(s->color)) && (unsigned)s->team <= SR_TEAMS && s->citizens >= 1 && s->citizens <= SR_CITIZENS) return 1;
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
    for (int i = 0; i < (int)sr_slots(); i++) {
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

// THE COLOUR SQUARE (the player 2026-12-21: "opening the color dialog when a player clicks on the player color square",
// the game's 16 beside it): in a single-player setup of a random map the player's square's left click opens the colour
// screen (screens/player_colour.c through g_sr_colour_open - engine/ knows no screen) instead of going one colour on; a
// right click still goes one back, from an own colour (game/players.c OWN COLOURS) to the one of the 16 nearest it. The
// screen's OK sets the colour the game's way, by the right click's event from one past it (the event's color, its
// execute's own code: the server told, the square and every copy of the setup brought up to date as by a click). A
// multiplayer lobby, a scenario's or a saved game's setup: the game's own steps
internal int (*g_sr_colour_open)(int color);   // the screen opened on the slot's colour: 0 not shown
internal struct { eeuiele_dec_change_color *dec; ee_ui_form *form; uint32_t button; } g_sr_col;
internal int sr_human_slot(const ee_setup *s) {   // a single-player setup's one human's slot, -1 none
    for (int i = 0; i < (int)sr_slots(); i++) if (setup_slot_get_type(setup_slot_at(s, i)) == 1) return i;
    return -1;
}
internal uint32_t __thiscall hook_sr_colour_on(eeuiele_inc_change_color *ev, ee_ui_form *form, uint32_t arg) {
    ee_setup *s = setup_lobby_at();
    int slot = sr_human_slot(s);
    eeuiele_dec_change_color *dec = arg ? ui_control_right_click_event((ee_ui_control *)(uintptr_t)arg) : NULL;   // (arg: the square, a dual button)
    if (!g_sr_colour_open || setup_multiplayer(s) || setup_get_mode(s) != 0 || slot < 0 || !dec) return eeuiele_inc_change_color_execute(ev, form, arg);
    g_sr_col.dec = dec, g_sr_col.form = form, g_sr_col.button = arg;
    if (g_sr_colour_open(setup_slot_get_color(setup_slot_at(s, slot)))) return 0;
    g_sr_col.dec = NULL;
    return eeuiele_inc_change_color_execute(ev, form, arg);
}
internal uint32_t __thiscall hook_sr_colour_back(eeuiele_dec_change_color *ev, ee_ui_form *form, uint32_t arg) {
    int c = eeuiele_dec_change_color_get_color(ev);
    if (c >= COLOR_STEPS && color_rgb(c)) {
        uint8_t b[3];
        color_bytes(c, b);
        eeuiele_dec_change_color_set_color(ev, color_nearest(b) + 1);
    }
    return eeuiele_dec_change_color_execute(ev, form, arg);
}
// the screen answered: the player's colour the table's entry c (one of the 16, or an own one's); -1 as it was
internal void sr_colour_set(int c) {
    if (!g_sr_col.dec) return;
    if (c < 0) { g_sr_col.dec = NULL; return; }
    eeuiele_dec_change_color_set_color(g_sr_col.dec, c + 1);
    eeuiele_dec_change_color_execute(g_sr_col.dec, g_sr_col.form, g_sr_col.button);   // (the game's own, not the hook)
    ee_setup *s = setup_lobby_at();
    int slot = sr_human_slot(s), now = slot < 0 ? -1 : setup_slot_get_color(setup_slot_at(s, slot));
    if (g_log) log_locked("# setup: the player's colour %d%s\n", c, now == c ? "" : " - NOT taken by the setup");
    g_sr_col.dec = NULL;
}
internal void sr_colour_install(void) {
    int n = patch_change_color_inc(hook_sr_colour_on) + patch_change_color_dec(hook_sr_colour_back);
    if (g_log) fprintf(g_log, "# setup: the colour square's clicks %d of 2 hooked%s\n", n, n == 2 ? "" : " - FAILED: the exe differs");
}

// a game starts from the setup (hook_lobby_check, the Start button's check passed)
internal void sr_save(const ee_setup *s) {
    if (setup_multiplayer(s) || setup_get_mode(s) != 0) return;
    FILE *f = os_fopen(g_sr_path, "w");
    if (!f) { if (g_log) log_locked("# setup: %s can't be written - the players not kept\n", g_sr_path); return; }
    fputs("; The last skirmish's players, for the next one's setup. Written when a game starts; delete it for the game's own.\n[players]\n", f);
    for (int i = 0; i < (int)sr_slots(); i++) {
        const ee_setup_slot *t = setup_slot_at(s, i);
        int type = setup_slot_get_type(t), c = setup_slot_get_color(t);
        char colour[16];
        uint8_t rgb[3];
        color_bytes(c, rgb);
        if (color_is_own(c)) snprintf(colour, sizeof colour, "#%02X%02X%02X", rgb[0], rgb[1], rgb[2]);
        else snprintf(colour, sizeof colour, "%d", c);
        fprintf(f, "slot%d = %s, colour %s, team %d, citizens %d\n", i + 1, type == 1 ? "human" : type == 0 ? "computer" : "closed",
                colour, setup_slot_get_team(t), setup_slot_get_citizens(t));
    }
    fclose(f);
}
