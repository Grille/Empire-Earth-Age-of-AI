// THE PLAYER'S COLOUR SCREEN (the player 2026-12-21: "opening the color dialog when a player clicks on the player color
// square? (with the 16 default colors in a list to the side)"): a single-player setup's colour square, left clicked
// (engine/setup_rows.c THE COLOUR SQUARE), opens it over the setup screen in the menus' look. The game's 16 colours
// as two columns of 8 (a click takes one; the one the colour is framed in yellow) beside the picker (colour_pick.c:
// the square, the hues, the fields, the colour over what it was, the colours used last), two lines of what follows of
// it, OK and Cancel. OK gives the player one of the 16 if the colour is one, else an own colour (game/players.c OWN
// COLOURS) - the setup's square shows it at once, the game starts with it. A screen of options (options.c) without
// rows: the picker is all of it.
#define PCOL_W 500          // the inner width (design pixels: screen.c THE SCALE)
#define PCOL_LINE 22        // the list's label, the hints: a line each
#define PCOL_GAP 10
#define PCOL_CELL_W 32      // a colour of the 16: two columns ...
#define PCOL_CELL_H 24      // ... of 8 rows - the picker as tall
internal struct {
    struct opt_screen o;
    struct cpick k;       // the picker; its own picture the 16
    ee_ui_control *label, *lighter, *kept;
    char title[SCR_TEXT];
    uint8_t rgb[3];       // the colour chosen
} g_pcol;

internal int pcol_item(int row, int k, int *v, char *text, int cap) { (void)row, (void)k, (void)v, (void)text, (void)cap; return 0; }
internal void pcol_init(int *v) { (void)v; }
internal const struct opt_own k_pcol_own = { 0, NULL, pcol_item, pcol_init };

// THE 16, the picker's own picture: column after column; the one the colour is framed in yellow
internal uint8_t *pcol_colour(void) { return g_pcol.rgb; }
internal void pcol_list(uint32_t *px, int w, int h) {
    for (int c = 0; c < COLOR_STEPS; c++) {
        int col = c / (COLOR_STEPS / 2), row = c % (COLOR_STEPS / 2);
        int l = col * w / 2, r = (col + 1) * w / 2, t = row * h / (COLOR_STEPS / 2), b = (row + 1) * h / (COLOR_STEPS / 2);
        uint8_t rgb[3];
        color_bytes(c, rgb);
        cpick_fill(px, w, l, t, r, b, cpick_px(rgb));
        cpick_cell(px, w, h, l, t, r, b, !memcmp(rgb, g_pcol.rgb, 3));
    }
}
internal void pcol_take(int c) {   // the game's colour c
    uint8_t rgb[3];
    color_bytes(c, rgb);
    cpick_set(&g_pcol.k, rgb, -1);
}
internal void pcol_press(float across, float down) {
    int col = (int)(across * 1.999f), row = (int)(down * (COLOR_STEPS / 2 - 0.001f));
    pcol_take(col * (COLOR_STEPS / 2) + row);
}
internal const struct cpick_owner k_pcol_pick = { pcol_colour, NULL, pcol_list, pcol_press, CPICK_TEX, "setup colour" };

// THE LAYOUT: the list's label; the 16 and the picker beside them; the recent colours; the two hints; OK, Cancel. The
// options' column has nothing to show: its frame out of the window
internal float pcol_picker_h(void) { return (float)(COLOR_STEPS / 2) * PCOL_CELL_H; }
internal struct opt_place pcol_layout(void) {
    struct opt_place c;
    float w = (float)g_pcol.o.w, h = (float)g_pcol.o.h;
    float body = PCOL_LINE + pcol_picker_h() + PCOL_GAP + SCR_FIELD_H + PCOL_GAP + 2 * PCOL_LINE + 2 * PCOL_GAP + g_scr_look->high;
    float want = scr_px(OPT_MARGIN + OPT_HEAD_H + body + OPT_MARGIN), wide = scr_px(PCOL_W + 2 * OPT_MARGIN);
    c.l = scr_whole((w - wide) / 2), c.r = c.l + wide;
    c.t = scr_whole((h - want) / 2), c.b = c.t + want;
    if (c.t < 0) c.b -= c.t, c.t = 0;   // (a window too small: its top shown)
    c.o0 = c.o1 = c.ft = c.fb = -scr_px(64);
    return c;
}
internal void pcol_place(const struct opt_place *c) {
    float m = scr_px(OPT_MARGIN), gap = scr_px(PCOL_GAP), line = scr_px(PCOL_LINE), pad = scr_px(SCR_PAD);
    float x0 = c->l + m, x1 = c->r - m, y = c->t + scr_px(OPT_MARGIN + OPT_HEAD_H);
    scr_put(g_pcol.label, x0, y, x1, y + line, scr_body_font());
    y += line;
    float lx1 = scr_whole(x0 + scr_px(2 * PCOL_CELL_W));
    cpick_put(&g_pcol.k, CPICK_P_OWN, x0, y, lx1, y + scr_whole(scr_px(pcol_picker_h())));
    y = cpick_place(&g_pcol.k, scr_whole(lx1 + scr_px(16)), x1, y, pcol_picker_h()) + gap;
    y = cpick_place_recent(&g_pcol.k, x0, x1, y, g_pcol.o.measure) + gap;
    scr_put(g_pcol.lighter, x0 + pad, y, x1, y + line, scr_small_font());
    y += line;
    scr_put(g_pcol.kept, x0 + pad, y, x1, y + line, scr_small_font());
    y += line + 2 * gap;
    opt_put_answers(scr_whole((x0 + x1) / 2) + scr_px(4), x1, y);
    cpick_draw_all(&g_pcol.k);
}
internal void pcol_look(void) {
    scr_set(g_pcol.o.title, g_pcol.title, word("colour_player"));
    scr_look_label(g_pcol.label, 0);
    scr_look_label(g_pcol.lighter, 0);
    scr_look_label(g_pcol.kept, 0);
    cpick_look(&g_pcol.k);
}
internal int pcol_clicked(void *ev) { return cpick_clicked(&g_pcol.k, ev, g_pcol.o.form); }
internal void pcol_update(void) {
    cpick_typed(&g_pcol.k);
    cpick_mouse(&g_pcol.k, g_pcol.o.form);
}
internal void pcol_closing(void) { g_pcol.k.drag = 0; }
internal void pcol_log(char *out, int cap) { snprintf(out, (size_t)cap, ", #%02X%02X%02X", g_pcol.rgb[0], g_pcol.rgb[1], g_pcol.rgb[2]); }
// OK: one of the 16 if it is one, else an own colour (none free - 15 of them, one a player: never in single player -
// the nearest of the 16); Cancel: the colour as it was
internal void pcol_answered(int ok) {
    int c = -1;
    if (ok) {
        cpick_remember(&g_pcol.k);
        c = color_own_index(g_pcol.rgb);
        if (c < 0) c = color_nearest(g_pcol.rgb);
    }
    sr_colour_set(c);
}
internal int pcol_make(ee_ui_form *f, int *index) {
    if (!cpick_make(&g_pcol.k, f, index, &k_pcol_pick)) return 0;
    if (!(g_pcol.label = scr_label(f, index, word("colour_game"), scr_body_font(), OPT_G_MAIN))) return 0;
    if (!(g_pcol.lighter = scr_label(f, index, word("colour_lighter"), scr_small_font(), OPT_G_MAIN))) return 0;
    return (g_pcol.kept = scr_label(f, index, word("colour_kept"), scr_small_font(), OPT_G_MAIN)) != NULL;
}
internal const struct opt_def k_pcol = {
    .own = &k_pcol_own, .title = "colour_player", .prefix = "colour", .what = "setup colour",
    .arrange = pcol_layout, .make = pcol_make, .look = pcol_look, .place = pcol_place, .clicked = pcol_clicked, .update = pcol_update,
    .closing = pcol_closing, .log = pcol_log, .answered = pcol_answered,
};

// asked for (setup_rows.c hook_sr_colour_on: the square's left click) on the player's colour, an entry of the
// table: 0 not shown (another options' screen open: the map's, the rules')
internal int pcol_open(int color) {
    if (opt_up() && opt_is_open(g_opt)) return 0;
    color_bytes(color, g_pcol.rgb);
    cpick_reset(&g_pcol.k);
    if (opt_open(&g_pcol.o, &k_pcol, &k_scr_menu) != 1) return 0;
    cpick_begin(&g_pcol.k);
    cpick_draw_all(&g_pcol.k);
    return 1;
}
internal void player_colour_install(void) {
    g_sr_colour_open = pcol_open;
    g_scr_edit_rgb = cpick_edit_rgb;
}

// playercolour [rows | game K | type r|g|b|hex TEXT | square SAT VAL | hue H | was | recent K | ok | cancel]: the
// screen's parts as clicks and typing use them (game K: the game's colour K, 0 .. 15); open it with a click on the
// setup's colour square. playercolour players: each player's colour in the game, the table's own entries
internal void cmd_playercolour(char *out, const char *args) {
    char what[16] = "", key[48] = "", val[64] = "";
    sscanf(args, "%15s %47s %63[^\n]", what, key, val);
    if (!strcmp(what, "players")) {
        for (int i = 1; i < nplayers(); i++) if (player_at(i)) REPLY("P%d %06X\n", i, player_rgb(i));
        for (int c = COLOR_OWN_FIRST; c < COLOR_OWN_END; c++) {
            uint8_t b[3];
            color_bytes(c, b);
            if (color_is_own(c) && memcmp(b, (uint8_t[3]){ 255, 255, 255 }, 3)) REPLY("entry %d %02X%02X%02X\n", c, b[0], b[1], b[2]);
        }
        return;
    }
    if (!opt_up() || g_opt != &g_pcol.o) { REPLY("error: the colour screen is not open\n"); return; }
    if (!strcmp(what, "rows") || !what[0]) { cpick_state(&g_pcol.k, out); return; }
    if (!strcmp(what, "game")) {
        int c = atoi(key);
        if (c < 0 || c >= COLOR_STEPS) { REPLY("error: game 0 .. %d\n", COLOR_STEPS - 1); return; }
        pcol_take(c);
        REPLY("ok\n");
        return;
    }
    if (opt_cmd(out, what, key, val) || cpick_cmd(&g_pcol.k, out, what, key, val)) return;
    REPLY("error: playercolour [rows | game K | type r|g|b|hex TEXT | square SAT VAL | hue H | was | recent K | ok | cancel]\n");
}
