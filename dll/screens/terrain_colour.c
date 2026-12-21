// THE TERRAIN COLOUR SCREEN (the scenario editor's terrain panel: a colour type of the map's own, engine/terrain_dialog.c
// g_td): a Windows dialog over the game until 2026-12-21, a screen of the game's interface since (the player: the last
// of the mod's dialogs brought into the game, in both looks). A screen of options (options.c) whose three rows are its
// own - the kind, a ramp's blend, the slots -, under them the slots free and a hint, the type's colours as a strip (a
// click chooses the slot the picker works on: a ramp's end nearer the click), the picker - a square of saturation and
// value of the hue chosen, the bar of the hues, R, G, B and hex to type in (red while the text is no value; the colour
// stays as it was then), the colour over what it was (a click on that half brings it back) -, the colours used last
// (kept while the game runs), Delete (a type of the map's own), OK and Cancel. The picker's parts are pictures of their
// own pixels (game/api/ui.c ui_picture_new) drawn anew at a change, at the size they are shown; the mouse on them is
// read every frame (a press on the square or the bar holds it until the button is let go, wherever the mouse goes).
enum { TCOL_KIND, TCOL_BLEND, TCOL_SLOTS, TCOL_ROWS };
enum { TCOL_P_STRIP, TCOL_P_SQUARE, TCOL_P_HUE, TCOL_P_SWATCH, TCOL_P_RECENT, TCOL_P_N };   // the pictures
enum { TCOL_F_R, TCOL_F_G, TCOL_F_B, TCOL_F_HEX, TCOL_F_N };                             // the fields
#define TCOL_W 500          // the inner width (design pixels: screen.c THE SCALE)
#define TCOL_LINE 22        // the slots free, the hint: a line each
#define TCOL_GAP 10
#define TCOL_STRIP 36       // the strip's height
#define TCOL_BAR 20         // the hues' bar: its width
#define TCOL_LABEL 44       // a field's label (R:, G:, B:, Hex:)
#define TCOL_FIELD 92
#define TCOL_SWATCH 64
#define TCOL_RECENTS 16
#define TCOL_TEX 512        // a picture's texture, a side (the strip's and the recent colours': TCOL_TEX_WIDE)
#define TCOL_TEX_WIDE 1024
#define TCOL_YELLOW 0xFEF720u   // the slot the picker works on: framed in the look's yellow
struct tcol_pic {   // a picture in its frame: its texture's side, its place inside the frame (the window's pixels)
    ee_ui_control *frame, *pic;
    ee_bitmap *bitmap;
    ee_texture *texture;
    uint32_t side;
    float l, t, r, b;
    int drawn;
};
internal struct {
    struct opt_screen o;
    struct tcol_pic pic[TCOL_P_N];
    ee_ui_control *status, *hint, *recent_label, *field[TCOL_F_N], *field_label[TCOL_F_N], *del;
    void *del_click, *pic_click[TCOL_P_N];
    uint32_t box_mode;    // a field's display mode shown
    char title[SCR_TEXT], status_text[SCR_TEXT], hint_text[SCR_TEXT], was[TCOL_F_N][16];   // was: a field's text as last read
    unsigned bad;         // the fields whose text is no value (a bit each)
    float hue, sat, val;  // the picker's place (0 .. 1): the colour's, with what a grey or black doesn't tell
    uint8_t before[3];    // the slot's colour as the picker began on it
    unsigned on;          // the slot the picker began on, + 1 (0: none yet)
    int edited;           // its colour changed since
    int drag, mouse_was;  // a press held on the square or the bar: its picture + 1
    int listed;           // a row's list open over the screen: its own texts hidden
    enum td_answer answer;
} g_tcol;
internal uint8_t g_tcol_recent[TCOL_RECENTS][3];   // the colours used last, the newest first
internal unsigned g_tcol_recents;
internal const float k_tcol_red[3] = { 1, 0.38f, 0.32f };   // (options.c k_opt_bad's)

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

// THE PICTURES, each drawn at the size it is shown (up to its texture's side, larger then)
internal uint32_t tcol_px(const uint8_t c[3]) { return (uint32_t)c[0] << 16 | (uint32_t)c[1] << 8 | c[2]; }
// a frame n pixels thick just inside l, t .. r, b (r, b past its last pixel), cut to the picture
internal void tcol_frame(uint32_t *px, int w, int h, int l, int t, int r, int b, uint32_t c, int n) {
    for (int i = 0; i < n; i++, l++, t++, r--, b--)
        for (int y = t; y < b; y++) {
            if (y < 0 || y >= h) continue;
            for (int x = l; x < r; x++) {
                if (x < 0 || x >= w) continue;
                if (y == t || y == b - 1 || x == l || x == r - 1) px[y * w + x] = c;
                else x = r - 2;   // (its inside: on to the right edge)
            }
        }
}
internal void tcol_fill(uint32_t *px, int w, int l, int t, int r, int b, uint32_t c) {
    for (int y = t; y < b; y++)
        for (int x = l; x < r; x++) px[y * w + x] = c;
}
internal int tcol_thick(float design) { int n = (int)(scr_px(design) + 0.5f); return n > 0 ? n : 1; }
internal void tcol_draw_part(int part, uint32_t *px, int w, int h) {
    int t = tcol_thick(1);
    if (part == TCOL_P_SQUARE || part == TCOL_P_HUE) {
        uint8_t c[3];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                if (part == TCOL_P_HUE) hsv_to_rgb((float)y / (float)(h - 1), 1, 1, c);
                else hsv_to_rgb(g_tcol.hue, (float)x / (float)(w - 1), 1 - (float)y / (float)(h - 1), c);
                px[y * w + x] = tcol_px(c);
            }
        if (part == TCOL_P_HUE) {   // the hue chosen: a band across the bar
            int my = (int)(g_tcol.hue * (float)(h - 1) + 0.5f), a = tcol_thick(3);
            tcol_frame(px, w, h, 0, my - a, w, my + a + 1, 0, t);
            tcol_frame(px, w, h, t, my - a + t, w - t, my + a + 1 - t, 0xFFFFFFu, t);
        } else {                 // the colour: a ring round it
            int mx = (int)(g_tcol.sat * (float)(w - 1) + 0.5f), my = (int)((1 - g_tcol.val) * (float)(h - 1) + 0.5f), a = tcol_thick(5);
            tcol_frame(px, w, h, mx - a, my - a, mx + a + 1, my + a + 1, 0, t);
            tcol_frame(px, w, h, mx - a + t, my - a + t, mx + a + 1 - t, my + a + 1 - t, 0xFFFFFFu, t);
        }
    } else if (part == TCOL_P_SWATCH) {   // the colour over what it was
        tcol_fill(px, w, 0, 0, w, h / 2, tcol_px(g_td.cell[g_td.sel]));
        tcol_fill(px, w, 0, h / 2, w, h, tcol_px(g_tcol.before));
    } else if (part == TCOL_P_STRIP) {    // the slots; what a click chooses framed, the one the picker works on in yellow
        for (unsigned k = 0; k < g_td.n; k++) {
            int l = (int)k * w / (int)g_td.n, r = (int)(k + 1) * w / (int)g_td.n;
            tcol_fill(px, w, l, 0, r, h, tcol_px(g_td.cell[k]));
            if (!td_choosable(k)) continue;
            int sel = k == g_td.sel;
            tcol_frame(px, w, h, l, 0, r, h, 0, t);
            tcol_frame(px, w, h, l + t, t, r - t, h - t, sel ? TCOL_YELLOW : 0xFFFFFFu, sel ? 2 * t : t);
            if (sel) tcol_frame(px, w, h, l + 3 * t, 3 * t, r - 3 * t, h - 3 * t, 0, t);
        }
    } else {                           // the colours used last; an empty one framed in a dark grey on black
        for (unsigned k = 0; k < TCOL_RECENTS; k++) {
            int l = (int)k * w / TCOL_RECENTS, r = (int)(k + 1) * w / TCOL_RECENTS;
            tcol_fill(px, w, l, 0, r, h, k < g_tcol_recents ? tcol_px(g_tcol_recent[k]) : 0x080808u);
            tcol_frame(px, w, h, l, 0, r, h, k < g_tcol_recents ? 0 : 0x596564u, t);
        }
    }
}
internal void tcol_draw(int part) {
    struct tcol_pic *p = &g_tcol.pic[part];
    float sw = p->r - p->l, sh = p->b - p->t;
    int w = (int)sw < (int)p->side ? (int)sw : (int)p->side, h = (int)sh < (int)p->side ? (int)sh : (int)p->side;
    uint32_t *px = w >= 2 && h >= 2 && p->bitmap ? malloc((size_t)w * (size_t)h * sizeof *px) : NULL;
    if (!px) { p->drawn = 0; scr_pic_show(p->pic, 0); return; }
    tcol_draw_part(part, px, w, h);
    p->drawn = ui_picture_fill_wh(p->bitmap, p->texture, p->side, px, (uint32_t)w, (uint32_t)h, sw, sh);
    free(px);
    scr_pic_show(p->pic, p->drawn);
}
internal void tcol_draw_all(void) { for (int i = 0; i < TCOL_P_N; i++) tcol_draw(i); }

// THE PICKER on the slot g_td.sel
internal void tcol_fields(int skip) {   // the fields from the colour, but the one being typed in
    const uint8_t *c = g_td.cell[g_td.sel];
    for (int k = 0; k < TCOL_F_N; k++) {
        if (k == skip) continue;
        if (k == TCOL_F_HEX) snprintf(g_tcol.was[k], sizeof g_tcol.was[k], "%02X%02X%02X", c[0], c[1], c[2]);
        else snprintf(g_tcol.was[k], sizeof g_tcol.was[k], "%u", c[k]);
        scr_type(g_tcol.field[k], g_tcol.was[k]);
        g_tcol.bad &= ~(1u << k);
    }
}
internal void tcol_remember(void) {   // the colour it worked on into the recent ones' front, if it was changed
    if (!g_tcol.edited || !g_tcol.on) return;
    g_tcol.edited = 0;
    uint8_t c[3];
    memcpy(c, g_td.cell[g_tcol.on - 1], 3);
    unsigned at = 0;
    while (at < g_tcol_recents && memcmp(g_tcol_recent[at], c, 3)) at++;
    if (at == g_tcol_recents && g_tcol_recents < TCOL_RECENTS) g_tcol_recents++;
    if (at == g_tcol_recents) at--;
    memmove(g_tcol_recent[1], g_tcol_recent[0], at * 3);
    memcpy(g_tcol_recent[0], c, 3);
}
internal void tcol_texts(void) {   // the slots free, the hint
    char s[SCR_TEXT];
    if (g_td.n <= g_td.avail) word_fill(s, sizeof s, "slots_taken", g_td.n, g_td.avail);
    else word_fill(s, sizeof s, "slots_short", g_td.avail, 0);
    scr_set(g_tcol.status, g_tcol.status_text, s);
    scr_label_color(g_tcol.status, g_td.n <= g_td.avail ? g_scr_look->text : k_tcol_red);
    scr_set(g_tcol.hint, g_tcol.hint_text, word(g_td.mode == TP_RAMP ? "hint_ramp" : g_td.mode == TP_EACH ? "hint_each" : "hint_flat"));
}
// what follows a change of the kind, the slots or the slot chosen: the picker begins on the slot chosen (the one
// before into the recent colours, if changed), the texts, the pictures
internal void tcol_follow(void) {
    if (g_tcol.on != g_td.sel + 1) {
        tcol_remember();
        g_tcol.on = g_td.sel + 1;
        memcpy(g_tcol.before, g_td.cell[g_td.sel], 3);
        rgb_to_hsv(g_td.cell[g_td.sel], &g_tcol.hue, &g_tcol.sat, &g_tcol.val);
        tcol_fields(-1);
    }
    tcol_texts();
    tcol_draw_all();
}
// the colour changed (skip: the field it was typed in): a ramp's slots between its ends follow
internal void tcol_changed_colour(int skip) {
    g_tcol.edited = 1;
    td_derive();
    tcol_fields(skip);
    for (int i = TCOL_P_STRIP; i <= TCOL_P_SWATCH; i++) tcol_draw(i);
}
internal void tcol_set(const uint8_t c[3], int skip) {   // a colour for it (what it was, a recent one, the fields)
    memmove(g_td.cell[g_td.sel], c, 3);
    rgb_to_hsv(c, &g_tcol.hue, &g_tcol.sat, &g_tcol.val);
    tcol_changed_colour(skip);
}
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

// THE FIELDS typed in: what is a value is the colour at once, what is not shown red (the colour as it was)
internal void tcol_typed(void) {
    for (int k = 0; k < TCOL_F_N; k++) {
        const char *t = edit_text(g_tcol.field[k]);
        if (!t || !strcmp(t, g_tcol.was[k])) continue;
        os_strcpyn(g_tcol.was[k], t, sizeof g_tcol.was[k]);
        unsigned v;
        int ok = color_number_parse(t, k == TCOL_F_HEX, &v);
        g_tcol.bad = ok ? g_tcol.bad & ~(1u << k) : g_tcol.bad | 1u << k;
        if (!ok) continue;
        uint8_t c[3];
        memcpy(c, g_td.cell[g_td.sel], 3);
        if (k == TCOL_F_HEX) c[0] = (uint8_t)(v >> 16), c[1] = (uint8_t)(v >> 8), c[2] = (uint8_t)v;
        else c[k] = (uint8_t)v;
        if (memcmp(c, g_td.cell[g_td.sel], 3)) tcol_set(c, k);
    }
}
// a field's text red while it is no value (screen.c g_scr_edit_rgb)
internal const float *tcol_edit_rgb(const ee_ui_control *c) {
    for (int k = 0; g_opt == &g_tcol.o && k < TCOL_F_N; k++)
        if (c == g_tcol.field[k]) return g_tcol.bad >> k & 1 ? k_tcol_red : NULL;
    return NULL;
}

// THE MOUSE on the pictures: a press on the square or the bar holds it (its place the colour, kept on it outside), on
// the strip chooses a slot, on the colour as it was brings it back, on a recent colour takes it. Read every frame (the
// drag), and each picture is a button whose click comes too: a click shorter than a frame (a slow one, a headless
// test's 5 a second) is never missed - the press again where it was let go
internal int tcol_hit(int part, float x, float y) {
    const struct tcol_pic *p = &g_tcol.pic[part];
    return p->drawn && x >= p->l && x < p->r && y >= p->t && y < p->b;
}
internal float tcol_across(int part, float x) { float w = g_tcol.pic[part].r - g_tcol.pic[part].l; return w > 1 ? clamp01((x - g_tcol.pic[part].l) / (w - 1)) : 0; }
internal float tcol_down(int part, float y) { float h = g_tcol.pic[part].b - g_tcol.pic[part].t; return h > 1 ? clamp01((y - g_tcol.pic[part].t) / (h - 1)) : 0; }
internal void tcol_drag(float x, float y) {
    int part = g_tcol.drag - 1;
    if (part == TCOL_P_HUE) g_tcol.hue = tcol_down(part, y);
    else g_tcol.sat = tcol_across(part, x), g_tcol.val = 1 - tcol_down(part, y);
    hsv_to_rgb(g_tcol.hue, g_tcol.sat, g_tcol.val, g_td.cell[g_td.sel]);
    tcol_changed_colour(-1);
}
internal void tcol_choose(unsigned k) {   // the slot the picker works on
    g_td.sel = k < g_td.n ? k : g_td.n - 1;
    tcol_follow();
}
// a press on picture part at x, y (hold: the square's and the bar's held on from here)
internal void tcol_press(int part, float x, float y, int hold) {
    if (part == TCOL_P_SQUARE || part == TCOL_P_HUE) {
        int was = g_tcol.drag;
        g_tcol.drag = part + 1;
        tcol_drag(x, y);
        g_tcol.drag = hold ? part + 1 : was;
    } else if (part == TCOL_P_STRIP) tcol_choose(td_slot_at(tcol_across(TCOL_P_STRIP, x)));
    else if (part == TCOL_P_SWATCH && tcol_down(TCOL_P_SWATCH, y) >= 0.5f) tcol_set(g_tcol.before, -1);
    else if (part == TCOL_P_RECENT) {
        unsigned k = (unsigned)(tcol_across(TCOL_P_RECENT, x) * (TCOL_RECENTS - 0.001f));
        if (k < g_tcol_recents) {
            uint8_t c[3];
            memcpy(c, g_tcol_recent[k], 3);
            tcol_set(c, -1);
        }
    }
}
internal void tcol_click(float x, float y) {
    for (int i = 0; i < TCOL_P_N; i++)
        if (tcol_hit(i, x, y)) { tcol_press(i, x, y, 1); return; }
}
internal void tcol_mouse(void) {
    ee_ui_form *f = g_tcol.o.form;
    ee_input_mouse *ms = input_mouse();
    if (!f || !ms) return;
    int down = input_mouse_buttons_at(ms)[0] & 1, was = g_tcol.mouse_was;
    g_tcol.mouse_was = down;
    if (g_tcol.listed || !down) { g_tcol.drag = 0; return; }   // (a list over the screen takes the press)
    float x = ui_form_get_mouse_x(f), y = ui_form_get_mouse_y(f);
    if (!was) tcol_click(x, y);
    else if (g_tcol.drag) tcol_drag(x, y);
}

// THE LAYOUT: the rows' column; under it the slots free and the hint, the strip, the picker (the square, the bar, the
// fields, the colour over what it was - as tall as four rows), the recent colours, Delete and OK, Cancel
internal float tcol_picker_h(void) { return 3 * g_scr_look->row + g_scr_look->high; }
internal struct opt_place tcol_layout(void) {
    struct opt_place c;
    float w = (float)g_tcol.o.w, h = (float)g_tcol.o.h, col = (float)TCOL_ROWS * g_scr_look->row + 2 * SCR_PAD;
    float below = TCOL_GAP + 2 * TCOL_LINE + TCOL_GAP + TCOL_STRIP + TCOL_GAP + tcol_picker_h() + TCOL_GAP + SCR_FIELD_H + 2 * TCOL_GAP + g_scr_look->high;
    float want = scr_px(OPT_MARGIN + OPT_HEAD_H + col + below + OPT_MARGIN), wide = scr_px(TCOL_W + 2 * OPT_MARGIN);
    c.l = scr_whole((w - wide) / 2), c.r = c.l + wide;
    c.t = scr_whole((h - want) / 2), c.b = c.t + want;
    if (c.t < 0) c.b -= c.t, c.t = 0;   // (a window too small: its top shown)
    c.o0 = c.l + scr_px(OPT_MARGIN), c.o1 = c.r - scr_px(OPT_MARGIN);
    c.ft = c.t + scr_px(OPT_MARGIN + OPT_HEAD_H), c.fb = c.ft + scr_px(col);
    return c;
}
internal void tcol_pic_put(int part, float l, float t, float r, float b) {   // its frame (a field's sunken border), the picture inside
    float e = (float)scr_bevel();
    scr_put(g_tcol.pic[part].frame, l, t, r, b, NULL);
    ui_control_set_border(g_tcol.pic[part].frame, scr_bevel());
    g_tcol.pic[part].l = scr_whole(l + e), g_tcol.pic[part].t = scr_whole(t + e), g_tcol.pic[part].r = scr_whole(r - e), g_tcol.pic[part].b = scr_whole(b - e);
    scr_put(g_tcol.pic[part].pic, g_tcol.pic[part].l, g_tcol.pic[part].t, g_tcol.pic[part].r, g_tcol.pic[part].b, NULL);
}
internal void tcol_texts_hide(void) {   // under a list: the texts are drawn after the backgrounds and pictures, they would stand in it
    ee_ui_control *labels[] = { g_tcol.status, g_tcol.hint, g_tcol.recent_label, g_tcol.del, g_tcol.field_label[0], g_tcol.field_label[1], g_tcol.field_label[2], g_tcol.field_label[3] };
    for (unsigned i = 0; i < sizeof labels / sizeof *labels; i++) scr_hide(labels[i]);
    for (int k = 0; k < TCOL_F_N; k++) opt_show(g_tcol.field[k], 0, g_tcol.box_mode), scr_hide(g_tcol.field[k]);
}
internal void tcol_place(const struct opt_place *c) {
    float gap = scr_px(TCOL_GAP), x0 = c->o0, x1 = c->o1, y = c->fb + gap, bh = scr_px(g_scr_look->high), fh = scr_pic_px(SCR_PIC_DROP), pad = scr_px(SCR_PAD);
    scr_put(g_tcol.status, x0 + pad, y, x1, y + scr_px(TCOL_LINE), scr_body_font());
    y += scr_px(TCOL_LINE);
    scr_put(g_tcol.hint, x0 + pad, y, x1, y + scr_px(TCOL_LINE), scr_small_font());
    y += scr_px(TCOL_LINE) + gap;
    tcol_pic_put(TCOL_P_STRIP, x0, y, x1, y + scr_px(TCOL_STRIP));
    y += scr_px(TCOL_STRIP) + gap;
    // the picker: the swatch at the right, the fields left of it, the bar, the square the rest
    float ph = scr_whole(scr_px(tcol_picker_h())), sx = scr_whole(x1 - scr_px(TCOL_SWATCH)), fx1 = scr_whole(sx - scr_px(16)), fx0 = scr_whole(fx1 - scr_px(TCOL_FIELD));
    float lx = scr_whole(fx0 - scr_px(TCOL_LABEL)), hx1 = scr_whole(lx - scr_px(16)), hx0 = scr_whole(hx1 - scr_px(TCOL_BAR)), qx1 = scr_whole(hx0 - scr_px(8));
    tcol_pic_put(TCOL_P_SQUARE, x0, y, qx1, y + ph);
    tcol_pic_put(TCOL_P_HUE, hx0, y, hx1, y + ph);
    tcol_pic_put(TCOL_P_SWATCH, sx, y, x1, y + ph);
    for (int k = 0; k < TCOL_F_N; k++) {
        float t = y + scr_px((float)k * g_scr_look->row), ft = opt_field_top(t);
        scr_put(g_tcol.field_label[k], lx, t, fx0, t + bh, scr_body_font());
        scr_put_edit(g_tcol.field[k], fx0, ft, fx1, ft + fh);
        opt_show(g_tcol.field[k], 1, g_tcol.box_mode);
    }
    y += ph + gap;
    ui_control_change_font(g_tcol.o.measure, scr_body_font());   // (measured in the look's font: the menus' is larger)
    float rw = scr_whole(scr_width(g_tcol.o.measure, word("recent")) + scr_px(12));
    scr_put(g_tcol.recent_label, x0, y + (fh - bh) / 2, x0 + rw, y + (fh + bh) / 2, scr_body_font());
    tcol_pic_put(TCOL_P_RECENT, x0 + rw, y, x1, y + fh);
    y += fh + 2 * gap;
    float mid = scr_whole((x0 + x1) / 2), g8 = scr_px(8);
    if (g_td.type >= 0) scr_put_button(g_tcol.del, x0, y, scr_whole(x0 + (x1 - x0) / 4), y + bh, scr_btn_font());
    else scr_hide(g_tcol.del);
    opt_put_answers(mid + g8 / 2, x1, y);
    if (g_tcol.listed) tcol_texts_hide();
    tcol_texts();
    tcol_draw_all();
}
internal void tcol_listed(int on) {
    g_tcol.listed = on;
    if (on) { g_tcol.drag = 0; tcol_texts_hide(); return; }
    struct opt_place c = tcol_layout();
    tcol_place(&c);
}
internal void tcol_look(void) {
    scr_set(g_tcol.o.title, g_tcol.title, word(g_td.type < 0 ? "colour_new" : "colour_edit"));
    scr_look_label(g_tcol.status, 0);
    scr_look_label(g_tcol.hint, 0);
    scr_look_label(g_tcol.recent_label, 0);
    for (int k = 0; k < TCOL_F_N; k++) scr_look_label(g_tcol.field_label[k], 0), scr_look_edit(g_tcol.field[k]);
    scr_look_button(g_tcol.del);
}
internal int tcol_clicked(void *ev) {
    for (int i = 0; i < TCOL_P_N; i++)
        if (ev == g_tcol.pic_click[i]) {
            ee_ui_form *f = g_tcol.o.form;
            float x = ui_form_get_mouse_x(f), y = ui_form_get_mouse_y(f);
            if (!g_tcol.listed && tcol_hit(i, x, y)) tcol_press(i, x, y, 0);
            return 1;
        }
    if (ev != g_tcol.del_click) return 0;
    g_tcol.answer = TD_DELETE;
    opt_answer(0);
    return 1;
}
internal void tcol_update(void) {
    tcol_typed();
    tcol_mouse();
}
internal void tcol_closing(void) { g_tcol.drag = 0; }
internal void tcol_log(char *out, int cap) { snprintf(out, (size_t)cap, ", %u slots", g_td.n); }
internal void tcol_answered(int ok) {
    if (ok) tcol_remember();
    td_done(ok ? TD_OK : g_tcol.answer);
}
internal int tcol_make(ee_ui_form *f, int *index) {
    static const uint32_t sides[TCOL_P_N] = { TCOL_TEX_WIDE, TCOL_TEX, TCOL_TEX, TCOL_TEX, TCOL_TEX_WIDE };
    static const char *const labels[TCOL_F_N] = { "R:", "G:", "B:", "Hex:" };
    for (int i = 0; i < TCOL_P_N; i++) {   // (the frames first: the backgrounds are drawn in the order made)
        if (!(g_tcol.pic[i].frame = scr_label(f, index, "", scr_body_font(), OPT_G_FRAMES))) return 0;
        ui_control_set_bg_opacity(g_tcol.pic[i].frame, 1);
    }
    for (int i = 0; i < TCOL_P_N; i++) {
        g_tcol.pic[i].side = sides[i];
        g_tcol.pic[i].bitmap = ui_picture_new(f, sides[i], &g_tcol.pic[i].texture);
        if (!g_tcol.pic[i].bitmap && g_log) log_locked("# terrain palette: no texture for the colour screen's picture %d\n", i);
        if (!g_tcol.pic[i].bitmap) continue;
        if (!(g_tcol.pic[i].pic = scr_pic_button(f, index, g_tcol.pic[i].bitmap, NULL, OPT_G_FRAMES))) return 0;
        void *ev = ui_event_own(g_opt_btn_vt, (void *)opt_on_button);   // (THE MOUSE: its click)
        if (!ev) return 0;
        ui_button_on_click(g_tcol.pic[i].pic, ev);
        g_tcol.pic_click[i] = ev;   // (the button keeps the event)
        action_release(ev);
    }
    if (!(g_tcol.status = scr_label(f, index, "", scr_body_font(), OPT_G_MAIN))) return 0;
    if (!(g_tcol.hint = scr_label(f, index, "", scr_small_font(), OPT_G_MAIN))) return 0;
    if (!(g_tcol.recent_label = scr_label(f, index, word("recent"), scr_body_font(), OPT_G_MAIN))) return 0;
    for (int k = 0; k < TCOL_F_N; k++) {
        if (!(g_tcol.field_label[k] = scr_label(f, index, labels[k], scr_body_font(), OPT_G_MAIN))) return 0;
        if (!(g_tcol.field[k] = scr_edit(f, index, 8, OPT_G_MAIN))) return 0;
        scr_edit_tinted(g_tcol.field[k]);
        g_tcol.box_mode = ui_control_get_mode_now(g_tcol.field[k]);
    }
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
    g_tcol.on = 0, g_tcol.edited = 0, g_tcol.bad = 0, g_tcol.drag = 0, g_tcol.listed = 0, g_tcol.answer = TD_CANCEL;
    g_tcol.mouse_was = 1;   // (the press that opened it isn't one on its pictures)
    g_tcol.hue = g_tcol.sat = g_tcol.val = 0;
    if (!opt_open(&g_tcol.o, &k_tcol, look)) return 0;
    tcol_follow();
    return 1;
}
internal int tcol_open(void) { return tcol_open_in(&k_scr_editor); }
internal void terrain_colour_install(void) {
    g_td_screen_open = tcol_open;
    g_scr_edit_rgb = tcol_edit_rgb;
}

// terraincolour [rows | set KEY VALUE | open KEY | pick N | slot K | type r|g|b|hex TEXT | square SAT VAL | hue H |
// was | recent K | look menu|editor | ok | cancel | delete]: the screen's parts as clicks and typing use them (options.c
// opt_cmd: the rows - kind 0 one colour, 1 a ramp, 2 each slot; blend 0 sRGB, 1 linear, 2 OKLab; slots 1 .. 16); open
// it with palette type select / edit (terrain_palette.c)
internal void cmd_terraincolour(char *out, const char *args) {
    char what[16] = "", key[48] = "", val[64] = "";
    sscanf(args, "%15s %47s %63[^\n]", what, key, val);
    if (!opt_up() || g_opt != &g_tcol.o) { REPLY("error: the terrain colour screen is not open\n"); return; }
    if (!strcmp(what, "rows") || !what[0]) {
        const uint8_t *c = g_td.cell[g_td.sel];
        opt_cmd(out, "rows", key, val);
        REPLY("%s type %d: %u of %u slots, the picker on slot %u: %02X%02X%02X (was %02X%02X%02X), hue %.3f sat %.3f val %.3f; fields %s %s %s %s%s; %u recent%s\n",
              g_td.type < 0 ? "a new" : "the", g_td.type, g_td.n, g_td.avail, g_td.sel, c[0], c[1], c[2], g_tcol.before[0], g_tcol.before[1], g_tcol.before[2],
              g_tcol.hue, g_tcol.sat, g_tcol.val, g_tcol.was[0], g_tcol.was[1], g_tcol.was[2], g_tcol.was[3], g_tcol.bad ? " (one red)" : "", g_tcol_recents, g_tcol.listed ? "; a list open" : "");
        for (unsigned k = 0; k < g_td.n; k++) REPLY("%s%02X%02X%02X", k ? " " : "  slots ", g_td.cell[k][0], g_td.cell[k][1], g_td.cell[k][2]);
        REPLY("\n");
        return;
    }
    if (!strcmp(what, "delete")) { tcol_clicked(g_tcol.del_click); REPLY("ok: delete\n"); return; }
    if (opt_cmd(out, what, key, val)) return;
    if (!strcmp(what, "slot")) { tcol_choose(td_slot_at(((float)atoi(key) + 0.5f) / (float)g_td.n)); REPLY("ok: slot %u\n", g_td.sel); return; }
    if (!strcmp(what, "type")) {
        static const char *const names[TCOL_F_N] = { "r", "g", "b", "hex" };
        for (int k = 0; k < TCOL_F_N; k++)
            if (!strcmp(key, names[k])) { scr_type(g_tcol.field[k], val); tcol_typed(); REPLY(g_tcol.bad >> k & 1 ? "ok: red\n" : "ok: taken\n"); return; }
        REPLY("error: type r|g|b|hex TEXT\n");
        return;
    }
    if (!strcmp(what, "square") || !strcmp(what, "hue")) {   // (as the mouse held there)
        if (what[0] == 'h') g_tcol.hue = clamp01((float)atof(key));
        else g_tcol.sat = clamp01((float)atof(key)), g_tcol.val = clamp01((float)atof(val));
        hsv_to_rgb(g_tcol.hue, g_tcol.sat, g_tcol.val, g_td.cell[g_td.sel]);
        tcol_changed_colour(-1);
        REPLY("ok\n");
        return;
    }
    if (!strcmp(what, "was")) { tcol_set(g_tcol.before, -1); REPLY("ok\n"); return; }
    if (!strcmp(what, "recent")) {
        unsigned k = (unsigned)atoi(key);
        if (k >= g_tcol_recents) { REPLY("error: %u recent colours\n", g_tcol_recents); return; }
        uint8_t c[3];
        memcpy(c, g_tcol_recent[k], 3);
        tcol_set(c, -1);
        REPLY("ok\n");
        return;
    }
    if (!strcmp(what, "look")) {
        g_tcol.o.look = !strcmp(key, "menu") ? &k_scr_menu : &k_scr_editor;
        opt_look();
        opt_place_all();
        REPLY("ok: the %s look\n", g_tcol.o.look == &k_scr_menu ? "menus'" : "editor's");
        return;
    }
    REPLY("error: terraincolour [rows | set KEY VALUE | open KEY | pick N | slot K | type r|g|b|hex TEXT | square SAT VAL | hue H | was | recent K | look menu|editor | ok | cancel | delete]\n");
}
