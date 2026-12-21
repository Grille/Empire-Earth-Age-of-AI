// THE COLOUR PICKER of the mod's colour screens (terrain_colour.c: a terrain colour type's slots, player_colour.c: the
// player's own colour), one part of each: a square of saturation and value of the hue chosen, the bar of the hues, R,
// G, B and hex to type in (red while the text is no value; the colour stays as it was then), the colour over what it
// was (a click on that half brings it back), the colours used last (kept while the game runs, one list for both
// screens) - and the screen's own picture beside them (the terrain's strip of slots, the game's 16 player colours),
// drawn and clicked through its owner (struct cpick_owner). The pictures are of their own pixels (game/api/ui.c
// ui_picture_new) drawn anew at a change, at the size they are shown; the mouse on them is read every frame (a press on
// the square or the bar holds it until the button is let go, wherever the mouse goes). Split from terrain_colour.c
// 2026-12-21 when the player's colour got a screen too.
enum { CPICK_P_SQUARE, CPICK_P_HUE, CPICK_P_SWATCH, CPICK_P_RECENT, CPICK_P_OWN, CPICK_P_N };   // the pictures (the owner's last)
enum { CPICK_F_R, CPICK_F_G, CPICK_F_B, CPICK_F_HEX, CPICK_F_N };                  // the fields
#define CPICK_BAR 20         // the hues' bar: its width (design pixels: screen.c THE SCALE)
#define CPICK_LABEL 44       // a field's label (R:, G:, B:, Hex:)
#define CPICK_FIELD 92
#define CPICK_SWATCH_W 64
#define CPICK_RECENTS 16
#define CPICK_TEX 512        // a picture's texture, a side (the recent colours': CPICK_TEX_WIDE)
#define CPICK_TEX_WIDE 1024
#define CPICK_YELLOW 0xFEF720u   // what the picker works on, in the owner's picture: framed in the look's yellow
struct cpick_pic {   // a picture in its frame: its texture's side, its place inside the frame (the window's pixels)
    ee_ui_control *frame, *pic;
    ee_bitmap *bitmap;
    ee_texture *texture;
    uint32_t side;
    float l, t, r, b;
    int drawn;
};
struct cpick_owner {
    uint8_t *(*colour)(void);                    // the colour worked on (the owner's, changed in place)
    void (*changed)(void);                       // ... changed by the picker (its picture is drawn again after)
    void (*draw)(uint32_t *px, int w, int h);    // the owner's picture
    void (*press)(float across, float down);     // a press on it (0 .. 1 each)
    uint32_t side;                               // its texture's side
    const char *what;                            // its name in the log
};
struct cpick {
    const struct cpick_owner *own;
    struct cpick_pic pic[CPICK_P_N];
    void *click[CPICK_P_N];
    ee_ui_control *recent_label, *field[CPICK_F_N], *field_label[CPICK_F_N];
    uint32_t box_mode;    // a field's display mode shown
    char was[CPICK_F_N][16];   // a field's text as last read
    unsigned bad;         // the fields whose text is no value (a bit each)
    float hue, sat, val;  // the picker's place (0 .. 1): the colour's, with what a grey or black doesn't tell
    uint8_t before[3];    // the colour as the picker began on it
    uint8_t now[3];       // ... as it is: what goes into the recent ones
    int edited;           // changed since it began
    int drag, mouse_was;  // a press held on the square or the bar: its picture + 1
    int listed;           // a list of the screen's rows open over it: its texts hidden, the mouse the list's
};
internal struct cpick *g_cpick;                          // the one shown last (its fields' red)
internal uint8_t g_cpick_recent[CPICK_RECENTS][3];       // the colours used last, the newest first
internal unsigned g_cpick_recents;
internal const float k_cpick_red[3] = { 1, 0.38f, 0.32f };   // (options.c k_opt_bad's)

// THE PICTURES, each drawn at the size it is shown (up to its texture's side, larger then)
internal uint32_t cpick_px(const uint8_t c[3]) { return (uint32_t)c[0] << 16 | (uint32_t)c[1] << 8 | c[2]; }
// a frame n pixels thick just inside l, t .. r, b (r, b past its last pixel), cut to the picture
internal void cpick_frame(uint32_t *px, int w, int h, int l, int t, int r, int b, uint32_t c, int n) {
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
internal void cpick_fill(uint32_t *px, int w, int l, int t, int r, int b, uint32_t c) {
    for (int y = t; y < b; y++)
        for (int x = l; x < r; x++) px[y * w + x] = c;
}
internal int cpick_thick(float design) { int n = (int)(scr_px(design) + 0.5f); return n > 0 ? n : 1; }
// a cell of an owner's picture: framed black, inside it white, or the look's yellow twice as thick (chosen)
internal void cpick_cell(uint32_t *px, int w, int h, int l, int t, int r, int b, int chosen) {
    int n = cpick_thick(1);
    cpick_frame(px, w, h, l, t, r, b, 0, n);
    cpick_frame(px, w, h, l + n, t + n, r - n, b - n, chosen ? CPICK_YELLOW : 0xFFFFFFu, chosen ? 2 * n : n);
    if (chosen) cpick_frame(px, w, h, l + 3 * n, t + 3 * n, r - 3 * n, b - 3 * n, 0, n);
}
internal void cpick_draw_part(struct cpick *k, int part, uint32_t *px, int w, int h) {
    int t = cpick_thick(1);
    if (part == CPICK_P_SQUARE || part == CPICK_P_HUE) {
        uint8_t c[3];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                if (part == CPICK_P_HUE) hsv_to_rgb((float)y / (float)(h - 1), 1, 1, c);
                else hsv_to_rgb(k->hue, (float)x / (float)(w - 1), 1 - (float)y / (float)(h - 1), c);
                px[y * w + x] = cpick_px(c);
            }
        if (part == CPICK_P_HUE) {   // the hue chosen: a band across the bar
            int my = (int)(k->hue * (float)(h - 1) + 0.5f), a = cpick_thick(3);
            cpick_frame(px, w, h, 0, my - a, w, my + a + 1, 0, t);
            cpick_frame(px, w, h, t, my - a + t, w - t, my + a + 1 - t, 0xFFFFFFu, t);
        } else {                 // the colour: a ring round it
            int mx = (int)(k->sat * (float)(w - 1) + 0.5f), my = (int)((1 - k->val) * (float)(h - 1) + 0.5f), a = cpick_thick(5);
            cpick_frame(px, w, h, mx - a, my - a, mx + a + 1, my + a + 1, 0, t);
            cpick_frame(px, w, h, mx - a + t, my - a + t, mx + a + 1 - t, my + a + 1 - t, 0xFFFFFFu, t);
        }
    } else if (part == CPICK_P_SWATCH) {   // the colour over what it was
        cpick_fill(px, w, 0, 0, w, h / 2, cpick_px(k->own->colour()));
        cpick_fill(px, w, 0, h / 2, w, h, cpick_px(k->before));
    } else if (part == CPICK_P_RECENT) {   // the colours used last; an empty one framed in a dark grey on black
        for (unsigned i = 0; i < CPICK_RECENTS; i++) {
            int l = (int)i * w / CPICK_RECENTS, r = (int)(i + 1) * w / CPICK_RECENTS;
            cpick_fill(px, w, l, 0, r, h, i < g_cpick_recents ? cpick_px(g_cpick_recent[i]) : 0x080808u);
            cpick_frame(px, w, h, l, 0, r, h, i < g_cpick_recents ? 0 : 0x596564u, t);
        }
    } else k->own->draw(px, w, h);
}
internal void cpick_draw(struct cpick *k, int part) {
    struct cpick_pic *p = &k->pic[part];
    float sw = p->r - p->l, sh = p->b - p->t;
    int w = (int)sw < (int)p->side ? (int)sw : (int)p->side, h = (int)sh < (int)p->side ? (int)sh : (int)p->side;
    uint32_t *px = w >= 2 && h >= 2 && p->bitmap ? malloc((size_t)w * (size_t)h * sizeof *px) : NULL;
    if (!px) { p->drawn = 0; scr_pic_show(p->pic, 0); return; }
    cpick_draw_part(k, part, px, w, h);
    p->drawn = ui_picture_fill_wh(p->bitmap, p->texture, p->side, px, (uint32_t)w, (uint32_t)h, sw, sh);
    free(px);
    scr_pic_show(p->pic, p->drawn);
}
internal void cpick_draw_all(struct cpick *k) { for (int i = 0; i < CPICK_P_N; i++) cpick_draw(k, i); }

// THE PICKER on the owner's colour
internal void cpick_fields(struct cpick *k, int skip) {   // the fields from the colour, but the one being typed in
    const uint8_t *c = k->own->colour();
    for (int i = 0; i < CPICK_F_N; i++) {
        if (i == skip) continue;
        if (i == CPICK_F_HEX) snprintf(k->was[i], sizeof k->was[i], "%02X%02X%02X", c[0], c[1], c[2]);
        else snprintf(k->was[i], sizeof k->was[i], "%u", c[i]);
        scr_type(k->field[i], k->was[i]);
        k->bad &= ~(1u << i);
    }
}
internal void cpick_remember(struct cpick *k) {   // the colour it worked on into the recent ones' front, if it was changed
    if (!k->edited) return;
    k->edited = 0;
    unsigned at = 0;
    while (at < g_cpick_recents && memcmp(g_cpick_recent[at], k->now, 3)) at++;
    if (at == g_cpick_recents && g_cpick_recents < CPICK_RECENTS) g_cpick_recents++;
    if (at == g_cpick_recents) at--;
    memmove(g_cpick_recent[1], g_cpick_recent[0], at * 3);
    memcpy(g_cpick_recent[0], k->now, 3);
}
// the picker begins on the owner's colour (another of its colours: the one before into the recent ones, if changed)
internal void cpick_begin(struct cpick *k) {
    cpick_remember(k);
    const uint8_t *c = k->own->colour();
    memcpy(k->before, c, 3), memcpy(k->now, c, 3);
    rgb_to_hsv(c, &k->hue, &k->sat, &k->val);
    cpick_fields(k, -1);
}
// the colour changed (skip: the field it was typed in): the owner follows, then the fields and pictures
internal void cpick_changed(struct cpick *k, int skip) {
    k->edited = 1;
    memcpy(k->now, k->own->colour(), 3);
    if (k->own->changed) k->own->changed();
    cpick_fields(k, skip);
    for (int i = 0; i < CPICK_P_N; i++) if (i != CPICK_P_RECENT) cpick_draw(k, i);
}
internal void cpick_set(struct cpick *k, const uint8_t c[3], int skip) {   // a colour for it (what it was, a recent one, the fields)
    memmove(k->own->colour(), c, 3);
    rgb_to_hsv(c, &k->hue, &k->sat, &k->val);
    cpick_changed(k, skip);
}

// THE FIELDS typed in: what is a value is the colour at once, what is not shown red (the colour as it was)
internal void cpick_typed(struct cpick *k) {
    for (int i = 0; i < CPICK_F_N; i++) {
        const char *t = edit_text(k->field[i]);
        if (!t || !strcmp(t, k->was[i])) continue;
        os_strcpyn(k->was[i], t, sizeof k->was[i]);
        unsigned v;
        int ok = color_number_parse(t, i == CPICK_F_HEX, &v);
        k->bad = ok ? k->bad & ~(1u << i) : k->bad | 1u << i;
        if (!ok) continue;
        uint8_t c[3];
        memcpy(c, k->own->colour(), 3);
        if (i == CPICK_F_HEX) c[0] = (uint8_t)(v >> 16), c[1] = (uint8_t)(v >> 8), c[2] = (uint8_t)v;
        else c[i] = (uint8_t)v;
        if (memcmp(c, k->own->colour(), 3)) cpick_set(k, c, i);
    }
}
// a field's text red while it is no value (screen.c g_scr_edit_rgb)
internal const float *cpick_edit_rgb(const ee_ui_control *c) {
    for (int i = 0; g_cpick && i < CPICK_F_N; i++)
        if (c == g_cpick->field[i]) return g_cpick->bad >> i & 1 ? k_cpick_red : NULL;
    return NULL;
}

// THE MOUSE on the pictures: a press on the square or the bar holds it (its place the colour, kept on it outside), on
// the colour as it was brings it back, on a recent colour takes it, on the owner's picture is the owner's. Read every
// frame (the drag), and each picture is a button whose click comes too: a click shorter than a frame (a slow one, a
// headless test's 5 a second) is never missed - the press again where it was let go
internal int cpick_hit(const struct cpick *k, int part, float x, float y) {
    const struct cpick_pic *p = &k->pic[part];
    return p->drawn && x >= p->l && x < p->r && y >= p->t && y < p->b;
}
internal float cpick_across(const struct cpick *k, int part, float x) { float w = k->pic[part].r - k->pic[part].l; return w > 1 ? clamp01((x - k->pic[part].l) / (w - 1)) : 0; }
internal float cpick_down(const struct cpick *k, int part, float y) { float h = k->pic[part].b - k->pic[part].t; return h > 1 ? clamp01((y - k->pic[part].t) / (h - 1)) : 0; }
internal void cpick_drag(struct cpick *k, float x, float y) {
    int part = k->drag - 1;
    if (part == CPICK_P_HUE) k->hue = cpick_down(k, part, y);
    else k->sat = cpick_across(k, part, x), k->val = 1 - cpick_down(k, part, y);
    hsv_to_rgb(k->hue, k->sat, k->val, k->own->colour());
    cpick_changed(k, -1);
}
// the recent colour i taken
internal int cpick_recent(struct cpick *k, unsigned i) {
    if (i >= g_cpick_recents) return 0;
    uint8_t c[3];
    memcpy(c, g_cpick_recent[i], 3);
    cpick_set(k, c, -1);
    return 1;
}
// a press on picture part at x, y (hold: the square's and the bar's held on from here)
internal void cpick_press(struct cpick *k, int part, float x, float y, int hold) {
    if (part == CPICK_P_SQUARE || part == CPICK_P_HUE) {
        int was = k->drag;
        k->drag = part + 1;
        cpick_drag(k, x, y);
        k->drag = hold ? part + 1 : was;
    } else if (part == CPICK_P_SWATCH && cpick_down(k, CPICK_P_SWATCH, y) >= 0.5f) cpick_set(k, k->before, -1);
    else if (part == CPICK_P_RECENT) cpick_recent(k, (unsigned)(cpick_across(k, CPICK_P_RECENT, x) * (CPICK_RECENTS - 0.001f)));
    else if (part == CPICK_P_OWN) k->own->press(cpick_across(k, part, x), cpick_down(k, part, y));
}
internal void cpick_mouse(struct cpick *k, ee_ui_form *f) {
    ee_input_mouse *ms = input_mouse();
    if (!f || !ms) return;
    int down = input_mouse_buttons_at(ms)[0] & 1, was = k->mouse_was;
    k->mouse_was = down;
    if (k->listed || !down) { k->drag = 0; return; }   // (a list over the screen takes the press)
    float x = ui_form_get_mouse_x(f), y = ui_form_get_mouse_y(f);
    if (was) { if (k->drag) cpick_drag(k, x, y); return; }
    for (int i = 0; i < CPICK_P_N; i++)
        if (cpick_hit(k, i, x, y)) { cpick_press(k, i, x, y, 1); return; }
}
// a button's event of the screen's: 1 one of the pictures' (their clicks: THE MOUSE)
internal int cpick_clicked(struct cpick *k, void *ev, ee_ui_form *f) {
    for (int i = 0; i < CPICK_P_N; i++)
        if (ev == k->click[i]) {
            float x = ui_form_get_mouse_x(f), y = ui_form_get_mouse_y(f);
            if (!k->listed && cpick_hit(k, i, x, y)) cpick_press(k, i, x, y, 0);
            return 1;
        }
    return 0;
}

// THE PARTS made (the screen's make: before its own labels), placed, in the look of now
internal int cpick_make(struct cpick *k, ee_ui_form *f, int *index, const struct cpick_owner *own) {
    static const uint32_t sides[CPICK_P_N] = { CPICK_TEX, CPICK_TEX, CPICK_TEX, CPICK_TEX_WIDE, 0 };
    static const char *const labels[CPICK_F_N] = { "R:", "G:", "B:", "Hex:" };
    k->own = own;
    for (int i = 0; i < CPICK_P_N; i++) {   // (the frames first: the backgrounds are drawn in the order made)
        if (!(k->pic[i].frame = scr_label(f, index, "", scr_body_font(), OPT_G_FRAMES))) return 0;
        ui_control_set_bg_opacity(k->pic[i].frame, 1);
    }
    for (int i = 0; i < CPICK_P_N; i++) {
        k->pic[i].side = i == CPICK_P_OWN ? own->side : sides[i];
        k->pic[i].bitmap = ui_picture_new(f, k->pic[i].side, &k->pic[i].texture);
        if (!k->pic[i].bitmap && g_log) log_locked("# %s: no texture for the colour screen's picture %d\n", own->what, i);
        if (!k->pic[i].bitmap) continue;
        if (!(k->pic[i].pic = scr_pic_button(f, index, k->pic[i].bitmap, NULL, OPT_G_FRAMES))) return 0;
        void *ev = ui_event_own(g_opt_btn_vt, (void *)opt_on_button);   // (THE MOUSE: its click)
        if (!ev) return 0;
        ui_button_on_click(k->pic[i].pic, ev);
        k->click[i] = ev;   // (the button keeps the event)
        action_release(ev);
    }
    if (!(k->recent_label = scr_label(f, index, word("recent"), scr_body_font(), OPT_G_MAIN))) return 0;
    for (int i = 0; i < CPICK_F_N; i++) {
        if (!(k->field_label[i] = scr_label(f, index, labels[i], scr_body_font(), OPT_G_MAIN))) return 0;
        if (!(k->field[i] = scr_edit(f, index, 8, OPT_G_MAIN))) return 0;
        scr_edit_tinted(k->field[i]);
        k->box_mode = ui_control_get_mode_now(k->field[i]);
    }
    return 1;
}
// the screen opened: nothing held, the picker on nothing yet (the press that opened it isn't one on its pictures)
internal void cpick_reset(struct cpick *k) {
    k->edited = 0, k->bad = 0, k->drag = 0, k->listed = 0, k->mouse_was = 1;
    k->hue = k->sat = k->val = 0;
    g_cpick = k;
}
internal void cpick_put(struct cpick *k, int part, float l, float t, float r, float b) {   // its frame (a field's sunken border), the picture inside
    float e = (float)scr_bevel();
    struct cpick_pic *p = &k->pic[part];
    scr_put(p->frame, l, t, r, b, NULL);
    ui_control_set_border(p->frame, scr_bevel());
    p->l = scr_whole(l + e), p->t = scr_whole(t + e), p->r = scr_whole(r - e), p->b = scr_whole(b - e);
    scr_put(p->pic, p->l, p->t, p->r, p->b, NULL);
}
// the square, the bar, the fields, the colour over what it was across x0 .. x1 from y, h high (design pixels: as tall
// as four rows at least): its bottom
internal float cpick_place(struct cpick *k, float x0, float x1, float y, float h) {
    float bh = scr_px(g_scr_look->high), fh = scr_pic_px(SCR_PIC_DROP);
    float ph = scr_whole(scr_px(h)), sx = scr_whole(x1 - scr_px(CPICK_SWATCH_W)), fx1 = scr_whole(sx - scr_px(16)), fx0 = scr_whole(fx1 - scr_px(CPICK_FIELD));
    float lx = scr_whole(fx0 - scr_px(CPICK_LABEL)), hx1 = scr_whole(lx - scr_px(16)), hx0 = scr_whole(hx1 - scr_px(CPICK_BAR)), qx1 = scr_whole(hx0 - scr_px(8));
    cpick_put(k, CPICK_P_SQUARE, x0, y, qx1, y + ph);
    cpick_put(k, CPICK_P_HUE, hx0, y, hx1, y + ph);
    cpick_put(k, CPICK_P_SWATCH, sx, y, x1, y + ph);
    for (int i = 0; i < CPICK_F_N; i++) {
        float t = y + scr_px((float)i * g_scr_look->row), ft = opt_field_top(t);
        scr_put(k->field_label[i], lx, t, fx0, t + bh, scr_body_font());
        scr_put_edit(k->field[i], fx0, ft, fx1, ft + fh);
        opt_show(k->field[i], 1, k->box_mode);
    }
    return y + ph;
}
internal float cpick_picker_h(void) { return 3 * g_scr_look->row + g_scr_look->high; }   // (four rows: the fields')
// the recent colours across x0 .. x1 from y, their label first (measured in the look's font: the menus' is larger):
// their bottom
internal float cpick_place_recent(struct cpick *k, float x0, float x1, float y, ee_ui_control *measure) {
    float bh = scr_px(g_scr_look->high), fh = scr_pic_px(SCR_PIC_DROP);
    ui_control_change_font(measure, scr_body_font());
    float rw = scr_whole(scr_width(measure, word("recent")) + scr_px(12));
    scr_put(k->recent_label, x0, y + (fh - bh) / 2, x0 + rw, y + (fh + bh) / 2, scr_body_font());
    cpick_put(k, CPICK_P_RECENT, x0 + rw, y, x1, y + fh);
    return y + fh;
}
internal void cpick_hide_texts(struct cpick *k) {   // under a list: the texts are drawn after the backgrounds and pictures, they would stand in it
    scr_hide(k->recent_label);
    for (int i = 0; i < CPICK_F_N; i++) scr_hide(k->field_label[i]), opt_show(k->field[i], 0, k->box_mode), scr_hide(k->field[i]);
}
internal void cpick_look(struct cpick *k) {
    scr_look_label(k->recent_label, 0);
    for (int i = 0; i < CPICK_F_N; i++) scr_look_label(k->field_label[i], 0), scr_look_edit(k->field[i]);
}

// the pipe's way to its parts (the screens' commands): type r|g|b|hex TEXT | square SAT VAL | hue H | was | recent K;
// 1 one of them
internal int cpick_cmd(struct cpick *k, char *out, const char *what, const char *key, const char *val) {
    if (!strcmp(what, "type")) {
        static const char *const names[CPICK_F_N] = { "r", "g", "b", "hex" };
        for (int i = 0; i < CPICK_F_N; i++)
            if (!strcmp(key, names[i])) { scr_type(k->field[i], val); cpick_typed(k); REPLY(k->bad >> i & 1 ? "ok: red\n" : "ok: taken\n"); return 1; }
        REPLY("error: type r|g|b|hex TEXT\n");
        return 1;
    }
    if (!strcmp(what, "square") || !strcmp(what, "hue")) {   // (as the mouse held there)
        if (what[0] == 'h') k->hue = clamp01((float)atof(key));
        else k->sat = clamp01((float)atof(key)), k->val = clamp01((float)atof(val));
        hsv_to_rgb(k->hue, k->sat, k->val, k->own->colour());
        cpick_changed(k, -1);
        REPLY("ok\n");
        return 1;
    }
    if (!strcmp(what, "was")) { cpick_set(k, k->before, -1); REPLY("ok\n"); return 1; }
    if (!strcmp(what, "recent")) {
        if (!cpick_recent(k, (unsigned)atoi(key))) REPLY("error: %u recent colours\n", g_cpick_recents);
        else REPLY("ok\n");
        return 1;
    }
    return 0;
}
// ... and what it shows, for the screens' rows
internal void cpick_state(const struct cpick *k, char *out) {
    const uint8_t *c = k->own->colour();
    REPLY("the picker: %02X%02X%02X (was %02X%02X%02X), hue %.3f sat %.3f val %.3f; fields %s %s %s %s%s; %u recent%s\n",
          c[0], c[1], c[2], k->before[0], k->before[1], k->before[2], k->hue, k->sat, k->val, k->was[0], k->was[1], k->was[2], k->was[3],
          k->bad ? " (one red)" : "", g_cpick_recents, k->listed ? "; a list open" : "");
}
