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
// THE CHAT (step 3): under the details, the talk with the player selected (voice/chat.c THE TALK: what you saw of it
// and wrote to it, its lines to others you read along, the mod's hints), the newest at the bottom, wrapped to the
// pane's width; under it a line to write in and Send (or Enter). A line goes out as the game's own chat line - every
// PC, the language model's answer, a human's screen as ever - to that player alone: your chat's recipients set to it
// (the chat form's and the game's diplomacy screen's messages) before the line and back to what they were after it,
// the messages carried out in order. A line to an AI alone is to that AI, whatever it names (voice/llm.c).
// THE TABS (step 4): under the selected player's name Overview (its details), Chat and Treaty - the form's groups, the
// tab's shown and the others hidden (neither drawn nor under the mouse): the pane is too short for the three at once.
// THE TREATY (step 4): a treaty with the player selected, written item by item (ai/treaty.c: a tribute once or each
// minute, peace, an alliance, war on a third player, vassalage) - who gives it and what from two lists, an amount, Add;
// an item a line, a button beside it takes it out; Propose sends it (the mod's own message: the AI's answer by its
// rules on every PC alike), "What would it take?" asks the AI its price - added to the treaty as your tribute -, Clear
// empties it. A treaty written per player (kept while you look at another), emptied when accepted; the answer under
// the items and, grey, in the chat.
// INCOMING (step 5): a treaty another player proposed to you, or an AI's standing offer (an alliance, its
// capitulation, a block's peace: diplo.c), takes the Treaty tab's place while it waits - who proposes, its items,
// Accept and Reject (the answer a message: ai/treaty.c); the player's row and the tab marked with a star meanwhile.
#define DS_LEFT 0.1f   // its place: fractions of the window
#define DS_RIGHT 0.9f
#define DS_TOP 0.08f
#define DS_BOTTOM 0.92f
#define DS_CONTROLS 200   // its control slots
#define DS_ROWS 15        // the players' rows: every player but the world and you
#define DS_DETAILS 8      // the selected player's lines
#define DS_REFRESH_MS 500
#define DS_CHAT 14        // the chat's lines at most (as many as fit are shown)
#define DS_CHAT_LH 25     // a line's height (design pixels)
enum { DS_BULLET, DS_NAME, DS_RELATION, DS_OPINION, DS_COLS };
#define DS_TEXT 256
enum { DS_TAB_OVERVIEW, DS_TAB_CHAT, DS_TAB_TREATY, DS_TABS };   // a tab's controls: the form's group tab + 1 (0: always)
#define DS_G_INCOMING (DS_TABS + 1)   // the Treaty tab's other face: a proposal to you
#define DS_GROUPS (DS_TABS + 2)
#define DS_TAB_H 36
#define DS_ITEMS 40       // the treaty's list of what: its lines at most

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
    ee_ui_control *chat[DS_CHAT], *input, *send, *measure;
    char chat_text[DS_CHAT][DS_TEXT];
    int chat_n;          // chat lines placed (as fit)
    float chat_top;      // the chat's top: under the details (window pixels)
    LONG chat_seq;       // the talk's g_talk_seq as shown
    int chat_with;       // ... of that player (-1: to be read)
    int enter_was;       // Enter down at the edit box's last keyboard update
    int rows;            // rows in use, as placed
    int sel;             // the player selected (0: none)
    int sel_placed;      // ... as the rows' frames show it
    int det_placed;      // the details' lines with a text, as placed (bit by line; -1: to be placed)
    int w, h;            // the window's size its controls were placed for
    unsigned opened;     // times shown
    uint32_t refreshed;  // os_ticks of the last refresh (0: at the next frame)
    int index;           // the form's next control slot (the treaty's lists made at the first placing)
    ee_ui_control *tab[DS_TABS];
    void *tab_click[DS_TABS];
    int tab_on;          // the tab shown
    // the treaty
    ee_ui_control *giver, *item, *amount, *add, *propose, *ask, *clear, *status;
    void *add_click, *propose_click, *ask_click, *clear_click;
    ee_ui_control *tr_line[TREATY_ITEMS], *tr_del[TREATY_ITEMS];
    void *tr_del_click[TREATY_ITEMS];
    char tr_text[TREATY_ITEMS][DS_TEXT], status_text[DS_TEXT];
    int tr_lines;        // its lines that fit
    int tr_placed;       // the take-out buttons placed (-1: to be placed)
    float tr_y;          // the first line's top (window pixels)
    struct { uint8_t kind, res, third; } what_line[DS_ITEMS];   // the list of what: its lines
    int items_n, items_for, items_mask;   // ... made for that player, those in the game (bits)
    char status_now[16][DS_TEXT];          // the answer line per player
    LONG ans_seen[16], ask_seen[16];       // g_tr_answer's seq and ask_seq as read
    LONG game;           // g_tr_game as read
    // a proposal to you (INCOMING)
    ee_ui_control *in_head, *in_line[TREATY_ITEMS], *in_accept, *in_reject;
    void *in_accept_click, *in_reject_click;
    char in_head_text[DS_TEXT], in_text[TREATY_ITEMS][DS_TEXT];
    int in_shown;        // the player selected has one: 1 a treaty, 2 a standing offer (0 none) - the face shown
    struct treaty in_t;  // ... as shown (accepted as shown)
    int tab_mark;        // the Treaty tab's star shown
} g_ds;
internal struct treaty g_ds_draft[16];   // the treaty written with each player (the UI's thread alone)
internal void *g_ds_close_vt[UI_EVENT_SLOTS], *g_ds_escape_vt[UI_EVENT_SLOTS], *g_ds_row_vt[UI_EVENT_SLOTS], *g_ds_update_vt[UI_EVENT_SLOTS];
internal void *g_ds_send_vt[UI_EVENT_SLOTS], *g_ds_btn_vt[UI_EVENT_SLOTS];
internal void *g_ds_edit_vt[48];   // the input line's vtable (+1): UIEditBox's, its UpdateKeyboard the mod's
internal ui_control_update_keyboard_fn g_ds_edit_keyboard;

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
// list's right one, at most half the panel (a 4:3 window narrows it) -, rows of DS_ROW_H; the details and the chat
// right of it, the line to write in and Send over Close
#define DS_MARGIN 28
#define DS_ROW_H 30
#define DS_LIST_W 570
#define DS_GAP 40       // between the list and the details
#define DS_BTN_W 180    // Send
#define DS_BTN_H 42
internal const float k_ds_col_x[DS_COLS + 1] = { 4, 26, 256, 430, DS_LIST_W };
// the list's width in the design's pixels, for the window placed
internal float ds_list_w(void) {
    float inner = (DS_RIGHT - DS_LEFT) * (float)g_ds.w / ds_scale() - 2 * DS_MARGIN;
    return inner * 0.5f < DS_LIST_W ? inner * 0.5f : DS_LIST_W;
}
internal float ds_col_x(int c) { return k_ds_col_x[c] * ds_list_w() / DS_LIST_W; }
// a GERectangle (bottom, left, right, top) in the window's pixels
internal void ds_rect(float *rc, float left, float top, float right, float bottom) { rc[0] = bottom, rc[1] = left, rc[2] = right, rc[3] = top; }
internal const float k_ds_none[4] = { 1, 0, 1, 0 };   // a row not in use: shrunk to the corner's pixel

// the right pane: from the details' left to the margin - the player's name, the tabs under it, the tab's content under
// them down to the bottom row (the line to write in, the treaty's buttons) over Close
internal float ds_pane_x(void) { return DS_LEFT * (float)g_ds.w + ds_px(DS_MARGIN + ds_list_w() + DS_GAP); }
internal float ds_pane_r(void) { return DS_RIGHT * (float)g_ds.w - ds_px(DS_MARGIN); }
internal float ds_name_y(void) { return DS_TOP * (float)g_ds.h + ds_px(DS_MARGIN + 70); }
internal float ds_tabs_y(void) { return ds_name_y() + ds_px(40 + 10); }
internal float ds_content_y(void) { return ds_tabs_y() + ds_px(DS_TAB_H + 14); }
internal float ds_row_y(void) { return DS_BOTTOM * (float)g_ds.h - ds_px(DS_MARGIN + DS_BTN_H + 12 + DS_BTN_H); }
internal float ds_content_b(void) { return ds_row_y() - ds_px(12); }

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
        ds_rect(rc, x0, y, x0 + ds_px(ds_list_w()), y + ds_px(DS_ROW_H - 2));
        ui_control_set_rectangle(g_ds.row[i].button, on ? rc : (float *)k_ds_none);
        ui_control_set_border(g_ds.row[i].button, on && g_ds.row[i].player == g_ds.sel ? bevel : 0);
        for (int c = 0; c < DS_COLS; c++) {
            if (!g_ds.row[i].cell[c]) continue;
            ds_rect(rc, x0 + ds_px(ds_col_x(c)), y + ds_px(3), x0 + ds_px(ds_col_x(c + 1)) - ds_px(4), y + ds_px(DS_ROW_H - 3));
            ui_control_set_rectangle(g_ds.row[i].cell[c], on ? rc : (float *)k_ds_none);
            ui_control_change_font(g_ds.row[i].cell[c], ds_body_font());
        }
    }
    g_ds.sel_placed = g_ds.sel;
}

internal void ds_place_pane(void);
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
        ds_rect(rc, x0 + ds_px(ds_col_x(c)), hy, x0 + ds_px(ds_col_x(c + 1)) - ds_px(4), hy + ds_px(28));
        ui_control_set_rectangle(g_ds.head[c], rc);
        ui_control_change_font(g_ds.head[c], ds_head_font());
    }
    for (int i = 0; i < DS_DETAILS; i++)
        if (g_ds.det[i]) ui_control_change_font(g_ds.det[i], i == 0 ? ds_name_font() : ds_body_font());
    // the line to write in over Close's row, from the details' left to Send at the right
    float dx = x0 + ds_px(ds_list_w() + DS_GAP), sx = r - m - ds_px(DS_BTN_W), sb = b - m - ds_px(DS_BTN_H + 12);
    if (g_ds.input) {
        ds_rect(rc, dx, sb - ds_px(DS_BTN_H - 4), sx - ds_px(16), sb - ds_px(4));
        edit_box_set_rectangle(g_ds.input, rc);
        ui_control_change_font(g_ds.input, ds_body_font());
    }
    if (g_ds.send) {
        ds_rect(rc, sx, sb - ds_px(DS_BTN_H), r - m, sb);
        ui_control_set_rectangle(g_ds.send, rc);
        ui_control_set_border(g_ds.send, bevel);
        ui_control_change_font(g_ds.send, ui_font_numbers(ds_font_px(26)));
    }
    for (int i = 0; i < DS_CHAT; i++) if (g_ds.chat[i]) ui_control_change_font(g_ds.chat[i], ds_body_font());
    if (g_ds.measure) ui_control_change_font(g_ds.measure, ds_body_font());
    g_ds.det_placed = -1;
    ds_place_rows();
    ds_place_pane();
}

// the details' lines one below the other from the columns' titles' height, an empty one left out (a player without
// a civilization, a lord, an opinion): placed when which of them are empty changed
internal void ds_place_details(void) {
    int shown = 0;
    for (int i = 0; i < DS_DETAILS; i++) if (g_ds.det_text[i][0]) shown |= 1 << i;
    if (shown == g_ds.det_placed) return;
    g_ds.det_placed = shown;
    float dx = ds_pane_x(), r = ds_pane_r(), dy = ds_content_y(), rc[4];
    for (int i = 0; i < DS_DETAILS; i++) {
        if (!g_ds.det[i]) continue;
        if (!(shown >> i & 1)) { ui_control_set_rectangle(g_ds.det[i], (float *)k_ds_none); continue; }
        if (i == 0) {   // the name in a larger font, over the tabs
            ds_rect(rc, dx, ds_name_y(), r, ds_name_y() + ds_px(40));
            ui_control_set_rectangle(g_ds.det[i], rc);
            continue;
        }
        ds_rect(rc, dx, dy, r, dy + ds_px(30));
        ui_control_set_rectangle(g_ds.det[i], rc);
        dy += ds_px(i == 4 ? 30 + 14 : 30 + 4);   // a gap before the lists
    }
}

// a combo box's (a drop-down list's) place and width: made at the first placing (its height is its font's then)
internal ee_ui_control *ds_combo(ee_ui_control *c, const float *rc) {
    if (c) {
        float at[2] = { rc[1], rc[3] };   // a GE2DPoint: its top left corner
        ui_control_set_location(c, at);
        combo_box_change_width((ui_combo_box *)c, (unsigned long)(rc[2] - rc[1]));
        return c;
    }
    if (!g_ds.form) return NULL;
    c = combo_box_new((unsigned)g_ds.index + 100, ds_body_font(), rc, g_ds.form, &g_ds.index);
    if (!c) return NULL;
    ui_control_set_bg_opacity(ui_combo_box_get_text_box((ui_combo_box *)c), 0.4f);
    combo_box_style((ui_combo_box *)c);
    ui_form_put_in(g_ds.form, c, 1 + DS_TAB_TREATY);   // (the last of the group: its list drawn over the others)
    return c;
}
// the tabs under the name, the chat's lines (as many as fit), the treaty's controls
internal void ds_place_pane(void) {
    float dx = ds_pane_x(), r = ds_pane_r(), w = r - dx, rc[4];
    unsigned long bevel = ds_font_px(2) ? ds_font_px(2) : 1;
    float tw = ds_px(170), ty = ds_tabs_y();
    if (tw > (w - ds_px(16)) / 3) tw = (w - ds_px(16)) / 3;
    for (int i = 0; i < DS_TABS; i++) {
        if (!g_ds.tab[i]) continue;
        float x = dx + (tw + ds_px(8)) * (float)i;
        ds_rect(rc, x, ty, x + tw, ty + ds_px(DS_TAB_H));
        ui_control_set_rectangle(g_ds.tab[i], rc);
        ui_control_set_border(g_ds.tab[i], i == g_ds.tab_on ? 0 : bevel);   // the tab shown flat, as pressed in
        ui_control_change_font(g_ds.tab[i], ui_font_numbers(ds_font_px(22)));
    }
    float ct = ds_content_y(), cb = ds_content_b(), lh = ds_px(DS_CHAT_LH);
    g_ds.chat_top = ct;
    int n = (int)((cb - ct) / lh);
    g_ds.chat_n = n < 0 ? 0 : n > DS_CHAT ? DS_CHAT : n;
    for (int i = 0; i < DS_CHAT; i++) {
        if (!g_ds.chat[i]) continue;
        float y = ct + lh * (float)i;
        ds_rect(rc, dx, y, r, y + lh);
        ui_control_set_rectangle(g_ds.chat[i], i < g_ds.chat_n ? rc : (float *)k_ds_none);
    }
    g_ds.chat_with = -1;   // wrapped anew for the lines' count
    // THE TREATY: who gives and what in a row, the amount and Add under them, its lines, the answer, its buttons on
    // the bottom row
    float gw = w * 0.36f, ay = ct + ds_px(42);
    ds_rect(rc, dx, ct, dx + gw, ct + ds_px(30));
    g_ds.giver = ds_combo(g_ds.giver, rc);
    ds_rect(rc, dx + gw + ds_px(10), ct, r, ct + ds_px(30));
    g_ds.item = ds_combo(g_ds.item, rc);
    g_ds.items_for = -1;   // its lines made anew
    if (g_ds.amount) {
        ds_rect(rc, dx, ay, dx + gw, ay + ds_px(34));
        edit_box_set_rectangle(g_ds.amount, rc);
        ui_control_change_font(g_ds.amount, ds_body_font());
    }
    ee_ui_control *btn[4] = { g_ds.add, g_ds.propose, g_ds.ask, g_ds.clear };
    float bx[4][2] = { { dx + gw + ds_px(10), dx + gw + ds_px(160) }, { dx, dx + w * 0.28f }, { dx + w * 0.30f, dx + w * 0.74f }, { dx + w * 0.76f, r } };
    float by[4][2] = { { ay, ay + ds_px(34) }, { ds_row_y(), ds_row_y() + ds_px(DS_BTN_H) }, { ds_row_y(), ds_row_y() + ds_px(DS_BTN_H) }, { ds_row_y(), ds_row_y() + ds_px(DS_BTN_H) } };
    for (int i = 0; i < 4; i++) {
        if (!btn[i]) continue;
        ds_rect(rc, bx[i][0], by[i][0], bx[i][1], by[i][1]);
        ui_control_set_rectangle(btn[i], rc);
        ui_control_set_border(btn[i], bevel);
        ui_control_change_font(btn[i], ui_font_numbers(ds_font_px(22)));
    }
    g_ds.tr_y = ay + ds_px(34 + 14);
    float tl = ds_px(28);
    n = (int)((cb - ds_px(30) - g_ds.tr_y) / tl);
    g_ds.tr_lines = n < 0 ? 0 : n > TREATY_ITEMS ? TREATY_ITEMS : n;
    for (int i = 0; i < TREATY_ITEMS; i++) {
        if (!g_ds.tr_line[i]) continue;
        float y = g_ds.tr_y + tl * (float)i;
        ds_rect(rc, dx, y, r - ds_px(40), y + tl);
        ui_control_set_rectangle(g_ds.tr_line[i], i < g_ds.tr_lines ? rc : (float *)k_ds_none);
        ui_control_change_font(g_ds.tr_line[i], ds_body_font());
        if (g_ds.tr_del[i]) ui_control_change_font(g_ds.tr_del[i], ds_body_font());
    }
    g_ds.tr_placed = -1;
    // INCOMING: who proposes, the items, Accept and Reject on the bottom row
    if (g_ds.in_head) {
        ds_rect(rc, dx, ct, r, ct + ds_px(30));
        ui_control_set_rectangle(g_ds.in_head, rc);
        ui_control_change_font(g_ds.in_head, ds_head_font());
    }
    for (int i = 0; i < TREATY_ITEMS; i++) {
        if (!g_ds.in_line[i]) continue;
        float y = ct + ds_px(44) + tl * (float)i;
        ds_rect(rc, dx + ds_px(16), y, r, y + tl);
        ui_control_set_rectangle(g_ds.in_line[i], y + tl <= cb ? rc : (float *)k_ds_none);
        ui_control_change_font(g_ds.in_line[i], ds_body_font());
    }
    ee_ui_control *ib[2] = { g_ds.in_accept, g_ds.in_reject };
    for (int i = 0; i < 2; i++) {
        if (!ib[i]) continue;
        ds_rect(rc, i ? dx + w * 0.52f : dx, ds_row_y(), i ? r : dx + w * 0.48f, ds_row_y() + ds_px(DS_BTN_H));
        ui_control_set_rectangle(ib[i], rc);
        ui_control_set_border(ib[i], bevel);
        ui_control_change_font(ib[i], ui_font_numbers(ds_font_px(22)));
    }
    if (g_ds.status) {
        ds_rect(rc, dx, cb - ds_px(28), r, cb);
        ui_control_set_rectangle(g_ds.status, rc);
        ui_control_change_font(g_ds.status, ds_body_font());
    }
}

// a label's text set when it changed (cache: its last, DS_TEXT)
internal void ds_set(ee_ui_control *label, char *cache, const char *text) {
    if (!label || !strcmp(cache, text)) return;
    os_strcpyn(cache, text, DS_TEXT);
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    label_set_text(label, w);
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

// THE CHAT'S LINES. A text's width in the body's font: measured by a label kept for it (not shown) - an estimate when
// it measures nothing
internal float ds_width(const char *s) {
    float w = ui_label_measure(g_ds.measure, s);
    return w > 0 || !*s ? w : (float)strlen(s) * ds_px(19) * 0.5f;
}
// s cut into lines of at most width px at its spaces (a word wider than a line cut where it must); the count
internal int ds_wrap(const char *s, float width, char (*out)[DS_TEXT], int max) {
    int n = 0;
    while (*s == ' ') s++;
    while (*s && n < max) {
        char buf[DS_TEXT];
        int fit = 0, end = 0;
        for (;;) {
            int nx = end;
            while (s[nx] == ' ') nx++;
            while (s[nx] && s[nx] != ' ') nx++;
            if (nx == end || nx >= DS_TEXT) break;
            memcpy(buf, s, (size_t)nx);
            buf[nx] = 0;
            if (fit && ds_width(buf) > width) break;
            fit = end = nx;
            if (!s[nx]) break;
        }
        if (!fit) fit = (int)strnlen(s, DS_TEXT - 1);
        memcpy(out[n], s, (size_t)fit);
        out[n++][fit] = 0;
        s += fit;
        while (*s == ' ') s++;
    }
    return n;
}
// the talk with player j as the chat shows it, when it or the player changed: lines from the newest back until the
// chat is full, a line "name: text" (between two others: "name -> name: text"), the mod's hints grey
internal void ds_chat_fill(int j) {
    LONG seq = g_talk_seq;
    if (j == g_ds.chat_with && seq == g_ds.chat_seq) return;
    g_ds.chat_with = j, g_ds.chat_seq = seq;
    static char vis[DS_CHAT][DS_TEXT];   // bottom up (the UI's thread alone)
    static uint8_t sys[DS_CHAT];
    int got = 0, me = own_player();
    float width = g_ds.chat[0] ? ui_control_get_right(g_ds.chat[0]) - ui_control_get_left(g_ds.chat[0]) : 0;
    if (j >= 1 && j <= 15 && width > 0) {
        const struct talk_log *t = &g_talk_with[j];
        LONG n = t->n;
        for (LONG e = n - 1; e >= 0 && e >= n - TALK_LINES && got < g_ds.chat_n; e--) {
            const struct talk_line *l = &t->line[e % TALK_LINES];
            char full[TALK_LEN + 160], part[8][DS_TEXT];
            ee_player *pf = l->from != TALK_SYSTEM ? player_at(l->from) : NULL, *pt = l->to ? player_at(l->to) : NULL;
            if (l->from == TALK_SYSTEM) snprintf(full, sizeof full, "%s", l->text);
            else if (pt && l->to != me && l->from != me && l->to != l->from) snprintf(full, sizeof full, "%s -> %s: %s", pf ? player_name(pf) : "?", player_name(pt), l->text);
            else snprintf(full, sizeof full, "%s: %s", pf ? player_name(pf) : "?", l->text);
            int k = ds_wrap(full, width, part, 8);
            while (k-- > 0 && got < g_ds.chat_n) {
                os_strcpyn(vis[got], part[k], DS_TEXT);
                sys[got++] = l->from == TALK_SYSTEM;
            }
        }
        if (!n) { os_strcpyn(vis[got], word("ds_talk_empty"), DS_TEXT); sys[got++] = 1; }
    }
    for (int i = 0; i < DS_CHAT; i++) {   // bottom up: line i from the top shows vis[chat_n - 1 - i]
        int v = g_ds.chat_n - 1 - i;
        int on = i < g_ds.chat_n && v < got;
        ee_ui_label_text *lt = g_ds.chat[i] ? ui_label_get_text((ee_ui_label *)g_ds.chat[i]) : NULL;
        if (lt) {
            float c = on && sys[v] ? 0.4f : 0;
            ui_label_text_set_r(lt, c); ui_label_text_set_g(lt, c); ui_label_text_set_b(lt, c);
        }
        ds_set(g_ds.chat[i], g_ds.chat_text[i], on ? vis[v] : "");
    }
}

// the line written sent to the player selected (Send, Enter): your chat's recipients set to it alone, the line, the
// recipients back - the line taken out of the box
internal void ds_send_text(const char *text) {
    int j = g_ds.sel, me = own_player();
    ee_player *pm = local_player(), *pj = j ? player_at(j) : NULL;
    char t[TALK_LEN];
    os_strcpyn(t, text ? text : "", sizeof t);
    for (int n = (int)strlen(t); n > 0 && t[n - 1] == ' '; ) t[--n] = 0;
    const char *s = t;
    while (*s == ' ') s++;
    if (!*s || !pm || !pj || j == me || is_out(pj)) return;
    int type = player_get_chat_to(pm), was[16], same = type == 3;
    for (int k = 0; k < 16; k++) {
        was[k] = player_get_chat_to_player(pm, k) != 0;
        if (k < nplayers() && was[k] != (k == j)) same = 0;
    }
    if (!same) {
        if (type != 3) chat_type_send(3);
        for (int k = 0; k < nplayers(); k++) if (was[k] != (k == j)) chat_pick_send(k, k == j);
    }
    chat_send(s);
    if (!same) {
        for (int k = 0; k < nplayers(); k++) if (was[k] != (k == j)) chat_pick_send(k, was[k]);
        if (type != 3) chat_type_send(type);
    }
    if (g_log) log_locked("# diplomacy screen: to P%d%s: %s\n", j, same ? "" : " (the recipients set and back)", s);
}
internal void ds_send(void) {
    if (!g_ds.input) return;
    const char *t = edit_text(g_ds.input);
    char line[TALK_LEN];
    os_strcpyn(line, t ? t : "", sizeof line);
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, "");
    edit_box_set_text(g_ds.input, w);
    wstring_free(w);
    ds_send_text(line);
}
internal uint32_t __thiscall ds_on_send(void *ev, ee_ui_form *form, uint32_t arg) { (void)ev; (void)form; (void)arg; ds_send(); return 0; }
// the line's keyboard (while it has it): Enter sends
internal int __thiscall ds_edit_keyboard(ee_ui_control *box) {
    int enter = ui_enter_key_pressed();
    int r = g_ds_edit_keyboard(box);
    if (box == g_ds.input && enter && !g_ds.enter_was) ds_send();
    g_ds.enter_was = enter;
    return r;
}

// THE TABS: tab i's group shown, the others' hidden; its button flat
internal void ds_tab_set(int i) {
    if (i < 0 || i >= DS_TABS) return;
    g_ds.tab_on = i;
    for (int k = 0; k < DS_TABS; k++) ui_form_group_hide(g_ds.form, (unsigned)(1 + k), k != i || (k == DS_TAB_TREATY && g_ds.in_shown));
    ui_form_group_hide(g_ds.form, DS_G_INCOMING, i != DS_TAB_TREATY || !g_ds.in_shown);
    unsigned long bevel = ds_font_px(2) ? ds_font_px(2) : 1;
    for (int k = 0; k < DS_TABS; k++) if (g_ds.tab[k]) ui_control_set_border(g_ds.tab[k], k == i ? 0 : bevel);
}

// THE TREATY. A combo box's line appended
internal void ds_combo_add(ee_ui_control *c, const char *text) {
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    combo_box_append((ui_combo_box *)c, w);
    wstring_free(w);
}
// the lists of who and what for player j, when it or those in the game changed: you or j; a resource once, each
// minute, peace, an alliance, war on each other player in the game, vassalage
internal void ds_tr_items(int j) {
    int me = own_player(), mask = 0;
    for (int k = 1; k < nplayers() && k < 16; k++) {
        ee_player *pk = player_at(k);
        if (pk && !is_out(pk)) mask |= 1 << k;
    }
    if (!g_ds.giver || !g_ds.item || (j == g_ds.items_for && mask == g_ds.items_mask)) return;
    g_ds.items_for = j, g_ds.items_mask = mask;
    combo_box_clear((ui_combo_box *)g_ds.giver);
    combo_box_clear((ui_combo_box *)g_ds.item);
    ds_combo_add(g_ds.giver, word("ds_you"));
    ds_combo_add(g_ds.giver, j && player_at(j) ? player_name(player_at(j)) : "?");
    combo_box_select((ui_combo_box *)g_ds.giver, 0);
    int n = 0;
    char t[DS_TEXT];
    for (int each = 0; each < 2; each++)
        for (int res = 2; res < 7; res++) {
            g_ds.what_line[n].kind = each ? TI_TRIBUTE_MIN : TI_TRIBUTE, g_ds.what_line[n].res = (uint8_t)res, g_ds.what_line[n++].third = 0;
            if (each) snprintf(t, sizeof t, "%s %s", word(k_tr_res[res]), word("ds_ti_each_minute"));
            else snprintf(t, sizeof t, "%s", word(k_tr_res[res]));
            ds_combo_add(g_ds.item, t);
        }
    static const uint8_t kinds[2] = { TI_PEACE, TI_ALLIANCE };
    static const char *const kw[2] = { "ds_ti_peace", "ds_ti_alliance" };
    for (int i = 0; i < 2; i++) {
        g_ds.what_line[n].kind = kinds[i], g_ds.what_line[n].res = 0, g_ds.what_line[n++].third = 0;
        ds_combo_add(g_ds.item, word(kw[i]));
    }
    for (int k = 1; k < 16 && n < DS_ITEMS - 1; k++) {
        if (!(mask >> k & 1) || k == me || k == j) continue;
        g_ds.what_line[n].kind = TI_WAR, g_ds.what_line[n].res = 0, g_ds.what_line[n++].third = (uint8_t)k;
        snprintf(t, sizeof t, "%s %s", word("ds_ti_war_on"), player_name(player_at(k)));
        ds_combo_add(g_ds.item, t);
    }
    g_ds.what_line[n].kind = TI_VASSAL, g_ds.what_line[n].res = 0, g_ds.what_line[n++].third = 0;
    ds_combo_add(g_ds.item, word("ds_ti_vassal"));
    g_ds.items_n = n;
    combo_box_select((ui_combo_box *)g_ds.item, 3);   // gold
}
// an item added to the treaty with player j: a tribute given before by the same one grows, the rest is there once
// (peace and an alliance whoever gives them); a word's key when it can't be
internal const char *ds_tr_add(int j, int by, int kind, int res, int third, int amount) {
    if (j < 1 || j > 15) return "ds_tr_r_player";
    struct treaty *d = &g_ds_draft[j];
    int tribute = kind == TI_TRIBUTE || kind == TI_TRIBUTE_MIN;
    if (tribute && (amount <= 0 || amount > 1000000)) return "ds_tr_r_amount";
    if (kind == TI_VASSAL && !mod_ai(by)) return "ds_tr_r_vassal";
    if (!tribute) amount = 0;
    if (tribute ? (res < 2 || res > 6) : res) return "ds_tr_r_amount";
    for (int i = 0; i < d->n; i++) {
        struct treaty_item *it = &d->item[i];
        if (it->kind != kind || it->res != res || it->third != third) continue;
        if (kind == TI_PEACE || kind == TI_ALLIANCE) return NULL;
        if (it->by != by) continue;
        if (tribute) it->amount += amount;
        return NULL;
    }
    if (d->n >= TREATY_ITEMS) return "ds_tr_full";
    struct treaty_item it = { (uint8_t)kind, (uint8_t)by, (uint8_t)res, (uint8_t)third, amount };
    d->item[d->n++] = it;
    return NULL;
}
internal void ds_tr_fill(int j);
// Add: who and what from the lists, the amount from its box
internal void ds_tr_add_picked(void) {
    int j = g_ds.sel, me = own_player();
    if (!g_ds.giver || !g_ds.item || j < 1 || j > 15) return;
    unsigned g = ui_combo_box_get_current_selection((ui_combo_box *)g_ds.giver), i = ui_combo_box_get_current_selection((ui_combo_box *)g_ds.item);
    if ((int)i >= g_ds.items_n) return;
    const char *t = g_ds.amount ? edit_text(g_ds.amount) : NULL;
    const char *bad = ds_tr_add(j, g ? j : me, g_ds.what_line[i].kind, g_ds.what_line[i].res, g_ds.what_line[i].third, t ? atoi(t) : 0);
    if (bad) os_strcpyn(g_ds.status_now[j], word(bad), DS_TEXT); else g_ds.status_now[j][0] = 0;
    ds_tr_fill(j);
}
internal void ds_tr_del(int i) {
    int j = g_ds.sel;
    if (j < 1 || j > 15 || i < 0 || i >= g_ds_draft[j].n) return;
    struct treaty *d = &g_ds_draft[j];
    memmove(&d->item[i], &d->item[i + 1], (size_t)(d->n - 1 - i) * sizeof *d->item);
    d->n--;
    g_ds.status_now[j][0] = 0;
    ds_tr_fill(j);
}
// Propose, What would it take: the treaty to player j as the mod's message (ai/treaty.c answers it on every PC)
internal void ds_tr_send(int op) {
    int j = g_ds.sel, me = own_player();
    if (j < 1 || j > 15 || me < 1) return;
    struct treaty t = g_ds_draft[j];
    if (!t.n) { os_strcpyn(g_ds.status_now[j], word("ds_tr_r_empty"), DS_TEXT); ds_tr_fill(j); return; }
    t.from = (uint8_t)me, t.to = (uint8_t)j, t.op = (uint8_t)op;
    int sent = treaty_send(&t);
    os_strcpyn(g_ds.status_now[j], word(!sent ? "ds_tr_not_sent" : op == TR_ASK ? "ds_tr_asked" : "ds_tr_proposed"), DS_TEXT);
    if (g_log) log_locked("# diplomacy screen: treaty %s to P%d, %d items%s\n", op == TR_ASK ? "asked about" : "proposed", j, t.n, sent ? "" : " - NOT sent");
    ds_tr_fill(j);
}
// the answers arrived (to this PC's player): a proposal's into its line, an accepted treaty emptied; an ask's price
// added to the treaty as your tribute
internal void ds_tr_answers(void) {
    int me = own_player();
    if (g_ds.game != g_tr_game) {   // a new game: the treaties written are gone
        g_ds.game = g_tr_game;
        memset(g_ds_draft, 0, sizeof g_ds_draft);
        memset(g_ds.status_now, 0, sizeof g_ds.status_now);
        memset(g_ds.ans_seen, 0, sizeof g_ds.ans_seen);
        memset(g_ds.ask_seen, 0, sizeof g_ds.ask_seen);
    }
    if (me < 1 || me > 15) return;
    for (int j = 1; j < 16; j++) {
        LONG a = g_tr_answer[me][j].seq, q = g_tr_answer[me][j].ask_seq;
        if (a != g_ds.ans_seen[j]) {
            g_ds.ans_seen[j] = a;
            os_strcpyn(g_ds.status_now[j], g_tr_answer[me][j].text, DS_TEXT);
            if (g_tr_answer[me][j].accepted) g_ds_draft[j].n = 0;
        }
        if (q != g_ds.ask_seen[j]) {
            g_ds.ask_seen[j] = q;
            int price = g_tr_answer[me][j].price;
            if (price > 0 && !ds_tr_add(j, me, TI_TRIBUTE, g_tr_answer[me][j].res, 0, price))
                snprintf(g_ds.status_now[j], DS_TEXT, "%s %s", g_tr_answer[me][j].text, word("ds_tr_added"));
            else os_strcpyn(g_ds.status_now[j], g_tr_answer[me][j].text, DS_TEXT);
        }
    }
}
// the treaty with player j as shown: a line an item ("You: 500 Gold", "Peace": mutual), a take-out button beside it;
// the answer under them (or a hint while it is empty)
internal void ds_tr_fill(int j) {
    const struct treaty *d = j >= 1 && j <= 15 ? &g_ds_draft[j] : NULL;
    int n = d ? (d->n < g_ds.tr_lines ? d->n : g_ds.tr_lines) : 0, me = own_player();
    char t[DS_TEXT], what[DS_TEXT];
    for (int i = 0; i < TREATY_ITEMS; i++) {
        t[0] = 0;
        if (i < n) {
            const struct treaty_item *it = &d->item[i];
            treaty_item_text(it, what, sizeof what);
            if (it->kind == TI_PEACE || it->kind == TI_ALLIANCE) snprintf(t, sizeof t, "%s", what);
            else snprintf(t, sizeof t, "%s: %s", it->by == me ? word("ds_you") : player_name(player_at(it->by)), what);
        }
        ds_set(g_ds.tr_line[i], g_ds.tr_text[i], t);
    }
    if (n != g_ds.tr_placed) {
        g_ds.tr_placed = n;
        float r = ds_pane_r(), tl = ds_px(28), rc[4];
        for (int i = 0; i < TREATY_ITEMS; i++) {
            if (!g_ds.tr_del[i]) continue;
            float y = g_ds.tr_y + tl * (float)i;
            ds_rect(rc, r - ds_px(32), y + ds_px(1), r, y + tl - ds_px(1));
            ui_control_set_rectangle(g_ds.tr_del[i], i < n ? rc : (float *)k_ds_none);
            ui_control_set_border(g_ds.tr_del[i], i < n ? (ds_font_px(2) ? ds_font_px(2) : 1) : 0);
        }
    }
    const char *st = d && g_ds.status_now[j][0] ? g_ds.status_now[j] : d && !d->n ? word("ds_tr_hint") : "";
    ds_set(g_ds.status, g_ds.status_text, st);
}
// INCOMING: what player j proposes to you now - a treaty waiting for your answer (1), an AI's standing offer (2, as
// items: its alliance or peace, its capitulation - vassal and tribute), or nothing (0); head: who proposes
internal int ds_incoming(int j, struct treaty *t, char *head, int cap) {
    int me = own_player();
    ee_player *pj = j >= 1 && j <= 15 ? player_at(j) : NULL;
    memset(t, 0, sizeof *t);
    if (head) head[0] = 0;
    if (!pj || me < 1 || me > 15 || is_out(pj)) return 0;
    if (g_tr_pend[me][j].at) {
        *t = g_tr_pend[me][j].t;
        if (head) snprintf(head, (size_t)cap, "%s %s", player_name(pj), word("ds_in_proposes"));
        return 1;
    }
    if (!mod_ai(j) || !g_offer_t[j][me] || !stance_of(pj, me)) return 0;
    t->from = (uint8_t)j, t->to = (uint8_t)me;
    int kind = g_offer_kind[j][me], vs = g_offer_vs[j][me];
    struct treaty_item it = { 0 };
    it.by = (uint8_t)j;
    if (kind == 1) {
        it.kind = TI_VASSAL;
        t->item[t->n++] = it;
        for (int res = 2; res < 7 && t->n < TREATY_ITEMS; res++)
            if (g_promise[j][res] > 0) {
                struct treaty_item tr = { TI_TRIBUTE, (uint8_t)j, (uint8_t)res, 0, g_promise[j][res] };
                t->item[t->n++] = tr;
            }
    } else {
        it.kind = kind == 0 && vs ? TI_ALLIANCE : TI_PEACE;
        t->item[t->n++] = it;
    }
    if (head) {
        if (kind == 0 && vs && player_at(vs)) snprintf(head, (size_t)cap, "%s %s %s:", player_name(pj), word("ds_in_offers_vs"), player_name(player_at(vs)));
        else snprintf(head, (size_t)cap, "%s %s", player_name(pj), word("ds_in_proposes"));
    }
    return 2;
}
// the incoming face for player j: shown instead of the treaty written while j proposes something, its lines
internal void ds_in_fill(int j) {
    char head[DS_TEXT], t[DS_TEXT], what[DS_TEXT];
    struct treaty in;
    int k = ds_incoming(j, &in, head, sizeof head), me = own_player();
    if (k != g_ds.in_shown) {
        g_ds.in_shown = k;
        ds_tab_set(g_ds.tab_on);
    }
    g_ds.in_t = in;
    ds_set(g_ds.in_head, g_ds.in_head_text, head);
    for (int i = 0; i < TREATY_ITEMS; i++) {
        t[0] = 0;
        if (k && i < in.n) {
            const struct treaty_item *it = &in.item[i];
            treaty_item_text(it, what, sizeof what);
            if (it->kind == TI_PEACE || it->kind == TI_ALLIANCE) snprintf(t, sizeof t, "%s", what);
            else snprintf(t, sizeof t, "%s: %s", it->by == me ? word("ds_you") : player_name(player_at(it->by)), what);
        }
        ds_set(g_ds.in_line[i], g_ds.in_text[i], t);
    }
    // the Treaty tab starred while j proposes and another tab is shown
    int mark = k && g_ds.tab_on != DS_TAB_TREATY;
    if (mark != g_ds.tab_mark && g_ds.tab[DS_TAB_TREATY]) {
        g_ds.tab_mark = mark;
        __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
        snprintf(t, sizeof t, "%s%s", word("ds_tab_treaty"), mark ? " *" : "");
        wstring_init_text(w, t);
        button_set_text(g_ds.tab[DS_TAB_TREATY], w, ui_font_numbers(ds_font_px(22)));
        wstring_free(w);
        ds_text_black(ui_button_get_text((ee_ui_button *)g_ds.tab[DS_TAB_TREATY]));
    }
}
// Accept, Reject: the answer to what is shown, as the mod's message
internal void ds_in_answer(int yes) {
    int j = g_ds.sel, me = own_player();
    if (!g_ds.in_shown || j < 1 || j > 15 || me < 1) return;
    struct treaty t = g_ds.in_t;
    t.from = (uint8_t)me, t.to = (uint8_t)j;
    if (g_ds.in_shown == 2) t.n = 0, t.op = (uint8_t)(yes ? TR_OFFER_ACCEPT : TR_OFFER_REJECT);
    else t.op = (uint8_t)(yes ? TR_ACCEPT : TR_REJECT);
    int sent = treaty_send(&t);
    os_strcpyn(g_ds.status_now[j], word(!sent ? "ds_tr_not_sent" : yes ? "ds_tr_accepted" : "ds_tr_rejected"), DS_TEXT);
    if (g_log) log_locked("# diplomacy screen: %s P%d's %s%s\n", yes ? "accepted" : "rejected", j, g_ds.in_shown == 2 ? "offer" : "treaty", sent ? "" : " - NOT sent");
}

// the tabs' and the treaty's buttons (one event kind: the event names the button)
internal uint32_t __thiscall ds_on_button(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)form; (void)arg;
    for (int i = 0; i < DS_TABS; i++) if (ev == g_ds.tab_click[i]) ds_tab_set(i);
    for (int i = 0; i < TREATY_ITEMS; i++) if (ev == g_ds.tr_del_click[i]) ds_tr_del(i);
    if (ev == g_ds.add_click) ds_tr_add_picked();
    if (ev == g_ds.propose_click) ds_tr_send(TR_PROPOSE);
    if (ev == g_ds.ask_click) ds_tr_send(TR_ASK);
    if (ev == g_ds.in_accept_click) ds_in_answer(1);
    if (ev == g_ds.in_reject_click) ds_in_answer(0);
    if (ev == g_ds.clear_click && g_ds.sel >= 1 && g_ds.sel <= 15) {
        g_ds_draft[g_ds.sel].n = 0;
        g_ds.status_now[g_ds.sel][0] = 0;
        ds_tr_fill(g_ds.sel);
    }
    return 0;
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
        struct treaty in;
        snprintf(t, sizeof t, "%s%s", player_name(pj), ds_incoming(j, &in, NULL, 0) ? " *" : "");   // it proposes something
        ds_set(g_ds.row[i].cell[DS_NAME], g_ds.row[i].text[DS_NAME], t);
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
    ds_chat_fill(j);
    ds_tr_answers();
    ds_tr_items(j);
    ds_tr_fill(j);
    ds_in_fill(j);
}

// the form's update event: every frame while it is shown - a refresh twice a second, or at once when asked (0); the
// chat at once when the talk has a new line
internal uint32_t __thiscall ds_on_update(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    uint32_t now = os_ticks();
    if (g_ds.chat_seq != g_talk_seq && g_ds.w) ds_chat_fill(g_ds.sel);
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
internal ee_ui_control *ds_label(ee_ui_form *f, int *index, const char *text, ee_font *font, unsigned group) {
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    ee_ui_control *c = text_label_new((unsigned)*index + 100, w, font, k_ds_none, f, index);
    wstring_free(w);
    if (!c) return NULL;
    ds_text_black(ui_label_get_text((ee_ui_label *)c));
    ui_form_put_in(f, c, group);
    return c;
}
// a button of the dialogs' look with text, into group, its click ds_on_button's (*click: its event, naming it)
internal ee_ui_control *ds_button(ee_ui_form *f, int *index, const char *text, unsigned group, void **click) {
    ee_ui_control *b = button_new((unsigned long)*index + 100, NULL, NULL, NULL, k_ds_none, f, (unsigned long)*index, 1);
    void *ev = b ? ui_event_own(g_ds_btn_vt, (void *)ds_on_button) : NULL;
    if (!ev) return NULL;
    (*index)++;
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    button_set_text(b, w, ui_font_numbers(ds_font_px(22)));
    wstring_free(w);
    ds_text_black(ui_button_get_text((ee_ui_button *)b));
    static float brown[3] = { 0.61f, 0.46f, 0 };
    ui_button_set_focused_text_color((ee_ui_button *)b, brown);
    ui_button_on_click(b, ev);
    *click = ev;   // (the button keeps the event)
    action_release(ev);
    ui_form_put_in(f, b, group);
    return b;
}
// the columns' titles, the rows - a flat button under its cells for the click - and the details' lines
internal int ds_make_list(ee_ui_form *f, int *index) {
    static const char *const head[DS_COLS] = { NULL, "ds_player", "ds_relation", "ds_opinion_col" };
    for (int c = 0; c < DS_COLS; c++)
        if (head[c] && !(g_ds.head[c] = ds_label(f, index, word(head[c]), ds_head_font(), 0))) return 0;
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
            if (!(g_ds.row[i].cell[c] = ds_label(f, index, "", ds_body_font(), 0))) return 0;
    }
    for (int i = 0; i < DS_DETAILS; i++)   // the name over the tabs, the rest Overview's
        if (!(g_ds.det[i] = ds_label(f, index, "", i == 0 ? ds_name_font() : ds_body_font(), i ? 1 + DS_TAB_OVERVIEW : 0))) return 0;
    static const char *const tabs[DS_TABS] = { "ds_tab_overview", "ds_tab_chat", "ds_tab_treaty" };
    for (int i = 0; i < DS_TABS; i++)
        if (!(g_ds.tab[i] = ds_button(f, index, word(tabs[i]), 0, &g_ds.tab_click[i]))) return 0;
    for (int i = 0; i < DS_CHAT; i++)
        if (!(g_ds.chat[i] = ds_label(f, index, "", ds_body_font(), 1 + DS_TAB_CHAT))) return 0;
    if (!(g_ds.measure = ds_label(f, index, "", ds_body_font(), 0))) return 0;
    // the line to write in: an edit box of the mod's own kind (its keyboard: Enter sends), the dialogs' look
    void **kb = edit_box_vtable_copy(g_ds_edit_vt, (int)(sizeof g_ds_edit_vt / sizeof *g_ds_edit_vt));
    ee_ui_control *box = kb ? edit_box_line_new((unsigned)*index + 100, TALK_LEN - 1, k_ds_none, f, index) : NULL;
    if (!box) return 0;
    g_ds_edit_keyboard = (ui_control_update_keyboard_fn)*kb;
    *kb = (void *)ds_edit_keyboard;
    *(void ***)box = g_ds_edit_vt + 1;
    ui_control_set_bg_opacity(box, 0.4f);
    ui_form_put_in(f, box, 1 + DS_TAB_CHAT);
    g_ds.input = box;
    ee_ui_control *send = button_new((unsigned long)*index + 100, NULL, NULL, NULL, k_ds_none, f, (unsigned long)*index, 1);
    void *ev = send ? ui_event_own(g_ds_send_vt, (void *)ds_on_send) : NULL;
    if (!ev) return 0;
    (*index)++;
    wstring_init_text(w, word("ds_send"));
    button_set_text(send, w, ui_font_numbers(ds_font_px(26)));
    wstring_free(w);
    ds_text_black(ui_button_get_text((ee_ui_button *)send));
    static float brown[3] = { 0.61f, 0.46f, 0 };
    ui_button_set_focused_text_color((ee_ui_button *)send, brown);
    ui_button_on_click(send, ev);
    action_release(ev);
    ui_form_put_in(f, send, 1 + DS_TAB_CHAT);
    g_ds.send = send;
    g_ds.chat_with = -1;
    // the treaty (its two lists made at the first placing: ds_place_pane)
    const unsigned tg = 1 + DS_TAB_TREATY;
    ee_ui_control *amount = edit_box_line_new((unsigned)*index + 100, 7, k_ds_none, f, index);
    if (!amount) return 0;
    ui_control_set_bg_opacity(amount, 0.4f);
    ui_form_put_in(f, amount, tg);
    g_ds.amount = amount;
    wstring_init_text(w, "500");
    edit_box_set_text(amount, w);
    wstring_free(w);
    if (!(g_ds.add = ds_button(f, index, word("ds_add"), tg, &g_ds.add_click))) return 0;
    for (int i = 0; i < TREATY_ITEMS; i++) {
        if (!(g_ds.tr_line[i] = ds_label(f, index, "", ds_body_font(), tg))) return 0;
        if (!(g_ds.tr_del[i] = ds_button(f, index, "x", tg, &g_ds.tr_del_click[i]))) return 0;
    }
    if (!(g_ds.status = ds_label(f, index, "", ds_body_font(), tg))) return 0;
    if (!(g_ds.propose = ds_button(f, index, word("ds_propose"), tg, &g_ds.propose_click))) return 0;
    if (!(g_ds.ask = ds_button(f, index, word("ds_ask"), tg, &g_ds.ask_click))) return 0;
    if (!(g_ds.clear = ds_button(f, index, word("ds_clear"), tg, &g_ds.clear_click))) return 0;
    if (!(g_ds.in_head = ds_label(f, index, "", ds_head_font(), DS_G_INCOMING))) return 0;
    for (int i = 0; i < TREATY_ITEMS; i++)
        if (!(g_ds.in_line[i] = ds_label(f, index, "", ds_body_font(), DS_G_INCOMING))) return 0;
    if (!(g_ds.in_accept = ds_button(f, index, word("ds_accept"), DS_G_INCOMING, &g_ds.in_accept_click))) return 0;
    if (!(g_ds.in_reject = ds_button(f, index, word("ds_reject"), DS_G_INCOMING, &g_ds.in_reject_click))) return 0;
    return 1;
}

// the form made (once): 0 no memory
internal int ds_make(void) {
    if (g_ds.form) return 1;
    ee_ui_form *f = ui_form_new(0, DS_CONTROLS, DS_GROUPS);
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
    g_ds.index = index;
    g_ds.items_for = -1;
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
    ds_tab_set(g_ds.tab_on);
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

// dscreen [close | game | select P | rows | say TEXT | tab overview|chat|treaty | tr ...]: the mod's diplomacy screen
// shown (whatever the setting) or closed, or the game's shown, a player selected as a click on its row, the rows',
// details', chat's and treaty's texts, a chat line sent, a tab shown; tr pick G I A (the lists' lines G and I picked,
// amount A typed, Add), tr add me|them KIND [RES|P] [A] (KIND tribute|minute|peace|alliance|war|vassal, RES 2-6 food..iron),
// tr del I, tr propose, tr ask, tr clear, tr accept, tr reject (a proposal to you), tr from (the treaty written sent as
// the player selected's to you) - a test's way to it without the mouse
internal void cmd_dscreen(char *out, const char *args) {
    if (!strncmp(args, "tab ", 4)) {
        int t = !strcmp(args + 4, "chat") ? DS_TAB_CHAT : !strcmp(args + 4, "treaty") ? DS_TAB_TREATY : DS_TAB_OVERVIEW;
        ds_tab_set(t);
        REPLY("ok: tab %d\n", g_ds.tab_on);
        return;
    }
    if (!strncmp(args, "tr ", 3)) {
        const char *a = args + 3;
        int j = g_ds.sel, me = own_player();
        if (!strncmp(a, "pick ", 5)) {
            int g = 0, i = 0, n = 0;
            if (sscanf(a + 5, "%d %d %d", &g, &i, &n) < 2 || !g_ds.giver || !g_ds.item) { REPLY("error: tr pick G I [A] (the lists not made?)\n"); return; }
            combo_box_select((ui_combo_box *)g_ds.giver, (unsigned)g);
            combo_box_select((ui_combo_box *)g_ds.item, (unsigned)i);
            char num[16];
            snprintf(num, sizeof num, "%d", n);
            __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
            wstring_init_text(w, num);
            edit_box_set_text(g_ds.amount, w);
            wstring_free(w);
            ds_tr_add_picked();
        } else if (!strncmp(a, "add ", 4)) {
            char who[8], kind[16];
            int x = 0, n = 0;
            if (sscanf(a + 4, "%7s %15s %d %d", who, kind, &x, &n) < 2) { REPLY("error: tr add me|them KIND [RES|P] [A]\n"); return; }
            int k = !strcmp(kind, "tribute") ? TI_TRIBUTE : !strcmp(kind, "minute") ? TI_TRIBUTE_MIN : !strcmp(kind, "peace") ? TI_PEACE
                  : !strcmp(kind, "alliance") ? TI_ALLIANCE : !strcmp(kind, "war") ? TI_WAR : !strcmp(kind, "vassal") ? TI_VASSAL : TI_NONE;
            int tribute = k == TI_TRIBUTE || k == TI_TRIBUTE_MIN;
            const char *bad = k ? ds_tr_add(j, !strcmp(who, "me") ? me : j, k, tribute ? x : 0, k == TI_WAR ? x : 0, n) : "ds_tr_r_empty";
            if (bad) { REPLY("error: %s\n", word(bad)); return; }
            ds_tr_fill(j);
        } else if (!strncmp(a, "del ", 4)) ds_tr_del(atoi(a + 4));
        else if (!strcmp(a, "propose")) ds_tr_send(TR_PROPOSE);
        else if (!strcmp(a, "ask")) ds_tr_send(TR_ASK);
        else if (!strcmp(a, "clear")) ds_on_button(g_ds.clear_click, NULL, 0);
        else if (!strcmp(a, "from")) {   // the treaty written, sent as the player selected's proposal to you (tests: a proposal to a human)
            struct treaty t = g_ds_draft[j];
            t.from = (uint8_t)j, t.to = (uint8_t)me, t.op = TR_PROPOSE;
            if (j < 1 || j > 15 || !t.n || !treaty_send(&t)) { REPLY("error: nothing written, or not sent\n"); return; }
            g_ds_draft[j].n = 0;
        } else if (!strcmp(a, "accept") || !strcmp(a, "reject")) {
            if (!g_ds.in_shown) { REPLY("error: P%d proposes nothing to you (as last shown)\n", j); return; }
            ds_in_answer(a[0] == 'a');
        } else { REPLY("error: tr pick|add|del|propose|ask|clear|accept|reject\n"); return; }
        REPLY("ok: the treaty with P%d has %d items\n", j, j >= 1 && j <= 15 ? g_ds_draft[j].n : 0);
        return;
    }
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
        REPLY("chat (%d lines):\n", g_ds.chat_n);
        for (int i = 0; i < g_ds.chat_n; i++) REPLY("  | %s\n", g_ds.chat_text[i]);
        if (g_ds.input) { const char *t = edit_text(g_ds.input); REPLY("input: %s\n", t ? t : ""); }
        REPLY("tab %d; treaty (%d lines fit):\n", g_ds.tab_on, g_ds.tr_lines);
        for (int i = 0; i < TREATY_ITEMS; i++) if (g_ds.tr_text[i][0]) REPLY("  [%d] %s\n", i, g_ds.tr_text[i]);
        REPLY("  answer: %s\n", g_ds.status_text);
        if (g_ds.in_shown) {
            REPLY("incoming (%s): %s\n", g_ds.in_shown == 2 ? "standing offer" : "treaty", g_ds.in_head_text);
            for (int i = 0; i < TREATY_ITEMS; i++) if (g_ds.in_text[i][0]) REPLY("  %s\n", g_ds.in_text[i]);
        }
        if (g_ds.item) REPLY("  lists: who %u, what %u of %d\n", ui_combo_box_get_current_selection((ui_combo_box *)g_ds.giver),
                              ui_combo_box_get_current_selection((ui_combo_box *)g_ds.item), g_ds.items_n);
        return;
    }
    if (!strncmp(args, "say ", 4)) {   // say TEXT: TEXT sent to the player selected, as Send does (TEXT "-": the box's own, as Enter)
        if (!strcmp(args + 4, "-")) ds_send(); else ds_send_text(args + 4);
        REPLY("ok: sent to P%d (if it can be)\n", g_ds.sel);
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
