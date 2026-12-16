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
// them - the player 2026-12-12: lightened ones looked dull; a dark one of a personality's own and the game's blue lifted: ds_readable), a dot before it the relation of the player selected towards it (green allied, grey neutral, red at war: the
// same both ways outside scenarios, game/neutral.c), the selected AI's opinion of it in signs, +++ to --- (you selected: each
// AI's of you), (V) after a vassal's name, a star while it proposes something to you; a legend under them. A click
// selects the player (its row framed as a button is).
// THE CONVERSATION, middle: the selected player's name, and a line - its civilization, the relation, a lord or
// vassal, its opinion of you; under them one timeline of the talk with it (voice/chat.c THE TALK: what you said and it
// answered, its lines to others you read along, the mod's lines grey: your proposals, its proposals, the answers, a
// war declared), the newest at the bottom; at its end, scrolling with it (the player 2026-12-12: "should the build
// proposal maybe be in the scrollable chat view? that way it dosnt need a limit and dodnt take space when someone wants
// to read old chat"), a proposal of its to you waiting for your answer (a treaty, or an AI's standing offer: an
// alliance, a capitulation, a block's peace - diplo.c) as a framed card with Accept, Reject and Counter (its items
// copied into your offer, to change and propose), and under it your offer: its items a line each - a sentence with
// its words to click underlined (AN OFFER'S LINE AS A SENTENCE), a tribute's amount one of them (THE AMOUNT'S BOX)
// -, a button to take one out, the last answer or a hint under them. Under the timeline Propose - its text what the offer is (ai/treaty.c treaty_kind):
// Propose, Give (a gift, at once), Declare war (a second click within DS_ARM_MS declares it), Threaten; a threat
// refused leaves its war alone in the offer and the time left to declare it in the answer's line -, Clear, and the line to write in and Send (or Enter). A line
// goes out as the game's own chat line - every PC, the language model's answer, a human's screen as ever - to that
// player alone: your chat's recipients set to it (the chat form's and the game's diplomacy screen's messages) before
// the line and back to what they were after it. You selected: your relations and the tributes running instead.
// THE ITEMS, right (the player 2026-12-12: "give resource and receive resource" with the resource chosen in the
// offer's line; 2026-12-13: "unefy give and ask for resources to "Tribute" add the same actor toggle like for declare
// war on"): Tribute (a line "You give 100 (140) Gold" of a resource that giver doesn't give yet - who gives it, you
// or the player selected, the resource stepping through the five that giver doesn't give in another line), peace, an alliance, the player selected becoming your vassal, war
// (the player 2026-12-13: "declare war on should maybe also become a single entry? with 2 toggles for who and the
// target"; "decalre war should become an item, on its own its a declaration, combined with demands it becomes threat"
// - a line "You declare war on Temur": who declares it, you or the player selected, and on whom - the player selected
// first, then the others -, each a word in the line to click, stepping to the next war that can be; such a word is a
// player's name without its title, voice/persona.c persona_bare_name) - grey while it can't be
// (ai/treaty.c treaty_check: a click tells why).
// A RIGHT CLICK GOES THE OTHER WAY (the player 2026-12-16: "the buttons and toggle should react to right cliks to,
// moving in the oposite direction, like the color selector" - the setup screen's colour button): a word of a line that
// steps goes to the one before (who gives it: the other of the two, as a left click), an item's button takes its last
// line out of the offer again. These buttons are UIDualButtons (ds_button_dual); the others have no other way to go.
// A treaty written per player (kept while you look at another), emptied when accepted; the answers come back as lines
// of the timeline and, the last, in your offer's title.
// WHAT THE AI THINKS IN WORDS (the player 2026-12-15: "the price naming or full numbers should maybe be hidden into an
// debug mode only? leaving the player only with vaque hints and the ai's lines"): its opinion a word, its reasons and
// the list's opinions in signs, its refusals a hint (ai/haggle.c). [general] diplomacy_numbers (this PC's alone) shows
// the numbers and "What would it take?" beside Propose: an AI's price, added as your tribute.
#define DS_LEFT 0.1f   // its place: fractions of the window
#define DS_RIGHT 0.9f
#define DS_TOP 0.08f
#define DS_BOTTOM 0.92f
#define DS_ROWS 15        // the players' rows: every player but the world
#define DS_CONTROLS 340   // its control slots
#define DS_REFRESH_MS 500
#define DS_ARM_MS 4000    // Declare war's second click within it
#define DS_CHAT 24        // the timeline's lines at most (as many as fit are shown, one cut at each edge)
#define DS_CHAT_LH 24     // a line's height (design pixels)
#define DS_OFFER 15       // your offer's lines shown at once: their controls (as many as fit in the timeline, cut ones too)
#define DS_SEGS 4         // ... a line's texts at most: before, between and after its three places
#define DS_UNDER 23.5f    // ... the line under a word to click: this far under the offer's line's top (design pixels)
#define DS_TEXT 256
#define DS_PAL 7          // the items' buttons: tribute, peace, an alliance, vassalage, an income share, war, an alliance left
#define DS_LEGEND 4
enum { DS_DOT, DS_NAME, DS_OPINION, DS_COLS };
// the form's groups: the frames under the others; always; another player selected; its proposal to you. The mouse
// looks for its control through the groups from the last down and in a group takes the first shown one under it
// (UIForm::UpdateMouseLocation 0x10072CAF), a label too: a frame in a group of the buttons over it took their clicks
// (the player 2026-12-12: the players' names and Close under the backdrop) - the frames' group 0, looked at last
// (the last three THE AMOUNT'S BOX: the mouse finds a later group's control first - its click catcher, its panel
// over that, its boxes and buttons over the panel)
enum { DS_G_FRAMES, DS_G_ALWAYS, DS_G_OTHER, DS_G_CARD, DS_G_SHADE, DS_G_PANEL, DS_G_POPUP, DS_GROUPS };
// THE COLUMNS SCROLL (the player 2026-12-12: the players, the timeline and the items each on their own): a column shows
// what fits of what it holds, scrolled by pixels (the player 2026-12-12: "scrolling only works in full steps, are
// partial steps possible?") - a row its edge cuts is drawn cut (THE COLUMNS CUT AT THEIR EDGES) -, the wheel over it
// scrolls it, the game's scroll bar beside it while it holds more (the player 2026-12-12: "use the games scroll bar
// graphics"): the UI manager's pictures as UIScrollBar has them - the up and down arrows (a click a step: a line, a
// row, a button's step; held repeated after 500 ms every 100 ms as UIScrollButton's polls), the silver ball on the
// track (dragged, the column following the mouse; a click beside it a page), the track the slider's own: only its
// background, dark -, 20 x 20 at 1024 x 768 as the game's, grown with the scale. The wheel, an arrow and a page glide
// to where they go (DS_GLIDE_MS). The timeline counts from its newest line (back), a new line keeps what you scrolled
// back to in view; the others from their top
enum { DS_P_ROWS, DS_P_CHAT, DS_P_ITEMS, DS_PANES };
#define DS_BAR_W 20   // the bar's width (design pixels), inside the column's frame at its right
#define DS_PAD 6      // a column's frame to what it holds (design pixels)
enum { DS_PIC_UP, DS_PIC_UP_DOWN, DS_PIC_DOWN, DS_PIC_DOWN_DOWN, DS_PIC_BALL, DS_PICS };   // (_DOWN: pressed)
#define DS_GLIDE_MS 40.0f   // a scroll's glide: the way left shrinks to a third in about 45 ms
struct ds_pane {
    float x0, x1, top, bottom;   // the column's area in the window's pixels (the bar beside x1)
    float pos, to;               // pixels scrolled: from the top - with back from the bottom; where it glides to
    int back;
    float total, shown;          // the height of what it holds, of its area (pixels)
    float step;                  // an arrow's click (a line, a row, a button's step: pixels)
    float thumb_t, thumb_b;      // the ball as placed (both 0: no bar)
    ee_ui_control *track, *thumb, *up, *down;
    ee_ui_control *frame;        // its frame (the players' (the player 2026-12-12: "maybe the difrent sections should
                                 // get seperator/ a border?"): a dark field with the backdrop's thin light border,
                                 // the bar inside it - as the game's list boxes)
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
    ee_ui_control *name, *info, *why, *rg;   // the name, its line, the opinion of you and why, its role for you and why
    char name_text[DS_TEXT], info_text[DS_TEXT], why_text[DS_TEXT], rg_text[DS_TEXT];
    ee_ui_control *chat[DS_CHAT], *input, *send, *measure;
    char chat_text[DS_CHAT][DS_TEXT];
    struct { float t, l, r; int head; } chat_at[DS_CHAT];   // a label as placed: its top, left, right, title font (t -1: hidden)
    int chat_n;          // timeline labels in use (as fit)
    float chat_width;    // the timeline's width its talk was wrapped for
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
    // a proposal to you (the card, in the timeline: its title and lines the timeline's labels)
    ee_ui_control *card, *in_accept, *in_reject, *in_counter;
    void *in_accept_click, *in_reject_click, *in_counter_click;
    char in_head_text[DS_TEXT], in_text[TREATY_ITEMS][DS_TEXT];
    int in_shown;        // the player selected has one: 1 a treaty, 2 a standing offer (0 none)
    struct treaty in_t;  // ... as shown (accepted as shown)
    // your offer (in the timeline: its title and the answer the timeline's labels, an item a line of controls - each
    // line those of the item placed there, as the timeline is scrolled)
    struct ds_tr_line {
        ee_ui_control *txt[DS_SEGS], *who, *res, *amt, *del, *ul[3];   // ul: the lines under who, res and amt
        void *who_click, *res_click, *amt_click, *del_click;
        void *who_back, *res_back;   // (a right click)
        char text[DS_SEGS][DS_TEXT], who_text[DS_TEXT], res_text[DS_TEXT], amt_text[DS_TEXT];
        int of, item;        // the item it shows: of the treaty with player of (item -1: none)
        float at;            // its top as placed (-1: hidden)
        char laid[DS_TEXT];  // ... and what was laid out there: its sentence, words and colours (ds_tr_put's key)
    } tr[DS_OFFER];
    // the title, the answer; an item's text - one with words to click (a tribute, a war, an alliance left, an income
    // share): its sentence, "{1} gives {3} {2}"
    char offer_text[DS_TEXT], tr_status_text[DS_TEXT], tr_text[TREATY_ITEMS][DS_TEXT];
    char tr_pct[TREATY_ITEMS][8];   // ... an income share's percent (its tr_res_word)
    const char *tr_who_word[TREATY_ITEMS], *tr_res_word[TREATY_ITEMS];   // ... {1} who gives it; {2} a tribute's resource, a war's on whom
    char tr_amt[TREATY_ITEMS][32];   // ... {3} a tribute's amount, with what its giver pays for it: "1234 (1728)"
    // THE AMOUNT'S BOX: a tribute's amount typed, over the timeline
    struct {
        ee_ui_control *shade, *panel, *title, *label[2], *box[2], *fee, *ok, *cancel;   // label, box: received, paid
        void *shade_click, *ok_click, *cancel_click;
        int open, of, item;   // shown: for this item of the treaty with player of
        int focus;            // the keyboard still to give to its first box
        float rc[4];          // the panel's left, top, right, bottom: what the timeline holds there isn't drawn
        char was[2][16];      // the boxes' texts as last read (one typed into: the other follows)
        char title_text[DS_TEXT], fee_text[DS_TEXT], label_text[2][DS_TEXT];
    } amt;
    ee_ui_control *propose, *ask, *clear;
    void *propose_click, *ask_click, *clear_click;
    char propose_text[DS_TEXT];
    uint32_t propose_armed;   // os_ticks of a declaration's first click (0: not armed)
    char status_now[16][DS_TEXT];          // the last answer or hint per player
    LONG ans_seen[16], ask_seen[16];       // g_tr_answer's seq and ask_seq as read
    LONG game;           // g_tr_game as read
    // the items
    ee_ui_control *pal[DS_PAL];
    void *pal_click[DS_PAL], *pal_back[DS_PAL];   // (a left click, a right one)
    char pal_text[DS_PAL][DS_TEXT];
    struct { uint8_t kind, by; } pal_item[DS_PAL];   // by: 0 you, 1 the player selected (a war's: its line's)
    int pal_n, pal_for, pal_mask;          // the items made for that player, those in the game (bits)
    // the scrolling
    struct ds_pane pane[DS_PANES];
    int chat_player;     // the player the timeline was last filled for
    int drag;            // a bar's thumb held: its pane + 1 (0 none)
    float drag_dy;       // ... the mouse's place on it
    int mouse_was;       // the left button down at the last frame
    int rep, rep_dir;    // an arrow held: its pane + 1 (0 none), its way
    uint32_t rep_at;     // ... os_ticks of its next step
    uint32_t glide_at;   // os_ticks of the glides' last frame
    float tl_h, tl_block_h;   // the timeline's height, its offer's and card's (design pixels: its rows as last built)
    ee_bitmap *pic[DS_PICS];   // the bars' pictures at the scale (the manager's scaled: one each, shared by the bars)
    float pic_base[DS_PICS];   // ... the manager's own scale
    uint32_t pic_mode;   // a picture button's display mode shown (0: hidden)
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
internal float k_ds_focus[3] = { 1, 0.85f, 0.45f };   // a button's text under the mouse
internal float k_ds_word_focus[3] = { 1, 1, 1 };      // ... a word's to click in an offer's line (in a colour of its own)
#define DS_GREY 0.6f        // the mod's lines, the answer, an item that can't be
#define DS_BACKDROP 0.72f   // the backdrop's opacity (black)
// a player's colour as the names show it: one of the game's own colours exactly (the player 2026-12-12: "use the
// game's exact colors" - its dark grey and purple too), a colour of its own (a personality's rgb) too dark to be read
// on the backdrop lifted (the same day: "more as a failsafe for custom colors than for the buidl in"): scaled until
// its strongest part is DS_DARK_MIN - its hue and saturation kept, as mixing with white would not (the names came out
// pale that way) -, black a grey. A strong blue stays dark at its strongest (the eye sees blue darkest: the game's
// blue, 0 0 1, has a lightness of 0.11): the game's blue (the player 2026-12-13: "deep blue is a bit hard to read,
// maybe give it a slight brightness boost after all") and a colour of its own still under DS_LUMA_MIN once scaled are
// mixed with white just until they reach it (the game's blue 0.21 0.21 1) - the game's other colours stay exact
#define DS_DARK_MIN 0.6f
#define DS_LUMA_MIN 0.3f    // Rec. 601's lightness: 0.299 red, 0.587 green, 0.114 blue
internal void ds_lift(float *c) {
    float l = 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2];
    if (l >= DS_LUMA_MIN) return;
    float t = (DS_LUMA_MIN - l) / (1 - l);
    for (int k = 0; k < 3; k++) c[k] += (1 - c[k]) * t;
}
internal void ds_readable(const float *in, float *out);
// player j's colour as its name shows it (out of the game: grey)
internal void ds_player_rgb(int j, float *rgb) {
    ee_player *pj = j >= 1 && j <= 15 ? player_at(j) : NULL;
    if (!pj || is_out(pj)) rgb[0] = rgb[1] = rgb[2] = 0.5f;
    else ds_readable((const float *)player_color_at(pj), rgb);
}
// a resource's colour (2 food .. 6 iron; the player 2026-12-13: "the resource colors for the give/ask resource
// items"): the minimap's, db\dbcolortable.dat's records Berries, Trees, Stone, Gold, Iron (the same in Art of
// Conquest's; the colour table the game reads holds only the players' - its records' first colour, black for these),
// a too dark one lifted (the trees' dark green)
internal void ds_res_rgb(int res, float *rgb) {
    static const float k[5][3] = { { 0.39f, 0.90f, 0.04f }, { 0.12f, 0.31f, 0.08f }, { 1, 1, 1 }, { 1, 0.75f, 0 }, { 1, 0.57f, 0.81f } };
    if (res < 2 || res > 6) { rgb[0] = rgb[1] = rgb[2] = 1; return; }
    ds_readable(k[res - 2], rgb);
}
internal void ds_readable(const float *in, float *out) {
    for (int c = 0; c < 3; c++) out[c] = in[c];
    for (int k = 0; k < (int)(sizeof k_color_names / sizeof *k_color_names); k++) {
        const float *t = color_rgb(k);
        if (!t || fabsf(t[0] - in[0]) >= 0.002f || fabsf(t[1] - in[1]) >= 0.002f || fabsf(t[2] - in[2]) >= 0.002f) continue;
        if (k == 0) ds_lift(out);   // blue: k_color_names' first, as the game's table
        return;
    }
    float v = in[0] > in[1] ? in[0] : in[1];
    v = v > in[2] ? v : in[2];
    if (v < DS_DARK_MIN)
        for (int c = 0; c < 3; c++) out[c] = v < 0.01f ? DS_DARK_MIN : in[c] * DS_DARK_MIN / v;
    ds_lift(out);
}

// Close and Escape: the screen down, when it is the top one (a box of the game's over it stays)
internal void ds_close(void) {
    if (g_ds.form && ui_current_form(ui_manager()) == g_ds.form) ui_form_hide_top();
}
internal uint32_t __thiscall ds_on_close(void *ev, ee_ui_form *form, uint32_t arg) { (void)ev; (void)form; (void)arg; ds_close(); return 0; }
internal void ds_amt_close(void);
// Escape: the amount's box down while it is open, else the screen
internal uint32_t __thiscall ds_on_escape(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    if (g_ds.amt.open) ds_amt_close();
    else ds_close();
    return 0;
}

// THE LAYOUT, in the design's pixels (THE SCALE): three columns inside the margin - the players (about a quarter of
// the panel), the conversation, the items (a fifth) -, on one grid (the player 2026-12-13: "the ui looks a bit messy,
// noting looks aligned properly"): across the three a head (the title, the name selected and its line), the frames
// from one top to one bottom, under them two rows of a button's height - the legend's two lines; Propose, What would
// it take?, Clear over the line to write in and Send; Close
#define DS_MARGIN 24
#define DS_GAP 16       // between the columns
#define DS_HEAD_H 112   // the head: the frames' top under it (the name, its line, the opinion and the role with their reasons)
#define DS_VGAP 10      // the frames to the rows under them, the rows apart
// every button and box one height, the game's diplomacy screen's (the player 2026-12-12): its OK 55 pixels high at
// 2560 x 1440, 29.3 of the design's; a stack of them 4 apart, the players' rows 2
#define DS_BTN_H 29.33f
#define DS_BTN_STEP (DS_BTN_H + 4)
#define DS_ROW_H (DS_BTN_H + 2)
// a GERectangle (bottom, left, right, top) in the window's pixels, on whole pixels (the player 2026-12-13: "the lower
// corners of the boxes ... standing over a pixel sometimes"): the scale puts the layout between pixels (1.875 at 1440
// rows), and a bevel's edges, each rounded its own way, met a pixel apart at a corner
internal float ds_whole(float v) { return floorf(v + 0.5f); }
internal void ds_rect(float *rc, float left, float top, float right, float bottom) { rc[0] = ds_whole(bottom), rc[1] = ds_whole(left), rc[2] = ds_whole(right), rc[3] = ds_whole(top); }
internal const float k_ds_none[4] = { 1, 0, 1, 0 };   // a control not in use: shrunk to the corner's pixel
internal void ds_hide(ee_ui_control *c) { if (c) ui_control_set_rectangle(c, (float *)k_ds_none); }
// the columns in the window's pixels: the players l0..l1, the conversation m0..m1, the items r0..r1; top..bottom; the
// frames ft..fb, the rows under them from row1 (the upper's top) and row2 (the lower's)
struct ds_cols { float l0, l1, m0, m1, r0, r1, top, bottom, ft, fb, row1, row2; };
internal struct ds_cols ds_columns(void) {
    struct ds_cols c;
    float l = DS_LEFT * (float)g_ds.w + ds_px(DS_MARGIN), r = DS_RIGHT * (float)g_ds.w - ds_px(DS_MARGIN), inner = (r - l) / ds_scale();
    float lw = inner * 0.24f, rw = inner * 0.22f;
    lw = lw < 180 ? 180 : lw > 250 ? 250 : lw;
    rw = rw < 170 ? 170 : rw > 230 ? 230 : rw;
    c.l0 = l, c.l1 = l + ds_px(lw), c.r1 = r, c.r0 = r - ds_px(rw);
    c.m0 = c.l1 + ds_px(DS_GAP), c.m1 = c.r0 - ds_px(DS_GAP);
    c.top = DS_TOP * (float)g_ds.h + ds_px(DS_MARGIN), c.bottom = DS_BOTTOM * (float)g_ds.h - ds_px(DS_MARGIN);
    c.ft = c.top + ds_px(DS_HEAD_H);
    c.row2 = c.bottom - ds_px(DS_BTN_H), c.row1 = c.row2 - ds_px(DS_VGAP + DS_BTN_H), c.fb = c.row1 - ds_px(DS_VGAP);
    return c;
}

internal ee_font *ds_body_font(void) { return ui_font_numbers(ds_font_px(18)); }
internal ee_font *ds_small_font(void) { return ui_font_numbers(ds_font_px(16)); }
internal ee_font *ds_head_font(void) { return ui_font_title(ds_font_px(18)); }
internal ee_font *ds_name_font(void) { return ui_font_title(ds_font_px(26)); }
// a button's: the names' and the lines' (the player 2026-12-13: "make the butttons use the same font as the text and
// names")
internal ee_font *ds_btn_font(void) { return ds_body_font(); }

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
    edit_box_center_text(e);   // its text in the middle, as the buttons' beside it
}

// the pixels a column's top is scrolled down by from what it holds' top
internal float ds_pane_off(const struct ds_pane *p) {
    float room = p->total - p->shown;
    return room <= 0 ? 0 : p->back ? room - p->pos : p->pos;
}
internal void ds_pane_clamp(struct ds_pane *p) {
    float room = p->total - p->shown;
    if (room < 0) room = 0;
    p->pos = p->pos > room ? room : p->pos < 0 ? 0 : p->pos;
    p->to = p->to > room ? room : p->to < 0 ? 0 : p->to;
}
// scrolled to px at once (no glide)
internal void ds_pane_set(struct ds_pane *p, float px) { p->pos = p->to = px; }
// THE COLUMNS CUT AT THEIR EDGES: what a column holds draws through a copy of its class's vtable made for that column,
// whose draw_polygons and draw_text cut the drawing to the column's frame (game/api/ui.c g_ui_clip) around the class's
// own - a row scrolled half out shows its half, up to the frame's border. Without a renderer that cuts (g_ui_clip.able:
// the own one) a row its edge would cut is left out. Its frame's inside: the column's area and its padding but the
// border's 2 pixels
struct ds_vt { int pane; void **orig; void *vt[UI_VT_ROOM]; ui_control_draw_polygons_fn polys; ui_control_draw_text_fn text; };
internal struct ds_vt g_ds_vt[12];
internal int g_ds_vt_n;
internal float ds_pane_cut_top(const struct ds_pane *p) { return p->top - ds_px(DS_PAD - 2); }
internal float ds_pane_cut_bottom(const struct ds_pane *p) { return p->bottom + ds_px(DS_PAD - 2); }
// a row from t to b shown in the column: inside it - with a renderer that cuts, any part
internal int ds_pane_shows(const struct ds_pane *p, float t, float b) {
    float lo = ds_pane_cut_top(p) - ds_px(0.5f), hi = ds_pane_cut_bottom(p) + ds_px(0.5f);
    return g_ui_clip.able ? b > lo + ds_px(0.5f) && t < hi - ds_px(0.5f) : t >= lo && b <= hi;
}
internal struct ds_vt *ds_vt_of(const ee_ui_control *c) {
    void **v = *(void ***)c;
    for (int i = 0; i < g_ds_vt_n; i++)
        if (v == g_ds_vt[i].vt + 1) return &g_ds_vt[i];
    return NULL;
}
internal void ds_cut(int k) {
    const struct ds_pane *p = &g_ds.pane[k];
    float s = ds_px(DS_PAD - 2);
    ui_clip_set(p->x0 - s, ds_pane_cut_top(p), p->x1 + s, ds_pane_cut_bottom(p));
}
// under the amount's box (THE AMOUNT'S BOX): what the timeline holds there is not drawn while it is open - the texts
// are drawn after the backgrounds, a line of the talk would stand in the box
internal int ds_under_amt(const ee_ui_control *c, const struct ds_vt *e) {
    const float *rc = g_ds.amt.rc;
    if (!g_ds.amt.open || e->pane != DS_P_CHAT) return 0;
    float top = ui_control_get_top(c), bottom = ui_control_get_bottom(c);
    if (bottom - top < ds_px(4)) top -= ds_px(DS_UNDER);   // (the line under a word: gone with its word, whose foot it is)
    return ui_control_get_right(c) > rc[0] && ui_control_get_left(c) < rc[2] && bottom > rc[1] && top < rc[3];
}
internal int __thiscall ds_draw_polygons(ee_ui_control *c) {
    struct ds_vt *e = ds_vt_of(c);
    if (!e) return 0;
    if (ds_under_amt(c, e)) return 1;
    ds_cut(e->pane);
    int r = e->polys(c);
    ui_clip_off();
    return r;
}
internal int __thiscall ds_draw_text(ee_ui_control *c) {
    struct ds_vt *e = ds_vt_of(c);
    if (!e) return 0;
    if (ds_under_amt(c, e)) return 1;
    ds_cut(e->pane);
    int r = e->text(c);
    ui_clip_off();
    return r;
}
// control c drawn cut to column k (0: no room for another copy)
internal int ds_cut_in(ee_ui_control *c, int k) {
    if (!c) return 1;
    void **v = *(void ***)c;
    struct ds_vt *e = NULL;
    for (int i = 0; i < g_ds_vt_n && !e; i++)
        if (g_ds_vt[i].orig == v && g_ds_vt[i].pane == k) e = &g_ds_vt[i];
    if (!e) {
        if (g_ds_vt_n >= (int)(sizeof g_ds_vt / sizeof *g_ds_vt)) return 0;
        e = &g_ds_vt[g_ds_vt_n++];
        e->pane = k, e->orig = v;
        ui_control_vtable_copy(e->vt, c);
        e->polys = (ui_control_draw_polygons_fn)*ui_vt_draw_polygons(e->vt);
        e->text = (ui_control_draw_text_fn)*ui_vt_draw_text(e->vt);
        *ui_vt_draw_polygons(e->vt) = (void *)ds_draw_polygons;
        *ui_vt_draw_text(e->vt) = (void *)ds_draw_text;
    }
    *(void ***)c = e->vt + 1;
    return 1;
}
// a column's frame placed (left, top, right, bottom in the window's pixels)
internal void ds_frame_put(int k, float left, float top, float right, float bottom) {
    ee_ui_control *f = g_ds.pane[k].frame;
    if (!f) return;
    ds_put(f, left, top, right, bottom, NULL);
    ui_control_set_border(f, ds_bevel());
}
// the items' frame: its place whatever they hold (none while you are selected: no items)
internal void ds_items_frame(int self) {
    struct ds_cols c = ds_columns();
    if (self) ds_hide(g_ds.pane[DS_P_ITEMS].frame);
    else ds_frame_put(DS_P_ITEMS, c.r0, c.ft, c.r1, c.fb);
}
// a button with a picture hidden by its display mode, not shrunk as the others: it draws its picture at its corner
// at the picture's size whatever its rectangle (the window's top left corner)
internal void ds_pic_show(ee_ui_control *c, int on) {
    uint32_t mode = on ? g_ds.pic_mode : 0;
    if (c && ui_control_get_mode_now(c) != mode) ui_control_set_display_mode(c, mode);
}
// its bar the column's height beside it: the up arrow, the track, the down arrow, the ball where it stands - none
// while all of it fits, or the column is too short for the arrows and the ball
internal void ds_pane_bar(int k) {
    struct ds_pane *p = &g_ds.pane[k];
    ds_pane_clamp(p);
    float b = ds_px(DS_BAR_W), x = p->x1 + ds_px(4), xr = x + b, tt = p->top + b, tb = p->bottom - b;
    int on = p->total > p->shown + ds_px(0.5f) && p->shown > 0 && tb - tt >= b;
    ds_pic_show(p->up, on); ds_pic_show(p->down, on); ds_pic_show(p->thumb, on);
    if (!on) {
        ds_hide(p->track);
        p->thumb_t = p->thumb_b = 0;
        return;
    }
    p->thumb_t = tt + (tb - tt - b) * ds_pane_off(p) / (p->total - p->shown);
    p->thumb_b = p->thumb_t + b;
    ds_put(p->up, x, p->top, xr, tt, NULL);
    ds_put(p->down, x, tb, xr, p->bottom, NULL);
    ds_put(p->track, x, tt, xr, tb, NULL);
    ds_put(p->thumb, x, p->thumb_t, xr, p->thumb_b, NULL);
}
// the bars' pictures at the scale's size: the manager's (20 x 20 at its scale) scaled as UISlider scales its ball
internal void ds_pics_scale(void) {
    float s = ds_px(DS_BAR_W) * 0.05f;
    for (int i = 0; i < DS_PICS; i++)
        if (g_ds.pic[i]) bitmap_set_xy_scale(g_ds.pic[i], g_ds.pic_base[i] * s, g_ds.pic_base[i] * s);
}

// THE PLAYERS: the rows in the column's frame and their frames (the selected one's a button's bevel, the others none),
// from the first scrolled to; the opinions at the right
internal void ds_place_rows(void) {
    struct ds_cols c = ds_columns();
    float ft = c.ft, fb = c.fb;
    float y0 = ft + ds_px(DS_PAD), x0 = c.l0 + ds_px(DS_PAD), x1 = c.l1 - ds_px(DS_PAD), rh = ds_px(DS_ROW_H);
    struct ds_pane *p = &g_ds.pane[DS_P_ROWS];
    ds_frame_put(DS_P_ROWS, c.l0, ft, c.l1, fb);
    p->top = y0, p->bottom = fb - ds_px(DS_PAD);
    p->shown = p->bottom - p->top;
    p->total = g_ds.rows ? rh * (float)g_ds.rows - ds_px(2) : 0, p->back = 0, p->step = rh;   // (a row's frame 2 short of its step)
    if (p->total > p->shown + ds_px(0.5f)) x1 -= ds_px(DS_BAR_W + 4);   // the bar's room
    p->x0 = x0, p->x1 = x1;
    ds_pane_clamp(p);
    float off = ds_pane_off(p);
    for (int i = 0; i < DS_ROWS; i++) {
        float y = y0 + rh * (float)i - off;
        int on = i < g_ds.rows && ds_pane_shows(p, y, y + ds_px(DS_ROW_H - 2));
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
        ds_put(g_ds.row[i].cell[DS_NAME], x0 + ds_px(22), yt, x1 - ds_px(52), yb, ds_body_font());
        ds_put(g_ds.row[i].cell[DS_OPINION], x1 - ds_px(50), yt, x1 - ds_px(8), yb, ds_body_font());
    }
    g_ds.sel_placed = g_ds.sel;
    ds_pane_bar(DS_P_ROWS);
}

internal int ds_tribute(int kind) { return kind == TI_TRIBUTE; }
// an item that names a third player, who and on whom (with whom) in its line: a war, an alliance left
internal int ds_third(int kind) { return kind == TI_WAR || kind == TI_LEAVE; }
// an item with a line of its own kind: who gives it, its text, a button that steps it (a war's on whom, a share's
// percent)
internal int ds_stepped(int kind) { return ds_third(kind) || kind == TI_SHARE; }

// THE CONVERSATION: the header, the timeline in its frame, under it Propose, What would it take?, Clear over the line
// to write in and Send (you selected: those hidden, the frame where it ends anyway - the columns' one bottom). Placed
// when the window or who is selected changed (you or another, a card or none: the groups shown); force: anyway
internal void ds_tl_place(void);
internal void ds_chat_fill(int j);
internal void ds_mid_layout(int force) {
    int j = g_ds.sel, me = own_player(), self = !j || j == me;
    int key = self | (!self && g_ds.in_shown) << 1;
    if (!force && key == g_ds.mid_key) return;
    int moved = force || (key & 1) != (g_ds.mid_key & 1) || g_ds.mid_key < 0;
    g_ds.mid_key = key;
    if (!g_ds.form || !g_ds.w) return;
    ui_form_group_hide(g_ds.form, DS_G_OTHER, self);
    ui_form_group_hide(g_ds.form, DS_G_CARD, !(key & 2));
    if (!moved) return;
    struct ds_cols c = ds_columns();
    float m0 = c.m0, m1 = c.m1, w = m1 - m0, y = c.fb, g = ds_px(8), bh = ds_px(DS_BTN_H), pad = ds_px(DS_PAD);
    ds_put(g_ds.name, m0, c.top, m1, c.top + ds_px(34), ds_name_font());
    ds_put(g_ds.info, m0, c.top + ds_px(36), m1, c.top + ds_px(60), ds_body_font());
    ds_put(g_ds.why, m0, c.top + ds_px(60), m1, c.top + ds_px(84), ds_body_font());
    ds_put(g_ds.rg, m0, c.top + ds_px(84), m1, c.top + ds_px(108), ds_body_font());
    if (!self) {   // Propose, What would it take?, Clear over the line to write in and Send: Send under Clear, as wide
        float cl = m1 - w * 0.24f, pr = m0 + w * 0.28f;
        ds_put_button(g_ds.propose, m0, c.row1, g_ds.ask ? pr : cl - g, c.row1 + bh, ds_btn_font());
        ds_put_button(g_ds.ask, pr + g, c.row1, cl - g, c.row1 + bh, ds_btn_font());
        ds_put_button(g_ds.clear, cl, c.row1, m1, c.row1 + bh, ds_btn_font());
        ds_put_edit(g_ds.input, m0, c.row2, cl - g, c.row2 + bh);
        ds_put_button(g_ds.send, cl, c.row2, m1, c.row2 + bh, ds_btn_font());
    }
    // the timeline in its frame, the bar's room always kept (the talk is wrapped to its width)
    float ft = c.ft;
    ds_frame_put(DS_P_CHAT, m0, ft, m1, y);
    ds_items_frame(self);
    struct ds_pane *p = &g_ds.pane[DS_P_CHAT];
    p->x0 = m0 + pad, p->x1 = m1 - pad - ds_px(DS_BAR_W + 4), p->top = ft + pad, p->bottom = y - pad;
    for (int i = 0; i < DS_CHAT; i++) g_ds.chat_at[i].t = -2;   // all placed anew
    for (int s = 0; s < DS_OFFER; s++) g_ds.tr[s].at = -2;
    g_ds.chat_with = -1;
    ds_chat_fill(j);
}

// THE ITEMS: in two columns, a resource line's, vassalage's and a war's the whole width. Laid
// out from the top, then shown where they fall in the column scrolled (a step a button's): one cut by its edge left out. The
// scroll bar inside the column at its right (the window's frame beside it): the items narrower while it shows
internal void ds_place_items(void) {
    struct ds_cols c = ds_columns();
    float pad = ds_px(DS_PAD), top = c.ft + pad, r0 = c.r0 + pad, r1 = c.r1 - pad, y = top;
    float lim = c.fb - pad;   // in its frame, over Declare war
    float bh = ds_px(DS_BTN_H), step = ds_px(DS_BTN_STEP), it[DS_PAL][2], end = top;
    int col = 0;
    for (int i = 0; i < g_ds.pal_n && i < DS_PAL; i++) {
        int kind = g_ds.pal_item[i].kind, full = ds_tribute(kind) || kind == TI_VASSAL || ds_stepped(kind);
        if (full && col) y += step, col = 0;
        it[i][0] = (float)col, it[i][1] = y;
        end = y + bh;
        if (full) y += step;
        else if (!(col ^= 1)) y += step;
    }
    struct ds_pane *p = &g_ds.pane[DS_P_ITEMS];
    if (end > lim + 0.5f) r1 -= ds_px(DS_BAR_W + 4);
    float half = (r1 - r0 - ds_px(6)) / 2;
    p->x0 = r0, p->x1 = r1, p->top = top, p->bottom = lim, p->back = 0, p->step = step;
    p->shown = lim - top;
    p->total = end - top;
    ds_pane_clamp(p);
    float off = ds_pane_off(p);
#define DS_IN(t, h) ds_pane_shows(p, (t) - off, (t) - off + (h))
    for (int i = 0; i < DS_PAL; i++) {
        if (i >= g_ds.pal_n || !DS_IN(it[i][1], bh)) { ds_hide(g_ds.pal[i]); continue; }
        int kind = g_ds.pal_item[i].kind, full = ds_tribute(kind) || kind == TI_VASSAL || ds_stepped(kind);
        float x = r0 + (half + ds_px(6)) * it[i][0], t = it[i][1] - off;
        ds_put_button(g_ds.pal[i], x, t, full ? r1 : x + half, t + bh, ds_btn_font());
    }
#undef DS_IN
    ds_pane_bar(DS_P_ITEMS);
    ds_items_frame(!g_ds.sel || g_ds.sel == own_player());
}

// its controls placed for the window as it is, the scale's sizes: the title over the players, Close under the items
internal void ds_place(void) {
    ee_window *win = game_window();
    int w = (int)window_get_width(win), h = (int)window_get_height(win);
    if (w == g_ds.w && h == g_ds.h) return;
    ds_amt_close();   // (placed for the window as it was)
    g_ds.w = w, g_ds.h = h;
    // the form's design by the scale: the window's width over the scale, 768 high
    ui_form_set_design_size(g_ds.form, (int)((float)w / ds_scale() + 0.5f), (int)DS_DESIGN_H);
    struct ds_cols c = ds_columns();
    float fl = DS_LEFT * (float)w, fr = DS_RIGHT * (float)w, ft = DS_TOP * (float)h, fb = DS_BOTTOM * (float)h;
    ds_put(g_ds.backdrop, fl, ft, fr, fb, NULL);
    ui_control_set_border(g_ds.backdrop, ds_bevel());
    ds_put(g_ds.title, c.l0, c.top, c.l1, c.top + ds_px(34), ds_name_font());   // the name's line: one font, one middle
    ds_put_button(g_ds.close, c.r0, c.row2, c.r1, c.row2 + ds_px(DS_BTN_H), ds_btn_font());
    for (int i = 0; i < DS_LEGEND; i++) {   // two by two in the rows' lines, the dots under the players' dots
        float t = i < 2 ? c.row1 : c.row2, x = c.l0 + ds_px(DS_PAD + 4) + (i & 1) * (c.l1 - c.l0) / 2;
        ds_put(g_ds.legend[i], x, t, i & 1 ? c.l1 : x + (c.l1 - c.l0) / 2, t + ds_px(DS_BTN_H), ds_small_font());
    }
    if (g_ds.measure) ui_control_change_font(g_ds.measure, ds_body_font());
    ds_pics_scale();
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
// an AI's opinion of player me in words ("friendly", with the numbers on "friendly (+32)"); "" for a human (no opinion kept)
internal void ds_opinion(char *out, size_t cap, int ai, int me) {
    out[0] = 0;
    if (!mod_ai(ai) || me <= 0 || me >= 16) return;
    float o = g_opinion[ai][me];
    const char *k = o < -50 ? "op_hostile" : o < -15 ? "op_unfriendly" : o <= 15 ? "op_indifferent" : o <= 50 ? "op_friendly" : "op_trusting";
    if (g_set.diplomacy_numbers) snprintf(out, cap, "%s (%+d)", word(k), ds_round(o));
    else snprintf(out, cap, "%s", word(k));
}
// an opinion in the players' list: signs, by the words' steps (the numbers on: the number)
internal void ds_opinion_mark(char *out, size_t cap, float o) {
    if (g_set.diplomacy_numbers) snprintf(out, cap, "%+d", ds_round(o));
    else snprintf(out, cap, "%s", o < -50 ? "---" : o < -15 ? "--" : o < -5 ? "-" : o <= 5 ? "\xB1" : o <= 15 ? "+" : o <= 50 ? "++" : "+++");   // (a plus-minus: cp1250, 1251, 1252 alike)
}
// player k's name as the player at this PC may read it: FIRST CONTACT (ai/contact.c) - one never met has none, also
// where another's line or state names it (its lord, the third of a line between two others)
internal const char *ds_name(int k) {
    int me = own_player();
    ee_player *pk = player_at(k);
    return !pk ? "?" : me && !have_met(me, k) ? word("ds_unknown_player") : player_name(pk);
}
// "Allied with: A, B" - player j's relation rel towards the others it has met, "nobody" when none
internal void ds_who(char *out, size_t cap, const char *title, int j, int rel) {
    int n = snprintf(out, cap, "%s: ", word(title)), any = 0;
    for (int k = 1; k < nplayers() && n > 0 && (size_t)n < cap; k++) {
        ee_player *pk = player_at(k);
        if (k == j || !pk || is_out(pk) || !have_met(j, k) || relation_of(j, k) != rel) continue;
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
// THE TIMELINE'S ROWS, a step of its scroll each, bottom up: with another player selected your offer's answer (or a
// hint), its items, its title, over them the card of its proposal to you - Accept, Reject and Counter, its lines, who
// proposes -, over them the talk's lines; you selected only those. A row's height by its kind
enum { DS_T_LINE, DS_T_GREY, DS_T_HEAD, DS_T_CARD_HEAD, DS_T_CARD, DS_T_BUTTONS, DS_T_ITEM, DS_T_ANSWER };
struct ds_trow { uint8_t kind; int16_t i; const char *text; };   // i: an item's index (DS_T_ITEM)
internal char g_ds_tl_text[TALK_LINES * 8][DS_TEXT];   // the talk wrapped, bottom up (you selected: top down)
internal uint8_t g_ds_tl_sys[TALK_LINES * 8];          // ... a line of the mod's (grey)
internal int g_ds_tl_wrapped, g_ds_tl_self;
internal struct ds_trow g_ds_tl[TALK_LINES * 8 + 2 * TREATY_ITEMS + 8];
internal int g_ds_tl_n;
internal float ds_trow_h(int kind) {   // (design pixels)
    return kind == DS_T_HEAD || kind == DS_T_CARD_HEAD ? 34 : kind == DS_T_BUTTONS ? DS_BTN_H + 14 : kind == DS_T_ITEM ? DS_BTN_STEP : DS_CHAT_LH;
}
internal float ds_tl_width(void) { struct ds_pane *p = &g_ds.pane[DS_P_CHAT]; return p->x1 > p->x0 ? p->x1 - p->x0 : 0; }
// you selected: your relations, your lord and vassals - top down
internal void ds_self_wrap(int me, float width) {
    char lines[12][DS_TEXT], part[4][DS_TEXT];
    int n = 0, got = 0, cap = (int)(sizeof g_ds_tl_sys);
    ds_who(lines[n++], DS_TEXT, "ds_allied_with", me, REL_ALLIED);
    ds_who(lines[n++], DS_TEXT, "ds_neutral_with", me, REL_NEUTRAL);
    ds_who(lines[n++], DS_TEXT, "ds_at_war_with", me, REL_ENEMY);
    if (is_vassal(me) && player_at(g_lord[me])) snprintf(lines[n++], DS_TEXT, "%s: %s", word("your_lord"), player_name(player_at(g_lord[me])));
    for (int k = 1; k < 16 && n < 12; k++)
        if (k != me && g_lord[k] == me && is_vassal(k) && player_at(k)) snprintf(lines[n++], DS_TEXT, "%s: %s", word("your_vassal"), player_name(player_at(k)));
    for (int i = 0; i < n; i++) {
        int k = width > 0 ? ds_wrap(lines[i], width, part, 4) : 0;
        for (int q = 0; q < k && got < cap; q++) os_strcpyn(g_ds_tl_text[got], part[q], DS_TEXT), g_ds_tl_sys[got++] = 0;
    }
    g_ds_tl_wrapped = got, g_ds_tl_self = 1;
}
// the talk with player j: all its lines wrapped, from the newest back (TALK_LINES), a line "name: text" (between two
// others: "name -> name: text"), the mod's lines grey
internal void ds_talk_wrap(int j, float width) {
    int got = 0, cap = (int)(sizeof g_ds_tl_sys), me = own_player();
    if (j >= 1 && j <= 15 && width > 0) {
        const struct talk_log *t = &g_talk_with[j];
        LONG n = t->n;
        for (LONG e = n - 1; e >= 0 && e >= n - TALK_LINES && got < cap; e--) {
            const struct talk_line *l = &t->line[e % TALK_LINES];
            char full[TALK_LEN + 160], part[8][DS_TEXT];
            ee_player *pf = l->from != TALK_SYSTEM ? player_at(l->from) : NULL, *pt = l->to ? player_at(l->to) : NULL;
            if (l->from == TALK_SYSTEM) snprintf(full, sizeof full, "%s", l->text);
            else if (pt && l->to != me && l->from != me && l->to != l->from) snprintf(full, sizeof full, "%s -> %s: %s", pf ? player_name(pf) : "?", ds_name(l->to), l->text);
            else snprintf(full, sizeof full, "%s: %s", pf ? player_name(pf) : "?", l->text);
            int k = ds_wrap(full, width, part, 8);
            while (k-- > 0 && got < cap) {
                os_strcpyn(g_ds_tl_text[got], part[k], DS_TEXT);
                g_ds_tl_sys[got++] = l->from == TALK_SYSTEM;
            }
        }
        if (!n) { os_strcpyn(g_ds_tl_text[got], word("ds_talk_empty"), DS_TEXT); g_ds_tl_sys[got++] = 1; }
    }
    g_ds_tl_wrapped = got, g_ds_tl_self = 0;
}
// the timeline's rows built from what is shown now, placed. Scrolled back into the talk, what grew under it - a new
// line, your offer's - keeps the talk where it is; another player selected: its newest (you: the top)
internal void ds_tl_rows(void) {
    int j = g_ds.sel, me = own_player(), self = !j || j == me || g_ds_tl_self, n = 0, cap = (int)(sizeof g_ds_tl / sizeof *g_ds_tl);
#define DS_ROW(k, ix, tx) do { if (n < cap) g_ds_tl[n].kind = (uint8_t)(k), g_ds_tl[n].i = (int16_t)(ix), g_ds_tl[n++].text = (tx); } while (0)
    if (!self && j >= 1 && j <= 15) {
        if (g_ds.tr_status_text[0]) DS_ROW(DS_T_ANSWER, 0, g_ds.tr_status_text);
        for (int i = g_ds_draft[j].n - 1; i >= 0; i--) DS_ROW(DS_T_ITEM, i, g_ds.tr_text[i]);
        DS_ROW(DS_T_HEAD, 0, g_ds.offer_text);
        if (g_ds.in_shown) {
            DS_ROW(DS_T_BUTTONS, 0, NULL);
            for (int i = g_ds.in_t.n - 1; i >= 0; i--) DS_ROW(DS_T_CARD, i, g_ds.in_text[i]);
            DS_ROW(DS_T_CARD_HEAD, 0, g_ds.in_head_text);
        }
    }
    int block = n;
    for (int i = 0; i < g_ds_tl_wrapped; i++) {
        int t = g_ds_tl_self ? g_ds_tl_wrapped - 1 - i : i;
        DS_ROW(g_ds_tl_sys[t] ? DS_T_GREY : DS_T_LINE, 0, g_ds_tl_text[t]);
    }
#undef DS_ROW
    float h = 0, bh = 0;   // its height, the offer's and the card's under the talk (design pixels)
    for (int k = 0; k < n; k++) {
        h += ds_trow_h(g_ds_tl[k].kind);
        if (k == block - 1) bh = h;
    }
    struct ds_pane *p = &g_ds.pane[DS_P_CHAT];
    if (g_ds.chat_player != j || p->back != !self) ds_pane_set(p, 0);
    else if (p->back && p->pos > 0 && p->pos >= ds_px(g_ds.tl_block_h)) {   // in the talk: what grew under it pushes it up
        p->pos += ds_px(h - g_ds.tl_h);
        p->to += ds_px(h - g_ds.tl_h);
    }
    g_ds.chat_player = j;
    g_ds.tl_h = h, g_ds.tl_block_h = bh;
    g_ds_tl_n = n, p->back = !self;
    ds_tl_place();
}
// the talk wrapped anew when it, the player or the timeline's width changed; the rows built
internal void ds_chat_fill(int j) {
    LONG seq = g_talk_seq;
    float width = ds_tl_width();
    if (j != g_ds.chat_with || seq != g_ds.chat_seq || width != g_ds.chat_width) {
        g_ds.chat_with = j, g_ds.chat_seq = seq, g_ds.chat_width = width;
        int me = own_player();
        if (j && j == me) ds_self_wrap(me, width); else ds_talk_wrap(j, width);
    }
    ds_tl_rows();
}
// a timeline label (i) for a row at top t, rh high: its kind's place - a title's text at the row's foot in the title
// font, the card's lines indented, the answer too -, its colour (the mod's lines and the answer grey), its text
internal void ds_tl_label(int i, const struct ds_trow *r, float t, float rh) {
    struct ds_pane *p = &g_ds.pane[DS_P_CHAT];
    int k = r->kind, head = k == DS_T_HEAD || k == DS_T_CARD_HEAD;
    float l = p->x0 + ds_px(k == DS_T_CARD ? 24 : k == DS_T_CARD_HEAD ? 10 : k == DS_T_ANSWER ? 12 : 0), lt = head ? t + rh - ds_px(28) : t;
    if (g_ds.chat_at[i].t != lt || g_ds.chat_at[i].l != l || g_ds.chat_at[i].r != p->x1 || g_ds.chat_at[i].head != head) {
        g_ds.chat_at[i].t = lt, g_ds.chat_at[i].l = l, g_ds.chat_at[i].r = p->x1, g_ds.chat_at[i].head = head;
        ds_put(g_ds.chat[i], l, lt, p->x1, lt + ds_px(head ? 28 : DS_CHAT_LH), head ? ds_head_font() : ds_body_font());
    }
    float c = k == DS_T_GREY || k == DS_T_ANSWER ? DS_GREY : 1;
    ds_label_rgb(g_ds.chat[i], c, c, c);
    ds_set(g_ds.chat[i], g_ds.chat_text[i], r->text ? r->text : "");
}
// AN OFFER'S LINE AS A SENTENCE (the player 2026-12-15: "clickable colored underscored inline text as part of the item
// message istead of the buttons" - the buttons before had their fixed widths, a name was cut to them, and a line read
// as a row of boxes). An item with something to choose is a sentence of language.eeai - ds_line_give "{1} gives {3}
// {2}", one for you and one for another player (the verb's form), in each language's own order ("Sie erklaeren
// Benedict den Krieg") - laid out piece by piece along the line: its texts labels; {1} who gives or declares it and {2}
// the resource, the other player or the percent the words to click - buttons without a frame, as wide as their word,
// each in its colour (a player's, a resource's, a share gold's; one dark on the backdrop lifted, ds_lift: a word to
// click must be read) with a line under it in that colour (underlined: to click - the game's fonts have no such
// style: a label without a text, its background the line, in the frames' group - the mouse finds the word first),
// the word white while the mouse is over it (a button's gold is a player's colour too); {3} a tribute's amount, a
// word to click too, white (THE AMOUNT'S BOX). A line wider than the timeline: its names cut ("..."), the longer first.
enum { DS_S_TEXT, DS_S_WHO, DS_S_RES, DS_S_AMOUNT };
struct ds_seg { int kind, gap; float w; char s[DS_TEXT]; };   // a piece: gap a space before it; s a text's
// sentence tpl in its pieces (at most max); the count
internal int ds_sentence(const char *tpl, struct ds_seg *seg, int max) {
    int n = 0, gap = 0;
    for (const char *s = tpl; *s && n < max;) {
        if (*s == ' ') { gap = 1; s++; continue; }
        struct ds_seg *g = &seg[n++];
        g->gap = gap, gap = 0, g->w = 0, g->s[0] = 0;
        if (s[0] == '{' && s[1] >= '1' && s[1] <= '3' && s[2] == '}') { g->kind = s[1] - '0'; s += 3; continue; }
        g->kind = DS_S_TEXT;
        int k = 0;
        while (*s && !(s[0] == '{' && s[1] >= '1' && s[1] <= '3' && s[2] == '}') && k < DS_TEXT - 1) g->s[k++] = *s++;
        while (k > 0 && g->s[k - 1] == ' ') k--, gap = 1;
        g->s[k] = 0;
    }
    return n;
}
// a space's width in the body's font (a text's own spaces at its ends measure nothing)
internal float ds_space(void) {
    float w = ds_width("a a") - ds_width("aa");
    return w > 0 ? w : ds_px(5);
}
#define DS_WORD_PAD 2     // a word to click: its button this much wider than it, each side (design pixels)
// item i of the treaty with the player selected as one text (the pipe's rows): its sentence, a word to click
// between underscores
internal void ds_tr_sentence(int i, char *out, int cap) {
    struct ds_seg seg[2 * DS_SEGS];
    int n = ds_sentence(g_ds.tr_text[i], seg, 2 * DS_SEGS), o = 0;
    out[0] = 0;
    for (int k = 0; k < n && o < cap - 1; k++) {
        const struct ds_seg *g = &seg[k];
        const char *sp = g->gap && k ? " " : "";
        if (g->kind == DS_S_TEXT) o += snprintf(out + o, (size_t)(cap - o), "%s%s", sp, g->s);
        else o += snprintf(out + o, (size_t)(cap - o), "%s_%s_", sp, g->kind == DS_S_WHO ? g_ds.tr_who_word[i] : g->kind == DS_S_RES ? g_ds.tr_res_word[i] : g_ds.tr_amt[i]);
    }
}
// an offer's line (s) showing item i of the treaty with the player selected, at top t: its sentence's pieces from the
// left (one without words to click: its text), take it out at the right
internal void ds_tr_put(int s, int i, float t) {
    struct ds_tr_line *L = &g_ds.tr[s];
    struct ds_pane *p = &g_ds.pane[DS_P_CHAT];
    int j = g_ds.sel;
    const struct treaty_item *it = &g_ds_draft[j].item[i];
    int lay = ds_tribute(it->kind) ? 1 : ds_stepped(it->kind) ? 2 : 0;
    const char *who = lay && g_ds.tr_who_word[i] ? g_ds.tr_who_word[i] : "", *res = lay && g_ds.tr_res_word[i] ? g_ds.tr_res_word[i] : "";
    const char *amt = lay == 1 ? g_ds.tr_amt[i] : "";
    float rgb[3][3] = { { 1, 1, 1 }, { 1, 1, 1 }, { 1, 1, 1 } };   // who; on whom, the resource (a share: gold's); the amount
    if (lay) {
        ds_player_rgb(it->by, rgb[0]);
        if (ds_third(it->kind)) ds_player_rgb(it->third, rgb[1]);
        else ds_res_rgb(lay == 2 ? 5 : it->res, rgb[1]);
        ds_lift(rgb[0]), ds_lift(rgb[1]);
    }
    char key[DS_TEXT];
    snprintf(key, sizeof key, "%d %02x%02x%02x %02x%02x%02x|%s|%s|%s|%s", lay, (int)(rgb[0][0] * 255), (int)(rgb[0][1] * 255), (int)(rgb[0][2] * 255),
             (int)(rgb[1][0] * 255), (int)(rgb[1][1] * 255), (int)(rgb[1][2] * 255), who, res, amt, g_ds.tr_text[i]);
    L->of = j, L->item = i;
    if (L->at != t || strcmp(L->laid, key)) {
        L->at = t;
        os_strcpyn(L->laid, key, DS_TEXT);
        float b = t + ds_px(DS_BTN_H), x0 = p->x0 + ds_px(12), dl = p->x1 - ds_px(30), room = dl - ds_px(6) - x0;
        ds_put_button(L->del, dl, t, p->x1, b, ds_body_font());
        struct ds_seg seg[2 * DS_SEGS];
        int n = 1;
        if (lay) n = ds_sentence(g_ds.tr_text[i], seg, 2 * DS_SEGS);
        else seg[0].kind = DS_S_TEXT, seg[0].gap = 0, os_strcpyn(seg[0].s, g_ds.tr_text[i], DS_TEXT);
        char word[3][DS_TEXT];   // who and res as they fit, the amount
        os_strcpyn(word[0], who, DS_TEXT);
        os_strcpyn(word[1], res, DS_TEXT);
        os_strcpyn(word[2], amt, DS_TEXT);
        float sp = ds_space(), pad = ds_px(DS_WORD_PAD);
        for (int pass = 0, first = 0; pass < 3; pass++) {
            float total = 0;
            for (int k = 0; k < n; k++) {
                struct ds_seg *g = &seg[k];
                g->w = g->kind == DS_S_TEXT ? ds_width(g->s) : g->kind == DS_S_AMOUNT && lay != 1 ? 0 : ds_width(word[g->kind - 1]) + 2 * pad;
                total += g->w + (g->gap && k ? sp : 0);
            }
            if (!lay || total <= room || pass == 2) break;
            int c = pass ? !first : ds_width(word[1]) > ds_width(word[0]);   // too wide: the longer name cut, then the other
            float w = ds_width(word[c]) - (total - room);
            first = c;
            ds_fit(word[c], c ? res : who, w > ds_px(30) ? w : ds_px(30));
        }
        float x = x0;
        int texts = 0, put[4] = { 0, 0, 0, 0 };
        for (int k = 0; k < n; k++) {
            struct ds_seg *g = &seg[k];
            if (g->gap && k) x += sp;
            if (g->kind == DS_S_TEXT) {
                if (texts < DS_SEGS) {
                    float in = k ? ds_px(1.5f) : 0;   // (a label's text begins that far inside it: the gaps before and after a word the same)
                    ds_put(L->txt[texts], x - in, t, lay ? x + g->w + ds_px(2) : dl - ds_px(6), b, ds_body_font());
                    ds_set(L->txt[texts], L->text[texts], g->s);
                    texts++;
                }
            } else if ((g->kind != DS_S_AMOUNT || lay == 1) && !put[g->kind]++) {
                int r = g->kind - 1;
                ee_ui_control *c = r == 2 ? L->amt : r ? L->res : L->who;
                float uy = t + ds_px(DS_UNDER), uh = (float)(ds_font_px(1.25f) ? ds_font_px(1.25f) : 1);
                ds_put(c, x, t, x + g->w, b, ds_btn_font());
                ds_button_set(c, r == 2 ? L->amt_text : r ? L->res_text : L->who_text, word[r], ds_btn_font());
                ds_button_rgb(c, rgb[r][0], rgb[r][1], rgb[r][2]);
                ds_put(L->ul[r], x + pad, uy, x + g->w - pad, uy + uh, NULL);
                ui_control_set_bg_color(L->ul[r], rgb[r]);
            }
            x += g->w;
        }
        for (int k = texts; k < DS_SEGS; k++) ds_hide(L->txt[k]), ds_set(L->txt[k], L->text[k], "");
        if (!put[DS_S_WHO]) ds_hide(L->who), ds_hide(L->ul[0]);
        if (!put[DS_S_RES]) ds_hide(L->res), ds_hide(L->ul[1]);
        if (!put[DS_S_AMOUNT]) ds_hide(L->amt), ds_hide(L->ul[2]);
    }
}
internal void ds_tr_hide(int s) {
    struct ds_tr_line *L = &g_ds.tr[s];
    L->item = -1;
    if (L->at == -1) return;
    L->at = -1;
    for (int k = 0; k < DS_SEGS; k++) ds_hide(L->txt[k]);
    ds_hide(L->who); ds_hide(L->res); ds_hide(L->amt); ds_hide(L->del);
    for (int k = 0; k < 3; k++) ds_hide(L->ul[k]);
}
// the timeline's rows placed where it is scrolled to - up from its foot (the talk with another player: back from the
// newest), down from its top (you) - those it shows (cut at its edges); the card's frame round what shows of it, the bar
internal void ds_tl_place(void) {
    struct ds_pane *p = &g_ds.pane[DS_P_CHAT];
    if (!g_ds.form || !g_ds.w || p->bottom <= p->top) return;
    int n = g_ds_tl_n, lines = 0, used = 0, card = 0, buttons = 0;
    float ct = 0, cb = 0;
    p->total = ds_px(g_ds.tl_h), p->shown = p->bottom - p->top, p->step = ds_px(DS_CHAT_LH);
    ds_pane_clamp(p);
    float y = p->back ? p->bottom + p->pos : p->top - p->pos;
    for (int k = 0; k < n; k++) {
        const struct ds_trow *r = &g_ds_tl[p->back ? k : n - 1 - k];
        float rh = ds_px(ds_trow_h(r->kind)), t = p->back ? y - rh : y;
        y = p->back ? t : t + rh;
        if (p->back ? t >= ds_pane_cut_bottom(p) : t + rh <= ds_pane_cut_top(p)) continue;   // not yet up to it
        if (p->back ? t + rh <= ds_pane_cut_top(p) : t >= ds_pane_cut_bottom(p)) break;      // past it
        if (!ds_pane_shows(p, t, t + rh)) continue;   // (cut, and nothing cuts)
        if (r->kind == DS_T_CARD_HEAD || r->kind == DS_T_CARD || r->kind == DS_T_BUTTONS) {
            float a = r->kind == DS_T_CARD_HEAD ? t + ds_px(4) : t, b = r->kind == DS_T_BUTTONS ? t + rh - ds_px(2) : t + rh;
            if (!card++ || a < ct) ct = a;
            if (card == 1 || b > cb) cb = b;
        }
        if (r->kind == DS_T_BUTTONS) {
            float g = ds_px(8), bw = (p->x1 - p->x0 - ds_px(20) - 2 * g) / 3, bt = t + ds_px(6);
            ee_ui_control *ib[3] = { g_ds.in_accept, g_ds.in_reject, g_ds.in_counter };
            for (int q = 0; q < 3; q++) {
                float x = p->x0 + ds_px(10) + (bw + g) * (float)q;
                ds_put_button(ib[q], x, bt, x + bw, bt + ds_px(DS_BTN_H), ds_btn_font());
            }
            buttons = 1;
        } else if (r->kind == DS_T_ITEM) {
            if (used < DS_OFFER) ds_tr_put(used++, r->i, t);
        } else if (lines < DS_CHAT) ds_tl_label(lines++, r, t, rh);
    }
    for (int i = lines; i < DS_CHAT; i++) {
        if (g_ds.chat_at[i].t == -1) continue;
        g_ds.chat_at[i].t = -1;
        ds_hide(g_ds.chat[i]);
        ds_set(g_ds.chat[i], g_ds.chat_text[i], "");
    }
    for (int s = used; s < DS_OFFER; s++) ds_tr_hide(s);
    if (!buttons) { ds_hide(g_ds.in_accept); ds_hide(g_ds.in_reject); ds_hide(g_ds.in_counter); }
    if (card) {
        ds_put(g_ds.card, p->x0, ct, p->x1, cb, NULL);
        ui_control_set_border(g_ds.card, ds_bevel());
    } else ds_hide(g_ds.card);   // (in the frames' group, not hidden with the card's)
    g_ds.chat_n = lines;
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
// THE AMOUNT'S BOX (the player 2026-12-15, told that a tribute's number is what is received and that its giver pays
// the game's tribute fee on top: ""1234 (1728)" as underscored text that open a small dialog maybe?"). A tribute's
// amount in its line is a word to click as the others, white: what is received and, in brackets, what its giver pays
// for it (ai/treaty.c tr_cost: the amount and the game's fee, 40% until its giver's upgrades halve it; no brackets
// without a fee). The click opens a small box across the timeline's middle: the tribute's name, the amount received
// and the amount paid as two boxes to type in - one typed into, the other follows at the next frame -, the fee under
// them, OK (Enter) and Cancel (Escape, a click beside the box). While it is open the mouse reaches nothing else of
// the screen (a click catcher over all of it, in a group of its own under the panel's: the mouse takes a later
// group's control first) and what the timeline holds under it is not drawn (ds_under_amt).
#define DS_AMT_W 320   // its controls' width at most (design pixels); the panel as wide as the timeline
#define DS_AMT_H 196
internal void ds_type(ee_ui_control *box, const char *text);
internal void ds_tr_fill(int j);
// what the giver of a tribute pays for amount
internal int ds_amt_cost(int by, int amount) {
    ee_player *p = by >= 1 && by <= 15 ? player_at(by) : NULL;
    return p && amount > 0 ? tr_cost(p, amount) : amount;
}
// the most that is received for what its giver pays
internal int ds_amt_for(int by, int paid) {
    ee_player *p = by >= 1 && by <= 15 ? player_at(by) : NULL;
    float fee = p ? player_get_tribute_fee(p) : 0;
    int a = (int)((float)paid / (1 + (fee > 0 ? fee : 0)));
    while (ds_amt_cost(by, a + 1) <= paid) a++;
    while (a > 0 && ds_amt_cost(by, a) > paid) a--;
    return a;
}
internal void ds_amt_hide(void) {
    g_ds.amt.open = g_ds.amt.focus = 0;
    if (!g_ds.form) return;
    for (unsigned g = DS_G_SHADE; g <= DS_G_POPUP; g++) ui_form_group_hide(g_ds.form, g, 1);
}
internal void ds_amt_close(void) {
    if (!g_ds.amt.open) return;
    for (int k = 0; k < 2; k++)
        if (g_ds.form && ui_form_get_keyboard_captured(g_ds.form) == g_ds.amt.box[k]) ui_control_release_captured_keyboard(g_ds.amt.box[k]);
    g_ds.enter_was = 0;   // (an Enter that closed it was this box's: the line to write in sees the next one)
    ds_amt_hide();
}
// box k's text set (0: empty), and remembered as read
internal void ds_amt_box_set(int k, int v) {
    if (v > 0) snprintf(g_ds.amt.was[k], sizeof g_ds.amt.was[k], "%d", v);
    else g_ds.amt.was[k][0] = 0;
    ds_type(g_ds.amt.box[k], g_ds.amt.was[k]);
}
// opened for item i of the treaty with the player selected (a tribute)
internal void ds_amt_open(int i) {
    int j = g_ds.sel;
    if (!g_ds.form || !g_ds.w || j < 1 || j > 15 || i < 0 || i >= g_ds_draft[j].n || !ds_tribute(g_ds_draft[j].item[i].kind)) return;
    const struct treaty_item *it = &g_ds_draft[j].item[i];
    const struct ds_pane *p = &g_ds.pane[DS_P_CHAT];
    ee_player *giver = player_at(it->by);
    g_ds.amt.open = 1, g_ds.amt.of = j, g_ds.amt.item = i;
    // the panel across the timeline's middle, its controls in the middle of that
    float h = ds_px(DS_AMT_H), l = p->x0, r = p->x1, t = ds_whole((p->top + p->bottom - h) / 2), w = ds_px(DS_AMT_W);
    if (w > r - l - ds_px(16)) w = r - l - ds_px(16);
    float x0 = ds_whole((l + r - w) / 2), x1 = x0 + w, bh = ds_px(DS_BTN_H), y = t + ds_px(46);
    g_ds.amt.rc[0] = l, g_ds.amt.rc[1] = t, g_ds.amt.rc[2] = r, g_ds.amt.rc[3] = t + h;
    ds_put(g_ds.amt.shade, DS_LEFT * (float)g_ds.w, DS_TOP * (float)g_ds.h, DS_RIGHT * (float)g_ds.w, DS_BOTTOM * (float)g_ds.h, NULL);
    ds_put(g_ds.amt.panel, l, t, r, t + h, NULL);
    ui_control_set_border(g_ds.amt.panel, ds_bevel());
    ds_put(g_ds.amt.title, x0, t + ds_px(10), x1, t + ds_px(38), ds_head_font());
    for (int k = 0; k < 2; k++, y += bh + ds_px(8)) {
        ds_put(g_ds.amt.label[k], x0, y, x1 - ds_px(112), y + bh, ds_body_font());
        ds_put_edit(g_ds.amt.box[k], x1 - ds_px(104), y, x1, y + bh);
    }
    ds_put(g_ds.amt.fee, x0, y - ds_px(2), x1, y + ds_px(22), ds_small_font());
    y += ds_px(30);
    ds_put_button(g_ds.amt.ok, x0, y, (x0 + x1) / 2 - ds_px(4), y + bh, ds_btn_font());
    ds_put_button(g_ds.amt.cancel, (x0 + x1) / 2 + ds_px(4), y, x1, y + bh, ds_btn_font());
    char text[DS_TEXT];
    snprintf(text, sizeof text, "%s: %s", word("ds_ti_tribute"), word(k_tr_res[it->res & 7]));
    ds_set(g_ds.amt.title, g_ds.amt.title_text, text);
    ds_set(g_ds.amt.label[0], g_ds.amt.label_text[0], word("ds_amt_get"));
    ds_set(g_ds.amt.label[1], g_ds.amt.label_text[1], word("ds_amt_pay"));
    int pct = giver ? (int)(player_get_tribute_fee(giver) * 100 + 0.5f) : 0, o = 0;
    text[0] = 0;
    for (const char *s = word("ds_amt_fee"); pct > 0 && *s && o < DS_TEXT - 12; s++) {   // its {1}: the percent
        if (s[0] == '{' && s[1] == '1' && s[2] == '}') o += snprintf(text + o, 12, "%d", pct), s += 2;
        else text[o++] = *s, text[o] = 0;
    }
    ds_set(g_ds.amt.fee, g_ds.amt.fee_text, text);
    ds_amt_box_set(0, it->amount);
    ds_amt_box_set(1, ds_amt_cost(it->by, it->amount));
    for (unsigned g = DS_G_SHADE; g <= DS_G_POPUP; g++) ui_form_group_hide(g_ds.form, g, 0);
    g_ds.amt.focus = 1;   // the keyboard to the amount received, once the click's button is up (ds_amt_update)
}
// every frame while it is open: closed when its item is gone; the keyboard to its first box, the caret after its
// number (selected it could not be read: white on the selection's white), once the opening click's button is up (an
// edit box gives the keyboard back at a press beside it, engine/camera.c hook_edit_keyboard); the box not typed into
// follows the other
internal void ds_amt_update(void) {
    if (!g_ds.amt.open) return;
    int j = g_ds.amt.of, i = g_ds.amt.item;
    if (j != g_ds.sel || j < 1 || j > 15 || i >= g_ds_draft[j].n || !ds_tribute(g_ds_draft[j].item[i].kind)) { ds_amt_close(); return; }
    ee_input_mouse *ms = input_mouse();
    if (g_ds.amt.focus && !(ms && (input_mouse_buttons_at(ms)[0] & 1))) {
        g_ds.amt.focus = 0;
        ui_control_set_bg_opacity(g_ds.amt.box[0], 0.4f);   // (TabbedTo makes it opaque, and nothing gives a box left by a click its own back)
        edit_box_tabbed_to(g_ds.amt.box[0]);
        edit_box_set_caret(g_ds.amt.box[0], (unsigned long)strlen(g_ds.amt.was[0]));   // (after its number: Backspace, digits)
    }
    int by = g_ds_draft[j].item[i].by;
    char now[2][16];
    for (int k = 0; k < 2; k++) {
        const char *t = edit_text(g_ds.amt.box[k]);
        os_strcpyn(now[k], t ? t : "", sizeof now[k]);
    }
    for (int k = 0; k < 2; k++) {
        if (!strcmp(now[k], g_ds.amt.was[k])) continue;
        os_strcpyn(g_ds.amt.was[k], now[k], sizeof g_ds.amt.was[k]);
        int v = atoi(now[k]);
        ds_amt_box_set(!k, v <= 0 ? 0 : k ? ds_amt_for(by, v) : ds_amt_cost(by, v));
        break;
    }
}
// OK, Enter: the amount received the item's (none typed: as it was)
internal void ds_amt_ok(void) {
    ds_amt_update();   // (the box typed into last: the other follows first)
    if (!g_ds.amt.open) return;
    int j = g_ds.amt.of, i = g_ds.amt.item;
    const char *t = edit_text(g_ds.amt.box[0]);
    int v = t ? atoi(t) : 0;
    ds_amt_close();
    if (v <= 0) return;
    g_ds_draft[j].item[i].amount = v > 1000000 ? 1000000 : v;
    ds_tr_fill(j);
}
// the line's keyboard (while it has it): Enter sends; the amount's boxes': Enter is OK
internal int __thiscall ds_edit_keyboard(ee_ui_control *box) {
    int enter = ui_enter_key_pressed();
    int r = g_ds_edit_keyboard(box);
    if (box == g_ds.input && enter && !g_ds.enter_was && !g_ds.amt.open) ds_send();
    else if ((box == g_ds.amt.box[0] || box == g_ds.amt.box[1]) && enter && !g_ds.enter_was && g_ds.amt.open) { ds_amt_ok(); return r; }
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
    if (kind == TI_SHARE && (amount < 0 || amount > SHARE_MAX || amount % SHARE_STEP)) return "ds_tr_r_amount";
    if (!tribute && kind != TI_SHARE) amount = 0;
    if (tribute ? (res < 2 || res > 6) : res) return "ds_tr_r_amount";
    for (int i = 0; i < d->n; i++) {
        struct treaty_item *it = &d->item[i];
        if (it->kind != kind || it->res != res || it->third != third) continue;
        if (kind == TI_PEACE || kind == TI_ALLIANCE) return NULL;
        if (it->by != by) continue;
        if (tribute) it->amount += amount;
        if (kind == TI_SHARE) it->amount = amount;   // (one a giver: the percent set)
        return NULL;
    }
    if (d->n >= TREATY_ITEMS) return "ds_tr_full";
    struct treaty_item it = { (uint8_t)kind, (uint8_t)by, (uint8_t)res, (uint8_t)third, amount };
    d->item[d->n++] = it;
    return NULL;
}
// the lines no longer an item's (the treaty's items moved, another player's): each written anew where it is placed
internal void ds_tr_unbind(void) { for (int s = 0; s < DS_OFFER; s++) g_ds.tr[s].item = -1; }
internal void ds_tr_fill(int j);
internal void ds_tr_del(int i) {
    int j = g_ds.sel;
    if (j < 1 || j > 15 || i < 0 || i >= g_ds_draft[j].n) return;
    struct treaty *d = &g_ds_draft[j];
    memmove(&d->item[i], &d->item[i + 1], (size_t)(d->n - 1 - i) * sizeof *d->item);
    d->n--;
    ds_tr_unbind();
    g_ds.status_now[j][0] = 0;
    ds_tr_fill(j);
}
// WAR ON ANOTHER, AN ALLIANCE LEFT (kind TI_WAR, TI_LEAVE: items that name a third player, who and on whom / with whom
// in their line): why player by can't in a treaty with j (treaty_check's word), NULL: it can
internal const char *ds_third_why(int j, int kind, int by, int third) {
    struct treaty t;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)own_player(), t.to = (uint8_t)j, t.n = 1;
    struct treaty_item it = { (uint8_t)kind, (uint8_t)by, 0, (uint8_t)third, 0 };
    t.item[0] = it;
    return treaty_check(&t);
}
// the next third player of such an item by player by in the treaty with j after third (0: from the first; way -1: the
// one before; round to itself): one that can be, not in another line than skip (-2: in the treaty or not) - 0 none
internal int ds_third_next(int j, int kind, int by, int third, int skip, int way) {
    const struct treaty *d = &g_ds_draft[j];
    int me = own_player();
    for (int step = 1; step <= 15; step++) {
        int k = (third - 1 + way * step + 30) % 15 + 1, dup = 0;
        ee_player *pk = k < nplayers() ? player_at(k) : NULL;
        if (!pk || is_out(pk) || k == me || ds_third_why(j, kind, by, k)) continue;   // (on j: yours, a declaration or a threat)
        for (int q = 0; q < d->n && !dup && skip != -2; q++)   // (either kind: a war and leaving with one player don't go together)
            dup = q != skip && ds_third(d->item[q].kind) && d->item[q].by == by && d->item[q].third == k;
        if (!dup) return k;
    }
    return 0;
}
// AN INCOME SHARE (TI_SHARE: who gives it, the percent): why player by can't give j's other side pct percent in a
// treaty with j (treaty_check's word; that it needs peace is the whole offer's), NULL: it can
internal const char *ds_share_why(int j, int by, int pct) {
    struct treaty t;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)own_player(), t.to = (uint8_t)j, t.n = 1;
    struct treaty_item it = { TI_SHARE, (uint8_t)by, 0, 0, pct };
    t.item[0] = it;
    const char *why = treaty_check(&t);
    return why && !strcmp(why, "ds_tr_r_share_war") ? NULL : why;
}
// the percent after pct (25, 50, 75, 0: no longer - round to itself; way -1: the one before) that by can give; -1 none
internal int ds_share_next(int j, int by, int pct, int way) {
    const int all = SHARE_MAX + SHARE_STEP;
    for (int step = 1; step * SHARE_STEP <= all; step++) {
        int p = (pct + way * SHARE_STEP * step + all) % all;
        if (!ds_share_why(j, by, p)) return p;
    }
    return -1;
}
// whether by gives a share in another line of the treaty with j than skip
internal int ds_share_used(int j, int by, int skip) {
    const struct treaty *d = &g_ds_draft[j];
    for (int q = 0; q < d->n; q++) if (q != skip && d->item[q].kind == TI_SHARE && d->item[q].by == by) return 1;
    return 0;
}
// such an item's line: who switched (you, the player selected) - the third kept if it can be, else the next that can
internal void ds_third_switch(int i) {
    int j = g_ds.sel, me = own_player();
    struct treaty_item *it = &g_ds_draft[j].item[i];
    int by = it->by == me ? j : me, k = ds_third_next(j, it->kind, by, it->third - 1, i, 1);
    const char *why = k ? NULL : ds_third_why(j, it->kind, by, it->third);
    if (k) it->by = (uint8_t)by, it->third = (uint8_t)k, g_ds.status_now[j][0] = 0;
    else os_strcpyn(g_ds.status_now[j], word(why ? why : "ds_tr_r_player"), DS_TEXT);
}
// whether giver by gives resource res in another line of the treaty than skip
internal int ds_tr_res_used(const struct treaty *d, int by, int res, int skip) {
    for (int k = 0; k < d->n; k++)
        if (k != skip && ds_tribute(d->item[k].kind) && d->item[k].by == by && d->item[k].res == res) return 1;
    return 0;
}
// the resource after res (round to itself: food, wood, stone, gold, iron; way -1: before) that giver by doesn't give in
// another line of the treaty with j than skip - 0 none
internal int ds_res_next(int j, int by, int res, int skip, int way) {
    for (int step = 1; step <= 5; step++) {
        int r = 2 + (res - 2 + way * step + 5) % 5;
        if (!ds_tr_res_used(&g_ds_draft[j], by, r, skip)) return r;
    }
    return 0;
}
// a tribute's resource stepped to the next its giver doesn't give in another line; a war's on whom (an alliance's with
// whom) to the next that can be; way -1: to the one before
internal void ds_tr_res(int i, int way) {
    int j = g_ds.sel;
    if (j < 1 || j > 15 || i < 0 || i >= g_ds_draft[j].n) return;
    struct treaty_item *it = &g_ds_draft[j].item[i];
    if (it->kind == TI_SHARE) {   // the next percent its giver can give
        int p = ds_share_next(j, it->by, it->amount, way);
        if (p < 0) return;
        it->amount = p;
        ds_tr_fill(j);
        return;
    }
    int k = ds_third(it->kind) ? ds_third_next(j, it->kind, it->by, it->third, i, way) : ds_tribute(it->kind) ? ds_res_next(j, it->by, it->res, i, way) : 0;
    if (!k) return;
    if (ds_third(it->kind)) it->third = (uint8_t)k; else it->res = (uint8_t)k;
    ds_tr_fill(j);
}
// who gives an item switched (you, the player selected): a war's, an alliance left (ds_third_switch); a tribute's - its resource kept when
// the other doesn't give it in another line, else the next it doesn't (none, or the other can't give: why)
internal void ds_tr_who(int i) {
    int j = g_ds.sel, me = own_player();
    if (j < 1 || j > 15 || i < 0 || i >= g_ds_draft[j].n) return;
    struct treaty_item *it = &g_ds_draft[j].item[i];
    if (ds_third(it->kind)) ds_third_switch(i);
    else if (it->kind == TI_SHARE) {   // the other gives it: the percent kept when it can, else the next it can (none, a line of its own: why)
        int by = it->by == me ? j : me, p = ds_share_why(j, by, it->amount) ? ds_share_next(j, by, it->amount, 1) : it->amount;
        const char *why = ds_share_used(j, by, i) ? "ds_tr_r_share_same" : p < 0 ? ds_share_why(j, by, it->amount) : NULL;
        if (why) os_strcpyn(g_ds.status_now[j], word(why), DS_TEXT);
        else it->by = (uint8_t)by, it->amount = p, g_ds.status_now[j][0] = 0;
    } else if (ds_tribute(it->kind)) {
        int by = it->by == me ? j : me, r = ds_res_next(j, by, it->res - 1 < 2 ? 6 : it->res - 1, i, 1);
        struct treaty t;
        memset(&t, 0, sizeof t);
        t.from = (uint8_t)me, t.to = (uint8_t)j, t.n = 1;
        struct treaty_item one = { (uint8_t)it->kind, (uint8_t)by, (uint8_t)(r ? r : it->res), 0, it->amount };
        t.item[0] = one;
        const char *why = treaty_check(&t);
        if (why && !strcmp(why, "ds_tr_r_pay")) why = NULL;   // (whether it can be paid is the amount's)
        if (!r) why = "ds_tr_gives_all";
        if (why) os_strcpyn(g_ds.status_now[j], word(why), DS_TEXT);
        else it->by = (uint8_t)by, it->res = (uint8_t)r, g_ds.status_now[j][0] = 0;
    } else return;
    ds_tr_fill(j);
}
internal void ds_send_fill(int j);
// what your offer to player j is (ai/treaty.c treaty_kind: a proposal, a gift, a declaration, a threat)
internal int ds_draft_kind(int j) {
    if (j < 1 || j > 15) return TK_PROPOSAL;
    struct treaty t = g_ds_draft[j];
    t.from = (uint8_t)own_player(), t.to = (uint8_t)j;
    return treaty_kind(&t);
}
// Propose (a gift, a declaration, a threat as well), What would it take: the treaty to player j as the mod's message
// (ai/treaty.c answers it on every PC). A declaration: the first click arms it, the second within DS_ARM_MS sends it
internal void ds_tr_send(int op) {
    int j = g_ds.sel, me = own_player();
    if (j < 1 || j > 15 || me < 1 || j == me) return;
    struct treaty t = g_ds_draft[j];
    if (!t.n) { os_strcpyn(g_ds.status_now[j], word("ds_tr_r_empty"), DS_TEXT); ds_tr_fill(j); return; }
    t.from = (uint8_t)me, t.to = (uint8_t)j, t.op = (uint8_t)op;
    int kind = treaty_kind(&t);
    uint32_t now = os_ticks();
    if (op == TR_PROPOSE && kind == TK_DECLARATION && (!g_ds.propose_armed || now - g_ds.propose_armed > DS_ARM_MS)) {
        g_ds.propose_armed = now ? now : 1;
        ds_send_fill(j);
        return;
    }
    g_ds.propose_armed = 0;
    int sent = treaty_send(&t);
    const char *st = !sent ? "ds_tr_not_sent" : op == TR_ASK ? "ds_tr_asked" : kind == TK_GIFT || kind == TK_DECLARATION ? NULL : "ds_tr_proposed";
    if (st) os_strcpyn(g_ds.status_now[j], word(st), DS_TEXT); else g_ds.status_now[j][0] = 0;
    static const char *const kn[4] = { "proposed", "given", "declared", "threatened" };
    if (g_log) log_locked("# diplomacy screen: treaty %s to P%d, %d items%s\n", op == TR_ASK ? "asked about" : kn[kind & 3], j, t.n, sent ? "" : " - NOT sent");
    ds_send_fill(j);
    ds_tr_fill(j);
}
// the answers arrived (to this PC's player): a proposal's into the offer's title, an accepted treaty (a gift, a
// declaration too) emptied, a refused threat's war left alone in it - to declare it (ai/treaty.c g_tr_threat); an ask's
// price added to the treaty as your tribute
internal void ds_tr_answers(void) {
    int me = own_player();
    if (g_ds.game != g_tr_game) {   // a new game: the treaties written are gone
        g_ds.game = g_tr_game;
        memset(g_ds_draft, 0, sizeof g_ds_draft);
        ds_tr_unbind();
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
            if (g_tr_answer[me][j].accepted) g_ds_draft[j].n = 0, ds_tr_unbind();
            else if (g_tr_threat.until[me][j]) {
                struct treaty *d = &g_ds_draft[j];
                int n = 0;
                d->from = (uint8_t)me, d->to = (uint8_t)j;
                for (int i = 0; i < d->n; i++) if (tr_against_other(d, &d->item[i])) d->item[n++] = d->item[i];
                if (n) d->n = n, ds_tr_unbind();
            }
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
// your offer to player j as the timeline shows it: its title, a line an item (a sentence with its words to click:
// "You give 100 (140) Gold", "Khan declares war on Hedda" - ds_tr_put lays it out; "Peace": mutual), the last answer (or
// a hint while it is empty)
internal void ds_tr_fill(int j) {
    const struct treaty *d = j >= 1 && j <= 15 ? &g_ds_draft[j] : NULL;
    int n = d ? d->n : 0, me = own_player();
    char what[DS_TEXT];
    for (int i = 0; i < n; i++) {
        const struct treaty_item *it = &d->item[i];
        const char *by = it->by == me ? word("ds_you") : player_name(player_at(it->by));
        char *t = g_ds.tr_text[i];
        // the line's words to click: the name alone, no title (the player 2026-12-15: "maybe for the toggle buttons
        // onyl the names should be used? not full titles"); its sentence yours or another's (the verb's form)
        int you = it->by == me;
        g_ds.tr_who_word[i] = you ? by : persona_bare_name(it->by);
        if (ds_tribute(it->kind)) {   // {1} gives {3} {2}: who, the amount, the resource
            int cost = ds_amt_cost(it->by, it->amount);   // what is received (what its giver pays, when that is more)
            snprintf(t, DS_TEXT, "%s", word(you ? "ds_line_give_you" : "ds_line_give"));
            g_ds.tr_res_word[i] = word(k_tr_res[it->res & 7]);
            if (cost != it->amount) snprintf(g_ds.tr_amt[i], sizeof g_ds.tr_amt[i], "%d (%d)", (int)it->amount, cost);
            else snprintf(g_ds.tr_amt[i], sizeof g_ds.tr_amt[i], "%d", (int)it->amount);
        } else if (it->kind == TI_SHARE) {   // {1} gives {2} of all income: who, the percent
            snprintf(t, DS_TEXT, "%s", word(you ? "ds_line_share_you" : "ds_line_share"));
            snprintf(g_ds.tr_pct[i], sizeof g_ds.tr_pct[i], "%d%%", (int)it->amount);
            g_ds.tr_res_word[i] = g_ds.tr_pct[i];
        } else if (ds_third(it->kind)) {   // {1} declares war on {2}, {1} leaves the alliance with {2}: who, whom
            ee_player *px = player_at(it->third);
            if (it->kind == TI_WAR) snprintf(t, DS_TEXT, "%s", word(you ? "ds_line_war_you" : "ds_line_war"));
            else snprintf(t, DS_TEXT, "%s", word(you ? "ds_line_leave_you" : "ds_line_leave"));
            g_ds.tr_res_word[i] = px ? persona_bare_name(it->third) : "?";
        } else {
            treaty_item_text(it, what, sizeof what);
            if (it->kind == TI_PEACE || it->kind == TI_ALLIANCE) snprintf(t, DS_TEXT, "%s", what);
            else snprintf(t, DS_TEXT, "%s: %s", by, what);
        }
    }
    const char *st = d && g_ds.status_now[j][0] ? g_ds.status_now[j] : d && !n ? word("ds_tr_hint") : "";
    uint32_t until = d && me >= 1 && me < 16 ? g_tr_threat.until[me][j] : 0, gt = game_time();
    char left[DS_TEXT];
    if (until > gt) {   // a threat refused: the time left to declare the war (to leave the alliance)
        int sec = (int)((until - gt + 999) / 1000);
        snprintf(left, sizeof left, "%s %d:%02d", word(g_tr_threat.leave[me][j] ? "ds_threat_left_leave" : "ds_threat_left"), sec / 60, sec % 60);
        st = left;
    }
    os_strcpyn(g_ds.offer_text, word("ds_your_offer"), DS_TEXT);
    ds_fit(g_ds.tr_status_text, st, ds_tl_width() - ds_px(12));
    ds_send_fill(j);   // (Propose says what the offer is now)
    ds_tl_rows();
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
        if (head) snprintf(head, (size_t)cap, "%s %s", player_name(pj), word(treaty_kind(t) == TK_THREAT ? "ds_in_threatens" : "ds_in_proposes"));
        return 1;
    }
    int kind = g_offer_kind[j][me], vs = g_offer_vs[j][me];
    if (!mod_ai(j) || !g_offer_t[j][me] || (!stance_of(pj, me) && kind != 5)) return 0;   // (5: its protection, offered at peace - ai/quiet.c)
    t->from = (uint8_t)j, t->to = (uint8_t)me;
    struct treaty_item it = { 0 };
    it.by = (uint8_t)j;
    if (kind == 3 || kind == 5) {   // its demand, its protection: you become its vassal - and give it a share of your income, when it asks one
        it.kind = TI_VASSAL, it.by = (uint8_t)me;
        t->item[t->n++] = it;
        if (share_ask_of(j, me) > g_tr_share.pct[me][j]) {   // (as offer_accept sets it)
            struct treaty_item sh = { TI_SHARE, (uint8_t)me, 0, 0, share_ask_of(j, me) };
            t->item[t->n++] = sh;
        }
    } else if (kind == 1) {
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
        if (kind == 0 && vs && player_at(vs)) snprintf(head, (size_t)cap, "%s %s %s:", player_name(pj), word("ds_in_offers_vs"), ds_name(vs));
        else snprintf(head, (size_t)cap, "%s %s", player_name(pj), word(kind == 3 ? "ds_in_demands" : kind == 5 ? "ds_in_protects" : "ds_in_proposes"));
    }
    return 2;
}
// the card for player j: in the timeline while j proposes something to you, its lines
internal void ds_in_fill(int j) {
    char head[DS_TEXT], t[DS_TEXT], what[DS_TEXT];
    struct treaty in;
    int k = ds_incoming(j, &in, head, sizeof head), me = own_player();
    g_ds.in_shown = k;
    g_ds.in_t = in;
    os_strcpyn(g_ds.in_head_text, head, DS_TEXT);
    for (int i = 0; i < (k ? in.n : 0); i++) {
        const struct treaty_item *it = &in.item[i];
        treaty_item_text(it, what, sizeof what);
        if (it->kind == TI_TRIBUTE && ds_amt_cost(it->by, it->amount) != it->amount)   // received (paid), as an offer's own lines say it: a trade is judged by both
            snprintf(what, sizeof what, "%d (%d) %s", (int)it->amount, ds_amt_cost(it->by, it->amount), word(k_tr_res[it->res & 7]));
        if (it->kind == TI_PEACE || it->kind == TI_ALLIANCE) snprintf(t, sizeof t, "%s", what);
        else snprintf(t, sizeof t, "%s: %s", it->by == me ? word("ds_you") : player_name(player_at(it->by)), what);
        ds_fit(g_ds.in_text[i], t, ds_tl_width() - ds_px(34));
    }
    ds_mid_layout(0);   // the card's buttons' group
    ds_tl_rows();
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
    ds_tr_unbind();
    g_ds.status_now[j][0] = 0;
    g_ds.pane[DS_P_CHAT].to = 0;   // your offer in view (gliding there)
    ds_tr_fill(j);
}

// THE ITEMS for player j, when it or those in the game changed: tribute, peace, an alliance, its vassalage, an
// income share, war, an alliance left
internal void ds_pal_items(int j) {
    int mask = 0;
    for (int k = 1; k < nplayers() && k < 16; k++) {
        ee_player *pk = player_at(k);
        if (pk && !is_out(pk)) mask |= 1 << k;
    }
    if (j == g_ds.pal_for && mask == g_ds.pal_mask) return;
    g_ds.pal_for = j, g_ds.pal_mask = mask;
    static const uint8_t kinds[4][2] = { { TI_TRIBUTE, 0 }, { TI_PEACE, 0 }, { TI_ALLIANCE, 0 }, { TI_VASSAL, 1 } };
    int n = 0;
    for (int i = 0; i < 4; i++) g_ds.pal_item[n].kind = kinds[i][0], g_ds.pal_item[n++].by = kinds[i][1];
    g_ds.pal_item[n].kind = TI_SHARE, g_ds.pal_item[n++].by = 0;
    g_ds.pal_item[n].kind = TI_WAR, g_ds.pal_item[n++].by = 0;
    g_ds.pal_item[n].kind = TI_LEAVE, g_ds.pal_item[n++].by = 0;
    g_ds.pal_n = n;
    if (g_ds.w) ds_place_items();
}
// who gives item i: you or the player selected j
internal int ds_pal_by(int j, int i) { return g_ds.pal_item[i].by ? j : own_player(); }
// why item i can't be given now (treaty_check's word, a tribute of 1 gold - whether it can be paid is the offer's
// amount's; a war, an alliance left: none by either can be, in the offer or not - the reason of yours with the first
// other), NULL: it can
internal const char *ds_pal_why(int j, int i) {
    int me = own_player(), by = ds_pal_by(j, i), kind = g_ds.pal_item[i].kind;
    if (kind == TI_VASSAL && !mod_ai(by)) return "ds_tr_r_vassal";
    if (kind == TI_SHARE) return ds_share_next(j, me, 0, 1) >= 0 || ds_share_next(j, j, 0, 1) >= 0 ? NULL : "ds_tr_r_share_max";
    if (ds_third(kind)) {
        if (ds_third_next(j, kind, me, 0, -2, 1) || ds_third_next(j, kind, j, 0, -2, 1)) return NULL;
        for (int k = 1; k < nplayers() && k < 16; k++) {
            ee_player *pk = player_at(k);
            if (pk && !is_out(pk) && k != me) return ds_third_why(j, kind, me, k) ? ds_third_why(j, kind, me, k) : "ds_tr_r_player";
        }
        return "ds_tr_r_player";
    }
    struct treaty t;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)me, t.to = (uint8_t)j, t.n = 1;
    struct treaty_item it = { (uint8_t)kind, (uint8_t)by, (uint8_t)(ds_tribute(kind) ? 5 : 0), 0, ds_tribute(kind) ? 1 : 0 };
    t.item[0] = it;
    const char *bad = treaty_check(&t);
    return bad && !strcmp(bad, "ds_tr_r_pay") ? NULL : bad;
}
// an item's click: into your offer - a tribute a line of 100 of the first resource you don't give yet (gold, food,
// wood, stone, iron), else the player selected (all five both: 100 gold more of yours), a war (an alliance left) the
// first that can be and isn't in it (yours on the player selected first, then yours, then its; all in it: nothing more),
// an income share the player selected's first - the lowest percent it can give you -, then yours -, or why it can't be
internal void ds_pal_click(int i) {
    int j = g_ds.sel, me = own_player();
    if (j < 1 || j > 15 || j == me || i < 0 || i >= g_ds.pal_n) return;
    int kind = g_ds.pal_item[i].kind, by = ds_pal_by(j, i), res = 0;
    if (ds_tribute(kind)) {
        static const uint8_t order[5] = { 5, 2, 3, 4, 6 };
        for (int q = 0; q < 2 && !res; q++)
            for (int k = 0; k < 5 && !res; k++) if (!ds_tr_res_used(&g_ds_draft[j], q ? j : me, order[k], -1)) res = order[k], by = q ? j : me;
        if (!res) res = 5, by = me;
    }
    int third = 0, on_j = ds_third(kind) && !ds_third_why(j, kind, me, j);
    for (int q = 0; on_j && q < g_ds_draft[j].n; q++) on_j = !(ds_third(g_ds_draft[j].item[q].kind) && g_ds_draft[j].item[q].third == j);
    if (on_j) third = j, by = me;   // yours on (with) the player selected first
    for (int q = 0; ds_third(kind) && !third && q < 4; q++) third = ds_third_next(j, kind, by = q & 1 ? j : me, 0, q < 2 ? -1 : -2, 1);
    const char *bad = ds_third(kind) && !third ? (ds_pal_why(j, i) ? ds_pal_why(j, i) : "ds_tr_r_player") : ds_pal_why(j, i);
    int amount = ds_tribute(kind) ? 100 : 0;
    if (kind == TI_SHARE && !bad) {
        int first = !ds_share_used(j, j, -1) && ds_share_next(j, j, 0, 1) >= 0 ? j : me;
        by = ds_share_used(j, first, -1) ? 0 : first;
        amount = by ? ds_share_next(j, by, 0, 1) : -1;
        if (amount < 0) bad = by ? ds_share_why(j, by, SHARE_STEP) : "ds_tr_r_share_same";
    }
    if (!bad) bad = ds_tr_add(j, by, kind, res, third, amount);
    if (bad) os_strcpyn(g_ds.status_now[j], word(bad), DS_TEXT); else g_ds.status_now[j][0] = 0;
    g_ds.pane[DS_P_CHAT].to = 0;   // your offer in view (gliding there)
    ds_tr_fill(j);
}
// an item's right click: its last line out of your offer again (whoever gives it), none: nothing
internal void ds_pal_back(int i) {
    int j = g_ds.sel;
    if (j < 1 || j > 15 || i < 0 || i >= g_ds.pal_n) return;
    const struct treaty *d = &g_ds_draft[j];
    int q = d->n - 1;
    while (q >= 0 && d->item[q].kind != g_ds.pal_item[i].kind) q--;
    if (q < 0) return;
    g_ds.pane[DS_P_CHAT].to = 0;   // your offer in view (gliding there)
    ds_tr_del(q);
}
// the items as shown for player j: an item's text and grey while it can't be; Propose's text
internal void ds_pal_fill(int j) {
    ee_player *pj = j >= 1 && j <= 15 ? player_at(j) : NULL;
    ds_pal_items(j);
    for (int i = 0; i < g_ds.pal_n; i++) {
        const char *t = "";
        int kind = g_ds.pal_item[i].kind;
        if (ds_tribute(kind)) t = word("ds_ti_tribute");
        else if (kind == TI_VASSAL) t = word("ds_ti_vassal");   // (the player selected becomes yours)
        else if (kind == TI_PEACE) t = word("ds_ti_peace");
        else if (kind == TI_ALLIANCE) t = word("ds_ti_alliance");
        else if (kind == TI_WAR) t = word("ds_ti_war");
        else if (kind == TI_LEAVE) t = word("ds_ti_leave");
        else if (kind == TI_SHARE) t = word("ds_ti_share");
        char fit[DS_TEXT];
        ds_fit(fit, t, ds_line_width(g_ds.pal[i]) - ds_px(10));   // (a long name)
        ds_button_set(g_ds.pal[i], g_ds.pal_text[i], fit, ds_btn_font());
        float rgb[3] = { 1, 1, 1 }, c = pj && ds_pal_why(j, i) ? 0.45f : 1;   // (dimmed while it can't be)
        if (ds_tribute(kind) || kind == TI_SHARE) ds_res_rgb(5, rgb);   // resources: gold's
        else if (kind == TI_PEACE) relation_rgb(REL_NEUTRAL, rgb);
        else if (kind == TI_ALLIANCE) relation_rgb(REL_ALLIED, rgb);
        else if (kind == TI_WAR) relation_rgb(REL_ENEMY, rgb);
        else if (kind == TI_LEAVE) rgb[0] = 1, rgb[1] = 0.7f, rgb[2] = 0.35f;   // (orange: between an alliance's and war's)
        ds_button_rgb(g_ds.pal[i], rgb[0] * c, rgb[1] * c, rgb[2] * c);
    }
    ds_send_fill(j);
}
// Propose's text by what your offer to j is: Propose, Give, Declare war or Leave alliance (armed: Sure?), Threaten -
// the last three red, leaving orange
internal void ds_send_fill(int j) {
    uint32_t now = os_ticks();
    int kind = j >= 1 && j <= 15 && g_ds_draft[j].n ? ds_draft_kind(j) : TK_PROPOSAL;
    if (kind != TK_DECLARATION || now - g_ds.propose_armed > DS_ARM_MS) g_ds.propose_armed = 0;   // (armed for this declaration only)
    struct treaty d = j >= 1 && j <= 15 ? g_ds_draft[j] : g_ds_draft[0];
    d.from = (uint8_t)own_player(), d.to = (uint8_t)j;
    int leave = kind == TK_DECLARATION && tr_against_kind(&d) == TI_LEAVE;
    const char *t = kind == TK_GIFT ? "ds_give" : kind == TK_THREAT ? "ds_threaten"
                  : kind == TK_DECLARATION ? (g_ds.propose_armed ? "ds_war_sure" : leave ? "ds_ti_leave" : "ds_declare_war") : "ds_propose";
    char fit[DS_TEXT];
    ds_fit(fit, word(t), ds_line_width(g_ds.propose) - ds_px(10));
    ds_button_set(g_ds.propose, g_ds.propose_text, fit, ds_btn_font());
    if (leave) ds_button_rgb(g_ds.propose, 1, 0.7f, 0.35f);
    else if (kind == TK_DECLARATION || kind == TK_THREAT) ds_button_rgb(g_ds.propose, 1, 0.4f, 0.35f);
    else ds_button_rgb(g_ds.propose, 1, 1, 1);
}

// the buttons (one event kind: the event names the button)
internal uint32_t __thiscall ds_on_button(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)form; (void)arg;
    for (int s = 0; s < DS_OFFER; s++) {
        const struct ds_tr_line *L = &g_ds.tr[s];
        if (L->item < 0 || L->of != g_ds.sel) continue;
        if (ev == L->del_click) { ds_tr_del(L->item); return 0; }
        if (ev == L->who_click || ev == L->who_back) { ds_tr_who(L->item); return 0; }
        if (ev == L->res_click || ev == L->res_back) { ds_tr_res(L->item, ev == L->res_back ? -1 : 1); return 0; }
        if (ev == L->amt_click) { ds_amt_open(L->item); return 0; }
    }
    if (ev == g_ds.amt.ok_click) { ds_amt_ok(); return 0; }
    if (ev == g_ds.amt.cancel_click || ev == g_ds.amt.shade_click) { ds_amt_close(); return 0; }
    for (int i = 0; i < DS_PAL; i++) {
        if (ev == g_ds.pal_click[i]) ds_pal_click(i);
        if (ev == g_ds.pal_back[i]) ds_pal_back(i);
    }
    if (ev == g_ds.propose_click) ds_tr_send(TR_PROPOSE);
    if (ev == g_ds.ask_click) ds_tr_send(TR_ASK);
    if (ev == g_ds.in_accept_click) ds_in_answer(1);
    if (ev == g_ds.in_reject_click) ds_in_answer(0);
    if (ev == g_ds.in_counter_click) ds_in_counter();
    if (ev == g_ds.clear_click && g_ds.sel >= 1 && g_ds.sel <= 15) {
        g_ds_draft[g_ds.sel].n = 0;
        ds_tr_unbind();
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
    if (g_ds.sel && me && !have_met(me, g_ds.sel)) g_ds.sel = 0;   // FIRST CONTACT (ai/contact.c): no talk with one never met
    if (!g_ds.sel)
        for (int i = 0; i < n && !g_ds.sel; i++) if (list[i] != me && (!me || have_met(me, list[i]))) g_ds.sel = list[i];
    if (!g_ds.sel && n) g_ds.sel = me && player_at(me) ? me : list[0];
    if (moved || g_ds.sel != g_ds.sel_placed) ds_place_rows();
    int s = g_ds.sel;
    char t[DS_TEXT];
    for (int i = 0; i < n; i++) {
        int j = list[i], out = is_out(player_at(j));
        ee_player *pj = player_at(j);
        int known = !me || have_met(me, j);   // FIRST CONTACT: one you have not met is a row without a name, stance or opinion
        int rel = s && j != s && !out && known && have_met(s, j) ? relation_of(s, j) : -1;   // (nor what the selected one has not met)
        g_ds.row[i].rel = rel;
        float rgb[3];
        if (rel >= 0) relation_rgb(rel, rgb), ds_label_rgb(g_ds.row[i].cell[DS_DOT], rgb[0], rgb[1], rgb[2]);
        ds_set(g_ds.row[i].cell[DS_DOT], g_ds.row[i].text[DS_DOT], rel >= 0 ? "\x95" : "");   // a bullet (cp1252, cp1251 alike)
        if (known) ds_player_rgb(j, rgb);
        else rgb[0] = rgb[1] = rgb[2] = 0.5f;
        ds_label_rgb(g_ds.row[i].cell[DS_NAME], rgb[0], rgb[1], rgb[2]);
        struct treaty in;
        char you[64] = "", mark[32] = "";
        if (j == me) snprintf(you, sizeof you, " (%s)", word("ds_you"));
        if (is_vassal(j)) snprintf(mark, sizeof mark, " (%s)", word("ds_mark_vassal"));
        if (!known) snprintf(t, sizeof t, "%s", word("ds_unknown_player"));
        else snprintf(t, sizeof t, "%s%s%s%s", player_name(pj), you, mark, ds_incoming(j, &in, NULL, 0) ? " *" : "");   // *: it proposes something
        char fit[DS_TEXT];
        ds_fit(fit, t, ds_line_width(g_ds.row[i].cell[DS_NAME]));
        ds_set(g_ds.row[i].cell[DS_NAME], g_ds.row[i].text[DS_NAME], fit);
        t[0] = 0;
        if (!known || !have_met(s, j)) t[0] = 0;
        else if (!out && s == me && j != me && mod_ai(j) && me >= 1) ds_opinion_mark(t, sizeof t, g_opinion[j][me]);
        else if (!out && s != me && j != s && mod_ai(s)) ds_opinion_mark(t, sizeof t, g_opinion[s][j]);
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
            else if (is_vassal(j) && player_at(g_lord[j])) DS_PART("%s: %s", word("vassal"), ds_name(g_lord[j]));
            if (me && g_tr_share.pct[j][me]) DS_PART("%s: %d%%", word("ds_share_in"), g_tr_share.pct[j][me]);   // (INCOME SHARES)
            if (me && g_tr_share.pct[me][j]) DS_PART("%s: %d%%", word("ds_share_out"), g_tr_share.pct[me][j]);
        }
    }
#undef DS_PART
    char fit[DS_TEXT];
    ds_fit(fit, t, ds_line_width(g_ds.info));
    ds_set(g_ds.info, g_ds.info_text, fit);
    // its opinion of you with its largest reasons (ai/memory.c: what happened between you), its role for you with what
    // it is read from (ai/regard.c: your strength against its own, its trust) - a line each
    char op[DS_TEXT], why[DS_TEXT], rg[DS_TEXT];
    int ai = pj && j != me && !is_out(pj);
    t[0] = op[0] = why[0] = 0;
    if (ai) ds_opinion(op, sizeof op, j, me);
    if (ai && mod_ai(j)) mem_why(why, sizeof why, j, me, 3, g_set.diplomacy_numbers);
    if (op[0]) snprintf(t, sizeof t, "%s: %s%s%s", word("ds_opinion"), op, why[0] ? "  \x96  " : "", why);
    ds_fit(fit, t, ds_line_width(g_ds.why));
    ds_set(g_ds.why, g_ds.why_text, fit);
    t[0] = rg[0] = 0;
    if (ai && mod_ai(j) && me && regard_word(j, me)[0]) {
        regard_why(rg, sizeof rg, j, me, g_set.diplomacy_numbers);
        snprintf(t, sizeof t, "%s: %s%s%s", word("ds_sees_you_as"), regard_word(j, me), rg[0] ? "  \x96  " : "", rg);
    }
    if (ai && mod_ai(j) && me) lc_why(rg, sizeof rg, j, me); else rg[0] = 0;   // the mine of yours it claims (ai/landclaim.c): beside the role, no part of the opinion
    if (rg[0]) { int at = (int)strlen(t); snprintf(t + at, sizeof t - (size_t)at, "%s%s", at ? "  \xB7  " : "", rg); }
    ds_fit(fit, t, ds_line_width(g_ds.rg));
    ds_set(g_ds.rg, g_ds.rg_text, fit);
}

// the screen from the game as it is now (the UI's thread, the update event)
internal void ds_refresh(void) {
    ee_player *mp = local_player();
    int me = mp ? player_get_index(mp) : 0;
    ds_rows_fill(me);
    ds_header_fill(me);
    int j = g_ds.sel;
    ds_tr_answers();
    ds_in_fill(j);
    ds_tr_fill(j);
    ds_pal_fill(j);
    ds_chat_fill(j);
}

// column k placed anew where it is scrolled to; the texts read at the next frame (a row's name fitted to its place)
internal void ds_pane_moved(int k) {
    if (k == DS_P_ROWS) ds_place_rows();
    else if (k == DS_P_CHAT) ds_tl_place();
    else { ds_place_items(); ds_pal_fill(g_ds.sel); }
    g_ds.refreshed = 0;
}
// column k scrolled by px pixels (down: towards its end - the timeline's newest): gliding there, or at once
internal void ds_scroll(int k, float px, int glide) {
    struct ds_pane *p = &g_ds.pane[k];
    float was = p->pos;
    p->to += p->back ? -px : px;
    if (!glide) p->pos = p->to;
    ds_pane_clamp(p);
    if (p->pos != was) ds_pane_moved(k);
}
// the glides a frame on: the way left shrinking by the time since the last frame, the last half pixel at once
internal void ds_glide(void) {
    uint32_t now = os_ticks(), dt = g_ds.glide_at ? now - g_ds.glide_at : 16;
    g_ds.glide_at = now;
    float keep = expf(-(float)(dt > 200 ? 200 : dt) / DS_GLIDE_MS);
    for (int k = 0; k < DS_PANES; k++) {
        struct ds_pane *p = &g_ds.pane[k];
        if (p->pos == p->to) continue;
        float d = p->to - p->pos;
        p->pos = fabsf(d) < 0.5f ? p->to : p->to - d * keep;
        ds_pane_moved(k);
    }
}
// the column whose bar (b) or area is at the form's x, y (-1 none): the items' only with another player selected
internal int ds_pane_at(float x, float y, int b) {
    int self = !g_ds.sel || g_ds.sel == own_player();
    for (int k = 0; k < DS_PANES; k++) {
        const struct ds_pane *p = &g_ds.pane[k];
        if ((k == DS_P_ITEMS && self) || y < p->top || y > p->bottom || x > p->x1 + ds_px(DS_BAR_W + 6)) continue;
        if (b ? p->total > p->shown + ds_px(0.5f) && x >= p->x1 + ds_px(2) : x >= p->x0) return k;
    }
    return -1;
}
// the mouse, every frame: a press on a bar - an arrow a step (held: again after 500 ms, then every 100), the ball
// held and dragged, beside it a page that way (what shows but a step) -, the wheel over a column (3 lines a notch, 2
// rows or buttons)
#define DS_REP_FIRST 500
#define DS_REP_NEXT 100
internal void ds_mouse(void) {
    ee_ui_form *f = g_ds.form;
    ee_input_mouse *ms = input_mouse();
    if (!f || !ms || !g_ds.w) return;
    int down = input_mouse_buttons_at(ms)[0] & 1;
    float x = ui_form_get_mouse_x(f), y = ui_form_get_mouse_y(f), b = ds_px(DS_BAR_W);
    uint32_t now = os_ticks();
    if (down && !g_ds.mouse_was) {
        int k = ds_pane_at(x, y, 1);
        if (k >= 0) {
            struct ds_pane *p = &g_ds.pane[k];
            int arrow = y < p->top + b ? -1 : y > p->bottom - b ? 1 : 0;
            if (arrow) {
                ds_scroll(k, (float)arrow * p->step, 1);
                g_ds.rep = k + 1, g_ds.rep_dir = arrow, g_ds.rep_at = now + DS_REP_FIRST;
            } else if (y >= p->thumb_t && y <= p->thumb_b) g_ds.drag = k + 1, g_ds.drag_dy = y - p->thumb_t;
            else ds_scroll(k, (y < p->thumb_t ? -1.0f : 1.0f) * (p->shown > 2 * p->step ? p->shown - p->step : p->step), 1);
        }
    }
    if (!down) g_ds.drag = g_ds.rep = 0;
    else if (g_ds.rep && (int32_t)(now - g_ds.rep_at) >= 0) {
        ds_scroll(g_ds.rep - 1, (float)g_ds.rep_dir * g_ds.pane[g_ds.rep - 1].step, 1);
        g_ds.rep_at = now + DS_REP_NEXT;
    } else if (g_ds.drag) {
        int k = g_ds.drag - 1;
        struct ds_pane *p = &g_ds.pane[k];
        float h = p->bottom - p->top - 2 * b, th = p->thumb_b - p->thumb_t;   // the track between the arrows
        float room = p->total - p->shown;
        if (h > th && room > 0) {   // the ball under the mouse: the column where it says, at once
            float off = (y - g_ds.drag_dy - p->top - b) / (h - th) * room;
            off = off < 0 ? 0 : off > room ? room : off;
            float was = p->pos;
            ds_pane_set(p, p->back ? room - off : off);
            ds_pane_clamp(p);
            if (p->pos != was) ds_pane_moved(k);
        }
    }
    g_ds.mouse_was = down;
    int n = mouse_wheel_notches(), k = n ? ds_pane_at(x, y, 0) : -1;
    if (k >= 0) ds_scroll(k, -(float)n * (k == DS_P_CHAT ? 3.0f : 2.0f) * g_ds.pane[k].step, 1);   // (a notch up: back)
}

// the form's update event: every frame while it is shown - the mouse on the columns; a refresh twice a second, or at
// once when asked (0); the timeline at once when the talk has a new line
internal uint32_t __thiscall ds_on_update(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    ds_amt_update();
    if (!g_ds.amt.open) ds_mouse();   // (the columns don't scroll under the box)
    ds_glide();
    uint32_t now = os_ticks();
    if (g_ds.chat_seq != g_talk_seq && g_ds.w) ds_chat_fill(g_ds.sel);
    if (g_ds.refreshed && now - g_ds.refreshed < DS_REFRESH_MS) return 0;
    g_ds.refreshed = now ? now : 1;
    ds_refresh();
    return 0;
}
// a row's click: its player selected, shown at once
internal void ds_select(int player) {
    int me = own_player();
    if (me && player && !have_met(me, player)) return;   // FIRST CONTACT (ai/contact.c): an unknown player's row does nothing
    if (player != g_ds.sel) {
        ds_amt_close();
        ds_tr_unbind();
        g_ds.propose_armed = 0;
        ds_pane_set(&g_ds.pane[DS_P_ITEMS], 0);   // its items from the top (the timeline: its newest, ds_chat_fill)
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
// a button of the dialogs' look with text, into group, its click ds_on_button's (*click: its event, naming it) - with
// back its right click too (A RIGHT CLICK GOES THE OTHER WAY)
internal ee_ui_control *ds_button_dual(ee_ui_form *f, int *index, const char *text, ee_font *font, unsigned group, void **click, void **back) {
    ee_ui_control *b = back ? dual_button_new((unsigned long)*index + 100, k_ds_none, f, (unsigned long)*index, 1)
                            : button_new((unsigned long)*index + 100, NULL, NULL, NULL, k_ds_none, f, (unsigned long)*index, 1);
    void *ev = b ? ui_event_own(g_ds_btn_vt, (void *)ds_on_button) : NULL;
    void *right = ev && back ? ui_event_own(g_ds_btn_vt, (void *)ds_on_button) : NULL;
    if (!ev || (back && !right)) return NULL;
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
    if (back) {
        ui_button_on_right_click(b, right);
        *back = right;
        action_release(right);
    }
    ui_form_put_in(f, b, group);
    return b;
}
internal ee_ui_control *ds_button(ee_ui_form *f, int *index, const char *text, ee_font *font, unsigned group, void **click) {
    return ds_button_dual(f, index, text, font, group, click, NULL);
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
        ui_text_label_set_alignment((ui_text_label *)g_ds.row[i].cell[DS_OPINION], 2);   // the numbers at the right
    }
    static const int rels[3] = { REL_ALLIED, REL_NEUTRAL, REL_ENEMY };
    char t[DS_TEXT];
    for (int i = 0; i < DS_LEGEND; i++) {
        if (i < 3) snprintf(t, sizeof t, "\x95 %s", ds_relation_word(rels[i]));
        else snprintf(t, sizeof t, "(%s) %s", word("ds_mark_vassal"), word("vassal"));
        if (!(g_ds.legend[i] = ds_label(f, index, t, ds_small_font(), DS_G_ALWAYS))) return 0;
        float rgb[3] = { 1, 1, 1 };
        if (i < 3) relation_rgb(rels[i], rgb);
        ds_label_rgb(g_ds.legend[i], rgb[0], rgb[1], rgb[2]);
    }
    return 1;
}
// the conversation: the header, the timeline, the line to write in and Send, the card, your offer
internal int ds_make_conversation(ee_ui_form *f, int *index) {
    if (!(g_ds.name = ds_label(f, index, "", ds_name_font(), DS_G_ALWAYS))) return 0;
    if (!(g_ds.info = ds_label(f, index, "", ds_body_font(), DS_G_ALWAYS))) return 0;
    if (!(g_ds.why = ds_label(f, index, "", ds_body_font(), DS_G_ALWAYS))) return 0;
    if (!(g_ds.rg = ds_label(f, index, "", ds_body_font(), DS_G_ALWAYS))) return 0;
    for (int i = 0; i < DS_CHAT; i++) {
        if (!(g_ds.chat[i] = ds_label(f, index, "", ds_body_font(), DS_G_ALWAYS))) return 0;
        g_ds.chat_at[i].t = -2;
    }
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
    if (!(g_ds.in_accept = ds_button(f, index, word("ds_accept"), ds_btn_font(), DS_G_CARD, &g_ds.in_accept_click))) return 0;
    if (!(g_ds.in_reject = ds_button(f, index, word("ds_reject"), ds_btn_font(), DS_G_CARD, &g_ds.in_reject_click))) return 0;
    if (!(g_ds.in_counter = ds_button(f, index, word("ds_counter"), ds_btn_font(), DS_G_CARD, &g_ds.in_counter_click))) return 0;
    // your offer's lines
    for (int s = 0; s < DS_OFFER; s++) {
        struct ds_tr_line *L = &g_ds.tr[s];
        for (int k = 0; k < DS_SEGS; k++)
            if (!(L->txt[k] = ds_label(f, index, "", ds_body_font(), DS_G_OTHER))) return 0;
        // the words to click: buttons without a frame, a line under each (AN OFFER'S LINE AS A SENTENCE)
        if (!(L->who = ds_button_dual(f, index, "", ds_btn_font(), DS_G_OTHER, &L->who_click, &L->who_back))) return 0;
        if (!(L->res = ds_button_dual(f, index, "", ds_btn_font(), DS_G_OTHER, &L->res_click, &L->res_back))) return 0;
        ui_control_set_border(L->who, 0);
        ui_control_set_border(L->res, 0);
        ui_button_set_focused_text_color((ee_ui_button *)L->who, k_ds_word_focus);
        ui_button_set_focused_text_color((ee_ui_button *)L->res, k_ds_word_focus);
        for (int k = 0; k < 2; k++) {
            if (!(L->ul[k] = ds_label(f, index, "", ds_body_font(), DS_G_FRAMES))) return 0;
            ui_control_set_bg_opacity(L->ul[k], 1);
        }
        if (!(L->amt = ds_button(f, index, "", ds_btn_font(), DS_G_OTHER, &L->amt_click))) return 0;
        ui_control_set_border(L->amt, 0);
        if (!(L->ul[2] = ds_label(f, index, "", ds_body_font(), DS_G_FRAMES))) return 0;
        ui_control_set_bg_opacity(L->ul[2], 1);
        if (!(L->del = ds_button(f, index, "x", ds_body_font(), DS_G_OTHER, &L->del_click))) return 0;
        L->item = -1;
        L->at = 0;   // (hidden by the first placing)
    }
    if (!(g_ds.propose = ds_button(f, index, word("ds_propose"), ds_btn_font(), DS_G_OTHER, &g_ds.propose_click))) return 0;
    if (g_set.diplomacy_numbers && !(g_ds.ask = ds_button(f, index, word("ds_ask"), ds_btn_font(), DS_G_OTHER, &g_ds.ask_click))) return 0;
    if (!(g_ds.clear = ds_button(f, index, word("ds_clear"), ds_btn_font(), DS_G_OTHER, &g_ds.clear_click))) return 0;
    return 1;
}
// the amount's box (THE AMOUNT'S BOX): its click catcher, its panel, its texts, boxes and buttons, each in the group
// the mouse needs it in - hidden until an amount is clicked
internal int ds_make_amt(ee_ui_form *f, int *index) {
    if (!(g_ds.amt.shade = ds_button(f, index, "", ds_btn_font(), DS_G_SHADE, &g_ds.amt.shade_click))) return 0;
    ui_control_set_border(g_ds.amt.shade, 0);
    if (!(g_ds.amt.panel = ds_label(f, index, "", ds_body_font(), DS_G_PANEL))) return 0;
    ui_control_set_bg_opacity(g_ds.amt.panel, 0.93f);
    if (!(g_ds.amt.title = ds_label(f, index, "", ds_head_font(), DS_G_POPUP))) return 0;
    for (int k = 0; k < 2; k++) {
        if (!(g_ds.amt.label[k] = ds_label(f, index, "", ds_body_font(), DS_G_POPUP))) return 0;
        if (!(g_ds.amt.box[k] = ds_edit(f, index, k ? 8 : 7, DS_G_POPUP))) return 0;
        *(void ***)g_ds.amt.box[k] = g_ds_edit_vt + 1;   // (the line's keyboard: Enter)
    }
    if (!(g_ds.amt.fee = ds_label(f, index, "", ds_small_font(), DS_G_POPUP))) return 0;
    ds_label_rgb(g_ds.amt.fee, DS_GREY, DS_GREY, DS_GREY);
    if (!(g_ds.amt.ok = ds_button(f, index, word("ok"), ds_btn_font(), DS_G_POPUP, &g_ds.amt.ok_click))) return 0;
    if (!(g_ds.amt.cancel = ds_button(f, index, word("cancel"), ds_btn_font(), DS_G_POPUP, &g_ds.amt.cancel_click))) return 0;
    ds_amt_hide();
    return 1;
}
// the items' buttons
internal int ds_make_items(ee_ui_form *f, int *index) {
    for (int i = 0; i < DS_PAL; i++)
        if (!(g_ds.pal[i] = ds_button_dual(f, index, "", ds_btn_font(), DS_G_OTHER, &g_ds.pal_click[i], &g_ds.pal_back[i]))) return 0;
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
    // the columns' frames over it, under all else (made next: the backgrounds are drawn in the order made)
    for (int k = 0; k < DS_PANES; k++) {
        if (!(g_ds.pane[k].frame = ds_label(f, &index, "", ds_body_font(), DS_G_FRAMES))) return 0;
        ui_control_set_bg_opacity(g_ds.pane[k].frame, 0.35f);
    }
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
    void *esc = ui_event_own(g_ds_escape_vt, (void *)ds_on_escape);
    if (esc) ui_form_add_press_hotkey(f, 0x01, esc);   // DIK_ESCAPE; the form takes our reference over (no release)
    g_ds.form = f, g_ds.title = title, g_ds.close = close;
    if (!ds_make_players(f, &index) || !ds_make_conversation(f, &index) || !ds_make_items(f, &index)) return 0;
    if (!ds_make_amt(f, &index)) return 0;   // (after all the columns hold: its panel's background drawn over theirs)
    // what the columns hold drawn cut to them (THE COLUMNS CUT AT THEIR EDGES)
    int cut = 1;
    for (int i = 0; i < DS_ROWS; i++) {
        cut &= ds_cut_in(g_ds.row[i].button, DS_P_ROWS);
        for (int c = 0; c < DS_COLS; c++) cut &= ds_cut_in(g_ds.row[i].cell[c], DS_P_ROWS);
    }
    for (int i = 0; i < DS_CHAT; i++) cut &= ds_cut_in(g_ds.chat[i], DS_P_CHAT);
    ee_ui_control *in_tl[4] = { g_ds.card, g_ds.in_accept, g_ds.in_reject, g_ds.in_counter };
    for (int i = 0; i < 4; i++) cut &= ds_cut_in(in_tl[i], DS_P_CHAT);
    for (int s = 0; s < DS_OFFER; s++) {
        ee_ui_control *lc[7] = { g_ds.tr[s].who, g_ds.tr[s].res, g_ds.tr[s].amt, g_ds.tr[s].del, g_ds.tr[s].ul[0], g_ds.tr[s].ul[1], g_ds.tr[s].ul[2] };
        for (int i = 0; i < 7; i++) cut &= ds_cut_in(lc[i], DS_P_CHAT);
        for (int i = 0; i < DS_SEGS; i++) cut &= ds_cut_in(g_ds.tr[s].txt[i], DS_P_CHAT);
    }
    for (int i = 0; i < DS_PAL; i++) cut &= ds_cut_in(g_ds.pal[i], DS_P_ITEMS);
    if (!cut && g_log) log_locked("# diplomacy screen: not every column's control is cut at its edges (no room for another vtable)\n");
    // the columns' scroll bars of the game's pictures (the UI manager's, copies scaled to the bar: ds_pics_scale): the
    // arrows and the ball flat buttons with their pictures (an arrow's pressed one while held, as the game's), the ball
    // over its track (made before it: the pictures and backgrounds are drawn in the order made, unlike the texts) - a
    // label, the backdrop's black darker; the items' with the items
    ee_uim *m = ui_form_get_manager(f);
    if (!m) return 0;
    ee_bitmap *base[DS_PICS] = { uim_get_sb_up_normal(m), uim_get_sb_up_pressed(m), uim_get_sb_down_normal(m),
                                 uim_get_sb_down_pressed(m), uim_get_drag_bar(m) };
    for (int i = 0; i < DS_PICS; i++) {
        float rc[4];
        ds_rect(rc, 0, 0, DS_BAR_W, DS_BAR_W);   // (its own size: scaled to the window's by ds_pics_scale)
        g_ds.pic[i] = base[i] ? uim_create_bitmap_for_scaled_control(m, base[i], rc) : NULL;
        g_ds.pic_base[i] = base[i] ? bitmap_get_x_scale(base[i]) : 1;
    }
    for (int k = 0; k < DS_PANES; k++) {
        struct ds_pane *p = &g_ds.pane[k];
        unsigned group = k == DS_P_ITEMS ? DS_G_OTHER : DS_G_ALWAYS;
        ee_bitmap *const pics[3][2] = { { g_ds.pic[DS_PIC_UP], g_ds.pic[DS_PIC_UP_DOWN] }, { g_ds.pic[DS_PIC_DOWN], g_ds.pic[DS_PIC_DOWN_DOWN] },
                                        { g_ds.pic[DS_PIC_BALL], NULL } };
        ee_ui_control **c[3] = { &p->up, &p->down, &p->thumb };
        if (!(p->track = ds_label(f, &index, "", ds_body_font(), group))) return 0;
        ui_control_set_bg_opacity(p->track, 0.55f);
        for (int i = 0; i < 3; i++) {
            if (!(*c[i] = button_new((unsigned long)index + 100, pics[i][0], NULL, pics[i][1], k_ds_none, f, (unsigned long)index, 0))) return 0;
            index++;
            ui_form_put_in(f, *c[i], group);
            if (!g_ds.pic_mode) g_ds.pic_mode = ui_control_get_mode_now(*c[i]);
            ui_control_set_display_mode(*c[i], 0);   // (shown by ds_pane_bar)
        }
    }
    void *up = ui_event_own(g_ds_update_vt, (void *)ds_on_update);
    if (!up) return 0;
    ui_form_set_form_update_event(f, up);   // (it keeps a reference of its own)
    action_release(up);
    g_ds.w = g_ds.h = 0;
    g_ds.index = index;
    g_ds.pal_for = -1;
    g_ds.mid_key = -1;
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
    ds_amt_hide();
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
// dscreen [close | game | select P | rows | say TEXT | scroll ... | tr ...]: the mod's diplomacy screen shown (whatever the
// setting) or closed, or the game's shown, a player selected as a click on its row, the screen's texts, a column scrolled
// (scroll rows|chat|items N, as the wheel and the bars do), a chat line
// sent; tr item I (the items' button I clicked), tr who I (line I's giver
// switched), tr res I (line I's resource stepped; a war's on whom), either with " back" as a right click, tr propose (Propose
// clicked: a declaration twice), tr add
// me|them KIND [RES|P|PCT] [A] (KIND tribute|peace|alliance|war|vassal|leave|share, RES 2-6 food..iron), tr amount I A (typed
// into line I's box), tr del I, tr propose, tr ask, tr clear, tr accept, tr reject, tr counter (a proposal
// to you), tr from (your offer sent as the player selected's to you) - a test's way to it without the mouse
internal void cmd_dscreen(char *out, const char *args) {
    if (!strncmp(args, "tr ", 3)) {
        const char *a = args + 3;
        int j = g_ds.sel, me = own_player();
        int back = strstr(a, " back") != NULL;   // (a right click)
        if (!strncmp(a, "item ", 5)) { if (back) ds_pal_back(atoi(a + 5)); else ds_pal_click(atoi(a + 5)); }
        else if (!strncmp(a, "add ", 4)) {
            char who[8], kind[16];
            int x = 0, n = 0;
            if (sscanf(a + 4, "%7s %15s %d %d", who, kind, &x, &n) < 2) { REPLY("error: tr add me|them KIND [RES|P] [A]\n"); return; }
            int k = !strcmp(kind, "tribute") ? TI_TRIBUTE : !strcmp(kind, "peace") ? TI_PEACE
                  : !strcmp(kind, "alliance") ? TI_ALLIANCE : !strcmp(kind, "war") ? TI_WAR : !strcmp(kind, "vassal") ? TI_VASSAL
                  : !strcmp(kind, "leave") ? TI_LEAVE : !strcmp(kind, "share") ? TI_SHARE : TI_NONE;
            const char *bad = k ? ds_tr_add(j, !strcmp(who, "me") ? me : j, k, ds_tribute(k) ? x : 0, ds_third(k) ? x : 0, k == TI_SHARE ? x : n) : "ds_tr_r_empty";
            if (bad) { REPLY("error: %s\n", word(bad)); return; }
            ds_tr_fill(j);
        } else if (!strncmp(a, "amount ", 7)) {
            int i = -1, n = 0;
            if (sscanf(a + 7, "%d %d", &i, &n) < 2 || i < 0 || i >= TREATY_ITEMS) { REPLY("error: tr amount I A\n"); return; }
            if (i >= g_ds_draft[j].n || !ds_tribute(g_ds_draft[j].item[i].kind) || n <= 0) { REPLY("error: line %d is no tribute's, or no amount\n", i); return; }
            g_ds_draft[j].item[i].amount = n > 1000000 ? 1000000 : n;
            ds_tr_fill(j);
        } else if (!strncmp(a, "edit ", 5)) {   // the amount's box: edit I opens it as a click on line I's amount, get N / pay N type, ok, cancel
            ds_amt_open(atoi(a + 5));
            if (!g_ds.amt.open) { REPLY("error: line %s is no tribute's\n", a + 5); return; }
        } else if (!strncmp(a, "get ", 4) || !strncmp(a, "pay ", 4)) {
            if (!g_ds.amt.open) { REPLY("error: the amount's box is not open (tr edit I)\n"); return; }
            ds_type(g_ds.amt.box[a[0] == 'p'], a + 4);
            ds_amt_update();
        } else if (!strcmp(a, "ok")) {
            ds_amt_ok();
        } else if (!strcmp(a, "cancel")) {
            ds_amt_close();
        } else if (!strncmp(a, "res ", 4)) ds_tr_res(atoi(a + 4), back ? -1 : 1);
        else if (!strncmp(a, "who ", 4)) ds_tr_who(atoi(a + 4));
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
            ds_tr_unbind();
        } else if (!strcmp(a, "accept") || !strcmp(a, "reject")) {
            if (!g_ds.in_shown) { REPLY("error: P%d proposes nothing to you (as last shown)\n", j); return; }
            ds_in_answer(a[0] == 'a');
        } else { REPLY("error: tr item|add|amount|who|res|del|propose|ask|clear|accept|reject|counter|from\n"); return; }
        REPLY("ok: the treaty with P%d has %d items\n", j, j >= 1 && j <= 15 ? g_ds_draft[j].n : 0);
        return;
    }
    if (!strncmp(args, "close", 5)) { ds_close(); REPLY("ok: closed (if it was the top)\n"); return; }
    if (!strncmp(args, "scroll", 6)) {   // scroll rows|chat|items N: the column scrolled N steps down (back up: N < 0; N may be a fraction)
        char which[8] = "";
        float n = 0;
        if (sscanf(args + 6, "%7s %f", which, &n) < 2) { REPLY("error: scroll rows|chat|items N\n"); return; }
        int k = !strcmp(which, "rows") ? DS_P_ROWS : !strcmp(which, "chat") ? DS_P_CHAT : !strcmp(which, "items") ? DS_P_ITEMS : -1;
        if (k < 0) { REPLY("error: scroll rows|chat|items N\n"); return; }
        ds_scroll(k, n * g_ds.pane[k].step, 0);
        REPLY("ok: %s at %.1f px (%s) of %.1f, %.1f shown\n", which, g_ds.pane[k].pos, g_ds.pane[k].back ? "back" : "down", g_ds.pane[k].total, g_ds.pane[k].shown);
        return;
    }
    if (!strncmp(args, "select", 6)) {   // select P: as a click on P's row
        int p = atoi(args + 6);
        ds_select(player_at(p) ? p : 0);
        if (p != g_ds.sel && player_at(p)) REPLY("error: P%d is unknown to you (not met: diplo met) - P%d stays selected\n", p, g_ds.sel);
        else REPLY("ok: P%d selected\n", g_ds.sel);
        return;
    }
    if (!strncmp(args, "rows", 4)) {   // the screen's texts as shown
        static const char *const rel[3] = { "allied", "WAR", "neutral" };   // by REL_ALLIED, REL_ENEMY, REL_NEUTRAL
        for (int i = 0; i < g_ds.rows; i++)
            REPLY("%-7s P%-2d %-30s %5s%s\n", g_ds.row[i].rel >= 0 && g_ds.row[i].rel < 3 ? rel[g_ds.row[i].rel] : "-", g_ds.row[i].player,
                  g_ds.row[i].text[DS_NAME], g_ds.row[i].text[DS_OPINION], g_ds.row[i].player == g_ds.sel ? "   <- selected" : "");
        REPLY("== %s | %s\n", g_ds.name_text, g_ds.info_text);
        if (g_ds.why_text[0]) REPLY("== %s\n", g_ds.why_text);
        if (g_ds.rg_text[0]) REPLY("== %s\n", g_ds.rg_text);
        int j = g_ds.sel, back = g_ds.pane[DS_P_CHAT].back, items = 0;
        for (int s = 0; s < DS_OFFER; s++) items += g_ds.tr[s].item >= 0;
        REPLY("timeline (%d labels, %d offer lines shown):\n", g_ds.chat_n, items);
        for (int q = 0; q < g_ds.chat_n; q++) REPLY("  | %s\n", g_ds.chat_text[back ? g_ds.chat_n - 1 - q : q]);   // (top down)
        if (g_ds.in_shown) {
            REPLY("card (%s): %s\n", g_ds.in_shown == 2 ? "standing offer" : "treaty", g_ds.in_head_text);
            for (int i = 0; i < g_ds.in_t.n; i++) REPLY("  %s\n", g_ds.in_text[i]);
        }
        REPLY("%s  (%s)\n", g_ds.offer_text, g_ds.tr_status_text);
        for (int i = 0; j >= 1 && j <= 15 && i < g_ds_draft[j].n; i++) {
            const struct treaty_item *it = &g_ds_draft[j].item[i];
            int words = ds_tribute(it->kind) || ds_stepped(it->kind), s = 0;
            while (s < DS_OFFER && (g_ds.tr[s].item != i || g_ds.tr[s].of != j)) s++;
            char line[DS_TEXT * 2];
            if (words) ds_tr_sentence(i, line, sizeof line);   // (a word to click: _Temur_)
            REPLY("  [%d] %s%s\n", i, words ? line : g_ds.tr_text[i], s < DS_OFFER ? "" : "  (not in view)");
        }
        if (g_ds.amt.open) {
            char get[16];
            const char *t = edit_text(g_ds.amt.box[0]);
            os_strcpyn(get, t ? t : "", sizeof get);
            t = edit_text(g_ds.amt.box[1]);
            ee_ui_control *kb = ui_form_get_keyboard_captured(g_ds.form);
            REPLY("amount's box, line %d: %s | %s [%s] | %s [%s] | %s | keyboard: %s\n", g_ds.amt.item, g_ds.amt.title_text, g_ds.amt.label_text[0], get,
                  g_ds.amt.label_text[1], t ? t : "", g_ds.amt.fee_text, kb == g_ds.amt.box[0] ? "received" : kb == g_ds.amt.box[1] ? "paid" : "-");
        }
        if (g_ds.input) { const char *t = edit_text(g_ds.input); REPLY("input: %s\n", t ? t : ""); }
        REPLY("items:");
        for (int i = 0; i < g_ds.pal_n; i++) {
            const char *why = j >= 1 && j <= 15 ? ds_pal_why(j, i) : NULL;
            REPLY(" [%d] %s%s%s%s", i, g_ds.pal_text[i], why ? " (" : "", why ? why + 8 : "", why ? ")" : "");   // (the key past "ds_tr_r_")
        }
        REPLY("\npropose: %s\n", g_ds.propose_text);
        static const char *const pn[DS_PANES] = { "rows", "chat", "items" };
        REPLY("scrolled:");
        for (int k = 0; k < DS_PANES; k++)
            REPLY(" %s %.1f%s of %.1f px (%.1f shown)", pn[k], g_ds.pane[k].pos, g_ds.pane[k].back ? " back" : "", g_ds.pane[k].total, g_ds.pane[k].shown);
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
