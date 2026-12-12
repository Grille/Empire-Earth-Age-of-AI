// THE DIPLOMACY SCREEN OF THE MOD'S OWN (the player 2026-12-10: the game's is "primitive, and not usable for the
// features id like" - a full redesign in the game's look: what each AI thinks of you, vassals and lords, who is allied
// with whom, a chat with each player that the language model answers, and treaties built of items added and removed:
// tribute and trade, an alliance, a war declared on someone, a betrayal asked for). [general] diplomacy_screen: the
// top bar's Diplomacy button opens it in place of the game's form 27 (EEUIEMGDisplayDiplomacy's execute, by its
// vtable slot); else the game's, as before. The form: one of the mod's own, made in code as the game makes its message
// boxes (ui_form_new: no row of the UI database), in the look of the game's own diplomacy screen (the player
// 2026-12-12: "transparent dark" - the game behind it goes on and stays in view): a dark see-through backdrop, a thin
// light frame, white text, the players in their colours; its title and Close, Escape. Not modal:
// pushed on the UI's thread as the game pushes its own screens (a multiplayer game goes on). Made the first time it
// opens and kept (the UI may still hold it) - from game to game: the rows follow the game's players; its controls in
// the window's pixels (a form made in code scales itself: THE SCALE below), placed anew when it opens at another
// window size. Read from the game and the mod's diplomacy twice a second, by the form's update event (every frame of
// the UI while the screen is shown, on the UI's thread): only a text that changed is set.
// THREE COLUMNS (the player 2026-12-12: one negotiation and chat in the middle, the items to pick on the right, the
// relations part of the players on the left):
// THE PLAYERS, left: a row for every player, you too - its name in its colour (the game's exactly, as its own screen has
// them - the player 2026-12-12: lightened ones looked dull; a dark one of a personality's own lifted: ds_readable), a dot before it the relation of the player selected towards it (green allied, grey neutral, red at war: the
// same both ways outside scenarios, game/neutral.c), the selected AI's opinion of it as a number (you selected: each
// AI's of you), (V) after a vassal's name, a star while it proposes something to you; a legend under them. A click
// selects the player (its row framed as a button is).
// THE CONVERSATION, middle: the selected player's name, and a line - its civilization, the relation, a lord or
// vassal, its opinion of you; under them one timeline of the talk with it (voice/chat.c THE TALK: what you said and it
// answered, its lines to others you read along, the mod's lines grey: your proposals, its proposals, the answers, a
// war declared), the newest at the bottom; a proposal of its to you waiting for your answer (a treaty, or an AI's
// standing offer: an alliance, a capitulation, a block's peace - diplo.c) a framed card over your offer with Accept,
// Reject and Counter (its items copied into your offer, to change and propose). Your offer: its items a line each - a
// tribute with its resource to step through, its amount to type and once / each minute to switch -, a button to take one out, Propose, "What would
// it take?" (an AI's price, added as your tribute), Clear; under it the line to write in and Send (or Enter). A line
// goes out as the game's own chat line - every PC, the language model's answer, a human's screen as ever - to that
// player alone: your chat's recipients set to it (the chat form's and the game's diplomacy screen's messages) before
// the line and back to what they were after it. You selected: your relations and the tributes running instead.
// THE ITEMS, right (the player 2026-12-12: "give resource and receive resource" with the resource chosen in the
// offer's line): Give resources, Ask for resources (a line of 100 of a resource that giver doesn't give yet - its
// button in the line steps through the five), peace, an alliance, the player selected becoming your vassal, war on
// each other player declared by you or by it (a switch over them) - grey while it can't be (ai/treaty.c treaty_check:
// a click tells why). Declare war under them: a second click within DS_ARM_MS declares it (the mod's message: one-sided,
// no answer).
// A treaty written per player (kept while you look at another), emptied when accepted; the answers come back as lines
// of the timeline and, the last, in your offer's title.
#define DS_LEFT 0.1f   // its place: fractions of the window
#define DS_RIGHT 0.9f
#define DS_TOP 0.08f
#define DS_BOTTOM 0.92f
#define DS_ROWS 15        // the players' rows: every player but the world
#define DS_CONTROLS 220   // its control slots
#define DS_REFRESH_MS 500
#define DS_ARM_MS 4000    // Declare war's second click within it
#define DS_CHAT 22        // the timeline's lines at most (as many as fit are shown)
#define DS_CHAT_LH 24     // a line's height (design pixels)
#define DS_TEXT 256
#define DS_PAL 20         // the items' buttons: give and ask for resources, peace, an alliance, vassalage, war on up to 13 others
#define DS_LEGEND 4
enum { DS_DOT, DS_NAME, DS_OPINION, DS_COLS };
// the form's groups: the frames under the others; always; another player selected; its proposal to you. The mouse
// looks for its control through the groups from the last down and in a group takes the first shown one under it
// (UIForm::UpdateMouseLocation 0x10072CAF), a label too: a frame in a group of the buttons over it took their clicks
// (the player 2026-12-12: the players' names and Close under the backdrop) - the frames' group 0, looked at last
enum { DS_G_FRAMES, DS_G_ALWAYS, DS_G_OTHER, DS_G_CARD, DS_GROUPS };
// THE COLUMNS SCROLL (the player 2026-12-12: the players, the timeline and the items each on their own): a column shows
// what fits of what it holds - whole rows, lines, buttons (a control can't be cut) -, the wheel over it scrolls it, a
// slim bar in the gap beside it while it holds more (its thumb dragged, a click above or below it a page). The
// timeline counts from its newest line (back), a new line keeps what you scrolled back to in view; the others from
// their top
enum { DS_P_ROWS, DS_P_CHAT, DS_P_ITEMS, DS_PANES };
#define DS_BAR_W 8   // the bar's width (design pixels), 4 off the column in the gap
struct ds_pane {
    float x0, x1, top, bottom;   // the column's area in the window's pixels (the bar beside x1)
    int pos;                     // steps scrolled: from the top - with back from the bottom
    int back;
    int total, shown;            // steps it holds, steps that fit
    float thumb_t, thumb_b;      // the thumb as placed
    ee_ui_control *track, *thumb;
};

internal struct {
    ee_ui_form *form;
    ee_ui_control *backdrop, *title, *close;
    struct {
        ee_ui_control *button, *cell[DS_COLS];
        void *click;                // its click's event: which row was clicked
        int player;                 // the player it shows (0: none - shrunk to nothing)
        int rel;                    // the dot's relation (-1 none)
        char text[DS_COLS][DS_TEXT];
    } row[DS_ROWS];
    ee_ui_control *legend[DS_LEGEND];
    ee_ui_control *name, *info;
    char name_text[DS_TEXT], info_text[DS_TEXT];
    ee_ui_control *chat[DS_CHAT], *input, *send, *measure;
    char chat_text[DS_CHAT][DS_TEXT];
    int chat_n;          // timeline lines placed (as fit)
    LONG chat_seq;       // the talk's g_talk_seq as shown
    int chat_with;       // ... of that player (-1: to be read)
    int enter_was;       // Enter down at the edit box's last keyboard update
    int rows;            // rows in use, as placed
    int sel;             // the player selected (0: none)
    int sel_placed;      // ... as the rows' frames show it
    int w, h;            // the window's size its controls were placed for
    int mid_key;         // the middle column's layout as placed (ds_mid_layout; -1: to be placed)
    unsigned opened;     // times shown
    uint32_t refreshed;  // os_ticks of the last refresh (0: at the next frame)
    int index;           // the form's next control slot
    // a proposal to you (the card)
    ee_ui_control *card, *in_head, *in_line[TREATY_ITEMS], *in_accept, *in_reject, *in_counter;
    void *in_accept_click, *in_reject_click, *in_counter_click;
    char in_head_text[DS_TEXT], in_text[TREATY_ITEMS][DS_TEXT];
    int in_shown;        // the player selected has one: 1 a treaty, 2 a standing offer (0 none)
    struct treaty in_t;  // ... as shown (accepted as shown)
    // your offer
    ee_ui_control *offer_head, *tr_status, *tr_line[TREATY_ITEMS], *tr_res[TREATY_ITEMS], *tr_amount[TREATY_ITEMS], *tr_mode[TREATY_ITEMS];
    ee_ui_control *tr_del[TREATY_ITEMS];
    void *tr_res_click[TREATY_ITEMS], *tr_mode_click[TREATY_ITEMS], *tr_del_click[TREATY_ITEMS];
    char offer_text[DS_TEXT], tr_status_text[DS_TEXT], tr_text[TREATY_ITEMS][DS_TEXT], tr_res_text[TREATY_ITEMS][DS_TEXT];
    char tr_mode_text[TREATY_ITEMS][DS_TEXT];
    int tr_amount_shown[TREATY_ITEMS];   // the amount last written into a line's box (-1: none)
    ee_ui_control *propose, *ask, *clear;
    void *propose_click, *ask_click, *clear_click;
    char status_now[16][DS_TEXT];          // the last answer or hint per player
    LONG ans_seen[16], ask_seen[16];       // g_tr_answer's seq and ask_seq as read
    LONG game;           // g_tr_game as read
    // the items
    ee_ui_control *who_head, *giver[2], *war_head, *pal[DS_PAL], *declare;
    void *giver_click[2], *pal_click[DS_PAL], *declare_click;
    char giver_text[2][DS_TEXT], pal_text[DS_PAL][DS_TEXT], declare_text[DS_TEXT];
    struct { uint8_t kind, by, third; } pal_item[DS_PAL];   // by: 0 you, 1 the player selected, 2 who the switch says
    int pal_n, pal_for, pal_mask;          // the items made for that player, those in the game (bits)
    int giver_them;      // who declares the wars: 0 you, 1 the player selected
    int giver_placed;    // ... as the buttons' bevels show it (-1: to be set)
    int declare_on;      // Declare war placed (-1: to be placed)
    uint32_t declare_armed;   // os_ticks of the first click (0: not armed)
    // the scrolling
    struct ds_pane pane[DS_PANES];
    int chat_player;     // the player the timeline was last filled for
    int drag;            // a bar's thumb held: its pane + 1 (0 none)
    float drag_dy;       // ... the mouse's place on it
    int mouse_was;       // the left button down at the last frame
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
internal unsigned long ds_bevel(void) { return ds_font_px(2) ? ds_font_px(2) : 1; }   // the game's buttons' 2 at 1024 x 768

// a label's or a button's text in a colour; white, as the game's diplomacy screen has it (on the dark backdrop)
internal void ds_rgb(ee_ui_label_text *t, float r, float g, float b) {
    if (!t) return;
    ui_label_text_set_r(t, r); ui_label_text_set_g(t, g); ui_label_text_set_b(t, b);
}
internal void ds_text_white(ee_ui_label_text *t) {
    if (!t) return;
    ds_rgb(t, 1, 1, 1);
    ui_label_text_set_transparent(t, 1);
}
internal void ds_label_rgb(ee_ui_control *c, float r, float g, float b) { if (c) ds_rgb(ui_label_get_text((ee_ui_label *)c), r, g, b); }
internal void ds_button_rgb(ee_ui_control *c, float r, float g, float b) { if (c) ds_rgb(ui_button_get_text((ee_ui_button *)c), r, g, b); }
// a relation's colour: green allied, grey neutral, red at war
internal void ds_rel_rgb(int rel, float *rgb) {
    rgb[0] = rel == REL_ENEMY ? 1 : rel == REL_ALLIED ? 0.3f : 0.65f;
    rgb[1] = rel == REL_ALLIED ? 0.85f : rel == REL_ENEMY ? 0.3f : 0.65f;
    rgb[2] = rel == REL_NEUTRAL ? 0.65f : 0.3f;
}
internal float k_ds_focus[3] = { 1, 0.85f, 0.45f };   // a button's text under the mouse
#define DS_GREY 0.6f        // the mod's lines, the answer, an item that can't be
#define DS_BACKDROP 0.72f   // the backdrop's opacity (black)
// a player's colour as the names show it: one of the game's own colours exactly (the player 2026-12-12: "use the
// game's exact colors" - its dark grey and purple too), a colour of its own (a personality's rgb) too dark to be read
// on the backdrop lifted (the same day: "more as a failsafe for custom colors than for the buidl in"): scaled until
// its strongest part is DS_DARK_MIN - its hue and saturation kept, as mixing with white would not (the names came out
// pale that way) -, black a grey
#define DS_DARK_MIN 0.6f
internal void ds_readable(const float *in, float *out) {
    for (int c = 0; c < 3; c++) out[c] = in[c];
    for (int k = 0; k < (int)(sizeof k_color_names / sizeof *k_color_names); k++) {
        const float *t = color_rgb(k);
        if (t && fabsf(t[0] - in[0]) < 0.002f && fabsf(t[1] - in[1]) < 0.002f && fabsf(t[2] - in[2]) < 0.002f) return;
    }
    float v = in[0] > in[1] ? in[0] : in[1];
    v = v > in[2] ? v : in[2];
    if (v >= DS_DARK_MIN) return;
    for (int c = 0; c < 3; c++) out[c] = v < 0.01f ? DS_DARK_MIN : in[c] * DS_DARK_MIN / v;
}

// Close and Escape: the screen down, when it is the top one (a box of the game's over it stays)
internal void ds_close(void) {
    if (g_ds.form && ui_current_form(ui_manager()) == g_ds.form) ui_form_hide_top();
}
internal uint32_t __thiscall ds_on_close(void *ev, ee_ui_form *form, uint32_t arg) { (void)ev; (void)form; (void)arg; ds_close(); return 0; }

// THE LAYOUT, in the design's pixels (THE SCALE): three columns inside the margin - the players (about a quarter of
// the panel), the conversation, the items (a fifth) -, Close under the items
#define DS_MARGIN 24
#define DS_GAP 16       // between the columns
// every button and box one height, the game's diplomacy screen's (the player 2026-12-12): its OK 55 pixels high at
// 2560 x 1440, 29.3 of the design's; a stack of them 4 apart, the players' rows 2
#define DS_BTN_H 29.33f
#define DS_BTN_STEP (DS_BTN_H + 4)
#define DS_ROW_H (DS_BTN_H + 2)
#define DS_SEND_W 130
// a GERectangle (bottom, left, right, top) in the window's pixels
internal void ds_rect(float *rc, float left, float top, float right, float bottom) { rc[0] = bottom, rc[1] = left, rc[2] = right, rc[3] = top; }
internal const float k_ds_none[4] = { 1, 0, 1, 0 };   // a control not in use: shrunk to the corner's pixel
internal void ds_hide(ee_ui_control *c) { if (c) ui_control_set_rectangle(c, (float *)k_ds_none); }
// the columns in the window's pixels: the players l0..l1, the conversation m0..m1, the items r0..r1; top..bottom
struct ds_cols { float l0, l1, m0, m1, r0, r1, top, bottom; };
internal struct ds_cols ds_columns(void) {
    struct ds_cols c;
    float l = DS_LEFT * (float)g_ds.w + ds_px(DS_MARGIN), r = DS_RIGHT * (float)g_ds.w - ds_px(DS_MARGIN), inner = (r - l) / ds_scale();
    float lw = inner * 0.24f, rw = inner * 0.22f;
    lw = lw < 180 ? 180 : lw > 250 ? 250 : lw;
    rw = rw < 170 ? 170 : rw > 230 ? 230 : rw;
    c.l0 = l, c.l1 = l + ds_px(lw), c.r1 = r, c.r0 = r - ds_px(rw);
    c.m0 = c.l1 + ds_px(DS_GAP), c.m1 = c.r0 - ds_px(DS_GAP);
    c.top = DS_TOP * (float)g_ds.h + ds_px(DS_MARGIN), c.bottom = DS_BOTTOM * (float)g_ds.h - ds_px(DS_MARGIN);
    return c;
}

internal ee_font *ds_body_font(void) { return ui_font_numbers(ds_font_px(18)); }
internal ee_font *ds_small_font(void) { return ui_font_numbers(ds_font_px(16)); }
internal ee_font *ds_head_font(void) { return ui_font_title(ds_font_px(18)); }
internal ee_font *ds_name_font(void) { return ui_font_title(ds_font_px(26)); }
internal ee_font *ds_btn_font(void) { return ui_font_numbers(ds_font_px(20)); }
internal ee_font *ds_pal_font(void) { return ui_font_numbers(ds_font_px(17)); }

// a control placed with its font; a button with its bevel too
internal void ds_put(ee_ui_control *c, float left, float top, float right, float bottom, ee_font *font) {
    if (!c) return;
    float rc[4];
    ds_rect(rc, left, top, right, bottom);
    ui_control_set_rectangle(c, rc);
    if (font) ui_control_change_font(c, font);
}
internal void ds_put_button(ee_ui_control *b, float left, float top, float right, float bottom, ee_font *font) {
    if (!b) return;
    ds_put(b, left, top, right, bottom, font);
    ui_control_set_border(b, ds_bevel());
}
internal void ds_put_edit(ee_ui_control *e, float left, float top, float right, float bottom) {
    if (!e) return;
    float rc[4];
    ds_rect(rc, left, top, right, bottom);
    edit_box_set_rectangle(e, rc);
    ui_control_change_font(e, ds_body_font());
}

// a column's first step shown, counted from its top
internal int ds_pane_first(const struct ds_pane *p) {
    int room = p->total - p->shown;
    return room <= 0 ? 0 : p->back ? room - p->pos : p->pos;
}
internal void ds_pane_clamp(struct ds_pane *p) {
    int room = p->total - p->shown;
    if (p->pos > room) p->pos = room;
    if (p->pos < 0) p->pos = 0;
}
// its bar: the track the column's height beside it, the thumb its share where it stands - none while all of it fits
internal void ds_pane_bar(int k) {
    struct ds_pane *p = &g_ds.pane[k];
    ds_pane_clamp(p);
    if (p->total <= p->shown || p->shown <= 0 || p->bottom <= p->top) {
        ds_hide(p->track); ds_hide(p->thumb);
        p->thumb_t = p->thumb_b = 0;
        return;
    }
    float x = p->x1 + ds_px(4), xr = x + ds_px(DS_BAR_W), h = p->bottom - p->top;
    float th = h * (float)p->shown / (float)p->total;
    if (th < ds_px(20)) th = ds_px(20);
    p->thumb_t = p->top + (h - th) * (float)ds_pane_first(p) / (float)(p->total - p->shown);
    p->thumb_b = p->thumb_t + th;
    ds_put(p->track, x, p->top, xr, p->bottom, NULL);
    ui_control_set_border(p->track, 1);
    ds_put(p->thumb, x, p->thumb_t, xr, p->thumb_b, NULL);
    ui_control_set_border(p->thumb, 1);
}

// THE PLAYERS: the rows under the title and their frames (the selected one's a button's bevel, the others none) - as
// many as fit over the legend at the column's foot, from the first scrolled to
internal void ds_place_rows(void) {
    struct ds_cols c = ds_columns();
    float y0 = c.top + ds_px(56), x0 = c.l0, x1 = c.l1, rh = ds_px(DS_ROW_H);
    struct ds_pane *p = &g_ds.pane[DS_P_ROWS];
    p->x0 = x0, p->x1 = x1, p->top = y0, p->bottom = c.bottom - ds_px(22) * (float)DS_LEGEND - ds_px(6);
    p->shown = (int)((p->bottom - p->top + ds_px(2)) / rh);   // (a row's frame 2 short of its step)
    p->total = g_ds.rows, p->back = 0;
    ds_pane_clamp(p);
    int first = ds_pane_first(p);
    for (int i = 0; i < DS_ROWS; i++) {
        float y = y0 + rh * (float)(i - first);
        int on = i < g_ds.rows && i >= first && i < first + p->shown;
        if (!g_ds.row[i].button) continue;
        if (!on) {
            ds_hide(g_ds.row[i].button);
            for (int k = 0; k < DS_COLS; k++) ds_hide(g_ds.row[i].cell[k]);
            continue;
        }
        ds_put(g_ds.row[i].button, x0, y, x1, y + ds_px(DS_ROW_H - 2), NULL);
        ui_control_set_border(g_ds.row[i].button, g_ds.row[i].player == g_ds.sel ? ds_bevel() : 0);
        float yt = y + ds_px(2), yb = y + ds_px(DS_ROW_H - 2);
        ds_put(g_ds.row[i].cell[DS_DOT], x0 + ds_px(4), yt, x0 + ds_px(20), yb, ds_body_font());
        ds_put(g_ds.row[i].cell[DS_NAME], x0 + ds_px(22), yt, x1 - ds_px(46), yb, ds_body_font());
        ds_put(g_ds.row[i].cell[DS_OPINION], x1 - ds_px(44), yt, x1 - ds_px(2), yb, ds_body_font());
    }
    g_ds.sel_placed = g_ds.sel;
    ds_pane_bar(DS_P_ROWS);
}

internal int ds_tribute(int kind) { return kind == TI_TRIBUTE || kind == TI_TRIBUTE_MIN; }

// THE CONVERSATION: from the bottom up - the line to write in and Send; Propose, What would it take?, Clear; your
// offer's lines and its title; the card of a proposal to you -, the timeline over them up to the header (bottom
// aligned: the newest next to what answers it). Placed when what it holds changed (another player selected, you, the
// card's or your offer's lines, a tribute among them); force: anyway
internal void ds_mid_layout(int force) {
    int j = g_ds.sel, me = own_player(), self = !j || j == me;
    const struct treaty *d = j >= 1 && j <= 15 ? &g_ds_draft[j] : NULL;
    int n = self || !d ? 0 : d->n, trib = 0, card = self || !g_ds.in_shown ? -1 : g_ds.in_t.n;
    for (int i = 0; i < n; i++) if (ds_tribute(d->item[i].kind)) trib |= 1 << i;
    int key = self | (card + 1) << 1 | n << 6 | trib << 10;
    if (!force && key == g_ds.mid_key) return;
    g_ds.mid_key = key;
    if (!g_ds.form || !g_ds.w) return;
    ui_form_group_hide(g_ds.form, DS_G_OTHER, self);
    ui_form_group_hide(g_ds.form, DS_G_CARD, card < 0);
    struct ds_cols c = ds_columns();
    float m0 = c.m0, m1 = c.m1, w = m1 - m0, y = c.bottom, g = ds_px(8);
    ds_put(g_ds.name, m0, c.top, m1, c.top + ds_px(34), ds_name_font());
    ds_put(g_ds.info, m0, c.top + ds_px(36), m1, c.top + ds_px(60), ds_body_font());
    // the line to write in and Send
    float bh = ds_px(DS_BTN_H);
    ds_put_edit(g_ds.input, m0, y - bh, m1 - ds_px(DS_SEND_W + 10), y);
    ds_put_button(g_ds.send, m1 - ds_px(DS_SEND_W), y - bh, m1, y, ds_btn_font());
    y -= bh + ds_px(10);
    ds_put_button(g_ds.propose, m0, y - bh, m0 + w * 0.30f - g, y, ds_btn_font());
    ds_put_button(g_ds.ask, m0 + w * 0.30f, y - bh, m0 + w * 0.76f - g, y, ds_btn_font());
    ds_put_button(g_ds.clear, m0 + w * 0.76f, y - bh, m1, y, ds_btn_font());
    y -= bh + ds_px(4);
    // the last answer or a hint, under your offer's lines: a tribute's text, its amount, once / each minute, take it
    // out; another's text and take it out
    ds_put(g_ds.tr_status, m0 + ds_px(12), y - ds_px(24), m1, y, ds_body_font());
    y -= ds_px(24 + 2);
    float tl = ds_px(DS_BTN_STEP), oy = y - tl * (float)n;
    for (int i = 0; i < TREATY_ITEMS; i++) {
        float t = oy + tl * (float)i, b = t + bh;
        if (i >= n) {
            ds_hide(g_ds.tr_line[i]); ds_hide(g_ds.tr_res[i]); ds_hide(g_ds.tr_mode[i]); ds_hide(g_ds.tr_del[i]);
            if (g_ds.tr_amount[i]) edit_box_set_rectangle(g_ds.tr_amount[i], k_ds_none);
            continue;
        }
        float dl = m1 - ds_px(30);
        ds_put_button(g_ds.tr_del[i], dl, t, m1, b, ds_body_font());
        if (trib >> i & 1) {
            float ml = dl - ds_px(6 + 74), al = ml - ds_px(6 + 70), rl = al - ds_px(6 + 84);
            ds_put_button(g_ds.tr_mode[i], ml, t, dl - ds_px(6), b, ds_small_font());
            ds_put_edit(g_ds.tr_amount[i], al, t, ml - ds_px(6), b);
            ds_put_button(g_ds.tr_res[i], rl, t, al - ds_px(6), b, ds_small_font());
            ds_put(g_ds.tr_line[i], m0 + ds_px(12), t, rl - ds_px(6), b, ds_body_font());
        } else {
            ds_hide(g_ds.tr_mode[i]); ds_hide(g_ds.tr_res[i]);
            if (g_ds.tr_amount[i]) edit_box_set_rectangle(g_ds.tr_amount[i], k_ds_none);
            ds_put(g_ds.tr_line[i], m0 + ds_px(12), t, dl - ds_px(6), b, ds_body_font());
        }
        g_ds.tr_amount_shown[i] = -1;   // its box written anew
    }
    ds_put(g_ds.offer_head, m0, oy - ds_px(28), m1, oy - ds_px(2), ds_head_font());
    y = oy - ds_px(28 + 8);
    // the card: who proposes, its items, Accept, Reject, Counter
    if (card >= 0) {
        float ch = ds_px(8 + 26 + 6 + 8) + bh + ds_px(24) * (float)card, ct = y - ch, bt = y - ds_px(8) - bh;
        ds_put(g_ds.card, m0, ct, m1, y, NULL);
        ui_control_set_border(g_ds.card, ds_bevel());
        ds_put(g_ds.in_head, m0 + ds_px(10), ct + ds_px(8), m1 - ds_px(10), ct + ds_px(34), ds_head_font());
        for (int i = 0; i < TREATY_ITEMS; i++) {
            float t = ct + ds_px(34) + ds_px(24) * (float)i;
            if (i < card) ds_put(g_ds.in_line[i], m0 + ds_px(24), t, m1 - ds_px(10), t + ds_px(24), ds_body_font());
            else ds_hide(g_ds.in_line[i]);
        }
        float bw = (w - ds_px(20) - 2 * g) / 3;
        ee_ui_control *ib[3] = { g_ds.in_accept, g_ds.in_reject, g_ds.in_counter };
        for (int i = 0; i < 3; i++) {
            float x = m0 + ds_px(10) + (bw + g) * (float)i;
            ds_put_button(ib[i], x, bt, x + bw, bt + bh, ds_btn_font());
        }
        y = ct - ds_px(6);
    } else ds_hide(g_ds.card);   // (in the frames' group, not hidden with the card's)
    if (self) y = c.bottom;
    // the timeline: as many lines as fit, the last at the bottom (its bar placed with its lines: ds_chat_fill)
    float tt = c.top + ds_px(68), lh = ds_px(DS_CHAT_LH);
    int k = (int)((y - tt) / lh);
    g_ds.chat_n = k < 0 ? 0 : k > DS_CHAT ? DS_CHAT : k;
    for (int i = 0; i < DS_CHAT; i++) {
        float t = y - lh * (float)(g_ds.chat_n - i);
        if (i < g_ds.chat_n) ds_put(g_ds.chat[i], m0, t, m1, t + lh, ds_body_font());
        else ds_hide(g_ds.chat[i]);
    }
    struct ds_pane *p = &g_ds.pane[DS_P_CHAT];
    p->x0 = m0, p->x1 = m1, p->top = y - lh * (float)g_ds.chat_n, p->bottom = y, p->shown = g_ds.chat_n;
    g_ds.chat_with = -1;   // wrapped anew for the lines' count
}

// THE ITEMS: in two columns, a resource line's and vassalage's the whole width; over the wars who declares them (two
// buttons, the one chosen in the title's font, the other grey) and "War on:"; Declare war over Close. Laid out from
// the top, then shown where they fall in the column scrolled (a step a button's): one cut by its edge left out
internal void ds_place_items(void) {
    struct ds_cols c = ds_columns();
    float r0 = c.r0, r1 = c.r1, half = (r1 - r0 - ds_px(6)) / 2, y = c.top, lim = c.bottom - ds_px(DS_BTN_H + 10 + DS_BTN_H + 8);
    float bh = ds_px(DS_BTN_H), step = ds_px(DS_BTN_STEP), it[DS_PAL][2], who = -1, end = c.top;
    int col = 0, wars = 0;
    for (int i = 0; i < g_ds.pal_n && i < DS_PAL; i++) {
        int kind = g_ds.pal_item[i].kind, full = ds_tribute(kind) || kind == TI_VASSAL;
        if (kind == TI_WAR && !wars++) {
            if (col) y += step, col = 0;
            who = y += ds_px(8);   // its title, the two buttons, "War on:" (28 + a step + 4 + 28)
            y += ds_px(28) + step + ds_px(4 + 28);
        }
        if (full && col) y += step, col = 0;
        it[i][0] = r0 + (half + ds_px(6)) * (float)col, it[i][1] = y;
        end = y + bh;
        if (full) y += step;
        else if (!(col ^= 1)) y += step;
    }
    struct ds_pane *p = &g_ds.pane[DS_P_ITEMS];
    p->x0 = r0, p->x1 = r1, p->top = c.top, p->bottom = lim, p->back = 0;
    p->shown = (int)((lim - c.top + 0.5f) / step);
    p->total = end <= lim + 0.5f ? 0 : (int)ceilf((end - c.top) / step);   // (all fits: no bar)
    ds_pane_clamp(p);
    float off = step * (float)ds_pane_first(p);
#define DS_IN(t, h) ((t) - off >= c.top - 0.5f && (t) - off + (h) <= lim + 0.5f)
    for (int i = 0; i < DS_PAL; i++) {
        if (i >= g_ds.pal_n || !DS_IN(it[i][1], bh)) { ds_hide(g_ds.pal[i]); continue; }
        int full = ds_tribute(g_ds.pal_item[i].kind) || g_ds.pal_item[i].kind == TI_VASSAL;
        float x = it[i][0], t = it[i][1] - off;
        ds_put_button(g_ds.pal[i], x, t, full ? r1 : x + half, t + bh, ds_pal_font());
    }
    float gy = who + ds_px(28), wy = gy + step + ds_px(4);
    if (wars && DS_IN(who, ds_px(24))) ds_put(g_ds.who_head, r0, who - off, r1, who - off + ds_px(24), ds_head_font());
    else ds_hide(g_ds.who_head);
    for (int k = 0; k < 2; k++) {
        float x = r0 + (half + ds_px(6)) * (float)k;
        if (wars && DS_IN(gy, bh)) ds_put_button(g_ds.giver[k], x, gy - off, x + half, gy - off + bh, ds_pal_font());
        else ds_hide(g_ds.giver[k]);
    }
    if (wars && DS_IN(wy, ds_px(24))) ds_put(g_ds.war_head, r0, wy - off, r1, wy - off + ds_px(24), ds_head_font());
    else ds_hide(g_ds.war_head);
#undef DS_IN
    ds_pane_bar(DS_P_ITEMS);
    g_ds.giver_placed = g_ds.declare_on = -1;
}

// its controls placed for the window as it is, the scale's sizes: the title over the players, Close under the items
internal void ds_place(void) {
    ee_window *win = game_window();
    int w = (int)window_get_width(win), h = (int)window_get_height(win);
    if (w == g_ds.w && h == g_ds.h) return;
    g_ds.w = w, g_ds.h = h;
    // the form's design by the scale: the window's width over the scale, 768 high
    ui_form_set_design_size(g_ds.form, (int)((float)w / ds_scale() + 0.5f), (int)DS_DESIGN_H);
    struct ds_cols c = ds_columns();
    float fl = DS_LEFT * (float)w, fr = DS_RIGHT * (float)w, ft = DS_TOP * (float)h, fb = DS_BOTTOM * (float)h;
    ds_put(g_ds.backdrop, fl, ft, fr, fb, NULL);
    ui_control_set_border(g_ds.backdrop, ds_bevel());
    ds_put(g_ds.title, c.l0, c.top, c.l1, c.top + ds_px(44), ui_font_title(ds_font_px(34)));
    ds_put_button(g_ds.close, c.r0, c.bottom - ds_px(DS_BTN_H), c.r1, c.bottom, ds_btn_font());
    for (int i = 0; i < DS_LEGEND; i++) {
        float t = c.bottom - ds_px(22) * (float)(DS_LEGEND - i);
        ds_put(g_ds.legend[i], c.l0 + ds_px(4), t, c.l1, t + ds_px(22), ds_small_font());
    }
    if (g_ds.measure) ui_control_change_font(g_ds.measure, ds_body_font());
    ds_place_rows();
    ds_mid_layout(1);
    ds_place_items();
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
// a button's text set when it changed, black (its colour after it: the caller's)
internal void ds_button_set(ee_ui_control *b, char *cache, const char *text, ee_font *font) {
    if (!b || !strcmp(cache, text)) return;
    os_strcpyn(cache, text, DS_TEXT);
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    button_set_text(b, w, font);
    wstring_free(w);
    ds_text_white(ui_button_get_text((ee_ui_button *)b));
}

internal const char *ds_relation_word(int rel) { return word(rel == REL_ALLIED ? "allied" : rel == REL_NEUTRAL ? "neutral" : "at_war"); }
// you and player j: one word (outside scenarios always), else yours / its - a stance is one way in a scenario
internal void ds_relation(char *out, size_t cap, int me, int j) {
    out[0] = 0;
    if (!me) return;
    int a = relation_of(me, j), b = relation_of(j, me);
    if (a == b) snprintf(out, cap, "%s", ds_relation_word(a));
    else snprintf(out, cap, "%s / %s", ds_relation_word(a), ds_relation_word(b));
}
internal int ds_round(float o) { return (int)(o < 0 ? o - 0.5f : o + 0.5f); }
// an AI's opinion of player me in words and number ("friendly (+32)"); "" for a human (no opinion kept)
internal void ds_opinion(char *out, size_t cap, int ai, int me) {
    out[0] = 0;
    if (!mod_ai(ai) || me <= 0 || me >= 16) return;
    float o = g_opinion[ai][me];
    const char *k = o < -50 ? "op_hostile" : o < -15 ? "op_unfriendly" : o <= 15 ? "op_indifferent" : o <= 50 ? "op_friendly" : "op_trusting";
    snprintf(out, cap, "%s (%+d)", word(k), ds_round(o));
}
// "Allied with: A, B" - player j's relation rel towards the others, "nobody" when none
internal void ds_who(char *out, size_t cap, const char *title, int j, int rel) {
    int n = snprintf(out, cap, "%s: ", word(title)), any = 0;
    for (int k = 1; k < nplayers() && n > 0 && (size_t)n < cap; k++) {
        ee_player *pk = player_at(k);
        if (k == j || !pk || is_out(pk) || relation_of(j, k) != rel) continue;
        n += snprintf(out + n, cap - (size_t)n, "%s%s", any++ ? ", " : "", player_name(pk));
    }
    if (!any && n > 0 && (size_t)n < cap) snprintf(out + n, cap - (size_t)n, "%s", word("ds_nobody"));
}

// THE TIMELINE'S LINES. A text's width in the body's font: measured by a label kept for it (not shown) - an estimate
// when it measures nothing
internal float ds_width(const char *s) {
    float w = ui_label_measure(g_ds.measure, s);
    return w > 0 || !*s ? w : (float)strlen(s) * ds_px(18) * 0.5f;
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
// a label's width (window pixels)
internal float ds_line_width(ee_ui_control *c) { return c ? ui_control_get_right(c) - ui_control_get_left(c) : 0; }
// s as it fits into width px in the body's font: cut with "..." when it is wider (width 0: as it is)
internal void ds_fit(char *out, const char *s, float width) {
    os_strcpyn(out, s, DS_TEXT);
    if (width <= 0 || ds_width(out) <= width) return;
    for (int n = (int)strlen(out); n > 0; n--) {
        snprintf(out + n, (size_t)(DS_TEXT - n), "...");
        if (ds_width(out) <= width) return;
        out[n] = 0;
    }
}
internal float ds_chat_width(void) { return g_ds.chat[0] ? ui_control_get_right(g_ds.chat[0]) - ui_control_get_left(g_ds.chat[0]) : 0; }
// the timeline's labels from vis (bottom up: vis[0] the lowest), grey where sys
internal void ds_chat_show(char (*vis)[DS_TEXT], const uint8_t *sys, int got) {
    for (int i = 0; i < DS_CHAT; i++) {   // line i from the top shows vis[chat_n - 1 - i]
        int v = g_ds.chat_n - 1 - i;
        int on = i < g_ds.chat_n && v >= 0 && v < got;
        float c = on && sys[v] ? DS_GREY : 1;
        ds_label_rgb(g_ds.chat[i], c, c, c);
        ds_set(g_ds.chat[i], g_ds.chat_text[i], on ? vis[v] : "");
    }
}
// you selected: your relations, your lord and vassals, the tributes running (top down from the line scrolled to)
internal void ds_self_fill(int me) {
    static char top[(12 + TREATY_PAYS) * 4][DS_TEXT], vis[DS_CHAT][DS_TEXT];   // (the UI's thread alone)
    static uint8_t sys[DS_CHAT];
    char lines[12 + TREATY_PAYS][DS_TEXT], part[4][DS_TEXT];
    int n = 0, got = 0;
    float width = ds_chat_width();
    ds_who(lines[n++], DS_TEXT, "ds_allied_with", me, REL_ALLIED);
    ds_who(lines[n++], DS_TEXT, "ds_neutral_with", me, REL_NEUTRAL);
    ds_who(lines[n++], DS_TEXT, "ds_at_war_with", me, REL_ENEMY);
    if (is_vassal(me) && player_at(g_lord[me])) snprintf(lines[n++], DS_TEXT, "%s: %s", word("your_lord"), player_name(player_at(g_lord[me])));
    for (int k = 1; k < 16 && n < 12; k++)
        if (k != me && g_lord[k] == me && is_vassal(k) && player_at(k)) snprintf(lines[n++], DS_TEXT, "%s: %s", word("your_vassal"), player_name(player_at(k)));
    int head = 0;
    for (int k = 0; k < TREATY_PAYS && n < 12 + TREATY_PAYS - 1; k++) {
        if (!g_tr_pay[k].left || (g_tr_pay[k].from != me && g_tr_pay[k].to != me)) continue;
        if (!head++) snprintf(lines[n++], DS_TEXT, "%s", word("ds_tr_running"));
        ee_player *pf = player_at(g_tr_pay[k].from), *pt = player_at(g_tr_pay[k].to);
        snprintf(lines[n++], DS_TEXT, "  %s -> %s: %d %s (%d %s)", g_tr_pay[k].from == me ? word("ds_you") : pf ? player_name(pf) : "?",
                 g_tr_pay[k].to == me ? word("ds_you") : pt ? player_name(pt) : "?", g_tr_pay[k].amount, word(k_tr_res[g_tr_pay[k].res & 7]),
                 g_tr_pay[k].left, word("ds_min_left"));
    }
    // top down: the lines' parts in order, then from the first scrolled to bottom up for ds_chat_show (blank under them)
    for (int i = 0; i < n; i++) {
        int k = width > 0 ? ds_wrap(lines[i], width, part, 4) : 0;
        for (int p = 0; p < k && got < (int)(sizeof top / sizeof *top); p++) os_strcpyn(top[got++], part[p], DS_TEXT);
    }
    struct ds_pane *p = &g_ds.pane[DS_P_CHAT];
    p->back = 0, p->total = got;
    ds_pane_clamp(p);
    int first = ds_pane_first(p);
    for (int i = 0; i < g_ds.chat_n; i++) {
        int t = first + g_ds.chat_n - 1 - i;   // vis[i]: the line i from the bottom
        os_strcpyn(vis[i], t < got ? top[t] : "", DS_TEXT);
        sys[i] = 0;
    }
    ds_chat_show(vis, sys, g_ds.chat_n);
    ds_pane_bar(DS_P_CHAT);
}
// the talk with player j as the timeline shows it, when it or the player changed: all its lines wrapped, from the
// newest back (TALK_LINES), a line "name: text" (between two others: "name -> name: text"), the mod's lines grey -
// shown from the one scrolled back to. Lines come while you read older ones: your place moves up with them
internal void ds_chat_fill(int j) {
    LONG seq = g_talk_seq;
    if (j == g_ds.chat_with && seq == g_ds.chat_seq) return;
    struct ds_pane *p = &g_ds.pane[DS_P_CHAT];
    int was = j == g_ds.chat_player ? p->total : -1;
    if (was < 0) p->pos = 0;   // another player: its newest
    g_ds.chat_player = j;
    g_ds.chat_with = j, g_ds.chat_seq = seq;
    int me = own_player();
    if (j && j == me) { ds_self_fill(me); return; }
    static char all[TALK_LINES * 8][DS_TEXT];   // bottom up (the UI's thread alone)
    static uint8_t sys[TALK_LINES * 8];
    int got = 0, cap = (int)(sizeof sys);
    float width = ds_chat_width();
    if (j >= 1 && j <= 15 && width > 0) {
        const struct talk_log *t = &g_talk_with[j];
        LONG n = t->n;
        for (LONG e = n - 1; e >= 0 && e >= n - TALK_LINES && got < cap; e--) {
            const struct talk_line *l = &t->line[e % TALK_LINES];
            char full[TALK_LEN + 160], part[8][DS_TEXT];
            ee_player *pf = l->from != TALK_SYSTEM ? player_at(l->from) : NULL, *pt = l->to ? player_at(l->to) : NULL;
            if (l->from == TALK_SYSTEM) snprintf(full, sizeof full, "%s", l->text);
            else if (pt && l->to != me && l->from != me && l->to != l->from) snprintf(full, sizeof full, "%s -> %s: %s", pf ? player_name(pf) : "?", player_name(pt), l->text);
            else snprintf(full, sizeof full, "%s: %s", pf ? player_name(pf) : "?", l->text);
            int k = ds_wrap(full, width, part, 8);
            while (k-- > 0 && got < cap) {
                os_strcpyn(all[got], part[k], DS_TEXT);
                sys[got++] = l->from == TALK_SYSTEM;
            }
        }
        if (!n) { os_strcpyn(all[got], word("ds_talk_empty"), DS_TEXT); sys[got++] = 1; }
    }
    p->back = 1, p->total = got;
    if (was >= 0 && p->pos > 0 && got > was) p->pos += got - was;
    ds_pane_clamp(p);
    ds_chat_show(all + p->pos, sys + p->pos, got - p->pos);
    ds_pane_bar(DS_P_CHAT);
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

// YOUR OFFER. An item added to the treaty with player j: a tribute given before by the same one grows, the rest is
// there once (peace and an alliance whoever gives them); a word's key when it can't be
internal const char *ds_tr_add(int j, int by, int kind, int res, int third, int amount) {
    if (j < 1 || j > 15) return "ds_tr_r_player";
    struct treaty *d = &g_ds_draft[j];
    int tribute = ds_tribute(kind);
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
// the amounts typed into the tributes' boxes taken into the treaty with j (one not a number yet: as it was)
internal void ds_tr_amounts_read(int j) {
    if (j < 1 || j > 15) return;
    struct treaty *d = &g_ds_draft[j];
    for (int i = 0; i < d->n; i++) {
        if (!ds_tribute(d->item[i].kind) || !g_ds.tr_amount[i]) continue;
        const char *t = edit_text(g_ds.tr_amount[i]);
        int v = t ? atoi(t) : 0;
        if (v <= 0 || v == g_ds.tr_amount_shown[i]) continue;
        d->item[i].amount = v > 1000000 ? 1000000 : v;
        g_ds.tr_amount_shown[i] = v;
    }
}
internal void ds_tr_fill(int j);
internal void ds_tr_del(int i) {
    int j = g_ds.sel;
    if (j < 1 || j > 15 || i < 0 || i >= g_ds_draft[j].n) return;
    ds_tr_amounts_read(j);
    struct treaty *d = &g_ds_draft[j];
    memmove(&d->item[i], &d->item[i + 1], (size_t)(d->n - 1 - i) * sizeof *d->item);
    d->n--;
    g_ds.status_now[j][0] = 0;
    ds_tr_fill(j);
}
// a tribute's once / each minute switched
internal void ds_tr_mode(int i) {
    int j = g_ds.sel;
    if (j < 1 || j > 15 || i < 0 || i >= g_ds_draft[j].n || !ds_tribute(g_ds_draft[j].item[i].kind)) return;
    struct treaty_item *it = &g_ds_draft[j].item[i];
    it->kind = it->kind == TI_TRIBUTE ? TI_TRIBUTE_MIN : TI_TRIBUTE;
    ds_tr_fill(j);
}
// whether giver by gives resource res in another line of the treaty than skip
internal int ds_tr_res_used(const struct treaty *d, int by, int res, int skip) {
    for (int k = 0; k < d->n; k++)
        if (k != skip && ds_tribute(d->item[k].kind) && d->item[k].by == by && d->item[k].res == res) return 1;
    return 0;
}
// a tribute's resource stepped to the next its giver doesn't give in another line (food, wood, stone, gold, iron)
internal void ds_tr_res(int i) {
    int j = g_ds.sel;
    if (j < 1 || j > 15 || i < 0 || i >= g_ds_draft[j].n || !ds_tribute(g_ds_draft[j].item[i].kind)) return;
    struct treaty_item *it = &g_ds_draft[j].item[i];
    for (int step = 1; step < 5; step++) {
        int r = 2 + (it->res - 2 + step) % 5;
        if (!ds_tr_res_used(&g_ds_draft[j], it->by, r, i)) { it->res = (uint8_t)r; break; }
    }
    ds_tr_fill(j);
}
// Propose, What would it take: the treaty to player j as the mod's message (ai/treaty.c answers it on every PC)
internal void ds_tr_send(int op) {
    int j = g_ds.sel, me = own_player();
    if (j < 1 || j > 15 || me < 1 || j == me) return;
    ds_tr_amounts_read(j);
    struct treaty t = g_ds_draft[j];
    if (!t.n) { os_strcpyn(g_ds.status_now[j], word("ds_tr_r_empty"), DS_TEXT); ds_tr_fill(j); return; }
    t.from = (uint8_t)me, t.to = (uint8_t)j, t.op = (uint8_t)op;
    int sent = treaty_send(&t);
    os_strcpyn(g_ds.status_now[j], word(!sent ? "ds_tr_not_sent" : op == TR_ASK ? "ds_tr_asked" : "ds_tr_proposed"), DS_TEXT);
    if (g_log) log_locked("# diplomacy screen: treaty %s to P%d, %d items%s\n", op == TR_ASK ? "asked about" : "proposed", j, t.n, sent ? "" : " - NOT sent");
    ds_tr_fill(j);
}
// the answers arrived (to this PC's player): a proposal's into the offer's title, an accepted treaty emptied; an
// ask's price added to the treaty as your tribute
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
// your offer to player j as shown: its title with the last answer (or a hint while it is empty), a line an item
// ("You:" with its resource, amount and once / each minute, "Peace": mutual, "Khan: War on Hedda")
internal void ds_tr_fill(int j) {
    ds_mid_layout(0);
    const struct treaty *d = j >= 1 && j <= 15 ? &g_ds_draft[j] : NULL;
    int n = d ? d->n : 0, me = own_player();
    char t[DS_TEXT], what[DS_TEXT];
    for (int i = 0; i < TREATY_ITEMS; i++) {
        t[0] = 0;
        if (i < n) {
            const struct treaty_item *it = &d->item[i];
            const char *by = it->by == me ? word("ds_you") : player_name(player_at(it->by));
            if (ds_tribute(it->kind)) {
                snprintf(t, sizeof t, "%s:", by);
                ds_button_set(g_ds.tr_res[i], g_ds.tr_res_text[i], word(k_tr_res[it->res & 7]), ds_small_font());
                ds_button_set(g_ds.tr_mode[i], g_ds.tr_mode_text[i], word(it->kind == TI_TRIBUTE ? "ds_once" : "ds_per_minute"), ds_small_font());
                if (g_ds.tr_amount[i] && g_ds.tr_amount_shown[i] != it->amount) {
                    char num[16];
                    snprintf(num, sizeof num, "%d", (int)it->amount);
                    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
                    wstring_init_text(w, num);
                    edit_box_set_text(g_ds.tr_amount[i], w);
                    wstring_free(w);
                    g_ds.tr_amount_shown[i] = it->amount;
                }
            } else {
                treaty_item_text(it, what, sizeof what);
                if (it->kind == TI_PEACE || it->kind == TI_ALLIANCE) snprintf(t, sizeof t, "%s", what);
                else snprintf(t, sizeof t, "%s: %s", by, what);
            }
        }
        ds_set(g_ds.tr_line[i], g_ds.tr_text[i], t);
    }
    const char *st = d && g_ds.status_now[j][0] ? g_ds.status_now[j] : d && !n ? word("ds_tr_hint") : "";
    ds_set(g_ds.offer_head, g_ds.offer_text, word("ds_your_offer"));
    ds_fit(t, st, ds_line_width(g_ds.tr_status));
    ds_set(g_ds.tr_status, g_ds.tr_status_text, t);
    ds_label_rgb(g_ds.tr_status, DS_GREY, DS_GREY, DS_GREY);
}
// A PROPOSAL TO YOU: what player j proposes to you now - a treaty waiting for your answer (1), an AI's standing offer
// (2, as items: its alliance or peace, its capitulation - vassal and tribute), or nothing (0); head: who proposes
internal int ds_incoming(int j, struct treaty *t, char *head, int cap) {
    int me = own_player();
    ee_player *pj = j >= 1 && j <= 15 ? player_at(j) : NULL;
    memset(t, 0, sizeof *t);
    if (head) head[0] = 0;
    if (!pj || me < 1 || me > 15 || j == me || is_out(pj)) return 0;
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
// the card for player j: shown while j proposes something to you, its lines
internal void ds_in_fill(int j) {
    char head[DS_TEXT], t[DS_TEXT], what[DS_TEXT];
    struct treaty in;
    int k = ds_incoming(j, &in, head, sizeof head), me = own_player();
    g_ds.in_shown = k;
    g_ds.in_t = in;
    ds_mid_layout(0);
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
    ds_tr_fill(j);
}
// Counter: its items copied into your offer (yours there before replaced), to change and propose
internal void ds_in_counter(void) {
    int j = g_ds.sel;
    if (!g_ds.in_shown || j < 1 || j > 15) return;
    struct treaty *d = &g_ds_draft[j];
    d->n = 0;
    for (int i = 0; i < g_ds.in_t.n && d->n < TREATY_ITEMS; i++) d->item[d->n++] = g_ds.in_t.item[i];
    g_ds.status_now[j][0] = 0;
    ds_tr_fill(j);
}

// THE ITEMS for player j, when it or those in the game changed: give and ask for resources, peace, an alliance, its
// vassalage, war on each other player in the game
internal void ds_pal_items(int j) {
    int me = own_player(), mask = 0;
    for (int k = 1; k < nplayers() && k < 16; k++) {
        ee_player *pk = player_at(k);
        if (pk && !is_out(pk)) mask |= 1 << k;
    }
    if (j == g_ds.pal_for && mask == g_ds.pal_mask) return;
    g_ds.pal_for = j, g_ds.pal_mask = mask;
    static const uint8_t kinds[5][2] = { { TI_TRIBUTE, 0 }, { TI_TRIBUTE, 1 }, { TI_PEACE, 0 }, { TI_ALLIANCE, 0 }, { TI_VASSAL, 1 } };
    int n = 0;
    for (int i = 0; i < 5; i++) g_ds.pal_item[n].kind = kinds[i][0], g_ds.pal_item[n].by = kinds[i][1], g_ds.pal_item[n++].third = 0;
    for (int k = 1; k < 16 && n < DS_PAL; k++) {
        if (!(mask >> k & 1) || k == me || k == j) continue;
        g_ds.pal_item[n].kind = TI_WAR, g_ds.pal_item[n].by = 2, g_ds.pal_item[n++].third = (uint8_t)k;
    }
    g_ds.pal_n = n;
    if (g_ds.w) ds_place_items();
}
// who gives item i: you, the player selected j, or who the switch says
internal int ds_pal_by(int j, int i) {
    int me = own_player(), by = g_ds.pal_item[i].by;
    return by == 0 ? me : by == 1 ? j : g_ds.giver_them ? j : me;
}
// why item i can't be given now (treaty_check's word, a tribute of 1 gold - whether it can be paid is the offer's
// amount's), NULL: it can
internal const char *ds_pal_why(int j, int i) {
    int me = own_player(), by = ds_pal_by(j, i), kind = g_ds.pal_item[i].kind;
    if (kind == TI_VASSAL && !mod_ai(by)) return "ds_tr_r_vassal";
    struct treaty t;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)me, t.to = (uint8_t)j, t.n = 1;
    struct treaty_item it = { (uint8_t)kind, (uint8_t)by, (uint8_t)(ds_tribute(kind) ? 5 : 0), g_ds.pal_item[i].third, ds_tribute(kind) ? 1 : 0 };
    t.item[0] = it;
    const char *bad = treaty_check(&t);
    return bad && !strcmp(bad, "ds_tr_r_pay") ? NULL : bad;
}
// an item's click: into your offer - resources a line of 100 of the first its giver doesn't give yet (gold, food,
// wood, stone, iron; all five: 100 gold more) -, or why it can't be
internal void ds_pal_click(int i) {
    int j = g_ds.sel, me = own_player();
    if (j < 1 || j > 15 || j == me || i < 0 || i >= g_ds.pal_n) return;
    ds_tr_amounts_read(j);
    int kind = g_ds.pal_item[i].kind, by = ds_pal_by(j, i), res = 0;
    if (ds_tribute(kind)) {
        static const uint8_t order[5] = { 5, 2, 3, 4, 6 };
        for (int k = 0; k < 5 && !res; k++) if (!ds_tr_res_used(&g_ds_draft[j], by, order[k], -1)) res = order[k];
        if (!res) res = 5;
    }
    const char *bad = ds_pal_why(j, i);
    if (!bad) bad = ds_tr_add(j, by, kind, res, g_ds.pal_item[i].third, ds_tribute(kind) ? 100 : 0);
    if (bad) os_strcpyn(g_ds.status_now[j], word(bad), DS_TEXT); else g_ds.status_now[j][0] = 0;
    ds_tr_fill(j);
}
// whether you can declare war on j now (not at war, a player in the game, no fixed teams)
internal int ds_can_declare(int j) {
    int me = own_player();
    ee_player *pj = j >= 1 && j <= 15 ? player_at(j) : NULL;
    return pj && me >= 1 && j != me && !is_out(pj) && !TEAMS_LOCKED && relation_of(me, j) != REL_ENEMY;
}
// Declare war: the first click arms it, the second within DS_ARM_MS sends it (the mod's message: ai/treaty.c)
internal void ds_pal_fill(int j);
internal void ds_declare(void) {
    int j = g_ds.sel, me = own_player();
    if (!ds_can_declare(j)) return;
    uint32_t now = os_ticks();
    if (!g_ds.declare_armed || now - g_ds.declare_armed > DS_ARM_MS) {
        g_ds.declare_armed = now ? now : 1;
        ds_pal_fill(j);
        return;
    }
    g_ds.declare_armed = 0;
    struct treaty t;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)me, t.to = (uint8_t)j, t.op = TR_WAR;
    int sent = treaty_send(&t);
    if (!sent) os_strcpyn(g_ds.status_now[j], word("ds_tr_not_sent"), DS_TEXT);
    if (g_log) log_locked("# diplomacy screen: war declared on P%d%s\n", j, sent ? "" : " - NOT sent");
    ds_pal_fill(j);
    ds_tr_fill(j);
}
// the items as shown for player j: an item's text and grey while it can't be, who declares the wars, Declare war
internal void ds_pal_fill(int j) {
    ee_player *pj = j >= 1 && j <= 15 ? player_at(j) : NULL;
    ds_pal_items(j);
    ds_button_set(g_ds.giver[0], g_ds.giver_text[0], word("ds_you"), ds_pal_font());
    ds_button_set(g_ds.giver[1], g_ds.giver_text[1], pj ? player_name(pj) : "?", ds_pal_font());
    if (g_ds.giver_placed != g_ds.giver_them) {
        g_ds.giver_placed = g_ds.giver_them;
        for (int k = 0; k < 2; k++) if (g_ds.giver[k]) ui_control_change_font(g_ds.giver[k], k == g_ds.giver_them ? ds_head_font() : ds_pal_font());
    }
    for (int k = 0; k < 2; k++) {
        float c = k == g_ds.giver_them ? 1 : DS_GREY;
        ds_button_rgb(g_ds.giver[k], c, c, c);
    }
    for (int i = 0; i < g_ds.pal_n; i++) {
        const char *t = "";
        int kind = g_ds.pal_item[i].kind;
        if (ds_tribute(kind)) t = word(g_ds.pal_item[i].by ? "ds_ask_res" : "ds_give_res");
        else if (kind == TI_VASSAL) t = word("ds_ti_vassal");   // (the player selected becomes yours)
        else if (kind == TI_PEACE) t = word("ds_ti_peace");
        else if (kind == TI_ALLIANCE) t = word("ds_ti_alliance");
        else if (kind == TI_WAR && player_at(g_ds.pal_item[i].third)) t = player_name(player_at(g_ds.pal_item[i].third));
        char fit[DS_TEXT];
        ds_fit(fit, t, ds_line_width(g_ds.pal[i]) - ds_px(10));   // (a long name)
        ds_button_set(g_ds.pal[i], g_ds.pal_text[i], fit, ds_pal_font());
        float c = pj && ds_pal_why(j, i) ? 0.45f : 1;
        ds_button_rgb(g_ds.pal[i], c, c, c);
    }
    uint32_t now = os_ticks();
    if (g_ds.declare_armed && now - g_ds.declare_armed > DS_ARM_MS) g_ds.declare_armed = 0;
    int on = ds_can_declare(j);
    if (on != g_ds.declare_on) {
        g_ds.declare_on = on;
        struct ds_cols c = ds_columns();
        if (on) ds_put_button(g_ds.declare, c.r0, c.bottom - ds_px(DS_BTN_H + 10 + DS_BTN_H), c.r1, c.bottom - ds_px(DS_BTN_H + 10), ds_btn_font());
        else ds_hide(g_ds.declare);
    }
    ds_button_set(g_ds.declare, g_ds.declare_text, word(g_ds.declare_armed ? "ds_war_sure" : "ds_declare_war"), ds_btn_font());
    ds_button_rgb(g_ds.declare, 1, 0.4f, 0.35f);
}

// the buttons (one event kind: the event names the button)
internal uint32_t __thiscall ds_on_button(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)form; (void)arg;
    for (int i = 0; i < TREATY_ITEMS; i++) {
        if (ev == g_ds.tr_del_click[i]) ds_tr_del(i);
        if (ev == g_ds.tr_mode_click[i]) ds_tr_mode(i);
        if (ev == g_ds.tr_res_click[i]) ds_tr_res(i);
    }
    for (int i = 0; i < DS_PAL; i++) if (ev == g_ds.pal_click[i]) ds_pal_click(i);
    for (int k = 0; k < 2; k++) if (ev == g_ds.giver_click[k]) { g_ds.giver_them = k; ds_pal_fill(g_ds.sel); }
    if (ev == g_ds.propose_click) ds_tr_send(TR_PROPOSE);
    if (ev == g_ds.ask_click) ds_tr_send(TR_ASK);
    if (ev == g_ds.in_accept_click) ds_in_answer(1);
    if (ev == g_ds.in_reject_click) ds_in_answer(0);
    if (ev == g_ds.in_counter_click) ds_in_counter();
    if (ev == g_ds.declare_click) ds_declare();
    if (ev == g_ds.clear_click && g_ds.sel >= 1 && g_ds.sel <= 15) {
        g_ds_draft[g_ds.sel].n = 0;
        g_ds.status_now[g_ds.sel][0] = 0;
        ds_tr_fill(g_ds.sel);
    }
    return 0;
}

// the players' rows from the game as it is now: the dot the selected player's relation towards the row, the name in
// its colour, the selected AI's opinion of it (you selected: each AI's of you)
internal void ds_rows_fill(int me) {
    int n = 0, list[DS_ROWS];
    for (int j = 1; j < nplayers() && n < DS_ROWS; j++)
        if (player_at(j)) list[n++] = j;
    int moved = n != g_ds.rows;
    for (int i = 0; i < DS_ROWS; i++) {
        int j = i < n ? list[i] : 0;
        moved |= g_ds.row[i].player != j;
        g_ds.row[i].player = j;
    }
    g_ds.rows = n;
    if (g_ds.sel && !player_at(g_ds.sel)) g_ds.sel = 0;
    if (!g_ds.sel)
        for (int i = 0; i < n && !g_ds.sel; i++) if (list[i] != me) g_ds.sel = list[i];
    if (!g_ds.sel && n) g_ds.sel = list[0];
    if (moved || g_ds.sel != g_ds.sel_placed) ds_place_rows();
    int s = g_ds.sel;
    char t[DS_TEXT];
    for (int i = 0; i < n; i++) {
        int j = list[i], out = is_out(player_at(j));
        ee_player *pj = player_at(j);
        int rel = s && j != s && !out ? relation_of(s, j) : -1;
        g_ds.row[i].rel = rel;
        float rgb[3];
        if (rel >= 0) ds_rel_rgb(rel, rgb), ds_label_rgb(g_ds.row[i].cell[DS_DOT], rgb[0], rgb[1], rgb[2]);
        ds_set(g_ds.row[i].cell[DS_DOT], g_ds.row[i].text[DS_DOT], rel >= 0 ? "\x95" : "");   // a bullet (cp1252, cp1251 alike)
        if (out) rgb[0] = rgb[1] = rgb[2] = 0.5f;
        else ds_readable((const float *)player_color_at(pj), rgb);
        ds_label_rgb(g_ds.row[i].cell[DS_NAME], rgb[0], rgb[1], rgb[2]);
        struct treaty in;
        char you[64] = "", mark[32] = "";
        if (j == me) snprintf(you, sizeof you, " (%s)", word("ds_you"));
        if (is_vassal(j)) snprintf(mark, sizeof mark, " (%s)", word("ds_mark_vassal"));
        snprintf(t, sizeof t, "%s%s%s%s", player_name(pj), you, mark, ds_incoming(j, &in, NULL, 0) ? " *" : "");   // *: it proposes something
        char fit[DS_TEXT];
        ds_fit(fit, t, ds_line_width(g_ds.row[i].cell[DS_NAME]));
        ds_set(g_ds.row[i].cell[DS_NAME], g_ds.row[i].text[DS_NAME], fit);
        t[0] = 0;
        if (!out && s == me && j != me && mod_ai(j) && me >= 1) snprintf(t, sizeof t, "%+d", ds_round(g_opinion[j][me]));
        else if (!out && s != me && j != s && mod_ai(s)) snprintf(t, sizeof t, "%+d", ds_round(g_opinion[s][j]));
        ds_set(g_ds.row[i].cell[DS_OPINION], g_ds.row[i].text[DS_OPINION], t);
    }
    for (int i = n; i < DS_ROWS; i++)
        for (int c = 0; c < DS_COLS; c++) ds_set(g_ds.row[i].cell[c], g_ds.row[i].text[c], "");
}
// the conversation's header: the name, then its civilization, the relation, a lord or vassal, its opinion of you
internal void ds_header_fill(int me) {
    int j = g_ds.sel;
    ee_player *pj = j ? player_at(j) : NULL;
    const char *civ = pj ? player_civ(pj) : NULL;
    char t[DS_TEXT], part[DS_TEXT];
    ds_set(g_ds.name, g_ds.name_text, pj ? player_name(pj) : "");
    t[0] = 0;
    int o = 0;
#define DS_PART(...) do { snprintf(part, sizeof part, __VA_ARGS__); if (part[0]) o += snprintf(t + o, sizeof t - (size_t)o, "%s%s", o ? "  \xB7  " : "", part); } while (0)
    if (pj) {
        DS_PART("%s", civ ? civ : "");
        if (j == me) DS_PART("%s", word("ds_you"));
        else if (is_out(pj)) DS_PART("%s", word("defeated"));
        else {
            char rel[64];
            ds_relation(rel, sizeof rel, me, j);
            DS_PART("%s", rel);
            if (me && g_lord[j] == me && is_vassal(j)) DS_PART("%s", word("your_vassal"));
            else if (me && g_lord[me] == j && is_vassal(me)) DS_PART("%s", word("your_lord"));
            else if (is_vassal(j) && player_at(g_lord[j])) DS_PART("%s: %s", word("vassal"), player_name(player_at(g_lord[j])));
            char op[DS_TEXT];
            ds_opinion(op, sizeof op, j, me);
            if (op[0]) DS_PART("%s: %s", word("ds_opinion"), op);
        }
    }
#undef DS_PART
    char fit[DS_TEXT];
    ds_fit(fit, t, ds_line_width(g_ds.info));
    ds_set(g_ds.info, g_ds.info_text, fit);
}

// the screen from the game as it is now (the UI's thread, the update event)
internal void ds_refresh(void) {
    ee_player *mp = local_player();
    int me = mp ? player_get_index(mp) : 0;
    ds_rows_fill(me);
    ds_header_fill(me);
    int j = g_ds.sel;
    ds_tr_answers();
    ds_tr_amounts_read(j);   // (before the layout may change: it writes the boxes anew)
    ds_in_fill(j);
    ds_tr_fill(j);
    ds_pal_fill(j);
    ds_chat_fill(j);
}

// column k scrolled by steps (down: towards its end - the timeline's newest), what it shows placed anew; the texts
// read at the next frame (a row's name fitted to its place)
internal void ds_scroll(int k, int steps) {
    struct ds_pane *p = &g_ds.pane[k];
    int was = p->pos;
    p->pos += p->back ? -steps : steps;
    ds_pane_clamp(p);
    if (p->pos == was) return;
    if (k == DS_P_ROWS) ds_place_rows();
    else if (k == DS_P_CHAT) { g_ds.chat_with = -1; ds_chat_fill(g_ds.sel); }
    else { ds_place_items(); ds_pal_fill(g_ds.sel); }
    g_ds.refreshed = 0;
}
// the column whose bar (b) or area is at the form's x, y (-1 none): the items' only with another player selected
internal int ds_pane_at(float x, float y, int b) {
    int self = !g_ds.sel || g_ds.sel == own_player();
    for (int k = 0; k < DS_PANES; k++) {
        const struct ds_pane *p = &g_ds.pane[k];
        if ((k == DS_P_ITEMS && self) || y < p->top || y > p->bottom || x > p->x1 + ds_px(DS_BAR_W + 6)) continue;
        if (b ? p->total > p->shown && x >= p->x1 + ds_px(2) : x >= p->x0) return k;
    }
    return -1;
}
// the mouse, every frame: a press on a bar - its thumb held and dragged, beside it a page that way -, the wheel over
// a column (3 lines a notch, 2 rows or buttons)
internal void ds_mouse(void) {
    ee_ui_form *f = g_ds.form;
    ee_input_mouse *ms = input_mouse();
    if (!f || !ms || !g_ds.w) return;
    int down = input_mouse_buttons_at(ms)[0] & 1;
    float x = ui_form_get_mouse_x(f), y = ui_form_get_mouse_y(f);
    if (down && !g_ds.mouse_was) {
        int k = ds_pane_at(x, y, 1);
        if (k >= 0) {
            struct ds_pane *p = &g_ds.pane[k];
            if (y >= p->thumb_t && y <= p->thumb_b) g_ds.drag = k + 1, g_ds.drag_dy = y - p->thumb_t;
            else ds_scroll(k, (y < p->thumb_t ? -1 : 1) * (p->shown > 1 ? p->shown - 1 : 1));
        }
    }
    if (!down) g_ds.drag = 0;
    else if (g_ds.drag) {
        int k = g_ds.drag - 1;
        struct ds_pane *p = &g_ds.pane[k];
        float h = p->bottom - p->top, th = p->thumb_b - p->thumb_t;
        int room = p->total - p->shown;
        if (h > th && room > 0) {
            int first = (int)((y - g_ds.drag_dy - p->top) / (h - th) * (float)room + 0.5f);
            first = first < 0 ? 0 : first > room ? room : first;
            int want = p->back ? room - first : first;
            ds_scroll(k, p->back ? p->pos - want : want - p->pos);
        }
    }
    g_ds.mouse_was = down;
    int n = mouse_wheel_notches(), k = n ? ds_pane_at(x, y, 0) : -1;
    if (k >= 0) ds_scroll(k, -n * (k == DS_P_CHAT ? 3 : 2));   // (a notch up: back)
}

// the form's update event: every frame while it is shown - the mouse on the columns; a refresh twice a second, or at
// once when asked (0); the timeline at once when the talk has a new line
internal uint32_t __thiscall ds_on_update(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    ds_mouse();
    uint32_t now = os_ticks();
    if (g_ds.chat_seq != g_talk_seq && g_ds.w) ds_chat_fill(g_ds.sel);
    if (g_ds.refreshed && now - g_ds.refreshed < DS_REFRESH_MS) return 0;
    g_ds.refreshed = now ? now : 1;
    ds_refresh();
    return 0;
}
// a row's click: its player selected, shown at once
internal void ds_select(int player) {
    if (player != g_ds.sel) {
        ds_tr_amounts_read(g_ds.sel);   // what was typed for the one before stays its
        g_ds.declare_armed = 0;
        g_ds.pane[DS_P_ITEMS].pos = 0;   // its items from the top (the timeline: its newest, ds_chat_fill)
    }
    g_ds.sel = player;
    g_ds.refreshed = 0;
}
internal uint32_t __thiscall ds_on_row(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)form; (void)arg;
    for (int i = 0; i < g_ds.rows; i++)
        if (g_ds.row[i].click == ev && g_ds.row[i].player) ds_select(g_ds.row[i].player);
    return 0;
}

// a black text label put on the form, into group (placed by ds_place)
internal ee_ui_control *ds_label(ee_ui_form *f, int *index, const char *text, ee_font *font, unsigned group) {
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    ee_ui_control *c = text_label_new((unsigned)*index + 100, w, font, k_ds_none, f, index);
    wstring_free(w);
    if (!c) return NULL;
    ds_text_white(ui_label_get_text((ee_ui_label *)c));
    ui_form_put_in(f, c, group);
    return c;
}
// a button of the dialogs' look with text, into group, its click ds_on_button's (*click: its event, naming it)
internal ee_ui_control *ds_button(ee_ui_form *f, int *index, const char *text, ee_font *font, unsigned group, void **click) {
    ee_ui_control *b = button_new((unsigned long)*index + 100, NULL, NULL, NULL, k_ds_none, f, (unsigned long)*index, 1);
    void *ev = b ? ui_event_own(g_ds_btn_vt, (void *)ds_on_button) : NULL;
    if (!ev) return NULL;
    (*index)++;
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    button_set_text(b, w, font);
    wstring_free(w);
    ds_text_white(ui_button_get_text((ee_ui_button *)b));
    ui_button_set_focused_text_color((ee_ui_button *)b, k_ds_focus);
    ui_button_on_click(b, ev);
    *click = ev;   // (the button keeps the event)
    action_release(ev);
    ui_form_put_in(f, b, group);
    return b;
}
// a flat button without a text (a row's frame, the card's)
internal ee_ui_control *ds_frame(ee_ui_form *f, int *index, unsigned group) {
    ee_ui_control *b = button_new((unsigned long)*index + 100, NULL, NULL, NULL, k_ds_none, f, (unsigned long)*index, 0);
    if (!b) return NULL;
    (*index)++;
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, "");
    button_set_text(b, w, ds_body_font());
    wstring_free(w);
    ui_form_put_in(f, b, group);
    return b;
}
// an edit box of one line, the dialogs' look
internal ee_ui_control *ds_edit(ee_ui_form *f, int *index, unsigned long chars, unsigned group) {
    ee_ui_control *box = edit_box_line_new((unsigned)*index + 100, chars, k_ds_none, f, index);
    if (!box) return NULL;
    ui_control_set_bg_opacity(box, 0.4f);
    ui_form_put_in(f, box, group);
    return box;
}
// the players' rows - a flat button under its cells for the click - and the legend
internal int ds_make_players(ee_ui_form *f, int *index) {
    for (int i = 0; i < DS_ROWS; i++) {
        ee_ui_control *b = ds_frame(f, index, DS_G_ALWAYS);
        void *ev = b ? ui_event_own(g_ds_row_vt, (void *)ds_on_row) : NULL;
        if (!ev) return 0;
        ui_button_on_click(b, ev);
        g_ds.row[i].click = ev;   // (the button keeps the event: its pointer names the row)
        action_release(ev);
        g_ds.row[i].button = b;
        for (int c = 0; c < DS_COLS; c++)
            if (!(g_ds.row[i].cell[c] = ds_label(f, index, "", ds_body_font(), DS_G_ALWAYS))) return 0;
    }
    static const int rels[3] = { REL_ALLIED, REL_NEUTRAL, REL_ENEMY };
    char t[DS_TEXT];
    for (int i = 0; i < DS_LEGEND; i++) {
        if (i < 3) snprintf(t, sizeof t, "\x95 %s", ds_relation_word(rels[i]));
        else snprintf(t, sizeof t, "(%s) %s", word("ds_mark_vassal"), word("vassal"));
        if (!(g_ds.legend[i] = ds_label(f, index, t, ds_small_font(), DS_G_ALWAYS))) return 0;
        float rgb[3] = { 1, 1, 1 };
        if (i < 3) ds_rel_rgb(rels[i], rgb);
        ds_label_rgb(g_ds.legend[i], rgb[0], rgb[1], rgb[2]);
    }
    return 1;
}
// the conversation: the header, the timeline, the line to write in and Send, the card, your offer
internal int ds_make_conversation(ee_ui_form *f, int *index) {
    if (!(g_ds.name = ds_label(f, index, "", ds_name_font(), DS_G_ALWAYS))) return 0;
    if (!(g_ds.info = ds_label(f, index, "", ds_body_font(), DS_G_ALWAYS))) return 0;
    for (int i = 0; i < DS_CHAT; i++)
        if (!(g_ds.chat[i] = ds_label(f, index, "", ds_body_font(), DS_G_ALWAYS))) return 0;
    if (!(g_ds.measure = ds_label(f, index, "", ds_body_font(), DS_G_ALWAYS))) return 0;
    // the line to write in: an edit box of the mod's own kind (its keyboard: Enter sends)
    void **kb = edit_box_vtable_copy(g_ds_edit_vt, (int)(sizeof g_ds_edit_vt / sizeof *g_ds_edit_vt));
    ee_ui_control *box = kb ? ds_edit(f, index, TALK_LEN - 1, DS_G_OTHER) : NULL;
    if (!box) return 0;
    g_ds_edit_keyboard = (ui_control_update_keyboard_fn)*kb;
    *kb = (void *)ds_edit_keyboard;
    *(void ***)box = g_ds_edit_vt + 1;
    g_ds.input = box;
    ee_ui_control *send = button_new((unsigned long)*index + 100, NULL, NULL, NULL, k_ds_none, f, (unsigned long)*index, 1);
    void *ev = send ? ui_event_own(g_ds_send_vt, (void *)ds_on_send) : NULL;
    if (!ev) return 0;
    (*index)++;
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, word("ds_send"));
    button_set_text(send, w, ds_btn_font());
    wstring_free(w);
    ds_text_white(ui_button_get_text((ee_ui_button *)send));
    ui_button_set_focused_text_color((ee_ui_button *)send, k_ds_focus);
    ui_button_on_click(send, ev);
    action_release(ev);
    ui_form_put_in(f, send, DS_G_OTHER);
    g_ds.send = send;
    g_ds.chat_with = -1;
    // the card (its frame first: under its texts)
    if (!(g_ds.card = ds_frame(f, index, DS_G_FRAMES))) return 0;   // (not the card's group: its buttons' clicks)
    if (!(g_ds.in_head = ds_label(f, index, "", ds_head_font(), DS_G_CARD))) return 0;
    for (int i = 0; i < TREATY_ITEMS; i++)
        if (!(g_ds.in_line[i] = ds_label(f, index, "", ds_body_font(), DS_G_CARD))) return 0;
    if (!(g_ds.in_accept = ds_button(f, index, word("ds_accept"), ds_btn_font(), DS_G_CARD, &g_ds.in_accept_click))) return 0;
    if (!(g_ds.in_reject = ds_button(f, index, word("ds_reject"), ds_btn_font(), DS_G_CARD, &g_ds.in_reject_click))) return 0;
    if (!(g_ds.in_counter = ds_button(f, index, word("ds_counter"), ds_btn_font(), DS_G_CARD, &g_ds.in_counter_click))) return 0;
    // your offer
    if (!(g_ds.offer_head = ds_label(f, index, "", ds_head_font(), DS_G_OTHER))) return 0;
    if (!(g_ds.tr_status = ds_label(f, index, "", ds_body_font(), DS_G_OTHER))) return 0;
    for (int i = 0; i < TREATY_ITEMS; i++) {
        if (!(g_ds.tr_line[i] = ds_label(f, index, "", ds_body_font(), DS_G_OTHER))) return 0;
        if (!(g_ds.tr_res[i] = ds_button(f, index, "", ds_small_font(), DS_G_OTHER, &g_ds.tr_res_click[i]))) return 0;
        if (!(g_ds.tr_amount[i] = ds_edit(f, index, 7, DS_G_OTHER))) return 0;
        if (!(g_ds.tr_mode[i] = ds_button(f, index, "", ds_small_font(), DS_G_OTHER, &g_ds.tr_mode_click[i]))) return 0;
        if (!(g_ds.tr_del[i] = ds_button(f, index, "x", ds_body_font(), DS_G_OTHER, &g_ds.tr_del_click[i]))) return 0;
        g_ds.tr_amount_shown[i] = -1;
    }
    if (!(g_ds.propose = ds_button(f, index, word("ds_propose"), ds_btn_font(), DS_G_OTHER, &g_ds.propose_click))) return 0;
    if (!(g_ds.ask = ds_button(f, index, word("ds_ask"), ds_btn_font(), DS_G_OTHER, &g_ds.ask_click))) return 0;
    if (!(g_ds.clear = ds_button(f, index, word("ds_clear"), ds_btn_font(), DS_G_OTHER, &g_ds.clear_click))) return 0;
    return 1;
}
// the items: the items' buttons, who declares the wars, Declare war
internal int ds_make_items(ee_ui_form *f, int *index) {
    if (!(g_ds.who_head = ds_label(f, index, word("ds_war_who"), ds_head_font(), DS_G_OTHER))) return 0;
    for (int k = 0; k < 2; k++)
        if (!(g_ds.giver[k] = ds_button(f, index, "", ds_pal_font(), DS_G_OTHER, &g_ds.giver_click[k]))) return 0;
    char t[DS_TEXT];
    snprintf(t, sizeof t, "%s:", word("ds_ti_war_on"));
    if (!(g_ds.war_head = ds_label(f, index, t, ds_head_font(), DS_G_OTHER))) return 0;
    for (int i = 0; i < DS_PAL; i++)
        if (!(g_ds.pal[i] = ds_button(f, index, "", ds_pal_font(), DS_G_OTHER, &g_ds.pal_click[i]))) return 0;
    if (!(g_ds.declare = ds_button(f, index, "", ds_btn_font(), DS_G_OTHER, &g_ds.declare_click))) return 0;
    return 1;
}

// the form made (once): 0 no memory
internal int ds_make(void) {
    if (g_ds.form) return 1;
    ee_ui_form *f = ui_form_new(0, DS_CONTROLS, DS_GROUPS);
    if (!f) return 0;
    ui_form_place(f, DS_LEFT, DS_RIGHT, DS_TOP, DS_BOTTOM);
    int index = 0;
    // the backdrop - a label without a text, its background black and see-through, its border the frame: the first of
    // the form's controls, drawn under all the others, in the frames' group (the mouse's last)
    ui_form_group_hide(f, DS_G_ALWAYS, 0);   // (a form made shows only its group 0)
    if (!(g_ds.backdrop = ds_label(f, &index, "", ds_body_font(), DS_G_FRAMES))) return 0;
    ui_control_set_bg_opacity(g_ds.backdrop, DS_BACKDROP);
    float none[4] = { 1, 0, 1, 0 };   // placed by ds_place
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, word("diplomacy"));
    ee_ui_control *title = text_label_new((unsigned)index + 100, w, ui_font_title(ds_font_px(34)), none, f, &index);
    wstring_free(w);
    if (!title) return 0;
    ds_text_white(ui_label_get_text((ee_ui_label *)title));
    ui_form_put_in(f, title, DS_G_ALWAYS);
    ee_ui_control *close = button_new((unsigned long)index + 100, NULL, NULL, NULL, none, f, (unsigned long)index, 1);
    index++;
    void *ev = close ? ui_event_own(g_ds_close_vt, (void *)ds_on_close) : NULL;
    if (!ev) return 0;
    wstring_init_text(w, word("close"));
    button_set_text(close, w, ds_btn_font());
    wstring_free(w);
    ds_text_white(ui_button_get_text((ee_ui_button *)close));
    ui_button_set_focused_text_color((ee_ui_button *)close, k_ds_focus);
    ui_button_on_click(close, ev);
    action_release(ev);   // the button keeps its own reference
    ui_form_put_in(f, close, DS_G_ALWAYS);
    void *esc = ui_event_own(g_ds_escape_vt, (void *)ds_on_close);
    if (esc) ui_form_add_press_hotkey(f, 0x01, esc);   // DIK_ESCAPE; the form takes our reference over (no release)
    g_ds.form = f, g_ds.title = title, g_ds.close = close;
    if (!ds_make_players(f, &index) || !ds_make_conversation(f, &index) || !ds_make_items(f, &index)) return 0;
    // the columns' bars, labels with a thin frame: the thumb light grey and see-through, over its track (made after
    // it: drawn under) the backdrop's black a little darker; the items' with the items
    static const float grey[3] = { 0.65f, 0.65f, 0.65f };
    for (int k = 0; k < DS_PANES; k++) {
        unsigned group = k == DS_P_ITEMS ? DS_G_OTHER : DS_G_ALWAYS;
        if (!(g_ds.pane[k].thumb = ds_label(f, &index, "", ds_body_font(), group))) return 0;
        ui_control_set_bg_color(g_ds.pane[k].thumb, (void *)grey);
        ui_control_set_bg_opacity(g_ds.pane[k].thumb, 0.7f);
        if (!(g_ds.pane[k].track = ds_label(f, &index, "", ds_body_font(), group))) return 0;
        ui_control_set_bg_opacity(g_ds.pane[k].track, 0.4f);
    }
    void *up = ui_event_own(g_ds_update_vt, (void *)ds_on_update);
    if (!up) return 0;
    ui_form_set_form_update_event(f, up);   // (it keeps a reference of its own)
    action_release(up);
    g_ds.w = g_ds.h = 0;
    g_ds.index = index;
    g_ds.pal_for = -1;
    g_ds.mid_key = g_ds.giver_placed = g_ds.declare_on = -1;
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
    ds_mid_layout(1);      // the groups shown as they should be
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

// the edit box's text typed (the pipe's: as a player types it)
internal void ds_type(ee_ui_control *box, const char *text) {
    if (!box) return;
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    edit_box_set_text(box, w);
    wstring_free(w);
}
// dscreen [close | game | select P | rows | say TEXT | war | scroll ... | tr ...]: the mod's diplomacy screen shown (whatever the
// setting) or closed, or the game's shown, a player selected as a click on its row, the screen's texts, a column scrolled
// (scroll rows|chat|items N, as the wheel and the bars do), a chat line
// sent, Declare war clicked (twice declares); tr item I (the items' button I clicked), tr giver me|them (who
// declares the wars), tr res I (line I's resource stepped), tr add
// me|them KIND [RES|P] [A] (KIND tribute|minute|peace|alliance|war|vassal, RES 2-6 food..iron), tr amount I A (typed
// into line I's box), tr mode I, tr del I, tr propose, tr ask, tr clear, tr accept, tr reject, tr counter (a proposal
// to you), tr from (your offer sent as the player selected's to you) - a test's way to it without the mouse
internal void cmd_dscreen(char *out, const char *args) {
    if (!strncmp(args, "tr ", 3)) {
        const char *a = args + 3;
        int j = g_ds.sel, me = own_player();
        if (!strncmp(a, "item ", 5)) ds_pal_click(atoi(a + 5));
        else if (!strncmp(a, "giver ", 6)) { g_ds.giver_them = !strcmp(a + 6, "them"); ds_pal_fill(j); }
        else if (!strncmp(a, "add ", 4)) {
            char who[8], kind[16];
            int x = 0, n = 0;
            if (sscanf(a + 4, "%7s %15s %d %d", who, kind, &x, &n) < 2) { REPLY("error: tr add me|them KIND [RES|P] [A]\n"); return; }
            int k = !strcmp(kind, "tribute") ? TI_TRIBUTE : !strcmp(kind, "minute") ? TI_TRIBUTE_MIN : !strcmp(kind, "peace") ? TI_PEACE
                  : !strcmp(kind, "alliance") ? TI_ALLIANCE : !strcmp(kind, "war") ? TI_WAR : !strcmp(kind, "vassal") ? TI_VASSAL : TI_NONE;
            const char *bad = k ? ds_tr_add(j, !strcmp(who, "me") ? me : j, k, ds_tribute(k) ? x : 0, k == TI_WAR ? x : 0, n) : "ds_tr_r_empty";
            if (bad) { REPLY("error: %s\n", word(bad)); return; }
            ds_tr_fill(j);
        } else if (!strncmp(a, "amount ", 7)) {
            int i = -1, n = 0;
            if (sscanf(a + 7, "%d %d", &i, &n) < 2 || i < 0 || i >= TREATY_ITEMS) { REPLY("error: tr amount I A\n"); return; }
            char num[16];
            snprintf(num, sizeof num, "%d", n);
            ds_type(g_ds.tr_amount[i], num);
            ds_tr_amounts_read(j);
            ds_tr_fill(j);
        } else if (!strncmp(a, "mode ", 5)) ds_tr_mode(atoi(a + 5));
        else if (!strncmp(a, "res ", 4)) ds_tr_res(atoi(a + 4));
        else if (!strncmp(a, "del ", 4)) ds_tr_del(atoi(a + 4));
        else if (!strcmp(a, "propose")) ds_tr_send(TR_PROPOSE);
        else if (!strcmp(a, "ask")) ds_tr_send(TR_ASK);
        else if (!strcmp(a, "clear")) ds_on_button(g_ds.clear_click, NULL, 0);
        else if (!strcmp(a, "counter")) {
            if (!g_ds.in_shown) { REPLY("error: P%d proposes nothing to you (as last shown)\n", j); return; }
            ds_in_counter();
        } else if (!strcmp(a, "from")) {   // your offer, sent as the player selected's proposal to you (tests: a proposal to a human)
            struct treaty t = g_ds_draft[j];
            t.from = (uint8_t)j, t.to = (uint8_t)me, t.op = TR_PROPOSE;
            if (j < 1 || j > 15 || !t.n || !treaty_send(&t)) { REPLY("error: nothing written, or not sent\n"); return; }
            g_ds_draft[j].n = 0;
        } else if (!strcmp(a, "accept") || !strcmp(a, "reject")) {
            if (!g_ds.in_shown) { REPLY("error: P%d proposes nothing to you (as last shown)\n", j); return; }
            ds_in_answer(a[0] == 'a');
        } else { REPLY("error: tr item|giver|add|amount|res|mode|del|propose|ask|clear|accept|reject|counter|from\n"); return; }
        REPLY("ok: the treaty with P%d has %d items\n", j, j >= 1 && j <= 15 ? g_ds_draft[j].n : 0);
        return;
    }
    if (!strncmp(args, "close", 5)) { ds_close(); REPLY("ok: closed (if it was the top)\n"); return; }
    if (!strncmp(args, "scroll", 6)) {   // scroll rows|chat|items N: the column scrolled N steps down (back up: N < 0)
        char which[8] = "";
        int n = 0;
        if (sscanf(args + 6, "%7s %d", which, &n) < 2) { REPLY("error: scroll rows|chat|items N\n"); return; }
        int k = !strcmp(which, "rows") ? DS_P_ROWS : !strcmp(which, "chat") ? DS_P_CHAT : !strcmp(which, "items") ? DS_P_ITEMS : -1;
        if (k < 0) { REPLY("error: scroll rows|chat|items N\n"); return; }
        ds_scroll(k, n);
        REPLY("ok: %s at %d (%s) of %d, %d shown\n", which, g_ds.pane[k].pos, g_ds.pane[k].back ? "back" : "down", g_ds.pane[k].total, g_ds.pane[k].shown);
        return;
    }
    if (!strncmp(args, "select", 6)) {   // select P: as a click on P's row
        int p = atoi(args + 6);
        ds_select(player_at(p) ? p : 0);
        REPLY("ok: P%d selected\n", g_ds.sel);
        return;
    }
    if (!strcmp(args, "war")) {
        int could = ds_can_declare(g_ds.sel);
        ds_declare();
        REPLY("ok: Declare war clicked (%s)\n", !could ? "not possible" : g_ds.declare_armed ? "armed: click again" : "declared");
        return;
    }
    if (!strncmp(args, "rows", 4)) {   // the screen's texts as shown
        static const char *const rel[3] = { "allied", "WAR", "neutral" };   // by REL_ALLIED, REL_ENEMY, REL_NEUTRAL
        for (int i = 0; i < g_ds.rows; i++)
            REPLY("%-7s P%-2d %-30s %5s%s\n", g_ds.row[i].rel >= 0 && g_ds.row[i].rel < 3 ? rel[g_ds.row[i].rel] : "-", g_ds.row[i].player,
                  g_ds.row[i].text[DS_NAME], g_ds.row[i].text[DS_OPINION], g_ds.row[i].player == g_ds.sel ? "   <- selected" : "");
        REPLY("== %s | %s\n", g_ds.name_text, g_ds.info_text);
        REPLY("timeline (%d lines):\n", g_ds.chat_n);
        for (int i = 0; i < g_ds.chat_n; i++) REPLY("  | %s\n", g_ds.chat_text[i]);
        if (g_ds.in_shown) {
            REPLY("card (%s): %s\n", g_ds.in_shown == 2 ? "standing offer" : "treaty", g_ds.in_head_text);
            for (int i = 0; i < TREATY_ITEMS; i++) if (g_ds.in_text[i][0]) REPLY("  %s\n", g_ds.in_text[i]);
        }
        REPLY("%s  (%s)\n", g_ds.offer_text, g_ds.tr_status_text);
        int j = g_ds.sel;
        for (int i = 0; i < TREATY_ITEMS; i++) {
            if (!g_ds.tr_text[i][0]) continue;
            int trib = j >= 1 && j <= 15 && i < g_ds_draft[j].n && ds_tribute(g_ds_draft[j].item[i].kind);
            const char *t = trib && g_ds.tr_amount[i] ? edit_text(g_ds.tr_amount[i]) : NULL;
            REPLY("  [%d] %s%s%s%s%s%s%s\n", i, g_ds.tr_text[i], trib ? " " : "", trib ? g_ds.tr_res_text[i] : "", trib ? " [" : "", trib && t ? t : "",
                  trib ? "] " : "", trib ? g_ds.tr_mode_text[i] : "");
        }
        if (g_ds.input) { const char *t = edit_text(g_ds.input); REPLY("input: %s\n", t ? t : ""); }
        REPLY("items (wars declared by %s):", g_ds.giver_them ? "the player" : "you");
        for (int i = 0; i < g_ds.pal_n; i++) {
            const char *why = j >= 1 && j <= 15 ? ds_pal_why(j, i) : NULL;
            REPLY(" [%d] %s%s%s%s", i, g_ds.pal_text[i], why ? " (" : "", why ? why + 8 : "", why ? ")" : "");   // (the key past "ds_tr_r_")
        }
        REPLY("\ndeclare: %s\n", g_ds.declare_on ? g_ds.declare_text : "-");
        static const char *const pn[DS_PANES] = { "rows", "chat", "items" };
        REPLY("scrolled:");
        for (int k = 0; k < DS_PANES; k++)
            REPLY(" %s %d%s of %d (%d shown)", pn[k], g_ds.pane[k].pos, g_ds.pane[k].back ? " back" : "", g_ds.pane[k].total, g_ds.pane[k].shown);
        REPLY("\n");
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
