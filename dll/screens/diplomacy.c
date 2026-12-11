// THE DIPLOMACY SCREEN OF THE MOD'S OWN (the player 2026-12-10: the game's is "primitive, and not usable for the
// features id like" - a full redesign in the game's look: what each AI thinks of you, vassals and lords, who is allied
// with whom, a chat with each player that the language model answers, and treaties built of items added and removed:
// tribute and trade, an alliance, a war declared on someone, a betrayal asked for). [general] diplomacy_screen: the
// top bar's Diplomacy button opens it in place of the game's form 27 (EEUIEMGDisplayDiplomacy's execute, by its
// vtable slot); else the game's, as before. Built in steps. The form itself (step 1): one of the mod's own, made in
// code as the game makes its message boxes (ui_form_new: no row of the UI database), the game's gold panel, its title
// and Close, Escape. Not modal: pushed on the UI's thread as the game pushes its own screens (a multiplayer game goes
// on). Made the first time it opens and kept (the UI may still hold it) - from game to game: the rows follow the
// game's players; its controls in the window's pixels (a form made in code scales itself: THE SCALE below), placed
// anew when it opens at another window size.
// THE PLAYERS (step 2): a row for every other player - a bullet in its colour, its name, the relation (allied, neutral,
// at war: game/neutral.c's; a stance is one way - when yours and its differ, both), an AI's opinion of you in words and
// number, or Defeated. A click on a row selects the player (the row framed as a button is): the right side tells who it is - its
// civilization, a lord or vassal, its opinion of you, the two stances when they differ - and whom it is allied with, neutral towards, at war with (its
// own stances: who is allied with whom). Read from the game and the mod's diplomacy twice a second, by the form's
// update event (every frame of the UI while the screen is shown, on the UI's thread): only a text that changed is set.
#define DS_LEFT 0.1f   // its place: fractions of the window
#define DS_RIGHT 0.9f
#define DS_TOP 0.08f
#define DS_BOTTOM 0.92f
#define DS_CONTROLS 160   // its control slots
#define DS_ROWS 15        // the players' rows: every player but the world and you
#define DS_DETAILS 8      // the selected player's lines
#define DS_REFRESH_MS 500
enum { DS_BULLET, DS_NAME, DS_RELATION, DS_OPINION, DS_COLS };
#define DS_TEXT 256

internal struct {
    ee_ui_form *form;
    ee_ui_control *title, *close;
    ee_ui_control *head[DS_COLS];   // the columns' titles (the bullet's none)
    struct {
        ee_ui_control *button, *cell[DS_COLS];
        void *click;                // its click's event: which row was clicked
        int player;                 // the player it shows (0: none - shrunk to nothing)
        char text[DS_COLS][DS_TEXT];
    } row[DS_ROWS];
    ee_ui_control *det[DS_DETAILS];
    char det_text[DS_DETAILS][DS_TEXT];
    int rows;            // rows in use, as placed
    int sel;             // the player selected (0: none)
    int sel_placed;      // ... as the rows' frames show it
    int det_placed;      // the details' lines with a text, as placed (bit by line; -1: to be placed)
    int w, h;            // the window's size its controls were placed for
    unsigned opened;     // times shown
    uint32_t refreshed;  // os_ticks of the last refresh (0: at the next frame)
} g_ds;
internal void *g_ds_close_vt[UI_EVENT_SLOTS], *g_ds_escape_vt[UI_EVENT_SLOTS], *g_ds_row_vt[UI_EVENT_SLOTS], *g_ds_update_vt[UI_EVENT_SLOTS];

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

// THE LAYOUT, in the design's pixels (THE SCALE): the list from the left margin - its columns' left edges and the
// list's right one -, rows of DS_ROW_H; the details right of it
#define DS_MARGIN 28
#define DS_ROW_H 34
#define DS_LIST_W 570
#define DS_DET_X 610
internal const float k_ds_col_x[DS_COLS + 1] = { 4, 26, 256, 430, DS_LIST_W };
// a GERectangle (bottom, left, right, top) in the window's pixels
internal void ds_rect(float *rc, float left, float top, float right, float bottom) { rc[0] = bottom, rc[1] = left, rc[2] = right, rc[3] = top; }
internal const float k_ds_none[4] = { 1, 0, 1, 0 };   // a row not in use: shrunk to the corner's pixel

internal ee_font *ds_body_font(void) { return ui_font_numbers(ds_font_px(19)); }
internal ee_font *ds_head_font(void) { return ui_font_title(ds_font_px(19)); }
internal ee_font *ds_name_font(void) { return ui_font_title(ds_font_px(30)); }

// the rows and their frames: the selected one's a button's bevel, the others none
internal void ds_place_rows(void) {
    float l = DS_LEFT * (float)g_ds.w, t = DS_TOP * (float)g_ds.h, x0 = l + ds_px(DS_MARGIN), y0 = t + ds_px(DS_MARGIN + 70 + 32);
    unsigned long bevel = ds_font_px(2) ? ds_font_px(2) : 1;
    for (int i = 0; i < DS_ROWS; i++) {
        float rc[4], y = y0 + ds_px(DS_ROW_H) * (float)i;
        int on = i < g_ds.rows;
        if (!g_ds.row[i].button) continue;
        ds_rect(rc, x0, y, x0 + ds_px(DS_LIST_W), y + ds_px(DS_ROW_H - 4));
        ui_control_set_rectangle(g_ds.row[i].button, on ? rc : (float *)k_ds_none);
        ui_control_set_border(g_ds.row[i].button, on && g_ds.row[i].player == g_ds.sel ? bevel : 0);
        for (int c = 0; c < DS_COLS; c++) {
            if (!g_ds.row[i].cell[c]) continue;
            ds_rect(rc, x0 + ds_px(k_ds_col_x[c]), y + ds_px(4), x0 + ds_px(k_ds_col_x[c + 1]) - ds_px(4), y + ds_px(DS_ROW_H - 4));
            ui_control_set_rectangle(g_ds.row[i].cell[c], on ? rc : (float *)k_ds_none);
            ui_control_change_font(g_ds.row[i].cell[c], ds_body_font());
        }
    }
    g_ds.sel_placed = g_ds.sel;
}

// its controls placed for the window as it is, the scale's sizes: the title at the top, Close at the bottom right, the
// list and the details between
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
    float x0 = l + m, hy = t + m + ds_px(70), rc[4];
    for (int c = 0; c < DS_COLS; c++) {
        if (!g_ds.head[c]) continue;
        ds_rect(rc, x0 + ds_px(k_ds_col_x[c]), hy, x0 + ds_px(k_ds_col_x[c + 1]) - ds_px(4), hy + ds_px(28));
        ui_control_set_rectangle(g_ds.head[c], rc);
        ui_control_change_font(g_ds.head[c], ds_head_font());
    }
    for (int i = 0; i < DS_DETAILS; i++)
        if (g_ds.det[i]) ui_control_change_font(g_ds.det[i], i == 0 ? ds_name_font() : ds_body_font());
    g_ds.det_placed = -1;
    ds_place_rows();
}

// the details' lines one below the other from the columns' titles' height, an empty one left out (a player without
// a civilization, a lord, an opinion): placed when which of them are empty changed
internal void ds_place_details(void) {
    int shown = 0;
    for (int i = 0; i < DS_DETAILS; i++) if (g_ds.det_text[i][0]) shown |= 1 << i;
    if (shown == g_ds.det_placed) return;
    g_ds.det_placed = shown;
    float l = DS_LEFT * (float)g_ds.w, r = DS_RIGHT * (float)g_ds.w, t = DS_TOP * (float)g_ds.h, m = ds_px(DS_MARGIN);
    float dx = l + m + ds_px(DS_DET_X), dy = t + m + ds_px(70), rc[4];
    for (int i = 0; i < DS_DETAILS; i++) {
        if (!g_ds.det[i]) continue;
        if (!(shown >> i & 1)) { ui_control_set_rectangle(g_ds.det[i], (float *)k_ds_none); continue; }
        float hh = ds_px(i == 0 ? 40 : 30);   // the name in a larger font
        ds_rect(rc, dx, dy, r - m, dy + hh);
        ui_control_set_rectangle(g_ds.det[i], rc);
        dy += hh + ds_px(i == 0 || i == 4 ? 14 : 4);   // a gap after the name and before the lists
    }
}

// a label's text set when it changed (cache: its last, DS_TEXT)
internal void ds_set(ee_ui_control *label, char *cache, const char *text) {
    if (!label || !strcmp(cache, text)) return;
    os_strcpyn(cache, text, DS_TEXT);
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    text_label_set_text(label, w);
    wstring_free(w);
}

internal const char *ds_relation_word(int rel) { return word(rel == REL_ALLIED ? "allied" : rel == REL_NEUTRAL ? "neutral" : "at_war"); }
// you and player j: one word when both stand alike (the usual: a treaty makes it mutual), else yours / its - a stance
// is one way in the game
internal void ds_relation(char *out, size_t cap, int me, int j) {
    out[0] = 0;
    if (!me) return;
    int a = relation_of(me, j), b = relation_of(j, me);
    if (a == b) snprintf(out, cap, "%s", ds_relation_word(a));
    else snprintf(out, cap, "%s / %s", ds_relation_word(a), ds_relation_word(b));
}
// an AI's opinion of player me in words and number ("friendly (+32)"); "" for a human (no opinion kept)
internal void ds_opinion(char *out, size_t cap, int ai, int me) {
    out[0] = 0;
    if (!mod_ai(ai) || me <= 0 || me >= 16) return;
    float o = g_opinion[ai][me];
    const char *k = o < -50 ? "op_hostile" : o < -15 ? "op_unfriendly" : o <= 15 ? "op_indifferent" : o <= 50 ? "op_friendly" : "op_trusting";
    snprintf(out, cap, "%s (%+d)", word(k), (int)(o < 0 ? o - 0.5f : o + 0.5f));
}
// "Allied with: A, B" - player j's own stance rel towards the others (you among them), "nobody" when none
internal void ds_who(char *out, size_t cap, const char *title, int j, int rel) {
    int n = snprintf(out, cap, "%s: ", word(title)), any = 0;
    for (int k = 1; k < nplayers() && n > 0 && (size_t)n < cap; k++) {
        ee_player *pk = player_at(k);
        if (k == j || !pk || is_out(pk) || relation_of(j, k) != rel) continue;
        n += snprintf(out + n, cap - (size_t)n, "%s%s", any++ ? ", " : "", player_name(pk));
    }
    if (!any && n > 0 && (size_t)n < cap) snprintf(out + n, cap - (size_t)n, "%s", word("ds_nobody"));
}

// the rows and the details from the game as it is now (the UI's thread, the update event)
internal void ds_refresh(void) {
    ee_player *mp = local_player();
    int me = mp ? player_get_index(mp) : 0, n = 0, list[DS_ROWS];
    for (int j = 1; j < nplayers() && n < DS_ROWS; j++)
        if (j != me && player_at(j)) list[n++] = j;
    int moved = n != g_ds.rows;
    for (int i = 0; i < DS_ROWS; i++) {
        int j = i < n ? list[i] : 0;
        moved |= g_ds.row[i].player != j;
        g_ds.row[i].player = j;
    }
    g_ds.rows = n;
    if (g_ds.sel && !player_at(g_ds.sel)) g_ds.sel = 0;
    if (!g_ds.sel && n) g_ds.sel = list[0];
    if (moved || g_ds.sel != g_ds.sel_placed) ds_place_rows();
    char t[DS_TEXT];
    for (int i = 0; i < n; i++) {
        int j = list[i];
        ee_player *pj = player_at(j);
        const float *rgb = (const float *)player_color_at(pj);
        ee_ui_label_text *bt = g_ds.row[i].cell[DS_BULLET] ? ui_label_get_text((ee_ui_label *)g_ds.row[i].cell[DS_BULLET]) : NULL;
        if (bt) { ui_label_text_set_r(bt, rgb[0]); ui_label_text_set_g(bt, rgb[1]); ui_label_text_set_b(bt, rgb[2]); }
        ds_set(g_ds.row[i].cell[DS_BULLET], g_ds.row[i].text[DS_BULLET], "\x95");   // a bullet (cp1252, cp1251 alike)
        ds_set(g_ds.row[i].cell[DS_NAME], g_ds.row[i].text[DS_NAME], player_name(pj));
        ds_relation(t, sizeof t, me, j);
        ds_set(g_ds.row[i].cell[DS_RELATION], g_ds.row[i].text[DS_RELATION], t);
        if (is_out(pj)) os_strcpyn(t, word("defeated"), sizeof t);
        else ds_opinion(t, sizeof t, j, me);
        ds_set(g_ds.row[i].cell[DS_OPINION], g_ds.row[i].text[DS_OPINION], t);
    }
    for (int i = n; i < DS_ROWS; i++)
        for (int c = 0; c < DS_COLS; c++) ds_set(g_ds.row[i].cell[c], g_ds.row[i].text[c], "");
    // the details of the player selected
    int j = g_ds.sel;
    ee_player *pj = j ? player_at(j) : NULL;
    const char *civ = pj ? player_civ(pj) : NULL;
    ds_set(g_ds.det[0], g_ds.det_text[0], pj ? player_name(pj) : "");
    ds_set(g_ds.det[1], g_ds.det_text[1], civ ? civ : "");
    t[0] = 0;
    if (pj && is_out(pj)) os_strcpyn(t, word("defeated"), sizeof t);
    else if (pj && me && g_lord[j] == me && is_vassal(j)) os_strcpyn(t, word("your_vassal"), sizeof t);
    else if (pj && me && g_lord[me] == j && is_vassal(me)) os_strcpyn(t, word("your_lord"), sizeof t);
    else if (pj && is_vassal(j) && player_at(g_lord[j])) snprintf(t, sizeof t, "%s: %s", word("vassal"), player_name(player_at(g_lord[j])));
    ds_set(g_ds.det[2], g_ds.det_text[2], t);
    char o[DS_TEXT];
    ds_opinion(o, sizeof o, j, me);
    if (pj && o[0]) snprintf(t, sizeof t, "%s: %s", word("ds_opinion"), o); else t[0] = 0;
    ds_set(g_ds.det[3], g_ds.det_text[3], t);
    t[0] = 0;   // the two sides' stances spelled out when they differ
    if (pj && me && relation_of(me, j) != relation_of(j, me))
        snprintf(t, sizeof t, "%s: %s   %s: %s", word("ds_your_stance"), ds_relation_word(relation_of(me, j)), word("ds_their_stance"),
                 ds_relation_word(relation_of(j, me)));
    ds_set(g_ds.det[4], g_ds.det_text[4], t);
    if (pj) ds_who(t, sizeof t, "ds_allied_with", j, REL_ALLIED); else t[0] = 0;
    ds_set(g_ds.det[5], g_ds.det_text[5], t);
    if (pj) ds_who(t, sizeof t, "ds_neutral_with", j, REL_NEUTRAL); else t[0] = 0;
    ds_set(g_ds.det[6], g_ds.det_text[6], t);
    if (pj) ds_who(t, sizeof t, "ds_at_war_with", j, REL_ENEMY); else t[0] = 0;
    ds_set(g_ds.det[7], g_ds.det_text[7], t);
    ds_place_details();
}

// the form's update event: every frame while it is shown - a refresh twice a second, or at once when asked (0)
internal uint32_t __thiscall ds_on_update(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    uint32_t now = os_ticks();
    if (g_ds.refreshed && now - g_ds.refreshed < DS_REFRESH_MS) return 0;
    g_ds.refreshed = now ? now : 1;
    ds_refresh();
    return 0;
}
// a row's click: its player selected, shown at once
internal void ds_select(int player) {
    g_ds.sel = player;
    g_ds.refreshed = 0;
}
internal uint32_t __thiscall ds_on_row(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)form; (void)arg;
    for (int i = 0; i < g_ds.rows; i++)
        if (g_ds.row[i].click == ev && g_ds.row[i].player) ds_select(g_ds.row[i].player);
    return 0;
}

// a black text label put on the form, its text empty (placed by ds_place)
internal ee_ui_control *ds_label(ee_ui_form *f, int *index, const char *text, ee_font *font) {
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    ee_ui_control *c = text_label_new((unsigned)*index + 100, w, font, k_ds_none, f, index);
    wstring_free(w);
    if (!c) return NULL;
    ds_text_black(ui_label_get_text((ee_ui_label *)c));
    ui_form_put(f, c);
    return c;
}
// the columns' titles, the rows - a flat button under its cells for the click - and the details' lines
internal int ds_make_list(ee_ui_form *f, int *index) {
    static const char *const head[DS_COLS] = { NULL, "ds_player", "ds_relation", "ds_opinion_col" };
    for (int c = 0; c < DS_COLS; c++)
        if (head[c] && !(g_ds.head[c] = ds_label(f, index, word(head[c]), ds_head_font()))) return 0;
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    for (int i = 0; i < DS_ROWS; i++) {
        ee_ui_control *b = button_new((unsigned long)*index + 100, NULL, NULL, NULL, k_ds_none, f, (unsigned long)*index, 0);
        if (!b) return 0;
        (*index)++;
        wstring_init_text(w, "");
        button_set_text(b, w, ds_body_font());
        wstring_free(w);
        void *ev = ui_event_own(g_ds_row_vt, (void *)ds_on_row);
        if (!ev) return 0;
        ui_button_on_click(b, ev);
        g_ds.row[i].click = ev;   // (the button keeps the event: its pointer names the row)
        action_release(ev);
        ui_form_put(f, b);
        g_ds.row[i].button = b;
        for (int c = 0; c < DS_COLS; c++)
            if (!(g_ds.row[i].cell[c] = ds_label(f, index, "", ds_body_font()))) return 0;
    }
    for (int i = 0; i < DS_DETAILS; i++)
        if (!(g_ds.det[i] = ds_label(f, index, "", i == 0 ? ds_name_font() : ds_body_font()))) return 0;
    return 1;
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
    if (!ds_make_list(f, &index)) return 0;
    void *up = ui_event_own(g_ds_update_vt, (void *)ds_on_update);
    if (!up) return 0;
    ui_form_set_form_update_event(f, up);   // (it keeps a reference of its own)
    action_release(up);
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
    g_ds.refreshed = 0;   // the rows read at its first frame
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

// dscreen [close | game | select P | rows]: the mod's diplomacy screen shown (whatever the setting) or closed, or the game's
// shown, a player selected as a click on its row, the rows' and details' texts - a test's way to it without the mouse
internal void cmd_dscreen(char *out, const char *args) {
    if (!strncmp(args, "close", 5)) { ds_close(); REPLY("ok: closed (if it was the top)\n"); return; }
    if (!strncmp(args, "select", 6)) {   // select P: as a click on P's row
        int p = atoi(args + 6);
        ds_select(player_at(p) ? p : 0);
        REPLY("ok: P%d selected\n", g_ds.sel);
        return;
    }
    if (!strncmp(args, "rows", 4)) {   // the rows' texts as shown
        for (int i = 0; i < g_ds.rows; i++)
            REPLY("P%-2d %-24s | %-24s | %s%s\n", g_ds.row[i].player, g_ds.row[i].text[DS_NAME], g_ds.row[i].text[DS_RELATION],
                  g_ds.row[i].text[DS_OPINION], g_ds.row[i].player == g_ds.sel ? "   <- selected" : "");
        for (int i = 0; i < DS_DETAILS; i++) REPLY("  %s\n", g_ds.det_text[i]);
        return;
    }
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
