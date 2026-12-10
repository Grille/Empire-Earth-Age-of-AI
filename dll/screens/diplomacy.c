// THE DIPLOMACY SCREEN OF THE MOD'S OWN (the player 2026-12-10: the game's is "primitive, and not usable for the
// features id like" - a full redesign in the game's look: what each AI thinks of you, vassals and lords, who is allied
// with whom, a chat with each player that the language model answers, and treaties built of items added and removed:
// tribute and trade, an alliance, a war declared on someone, a betrayal asked for). [general] diplomacy_screen: the
// top bar's Diplomacy button opens it in place of the game's form 27 (EEUIEMGDisplayDiplomacy's execute, by its
// vtable slot); else the game's, as before. Built in steps; this is the first: the form itself - one of the mod's own,
// made in code as the game makes its message boxes (ui_form_new: no row of the UI database), the game's gold panel,
// its title and Close, Escape. Not modal: pushed on the UI's thread as the game pushes its own screens (a multiplayer
// game goes on). Made the first time it opens and kept (the UI may still hold it); its controls in the window's
// pixels (a form made in code scales itself: THE SCALE below), placed anew when it opens at another window size.
#define DS_LEFT 0.1f   // its place: fractions of the window
#define DS_RIGHT 0.9f
#define DS_TOP 0.08f
#define DS_BOTTOM 0.92f
#define DS_CONTROLS 64   // its control slots

internal struct {
    ee_ui_form *form;
    ee_ui_control *title, *close;
    int w, h;            // the window's size its controls were placed for
    unsigned opened;     // times shown
} g_ds;
internal void *g_ds_close_vt[UI_EVENT_SLOTS], *g_ds_escape_vt[UI_EVENT_SLOTS];

// THE SCALE, as the game's own screens have theirs: designed for 1024 x 768 (dbuiforms' size of the diplomacy screen
// and the menus), everything - texts, margins, the buttons' bevels, the gold panel's frame - grown with the window's
// height (the player 2026-12-10: at the window's own pixels "the windows and button borders are way to thin and small")
#define DS_DESIGN_H 768.0f
internal float ds_scale(void) { return (float)window_get_height(game_window()) / DS_DESIGN_H; }
internal float ds_px(float design) { return design * ds_scale(); }
internal unsigned long ds_font_px(float design) { return (unsigned long)(ds_px(design) + 0.5f); }

// the label's and the button's text: the dialogs' black (their message, ui.dialog_tint's panel under it)
internal void ds_text_black(ee_ui_label_text *t) {
    if (!t) return;
    ui_label_text_set_r(t, 0); ui_label_text_set_g(t, 0); ui_label_text_set_b(t, 0);
    ui_label_text_set_transparent(t, 1);
}

// Close and Escape: the screen down, when it is the top one (a box of the game's over it stays)
internal void ds_close(void) {
    if (g_ds.form && ui_current_form(ui_manager()) == g_ds.form) ui_form_hide_top();
}
internal uint32_t __thiscall ds_on_close(void *ev, ee_ui_form *form, uint32_t arg) { (void)ev; (void)form; (void)arg; ds_close(); return 0; }

// its controls placed for the window as it is, the scale's sizes: the title at the top, Close at the bottom right
internal void ds_place(void) {
    ee_window *win = game_window();
    int w = (int)window_get_width(win), h = (int)window_get_height(win);
    if (w == g_ds.w && h == g_ds.h) return;
    g_ds.w = w, g_ds.h = h;
    // the panel's texture by the scale: designed at the window's width over the scale, 768 high
    ui_form_set_design_size(g_ds.form, (int)((float)w / ds_scale() + 0.5f), (int)DS_DESIGN_H);
    float l = DS_LEFT * (float)w, r = DS_RIGHT * (float)w, t = DS_TOP * (float)h, b = DS_BOTTOM * (float)h, m = ds_px(28);
    float tr[4] = { t + m + ds_px(50), l + m, r - m, t + m };   // GERectangle: bottom, left, right, top
    float cr[4] = { b - m, r - m - ds_px(180), r - m, b - m - ds_px(42) };
    unsigned long bevel = ds_font_px(2) ? ds_font_px(2) : 1;   // the game's buttons' 2 at 1024 x 768
    if (g_ds.title) {
        ui_control_set_rectangle(g_ds.title, tr);
        ui_control_change_font(g_ds.title, ui_font_title(ds_font_px(42)));
    }
    if (g_ds.close) {
        ui_control_set_rectangle(g_ds.close, cr);
        ui_control_set_border(g_ds.close, bevel);
        ui_control_change_font(g_ds.close, ui_font_numbers(ds_font_px(26)));
    }
}

// the form made (once): 0 no memory
internal int ds_make(void) {
    if (g_ds.form) return 1;
    ee_ui_form *f = ui_form_new(0, DS_CONTROLS);
    if (!f) return 0;
    ui_form_place(f, DS_LEFT, DS_RIGHT, DS_TOP, DS_BOTTOM);
    if (!ui_form_gold_panel(f)) return 0;
    int index = 0;
    float none[4] = { 1, 0, 1, 0 };   // placed by ds_place
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, word("diplomacy"));
    ee_ui_control *title = text_label_new(1, w, ui_font_title(ds_font_px(42)), none, f, &index);
    wstring_free(w);
    if (!title) return 0;
    ds_text_black(ui_label_get_text((ee_ui_label *)title));
    ui_form_put(f, title);
    ee_ui_control *close = button_new(2, NULL, NULL, NULL, none, f, (unsigned long)index++, 1);
    void *ev = close ? ui_event_own(g_ds_close_vt, (void *)ds_on_close) : NULL;
    if (!ev) return 0;
    wstring_init_text(w, word("close"));
    button_set_text(close, w, ui_font_numbers(ds_font_px(26)));
    wstring_free(w);
    ds_text_black(ui_button_get_text((ee_ui_button *)close));
    static float brown[3] = { 0.61f, 0.46f, 0 };   // the message boxes' buttons' text under the mouse
    ui_button_set_focused_text_color((ee_ui_button *)close, brown);
    ui_button_on_click(close, ev);
    action_release(ev);   // the button keeps its own reference
    ui_form_put(f, close);
    void *esc = ui_event_own(g_ds_escape_vt, (void *)ds_on_close);
    if (esc) { ui_form_add_press_hotkey(f, 0x01, esc); action_release(esc); }   // DIK_ESCAPE
    g_ds.form = f, g_ds.title = title, g_ds.close = close;
    g_ds.w = g_ds.h = 0;
    if (g_log) log_locked("# diplomacy screen: made (form %p, %d controls)\n", (void *)f, index);
    return 1;
}

// shown (the button's, the pipe's): 0 not made (no memory - the caller opens the game's instead)
internal int ds_open(void) {
    if (!ds_make()) {
        if (g_log) log_locked("# diplomacy screen: NOT made (no memory)\n");
        return 0;
    }
    ds_place();
    ui_form_show(g_ds.form);
    g_ds.opened++;
    return 1;
}

// the top bar's Diplomacy button: the mod's screen with the setting, else the game's (form 27). The game opens it
// only with a local player - so does the mod
internal uint32_t __thiscall hook_ds_button(eeuiemg_display_diplomacy *ev, ee_ui_form *form, uint32_t arg) {
    if (!g_set.diplomacy_screen || !local_player() || !ds_open()) return eeuiemg_display_diplomacy_execute(ev, form, arg);
    return 0;
}

internal void diplomacy_screen_install(void) {
    int ok = patch_diplomacy_button(hook_ds_button);
    if (g_log) fprintf(g_log, "# diplomacy screen: the mod's %s, the Diplomacy button %s\n", g_set.diplomacy_screen ? "on" : "off (the game's)",
                       ok ? "hooked" : "NOT hooked - the exe differs");
}

// dscreen [close | game]: the mod's diplomacy screen shown (whatever the setting) or closed, or the game's shown - a test's way to it without the
// mouse; its state
internal void cmd_dscreen(char *out, const char *args) {
    if (!strncmp(args, "close", 5)) { ds_close(); REPLY("ok: closed (if it was the top)\n"); return; }
    if (!local_player()) { REPLY("error: no local player (not in a game)\n"); return; }
    if (!strncmp(args, "game", 4)) {   // the game's own (form 27), to compare
        ee_ui_form *g = ui_form(FORM_DIPLOMACY);
        if (g) ui_form_show(g);
        REPLY(g ? "ok: the game's shown (form %p)\n" : "error: the game's not found\n", (void *)g);
        return;
    }
    if (!ds_open()) { REPLY("error: not made (no memory)\n"); return; }
    REPLY("ok: shown (form %p, opened %u times, placed for %dx%d)\n", (void *)g_ds.form, g_ds.opened, g_ds.w, g_ds.h);
}
