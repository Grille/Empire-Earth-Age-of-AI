// THE TERRAIN COLOUR SCREEN (the scenario editor's terrain panel: a colour type of the map's own, engine/terrain_dialog.c
// g_td): a Windows dialog over the game until 2026-12-21, a screen of the game's interface since (the player: the last
// of the mod's dialogs brought into the game, in both looks). A screen of options (options.c) whose three rows are its
// own - the kind, a ramp's blend, the slots -, under them the slots free and a hint, the type's colours as a strip (a
// click chooses the slot the picker works on: a ramp's end nearer the click), the picker (colour_pick.c: the square,
// the hues, the fields, the colour over what it was, the colours used last), Delete (a type of the map's own), OK and
// Cancel.
enum { TCOL_KIND, TCOL_BLEND, TCOL_SLOTS, TCOL_ROWS };
#define TCOL_W 500          // the inner width (design pixels: screen.c THE SCALE)
#define TCOL_LINE 22        // the slots free, the hint: a line each
#define TCOL_GAP 10
#define TCOL_STRIP 36       // the strip's height
internal struct {
    struct opt_screen o;
    struct cpick k;       // the picker; its own picture the strip
    ee_ui_control *status, *hint, *del;
    void *del_click;
    char title[SCR_TEXT], status_text[SCR_TEXT], hint_text[SCR_TEXT];
    unsigned on;          // the slot the picker began on, + 1 (0: none yet)
    enum td_answer answer;
} g_tcol;

// THE ROWS: the kind (tp_mode), the blend (tp_blend), the slots (1 .. TP_TYPE_SLOTS)
internal const char *const k_tcol_names[TCOL_ROWS] = { "kind", "blend", "slots" };
internal int tcol_item(int row, int k, int *v, char *text, int cap) {
    static const char *const kinds[] = { "colour_flat", "colour_ramp", "colour_each" }, *const blends[] = { "blend_srgb", "blend_linear", "blend_oklab" };   // (their enums' order)
    if (k < 0 || k >= (row == TCOL_SLOTS ? TP_TYPE_SLOTS : 3)) return 0;
    *v = row == TCOL_SLOTS ? k + 1 : k;
    if (row == TCOL_SLOTS) snprintf(text, (size_t)cap, "%d", k + 1);
    else os_strcpyn(text, word((row == TCOL_KIND ? kinds : blends)[k]), cap);
    return 1;
}
internal void tcol_init(int *v) { v[TCOL_KIND] = g_td.mode, v[TCOL_BLEND] = g_td.blend, v[TCOL_SLOTS] = (int)g_td.n; }
internal const struct opt_own k_tcol_own = { TCOL_ROWS, k_tcol_names, tcol_item, tcol_init };
// the blend greyed but for a ramp, the slots for one colour; the slots red while there are fewer free (OK refused)
internal void tcol_judge(void) {
    int mode = g_tcol.o.v[TCOL_KIND];
    g_tcol.o.row[TCOL_BLEND].idle = mode != TP_RAMP;
    g_tcol.o.row[TCOL_SLOTS].idle = mode == TP_FLAT;
    g_tcol.o.row[TCOL_SLOTS].bad = (unsigned)(mode == TP_FLAT ? 1 : g_tcol.o.v[TCOL_SLOTS]) > g_td.avail;
}

// THE STRIP, the picker's own picture: the slots; what a click chooses framed, the one the picker works on in yellow
internal uint8_t *tcol_colour(void) { return g_td.cell[g_td.sel]; }
internal void tcol_strip(uint32_t *px, int w, int h) {
    for (unsigned k = 0; k < g_td.n; k++) {
        int l = (int)k * w / (int)g_td.n, r = (int)(k + 1) * w / (int)g_td.n;
        cpick_fill(px, w, l, 0, r, h, cpick_px(g_td.cell[k]));
        if (td_choosable(k)) cpick_cell(px, w, h, l, 0, r, h, k == g_td.sel);
    }
}
internal void tcol_texts(void) {   // the slots free, the hint
    char s[SCR_TEXT];
    if (g_td.n <= g_td.avail) word_fill(s, sizeof s, "slots_taken", g_td.n, g_td.avail);
    else word_fill(s, sizeof s, "slots_short", g_td.avail, 0);
    scr_set(g_tcol.status, g_tcol.status_text, s);
    scr_label_color(g_tcol.status, g_td.n <= g_td.avail ? g_scr_look->text : k_cpick_red);
    scr_set(g_tcol.hint, g_tcol.hint_text, word(g_td.mode == TP_RAMP ? "hint_ramp" : g_td.mode == TP_EACH ? "hint_each" : "hint_flat"));
}
// what follows a change of the kind, the slots or the slot chosen: the picker begins on the slot chosen (the one
// before into the recent colours, if changed), the texts, the pictures
internal void tcol_follow(void) {
    if (g_tcol.on != g_td.sel + 1) {
        g_tcol.on = g_td.sel + 1;
        cpick_begin(&g_tcol.k);
    }
    tcol_texts();
    cpick_draw_all(&g_tcol.k);
}
internal void tcol_choose(unsigned k) {   // the slot the picker works on
    g_td.sel = k < g_td.n ? k : g_td.n - 1;
    tcol_follow();
}
internal void tcol_strip_press(float across, float down) { (void)down; tcol_choose(td_slot_at(across)); }
// a choice taken in the rows: the type follows (one colour 1 slot, a ramp 8 at least from one)
internal void tcol_changed(void) {
    int *v = g_tcol.o.v, slots = v[TCOL_SLOTS] != (int)g_td.n;   // (a row at a time)
    td_mode(v[TCOL_KIND]);
    if (v[TCOL_BLEND] != g_td.blend) g_td.blend = v[TCOL_BLEND], td_fit();
    if (slots && g_td.mode != TP_FLAT) td_count((unsigned)v[TCOL_SLOTS]);
    v[TCOL_SLOTS] = (int)g_td.n;
    tcol_judge();
    opt_rows();
    tcol_follow();
}
// a ramp's slots between its ends follow its colour
internal const struct cpick_owner k_tcol_pick = { tcol_colour, td_derive, tcol_strip, tcol_strip_press, CPICK_TEX_WIDE, "terrain palette" };

// THE LAYOUT: the rows' column; under it the slots free and the hint, the strip, the picker (as tall as four rows),
// the recent colours, Delete and OK, Cancel
internal struct opt_place tcol_layout(void) {
    struct opt_place c;
    float w = (float)g_tcol.o.w, h = (float)g_tcol.o.h, col = (float)TCOL_ROWS * g_scr_look->row + 2 * SCR_PAD;
    float below = TCOL_GAP + 2 * TCOL_LINE + TCOL_GAP + TCOL_STRIP + TCOL_GAP + cpick_picker_h() + TCOL_GAP + SCR_FIELD_H + 2 * TCOL_GAP + g_scr_look->high;
    float want = scr_px(OPT_MARGIN + OPT_HEAD_H + col + below + OPT_MARGIN), wide = scr_px(TCOL_W + 2 * OPT_MARGIN);
    c.l = scr_whole((w - wide) / 2), c.r = c.l + wide;
    c.t = scr_whole((h - want) / 2), c.b = c.t + want;
    if (c.t < 0) c.b -= c.t, c.t = 0;   // (a window too small: its top shown)
    c.o0 = c.l + scr_px(OPT_MARGIN), c.o1 = c.r - scr_px(OPT_MARGIN);
    c.ft = c.t + scr_px(OPT_MARGIN + OPT_HEAD_H), c.fb = c.ft + scr_px(col);
    return c;
}
internal void tcol_texts_hide(void) {   // under a list: the texts are drawn after the backgrounds and pictures, they would stand in it
    scr_hide(g_tcol.status), scr_hide(g_tcol.hint), scr_hide(g_tcol.del);
    cpick_hide_texts(&g_tcol.k);
}
internal void tcol_place(const struct opt_place *c) {
    float gap = scr_px(TCOL_GAP), x0 = c->o0, x1 = c->o1, y = c->fb + gap, bh = scr_px(g_scr_look->high), pad = scr_px(SCR_PAD);
    scr_put(g_tcol.status, x0 + pad, y, x1, y + scr_px(TCOL_LINE), scr_body_font());
    y += scr_px(TCOL_LINE);
    scr_put(g_tcol.hint, x0 + pad, y, x1, y + scr_px(TCOL_LINE), scr_small_font());
    y += scr_px(TCOL_LINE) + gap;
    cpick_put(&g_tcol.k, CPICK_P_OWN, x0, y, x1, y + scr_px(TCOL_STRIP));
    y += scr_px(TCOL_STRIP) + gap;
    y = cpick_place(&g_tcol.k, x0, x1, y, cpick_picker_h()) + gap;
    y = cpick_place_recent(&g_tcol.k, x0, x1, y, g_tcol.o.measure) + 2 * gap;
    float mid = scr_whole((x0 + x1) / 2), g8 = scr_px(8);
    if (g_td.type >= 0) scr_put_button(g_tcol.del, x0, y, scr_whole(x0 + (x1 - x0) / 4), y + bh, scr_btn_font());
    else scr_hide(g_tcol.del);
    opt_put_answers(mid + g8 / 2, x1, y);
    if (g_tcol.k.listed) tcol_texts_hide();
    tcol_texts();
    cpick_draw_all(&g_tcol.k);
}
internal void tcol_listed(int on) {
    g_tcol.k.listed = on;
    if (on) { g_tcol.k.drag = 0; tcol_texts_hide(); return; }
    struct opt_place c = tcol_layout();
    tcol_place(&c);
}
internal void tcol_look(void) {
    scr_set(g_tcol.o.title, g_tcol.title, word(g_td.type < 0 ? "colour_new" : "colour_edit"));
    scr_look_label(g_tcol.status, 0);
    scr_look_label(g_tcol.hint, 0);
    cpick_look(&g_tcol.k);
    scr_look_button(g_tcol.del);
}
internal int tcol_clicked(void *ev) {
    if (cpick_clicked(&g_tcol.k, ev, g_tcol.o.form)) return 1;
    if (ev != g_tcol.del_click) return 0;
    g_tcol.answer = TD_DELETE;
    opt_answer(0);
    return 1;
}
internal void tcol_update(void) {
    cpick_typed(&g_tcol.k);
    cpick_mouse(&g_tcol.k, g_tcol.o.form);
}
internal void tcol_closing(void) { g_tcol.k.drag = 0; }
internal void tcol_log(char *out, int cap) { snprintf(out, (size_t)cap, ", %u slots", g_td.n); }
internal void tcol_answered(int ok) {
    if (ok) cpick_remember(&g_tcol.k);
    td_done(ok ? TD_OK : g_tcol.answer);
}
internal int tcol_make(ee_ui_form *f, int *index) {
    if (!cpick_make(&g_tcol.k, f, index, &k_tcol_pick)) return 0;
    if (!(g_tcol.status = scr_label(f, index, "", scr_body_font(), OPT_G_MAIN))) return 0;
    if (!(g_tcol.hint = scr_label(f, index, "", scr_small_font(), OPT_G_MAIN))) return 0;
    return (g_tcol.del = opt_button(f, index, word("delete"), OPT_G_MAIN, &g_tcol.del_click)) != NULL;
}
internal const struct opt_def k_tcol = {
    .own = &k_tcol_own, .title = "colour_new", .prefix = "colour", .what = "terrain palette", .label = 0.3f, .judge = tcol_judge, .changed = tcol_changed,
    .arrange = tcol_layout, .make = tcol_make, .look = tcol_look, .place = tcol_place, .clicked = tcol_clicked, .update = tcol_update, .closing = tcol_closing,
    .log = tcol_log, .answered = tcol_answered, .listed = tcol_listed,
};

// asked for (terrain_dialog.c td_open, g_td set up): 0 not shown
internal int tcol_open_in(const struct scr_look *look) {
    if (opt_up() && opt_is_open(g_opt)) return 0;   // (another options' screen open: the editor's map options)
    g_tcol.on = 0, g_tcol.answer = TD_CANCEL;
    cpick_reset(&g_tcol.k);
    if (!opt_open(&g_tcol.o, &k_tcol, look)) return 0;
    tcol_follow();
    return 1;
}
internal int tcol_open(void) { return tcol_open_in(&k_scr_editor); }
internal void terrain_colour_install(void) {
    g_td_screen_open = tcol_open;
    g_scr_edit_rgb = cpick_edit_rgb;
}

// terraincolour [rows | set KEY VALUE | open KEY | pick N | slot K | type r|g|b|hex TEXT | square SAT VAL | hue H |
// was | recent K | look menu|editor | ok | cancel | delete]: the screen's parts as clicks and typing use them (options.c
// opt_cmd: the rows - kind 0 one colour, 1 a ramp, 2 each slot; blend 0 sRGB, 1 linear, 2 OKLab; slots 1 .. 16;
// colour_pick.c cpick_cmd: the picker); open it with palette type select / edit (terrain_palette.c)
internal void cmd_terraincolour(char *out, const char *args) {
    char what[16] = "", key[48] = "", val[64] = "";
    sscanf(args, "%15s %47s %63[^\n]", what, key, val);
    if (!opt_up() || g_opt != &g_tcol.o) { REPLY("error: the terrain colour screen is not open\n"); return; }
    if (!strcmp(what, "rows") || !what[0]) {
        opt_cmd(out, "rows", key, val);
        REPLY("%s type %d: %u of %u slots, on slot %u; ", g_td.type < 0 ? "a new" : "the", g_td.type, g_td.n, g_td.avail, g_td.sel);
        cpick_state(&g_tcol.k, out);
        for (unsigned k = 0; k < g_td.n; k++) REPLY("%s%02X%02X%02X", k ? " " : "  slots ", g_td.cell[k][0], g_td.cell[k][1], g_td.cell[k][2]);
        REPLY("\n");
        return;
    }
    if (!strcmp(what, "delete")) { tcol_clicked(g_tcol.del_click); REPLY("ok: delete\n"); return; }
    if (opt_cmd(out, what, key, val) || cpick_cmd(&g_tcol.k, out, what, key, val)) return;
    if (!strcmp(what, "slot")) { tcol_choose(td_slot_at(((float)atoi(key) + 0.5f) / (float)g_td.n)); REPLY("ok: slot %u\n", g_td.sel); return; }
    if (!strcmp(what, "look")) {
        g_tcol.o.look = !strcmp(key, "menu") ? &k_scr_menu : &k_scr_editor;
        opt_look();
        opt_place_all();
        REPLY("ok: the %s look\n", g_tcol.o.look == &k_scr_menu ? "menus'" : "editor's");
        return;
    }
    REPLY("error: terraincolour [rows | set KEY VALUE | open KEY | pick N | slot K | type r|g|b|hex TEXT | square SAT VAL | hue H | was | recent K | look menu|editor | ok | cancel | delete]\n");
}
