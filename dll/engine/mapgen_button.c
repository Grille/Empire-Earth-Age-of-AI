// THE AGE OF AI MAP'S OPTIONS BUTTON on the game setup screen (the player 2026-11-25: "naming the option age of ai,
// with an options button appearing beside it when selected"; step 3 of the plan he agreed to). The setup screen (form
// 26, the lobby's too) is built from the UI database; its code reaches its controls by their index in the form's
// array of them (UIForm.controls, as long as the database makes it), and the form draws what is in a second array
// (controls_drawn) and finds the control under the mouse in its groups. So the button gets a slot of its own: both
// arrays one longer (ui_form_grow), the button at the new end - beyond every index the game's code knows -, with the
// map type list's id (the form finds a control's group by it) and in the list's group. Low-Level Engine.dll's
// UIButton without pictures, as the screen's own Start and Cancel (theirs are none either: a bevel of 2 and a
// background): the Cancel button's bevel and background, the word map_options_button in the lists' font (their text
// box's - the Cancel button's is larger) and yellow. Made the first time the screen is
// brought up to date with the list's event there (setup_screen_refresh: from then on the list has it; the form is
// kept, it has the button from then on). It takes the right part of the list's place: with the mod's type chosen the
// list - and its text box, which keeps its own width when the list's changes - gives up MB_WIDTH of its width (the
// form's coordinates) and the button shows there, else the list has its whole width back and the button is hidden -
// set when the screen is brought up to date, set up (its single-player, host and client activations) and when the
// map type or the game type changes. On a PC that joined a multiplayer game it stays hidden: the host's options are
// that game's (its Start sends them to every PC: mapgen.c hook_lobby_check), the host has the button. Its click opens
// the options' screen (mapgen_ask.c) for the setup's map size and players - with an example seed: the game draws
// its own when it starts, unless the options' "play this map" is ticked (mapgen.c g_mg_keep; in multiplayer it goes
// with the host's options).
// THE GAME VARIANT'S, the same beside the list of variants (the player 2026-12-19: "an age of ai option for game
// variant, wich also has an options butten"): shown with the mod's variant chosen (game_rules.c), its click opens the
// rules' screen (screens/rule_options.c).
#define MB_WIDTH 80.0f   // the button's width, in the form's coordinates (the list: 210)
#define MB_GAP 4.0f
#define MB_TAKE_WIDTH 130.0f   // a joined PC's: "Take the host's settings" (mp_settings.c)
struct mb_one { ee_ui_control *list, *button; float right; };   // a list, the button in its place, the list's own right edge
internal struct {
    ee_ui_form *form;
    struct mb_one map, rules;
    int joined;          // the screen set up for a multiplayer game this PC joined
    int label;           // the button's text now: 0 the map options, 1 the host's settings (a joined PC's)
    void *font;          // its font (the lists')
} g_mb;
// a single-player setup just opened, its first refresh not yet asked for: hook_mb_options asks for it (the server's
// thread), hook_mb_refresh ends the wait (the interface's)
internal volatile LONG g_mb_early;
internal void *g_mb_vt[UI_EVENT_SLOTS], *g_mb_rules_vt[UI_EVENT_SLOTS];
internal void (*g_game_rules_open)(void);   // the rules' screen (rule_options_install: engine/ knows no screen)

// the setup screen's map type: the mod's chosen in its list
internal int mb_ours(ee_ui_control *list) {
    unsigned i = ui_combo_box_get_current_selection((ui_combo_box *)list);
    return i < map_types_count() && mapgen_is_ours(map_type_name_text(map_types_at(i)));
}

// The list and the button kept are still the form's controls. The game builds its forms anew (another resolution: the
// editor's, its uiscale) and a new setup screen can come at the address the old one had: the list and the button kept
// were freed with it, and the click on Random Map's skirmish set the list's width through a freed text box (the
// player's game, 2026-11-27: "ee died after i clicked on the random map skirmish button", a jump to garbage under
// mb_update). Then they are forgotten - the screen's next refresh makes the button for the new form (hook_mb_refresh).
internal int mb_still(ee_ui_form *form) {
    if (!g_mb.map.button || setup_screen_map_list(form) != g_mb.map.list) return 0;
    for (unsigned i = 0, n = ui_form_control_count(form); i < n; i++)
        if (ui_form_control_at(form, i) == g_mb.map.button) return 1;
    return 0;
}
// a list at its whole width, or (on) with its button of that width beside it
internal void mb_one_set(struct mb_one *o, int on, float width) {
    ee_ui_control *list = o->list;
    if (!list || !o->button) return;
    float right = on ? o->right - width - MB_GAP : o->right, d = right - ui_control_get_right(list);
    ee_ui_control *box = ui_combo_box_get_text_box((ui_combo_box *)list);
    if (d != 0 && box) {   // the box first: the list's SetLocation puts the box at its corner and its arrow after the box
        float r[4] = { ui_control_get_bottom(box), ui_control_get_left(box), ui_control_get_right(box) + d, ui_control_get_top(box) };
        ui_control_set_rectangle(box, r);
    }
    if (d != 0) {
        float r[4] = { ui_control_get_bottom(list), ui_control_get_left(list), right, ui_control_get_top(list) };
        ui_control_set_rectangle(list, r);
    }
    ui_control_set_display_mode(o->button, on ? 1 : 0);
    if (on) ui_control_set_dirty(o->button, 1);   // drawn (made shown: its display mode alone changed nothing)
}
// the list's width and the button by what is chosen (the list hidden - a scenario's or a saved game's setup -, a
// multiplayer game this PC joined: the list whole, no button)
internal void mb_update(ee_ui_form *form) {
    if (!form || form != g_mb.form || !g_mb.map.list || !g_mb.map.button) return;
    if (!mb_still(form)) {
        if (g_log) log_locked("# mapgen: the setup screen made anew at %p - its options buttons made again at its refresh\n", (void *)form);
        g_mb.form = NULL;
        memset(&g_mb.map, 0, sizeof g_mb.map);
        memset(&g_mb.rules, 0, sizeof g_mb.rules);
        return;
    }
    ee_ui_control *list = g_mb.map.list;
    // (a joined PC: the button takes the host's settings while they differ from its own - mp_settings.c; wider, its
    // own text)
    int take = g_mb.joined && g_mps.offer, on = take || (!g_mb.joined && ui_control_get_mode_now(list) && mb_ours(list));
    float width = take ? MB_TAKE_WIDTH : MB_WIDTH;
    if (take != g_mb.label) {
        __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
        wstring_init_text(w, word(take ? "mp_take_button" : "map_options_button"));
        button_set_text(g_mb.map.button, w, g_mb.font);
        wstring_free(w);
        float br[4] = { ui_control_get_bottom(g_mb.map.button), g_mb.map.right - width, g_mb.map.right, ui_control_get_top(g_mb.map.button) };
        ui_control_set_rectangle(g_mb.map.button, br);
        g_mb.label = take;
    }
    mb_one_set(&g_mb.map, on, width);
    list = g_mb.rules.list;
    if (list) mb_one_set(&g_mb.rules, !g_mb.joined && ui_control_get_mode_now(list) && game_rules_variant() && setup_get_variant(setup_lobby_at()) == game_rules_variant(), MB_WIDTH);
}

// its click: the options for the setup's map (its size, its players: the slots of a human - a network one's too - or
// a computer)
internal uint32_t __thiscall mb_click(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    if (g_mb.label) { mps_take(); return 0; }   // (a joined PC's: the host's settings into its ini - mp_settings.c)
    ee_setup *s = setup_lobby_at();
    int np = setup_player_count(s);
    uint32_t seed = os_ticks() % 1000000u;   // an example: the game draws its own at the start
    mapgen_setup_ask(map_scale_tiles(setup_get_map_scale(s)), np > 0 ? np : 1, seed, setup_reveal_map(s));
    return 0;
}

internal uint32_t __thiscall mb_rules_click(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    if (g_game_rules_open) g_game_rules_open();
    return 0;
}

// a list's button made for the screen (once: the form keeps it), in the list's place; what: the log's name of it
internal void mb_make(ee_ui_form *form, ee_ui_control *list, struct mb_one *o, void **vt, void *on_click, const char *what) {
    ee_ui_control *cancel = setup_screen_cancel(form);
    ee_ui_button *c = (ee_ui_button *)cancel;
    float rect[4] = { ui_control_get_bottom(list), ui_control_get_right(list) - MB_WIDTH, ui_control_get_right(list), ui_control_get_top(list) };
    int group = ui_form_group_of(form, list);
    if (group < 0) { if (g_log) log_line("# mapgen: the setup screen's %s list in none of its form's groups - no options button\n", what); return; }
    ee_ui_control *b = button_new(ui_control_get_id(list), NULL, NULL, NULL, rect, form, ui_form_control_count(form), cancel ? ui_control_get_border(cancel) : 2);
    void *ev = b ? ui_event_own(vt, on_click) : NULL;
    if (!b || !ev || ui_form_grow(form, b) < 0) { if (g_log) log_line("# mapgen: the setup screen's %s options button not made (no memory)\n", what); return; }
    float color[3] = { 0, 0, 0 }, opacity = 1.0f;
    if (cancel) ui_control_bg(cancel, color, &opacity);
    ui_control_set_bg_color(b, color);
    ui_control_set_bg_opacity(b, opacity);
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, word("map_options_button"));
    // the lists' font (their text box's: smaller than the Cancel button's), else the Cancel button's
    ee_ui_control *box = ui_combo_box_get_text_box((ui_combo_box *)list);
    ee_ui_label_text *t = box && !strcmp(rtti_name(box), "UITextLabel@@") ? ui_text_label_get_text((ui_text_label *)box) : NULL;
    if (!t && c) t = ui_button_get_text(c);
    g_mb.font = t ? ui_label_text_get_font(t) : ui_get_font_label();
    button_set_text(b, w, g_mb.font);
    wstring_free(w);
    ee_ui_label_text *bt = ui_button_get_text((ee_ui_button *)b);
    if (bt) {   // the lists' yellow
        ui_label_text_set_r(bt, 0.99607843f); ui_label_text_set_g(bt, 0.96862745f); ui_label_text_set_b(bt, 0.1254902f);
        ui_label_text_set_transparent(bt, 1);
    }
    ui_button_on_click(b, ev);
    action_release(ev);   // the button keeps its own reference
    ui_form_add_control(form, b, (unsigned long)group);
    *o = (struct mb_one){ .list = list, .button = b, .right = ui_control_get_right(list) };
    if (g_log) log_locked("# mapgen: the setup screen's options button made (form %p, the %s list %u in group %d, %.0f .. %.0f, %s)\n", (void *)form, what,
                          ui_control_get_index(list), group, ui_control_get_left(list), o->right,
                          !c ? "no Cancel button found: a bevel of 2 on black" : t && t != ui_button_get_text(c) ? "the lists' font" : "the Cancel button's font");
}

// the screen brought up to date (setup_functions.setup_screen_refresh, after the game's own): the button made (the
// first time: the list has its event only from there on, on the PC that serves the game) and set
internal void __cdecl hook_mb_refresh(void) {
    os_atomic_xchg(&g_mb_early, 0);
    setup_screen_refresh();
    sr_refreshed();   // (a single-player setup just opened: the last one's players - setup_rows.c)
    mps_lobby_tick();   // (a multiplayer lobby: this PC's fingerprint - mp_settings.c)
    ee_ui_form *form = ui_form(FORM_SETUP);
    ee_ui_control *list = form ? setup_screen_map_list(form) : NULL;
    if (!list) return;
    if (form != g_mb.form || list != g_mb.map.list || !mb_still(form)) {   // (a form made anew where the old was)
        g_mb.form = form, g_mb.label = 0;
        memset(&g_mb.map, 0, sizeof g_mb.map);
        memset(&g_mb.rules, 0, sizeof g_mb.rules);
        mb_make(form, list, &g_mb.map, g_mb_vt, (void *)mb_click, "map type");
        ee_ui_control *variants = game_rules_variant() ? setup_screen_variant_list(form) : NULL;
        if (variants) mb_make(form, variants, &g_mb.rules, g_mb_rules_vt, (void *)mb_rules_click, "game variant");
    }
    mb_update(form);
}
// the screen set up for a single-player game, a multiplayer game's host, one who joined: which it is known before
// the game's own setting up (it refreshes the screen), the button set after it; an earlier lobby's options from its
// host forgotten, and the fingerprints of its PCs (mp_settings.c: a multiplayer lobby's own sent from here on)
internal uint32_t __thiscall hook_mb_sp(eeuiele_activate_single_player *ev, ee_ui_form *form, uint32_t arg) {
    g_mb.joined = 0;
    mapgen_host_forget(), game_rules_host_forget();
    mps_lobby_begin(0);
    sr_open(1);   // (its 16 rows - setup_rows.c)
    uint32_t r = eeuiele_activate_single_player_execute(ev, form, arg);
    mb_update(form);
    // the screen filled now: the player is seated already, but the game brings the screen up to date only when its
    // server's lobby message says so, with the server's second communications tick - 600 ms of labels without their
    // lists and rows (the player 2026-12-18: "it takes a second or two for the controls to appear"). Asked for
    // as soon as the game's options are there (hook_mb_options), the game's own refresh still follows
    ee_server *sv = game_server();
    if (sv && net_hosting() && server_get_seated(sv)) os_atomic_xchg(&g_mb_early, 1);
    return r;
}
// the game's options put into the setup screen's controls (posted to the interface's thread, the full options message
// on the server's): a single-player setup's first refresh posted right behind them, as the lobby's message posts it
// (a refresh posted at the click showed the screen before the options: the lists' texts filled in and checkboxes
// hidden a quarter of a second later, the player 2026-12-18)
internal void __thiscall hook_mb_options(ee_ui *ui) {
    ui_post_setup_options(ui);
    if (os_atomic_xchg(&g_mb_early, 0)) ui_post_setup_refresh(ui);
}
internal uint32_t __thiscall hook_mb_host(eeuiele_activate_multi_player_server *ev, ee_ui_form *form, uint32_t arg) {
    g_mb.joined = 0;
    mapgen_host_forget(), game_rules_host_forget();
    mps_lobby_begin(1);
    sr_open(0);
    uint32_t r = eeuiele_activate_multi_player_server_execute(ev, form, arg);
    mb_update(form);
    mps_lobby_tick();
    return r;
}
internal uint32_t __thiscall hook_mb_client(eeuiele_activate_multi_player_client *ev, ee_ui_form *form, uint32_t arg) {
    g_mb.joined = 1;
    mapgen_host_forget(), game_rules_host_forget();
    mps_lobby_begin(1);
    sr_open(0);
    uint32_t r = eeuiele_activate_multi_player_client_execute(ev, form, arg);
    mb_update(form);
    mps_lobby_tick();
    return r;
}
internal uint32_t __thiscall hook_mb_type(eeuiele_game_map_type *ev, ee_ui_form *form, uint32_t arg) {
    uint32_t r = eeuiele_game_map_type_execute(ev, form, arg);
    mb_update(form);
    return r;
}
internal uint32_t __thiscall hook_mb_game_type(eeuiele_game_type *ev, ee_ui_form *form, uint32_t arg) {
    uint32_t r = eeuiele_game_type_execute(ev, form, arg);
    mb_update(form);
    return r;
}
internal uint32_t __thiscall hook_mb_variant(eeuiele_game_variant *ev, ee_ui_form *form, uint32_t arg) {
    uint32_t r = eeuiele_game_variant_execute(ev, form, arg);
    mb_update(form);
    return r;
}
internal void mapgen_button_install(void) {
    int of = 0, calls = patch_setup_screen_refresh(hook_mb_refresh, &of);
    int n = patch_le_activate_sp(hook_mb_sp) + patch_le_activate_host(hook_mb_host) + patch_le_activate_client(hook_mb_client)
            + patch_le_map_type(hook_mb_type) + patch_le_game_type(hook_mb_game_type) + patch_le_variant(hook_mb_variant)
            + patch_full_options_posted(hook_mb_options);
    if (g_log) fprintf(g_log, "# mapgen: the setup screen's options button - the screen's refresh %d/%d calls, %d of 7 events hooked%s\n", calls, of, n,
                       n == 7 && calls == of && of ? "" : " - FAILED: the exe differs");
}

// the setup screen's options button clicked (its event fired as a click fires it): the pipe's mapoptions without a word
// (screens/map_options.c)
internal void mb_fire(char *out, const ee_ui_control *b, const char *other) {
    if (!b) { REPLY("error: no options button (the setup screen not brought up yet)\n"); return; }
    if (!ui_control_get_mode_now(b)) { REPLY("error: the options button is hidden (another %s, a multiplayer game joined)\n", other); return; }
    ui_control_fire_click((ee_ui_control *)b);
    REPLY("ok: the options button's click fired\n");
}
internal void cmd_mapbutton(char *out) { mb_fire(out, g_mb.map.button, "map type"); }
internal void cmd_rulebutton(char *out) { mb_fire(out, g_mb.rules.button, "game variant"); }   // ... the variant's: ruleoptions (screens/rule_options.c)

// mapkeep <seed>: the next Age of AI random map from that seed, as the options' "play this map" with it as its preview's
// (mapgen.c g_mg_keep) - a multiplayer test host's lobby without the screen (it goes with the host's options)
internal void cmd_mapkeep(char *out, const char *args) {
    unsigned seed;
    if (sscanf(args, "%u", &seed) != 1) { REPLY("error: mapkeep <seed>\n"); return; }
    g_mg_keep.on = 1;
    g_mg_keep.seed = seed;
    REPLY("ok: the next Age of AI map from seed %u\n", seed);
}
// the host's settings offered or no longer (mp_settings.c): the button shown or hidden at once
internal void mb_offer_changed(void) { mb_update(ui_form(FORM_SETUP)); }
