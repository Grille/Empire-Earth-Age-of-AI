// THE TERRAIN COLOUR SCREEN'S TYPE (`terrain_palette`, [editor]): a colour type of the map's own made or changed. The
// editor's colour list ends in an item of the mod's own, a strip of the hues round: selected (a click), the screen opens
// for a new type, the list's selection back on the item before; a double click on one of the map's own types opens it
// for that type. What is chosen there is g_td: its kind (one colour, a ramp between two, each slot its own; a ramp's
// blend: sRGB as the game's own, linear light or OKLab - tp_ramp), its slots (1 .. 16; a ramp 2 at least) and their
// colours, the slots free for it; OK makes the type (terrain_palette.c tp_type_put), Delete takes it out (td_done). The
// screen is one of the game's interface (screens/terrain_colour.c, opened through g_td_screen_open: engine/ knows no
// screen) since 2026-12-21 - a Windows dialog over the game before (the player: the last of the mod's dialogs brought
// into the game).
enum td_answer { TD_CANCEL, TD_OK, TD_DELETE };
internal struct {
    int type, item;                    // the type changed, -1 a new one; the list's item it was opened from
    int mode, blend;
    unsigned n, avail;                 // its slots; the slots it may have (free ones and its own)
    uint8_t cell[TP_TYPE_SLOTS][3];    // the slots' colours as shown
    unsigned sel;                      // the slot the picker works on
} g_td;
internal int g_td_prev = -1;           // the colour list's selection before the "new" item's
internal int (*g_td_screen_open)(void);   // screens/terrain_colour.c: 0 not shown (no memory, no screen)

// a ramp's slots between its ends anew, a single colour's one
internal void td_derive(void) {
    if (g_td.mode == TP_FLAT) g_td.n = 1;
    if (g_td.mode == TP_RAMP && g_td.n < 2) g_td.n = 2;
    if (g_td.mode == TP_RAMP) tp_ramp(g_td.cell[0], g_td.cell[g_td.n - 1], g_td.n, g_td.blend, g_td.cell);
}
// the slot the picker works on, one a click could choose: one colour's, a ramp's end nearer the one it was on, a slot
// of each its own's no further than the last
internal void td_fit(void) {
    td_derive();
    g_td.sel = g_td.mode == TP_FLAT ? 0 : g_td.mode == TP_RAMP ? (g_td.sel * 2 < g_td.n ? 0 : g_td.n - 1) : g_td.sel < g_td.n ? g_td.sel : g_td.n - 1;
}
// the count changed: new slots like the last one (a ramp keeps its last end, the picker stays on it)
internal void td_count(unsigned n) {
    unsigned had = g_td.n;
    uint8_t last[3];
    if (n < 1 || n > TP_TYPE_SLOTS || n == had) return;
    memcpy(last, g_td.cell[had - 1], 3);
    for (unsigned k = had; k < n; k++) memcpy(g_td.cell[k], last, 3);
    g_td.n = n;
    if (g_td.mode == TP_RAMP) {
        memcpy(g_td.cell[n - 1], last, 3);
        if (g_td.sel) g_td.sel = n - 1;
    }
    td_fit();
}
// the kind changed: a ramp from the first and last colour (8 slots from one), one colour the first
internal void td_mode(int mode) {
    if (mode == g_td.mode || mode < TP_FLAT || mode > TP_EACH) return;
    g_td.mode = mode;
    if (mode == TP_RAMP && g_td.n < 2) td_count(8);
    td_fit();
}
// what a click on the strip at x (0 .. 1 across it) chooses: a ramp's end nearer it, one colour's only slot
internal unsigned td_slot_at(float x) {
    unsigned k = x > 0 ? (unsigned)(x * (float)g_td.n) : 0;
    if (k >= g_td.n) k = g_td.n - 1;
    return g_td.mode == TP_FLAT ? 0 : g_td.mode == TP_RAMP ? (k * 2 < g_td.n ? 0 : g_td.n - 1) : k;
}
// a slot a click can choose (one colour's, a ramp's ends, each of each its own's): framed on the strip
internal int td_choosable(unsigned k) { return g_td.mode != TP_RAMP || k == 0 || k + 1 == g_td.n; }

// the screen answered: the type made, changed or taken out, the list's selection on it
internal void td_done(enum td_answer a) {
    int i = g_td.type, sel = g_td.item;
    if (g_log) log_locked("# terrain palette: the colour screen for %s %d: %s%s\n", i < 0 ? "a new type, from item" : "type", i < 0 ? sel : i,
                          a == TD_OK ? "OK" : a == TD_DELETE ? "delete" : "cancel",
                          a != TD_OK ? "" : g_td.mode == TP_FLAT ? ", one colour" : g_td.mode == TP_EACH ? ", each slot" :
                          (const char *[]){ ", a ramp (sRGB)", ", a ramp (linear light)", ", a ramp (OKLab)" }[g_td.blend]);
    ee_se_color_list *list = g_tp_panel ? se_terrain_get_color_list(g_tp_panel) : NULL;
    if (!list || !tp_mesh()) return;   // (the editor closed meanwhile)
    if (a == TD_OK) {
        unsigned k = i < 0 ? g_tp_types : (unsigned)i;
        uint8_t rgb[TP_TYPE_SLOTS][3];
        memcpy(rgb, g_td.cell, sizeof rgb);
        if (g_td.mode == TP_RAMP) memcpy(rgb[1], g_td.cell[g_td.n - 1], 3);   // tp_type_put's ramp: its two ends
        if (tp_type_put(k, g_td.mode, g_td.blend, g_td.n, (const uint8_t (*)[3])rgb)) se_color_list_select(list, g_tp_list_base + k, 1, 1);
    } else if (a == TD_DELETE && i >= 0 && tp_type_delete((unsigned)i))
        se_color_list_select(list, sel >= 0 && (unsigned)sel < g_tp_list_base ? (unsigned)sel : 0, 1, 1);
}

// the screen for type i (-1: a new one, its colours from the list's item sel); 1 shown
internal int td_open(int i, int sel) {
    void *mesh = tp_mesh();
    if (!mesh || !g_tp_panel) return 0;
    memset(&g_td, 0, sizeof g_td);
    g_td.type = i, g_td.item = sel;
    unsigned avail = 0;
    for (unsigned s = 0; s < TP_SLOTS; s++) avail += g_tp_free[s] && !g_tp_own[s];
    if (i >= 0) {
        const struct tp_type *t = &g_tp_type[i];
        g_td.mode = t->mode, g_td.blend = t->blend, g_td.n = t->n, g_td.avail = avail + t->n;
        for (unsigned k = 0; k < t->n; k++) memcpy(g_td.cell[k], g_tp_rgb[t->slot[k]], 3);
    } else {   // a ramp of 8 from the first and last colour of the item selected before
        g_td.mode = TP_RAMP, g_td.n = 8, g_td.avail = avail;
        uint8_t a[3] = { 96, 96, 96 }, b[3] = { 255, 255, 255 };
        ee_color_type *ct = sel >= 0 ? se_terrain_color_type_at(g_tp_panel, (unsigned)sel) : NULL;
        int own = sel >= (int)g_tp_list_base && (unsigned)(sel - (int)g_tp_list_base) < g_tp_types;
        unsigned first = own ? g_tp_type[sel - g_tp_list_base].slot[0] : ct ? color_type_get_first(ct) : TP_SLOTS;
        unsigned last = own ? g_tp_type[sel - g_tp_list_base].slot[g_tp_type[sel - g_tp_list_base].n - 1] : ct ? color_type_get_last(ct) : TP_SLOTS;
        for (int j = 0; j < 3 && first < TP_SLOTS && last < TP_SLOTS; j++)
            a[j] = (uint8_t)(mesh_color(mesh, first)[j] * 255.0f + 0.5f), b[j] = (uint8_t)(mesh_color(mesh, last)[j] * 255.0f + 0.5f);
        memcpy(g_td.cell[0], a, 3), memcpy(g_td.cell[7], b, 3);
    }
    td_fit();
    int shown = g_td_screen_open && g_td_screen_open();
    if (!shown && g_log) log_locked("# terrain palette: the colour screen for %s %d NOT shown\n", i < 0 ? "a new type, from item" : "type", i < 0 ? sel : i);
    return shown;
}

// the colour list's selection: the last item (the mod's "new" one) opens the screen for a new type
internal uint32_t __thiscall hook_td_change(eeuie_terrain_color_change *ev, ee_ui_form *form, uint32_t arg) {
    uint32_t r = eeuie_terrain_color_change_execute(ev, form, arg);
    ee_se_color_list *list = g_tp_panel ? se_terrain_get_color_list(g_tp_panel) : NULL;
    if (!list) return r;
    int sel = se_color_list_get_selected(list);
    if (sel != (int)(g_tp_list_base + g_tp_types)) { g_td_prev = sel; return r; }
    int prev = g_td_prev >= 0 && g_td_prev < sel ? g_td_prev : 0;
    se_color_list_select(list, (unsigned)prev, 1, 0);
    td_open(-1, prev);
    return r;
}

// a double click on one of the map's own types opens the screen for it
internal int __thiscall hook_td_double(ee_se_color_list *list) {
    int r = se_color_list_mouse_l_button_double_pressed(list);
    int sel = se_color_list_get_selected(list);
    if (g_tp_panel && list == se_terrain_get_color_list(g_tp_panel) && sel >= (int)g_tp_list_base && sel < (int)(g_tp_list_base + g_tp_types))
        td_open(sel - (int)g_tp_list_base, sel);
    return r;
}

internal int terrain_dialog_install(void) {
    return patch_terrain_color_change(hook_td_change) + patch_se_color_list_double_click(hook_td_double);
}
