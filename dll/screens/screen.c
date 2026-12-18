// WHAT THE MOD'S OWN SCREENS ARE MADE OF (the diplomacy screen's parts first, 2026-12-10 to 13; shared since 2026-12-17:
// the map options became a screen of the game's interface too, the player: "what do you think on bringing them into the
// game too?"). A screen is a form made in code as the game makes its message boxes (ui_form_new: no row of the UI
// database), pushed on the UI's thread as the game pushes its own (not modal: the game, a lobby go on), made the first
// time it opens and kept, in the look of the game's own diplomacy screen: a dark see-through backdrop, a thin light
// frame, white text. Here: the scale, the fonts, a control made, placed, its text set; the columns that scroll, cut at
// their edges, with the game's scroll bar. The screens: diplomacy.c, map_options.c.
#define SCR_TEXT 256   // a text's room

// THE SCALE, as the game's own screens have theirs: designed for 1024 x 768 (dbuiforms' size of the diplomacy screen
// and the menus), everything - texts, margins, the buttons' bevels, the gold panel's frame - grown with the window's
// height (the player 2026-12-10: at the window's own pixels "the windows and button borders are way to thin and small")
// - but a screen over the scenario editor has the editor's own pixels (its panels are laid out unscaled at any window:
// game/api/editor_layout.h), the player 2026-12-18: "scaled up instead of having the same scale as the other ui". Each
// screen says which before it places its controls (scr_scale_with_window)
#define SCR_DESIGN_H 768.0f
internal int g_scr_unscaled;   // 1: the scale 1 (the editor's), else the window's
internal void scr_scale_with_window(int on) { g_scr_unscaled = !on; }
internal float scr_scale(void) { return g_scr_unscaled ? 1.0f : (float)window_get_height(game_window()) / SCR_DESIGN_H; }
internal float scr_px(float design) { return design * scr_scale(); }
internal unsigned long scr_font_px(float design) { return (unsigned long)(scr_px(design) + 0.5f); }
internal unsigned long scr_bevel(void) { return scr_font_px(2) ? scr_font_px(2) : 1; }   // the game's buttons' 2 at 1024 x 768

// a label's or a button's text in a colour; white, as the game's diplomacy screen has it (on the dark backdrop)
internal void scr_rgb(ee_ui_label_text *t, float r, float g, float b) {
    if (!t) return;
    ui_label_text_set_r(t, r); ui_label_text_set_g(t, g); ui_label_text_set_b(t, b);
}
internal void scr_text_white(ee_ui_label_text *t) {
    if (!t) return;
    scr_rgb(t, 1, 1, 1);
    ui_label_text_set_transparent(t, 1);
}
internal void scr_label_rgb(ee_ui_control *c, float r, float g, float b) { if (c) scr_rgb(ui_label_get_text((ee_ui_label *)c), r, g, b); }
internal void scr_button_rgb(ee_ui_control *c, float r, float g, float b) { if (c) scr_rgb(ui_button_get_text((ee_ui_button *)c), r, g, b); }
internal float k_scr_focus[3] = { 1, 0.85f, 0.45f };   // a button's text under the mouse
#define SCR_GREY 0.6f        // the mod's lines, an answer, what can't be
#define SCR_BACKDROP 0.72f   // the backdrop's opacity (black)

// every button and box one height, the game's diplomacy screen's (the player 2026-12-12): its OK 55 pixels high at
// 2560 x 1440, 29.3 of the design's; a stack of them 4 apart
#define SCR_BTN_H 29.33f
#define SCR_BTN_STEP (SCR_BTN_H + 4)
// a GERectangle (bottom, left, right, top) in the window's pixels, on whole pixels (the player 2026-12-13: "the lower
// corners of the boxes ... standing over a pixel sometimes"): the scale puts the layout between pixels (1.875 at 1440
// rows), and a bevel's edges, each rounded its own way, met a pixel apart at a corner
// - the interface's whole pixels also where it is drawn larger (the editor's editor_uiscale, the menus at the window's
// size): the renderer puts a face on the picture's pixel its first interface pixel starts in (render_3d.c rd3_ui_flat),
// a fraction between moved a field's border and its arrow apart (the player 2026-12-18: "box and its button still move
// independently"). A GERectangle's right and bottom are its last pixel's (the game draws to right + 1:
// UIForm::DrawBackground, CalculateRectangle's - 1): the control from left up to right, top up to bottom - one an
// interface pixel larger stood that much past the picture beside it
internal float scr_whole(float v) { return floorf(v + 0.5f); }
internal void scr_rect(float *rc, float left, float top, float right, float bottom) {
    rc[0] = scr_whole(bottom) - 1, rc[1] = scr_whole(left), rc[2] = scr_whole(right) - 1, rc[3] = scr_whole(top);
}
// a screen's form over its panel only (left, top, right, bottom as scr_put's): the screen behind keeps its texts
// around it (ui_form_cover). The mouse goes to the top form only, wherever it is
internal void scr_cover(ee_ui_form *f, float left, float top, float right, float bottom) {
    ui_form_cover(f, scr_whole(left), scr_whole(top), scr_whole(right) - 1, scr_whole(bottom) - 1);
}
// THE PHASE: drawn larger, an interface pixel is a fraction of the picture's (1.25 in the editor at 1440 rows, 1.875 in
// the menus), and a border 2 of its pixels is 2 or 3 of the picture's by where its control falls - the rows' borders
// unequal, flickering as they scrolled (the player 2026-12-18). Every q of the interface's pixels the two fall together
// (q times the scale whole: 4 at 1.25, 8 at 1.875): rows a multiple of q apart, scrolled by multiples of q, are drawn
// alike. 1 at the interface's own size, or a scale that needs more than 8
internal float scr_phase(void) {
    float s = rd_ui_px_y();
    for (int q = 1; q <= 8; q++) {
        float v = s * (float)q;
        if (fabsf(v - floorf(v + 0.5f)) < 0.002f) return (float)q;
    }
    return 1;
}
internal const float k_scr_none[4] = { 1, 0, 1, 0 };   // a control not in use: shrunk to the corner's pixel
internal void scr_hide(ee_ui_control *c) { if (c) ui_control_set_rectangle(c, (float *)k_scr_none); }

internal ee_font *scr_body_font(void) { return ui_font_numbers(scr_font_px(18)); }
internal ee_font *scr_small_font(void) { return ui_font_numbers(scr_font_px(16)); }
internal ee_font *scr_head_font(void) { return ui_font_title(scr_font_px(18)); }
internal ee_font *scr_name_font(void) { return ui_font_title(scr_font_px(26)); }
// a button's: the names' and the lines' (the player 2026-12-13: "make the butttons use the same font as the text and
// names")
internal ee_font *scr_btn_font(void) { return scr_body_font(); }

// a control placed with its font; a button with its bevel too
internal void scr_put(ee_ui_control *c, float left, float top, float right, float bottom, ee_font *font) {
    if (!c) return;
    float rc[4];
    scr_rect(rc, left, top, right, bottom);
    ui_control_set_rectangle(c, rc);
    if (font) ui_control_change_font(c, font);
}
internal void scr_put_button(ee_ui_control *b, float left, float top, float right, float bottom, ee_font *font) {
    if (!b) return;
    scr_put(b, left, top, right, bottom, font);
    ui_control_set_border(b, scr_bevel());
}
internal void scr_put_edit(ee_ui_control *e, float left, float top, float right, float bottom) {
    if (!e) return;
    float rc[4];
    scr_rect(rc, left, top, right, bottom);
    edit_box_set_rectangle(e, rc);
    ui_control_change_font(e, scr_body_font());
    edit_box_center_text(e);   // its text in the middle, as the buttons' beside it
}

// a label's text set when it changed (cache: its last, SCR_TEXT)
internal void scr_set(ee_ui_control *label, char *cache, const char *text) {
    if (!label || !strcmp(cache, text)) return;
    os_strcpyn(cache, text, SCR_TEXT);
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    label_set_text(label, w);
    wstring_free(w);
}
// a button's text set when it changed, white (its colour after it: the caller's)
internal void scr_button_set(ee_ui_control *b, char *cache, const char *text, ee_font *font) {
    if (!b || !strcmp(cache, text)) return;
    os_strcpyn(cache, text, SCR_TEXT);
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    button_set_text(b, w, font);
    wstring_free(w);
    scr_text_white(ui_button_get_text((ee_ui_button *)b));
}
// an edit box's text set
internal void scr_type(ee_ui_control *box, const char *text) {
    if (!box) return;
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    edit_box_set_text(box, w);
    wstring_free(w);
}

// a text's width in the body's font: measured by a label kept for it (measure, not shown) - an estimate when it
// measures nothing
internal float scr_width(ee_ui_control *measure, const char *s) {
    float w = ui_label_measure(measure, s);
    return w > 0 || !*s ? w : (float)strlen(s) * scr_px(18) * 0.5f;
}
// a control's width (window pixels)
internal float scr_line_width(ee_ui_control *c) { return c ? ui_control_get_right(c) - ui_control_get_left(c) : 0; }
// s as it fits into width px in the body's font: cut with "..." when it is wider (width 0: as it is)
internal void scr_fit(ee_ui_control *measure, char *out, const char *s, float width) {
    os_strcpyn(out, s, SCR_TEXT);
    if (width <= 0 || scr_width(measure, out) <= width) return;
    for (int n = (int)strlen(out); n > 0; n--) {
        snprintf(out + n, (size_t)(SCR_TEXT - n), "...");
        if (scr_width(measure, out) <= width) return;
        out[n] = 0;
    }
}

// a white text label put on the form, into group (placed by its screen)
internal ee_ui_control *scr_label(ee_ui_form *f, int *index, const char *text, ee_font *font, unsigned group) {
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    ee_ui_control *c = text_label_new((unsigned)*index + 100, w, font, k_scr_none, f, index);
    wstring_free(w);
    if (!c) return NULL;
    scr_text_white(ui_label_get_text((ee_ui_label *)c));
    ui_form_put_in(f, c, group);
    return c;
}
// a button of the dialogs' look with text, into group; its click runs on (an event's execute; vt: the room of that
// event's vtable, one per handler), *click its event, naming it - with back its right click too
internal ee_ui_control *scr_button(ee_ui_form *f, int *index, const char *text, ee_font *font, unsigned group, void **vt, void *on, void **click, void **back) {
    ee_ui_control *b = back ? dual_button_new((unsigned long)*index + 100, k_scr_none, f, (unsigned long)*index, 1)
                            : button_new((unsigned long)*index + 100, NULL, NULL, NULL, k_scr_none, f, (unsigned long)*index, 1);
    void *ev = b ? ui_event_own(vt, on) : NULL;
    void *right = ev && back ? ui_event_own(vt, on) : NULL;
    if (!ev || (back && !right)) return NULL;
    (*index)++;
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, text);
    button_set_text(b, w, font);
    wstring_free(w);
    scr_text_white(ui_button_get_text((ee_ui_button *)b));
    ui_button_set_focused_text_color((ee_ui_button *)b, k_scr_focus);
    ui_button_on_click(b, ev);
    if (click) *click = ev;   // (the button keeps the event)
    action_release(ev);
    if (back) {
        ui_button_on_right_click(b, right);
        *back = right;
        action_release(right);
    }
    ui_form_put_in(f, b, group);
    return b;
}
// a flat button without a text (a row's frame, a card's)
internal ee_ui_control *scr_frame(ee_ui_form *f, int *index, unsigned group) {
    ee_ui_control *b = button_new((unsigned long)*index + 100, NULL, NULL, NULL, k_scr_none, f, (unsigned long)*index, 0);
    if (!b) return NULL;
    (*index)++;
    __attribute__((aligned(8))) uint8_t w[GAME_STRING_ROOM];
    wstring_init_text(w, "");
    button_set_text(b, w, scr_body_font());
    wstring_free(w);
    ui_form_put_in(f, b, group);
    return b;
}
// an edit box of one line, the dialogs' look
internal ee_ui_control *scr_edit(ee_ui_form *f, int *index, unsigned long chars, unsigned group) {
    ee_ui_control *box = edit_box_line_new((unsigned)*index + 100, chars, k_scr_none, f, index);
    if (!box) return NULL;
    ui_control_set_bg_opacity(box, 0.4f);
    ui_form_put_in(f, box, group);
    return box;
}

// THE COLUMNS SCROLL (the player 2026-12-12: the players, the timeline and the items each on their own): a column shows
// what fits of what it holds, scrolled by pixels (the player 2026-12-12: "scrolling only works in full steps, are
// partial steps possible?") - a row its edge cuts is drawn cut (THE COLUMNS CUT AT THEIR EDGES) -, the wheel over it
// scrolls it, the game's scroll bar beside it while it holds more (the player 2026-12-12: "use the games scroll bar
// graphics"): the UI manager's pictures as UIScrollBar has them - the up and down arrows (a click a step: a line, a
// row, a button's step; held repeated after 500 ms every 100 ms as UIScrollButton's polls), the silver ball on the
// track (dragged, the column following the mouse; a click beside it a page), the track the slider's own: only its
// background, dark -, 20 x 20 at 1024 x 768 as the game's, grown with the scale. The wheel, an arrow and a page glide
// to where they go (SCR_GLIDE_MS). One with back counts from its end (a timeline from its newest line), the others
// from their top
#define SCR_BAR_W 20   // the bar's width (design pixels), inside the column's frame at its right
#define SCR_PAD 6      // a column's frame to what it holds (design pixels)
enum { SCR_PIC_UP, SCR_PIC_UP_DOWN, SCR_PIC_DOWN, SCR_PIC_DOWN_DOWN, SCR_PIC_BALL, SCR_PIC_DROP, SCR_PIC_TICK_OFF, SCR_PIC_TICK_ON, SCR_PIC_TICK_NO, SCR_PICS };   // (_DOWN: pressed; TICK_NO: can't be ticked, the red X pressed in)
// A DROPDOWN AND A CHECK BOX as the game has them (the player 2026-12-17: "checkboxes dont need it, and dropboxes should
// only have an inset border around the text part, fitting to their dropdown button"): the dropdown a text in a sunken
// field - a label's or an edit box's border is drawn sunken, a button's raised - and the arrow's picture right beside
// it, as high as the field; the check box its picture alone. The pictures have their own bevel. 20 high as the game's
// (its arrow's own size; the player 2026-12-18: 24 was "heigher (and their button larger) than in the games ui")
#define SCR_FIELD_H 20.0f
internal float scr_pic_px(int i) { return i >= SCR_PIC_DROP ? scr_whole(scr_px(SCR_FIELD_H)) : scr_px(SCR_BAR_W); }
#define SCR_GLIDE_MS 40.0f   // a scroll's glide: the way left shrinks to a third in about 45 ms
struct scr_pane {
    float x0, x1, top, bottom;   // the column's area in the window's pixels (the bar beside x1)
    float pos, to;               // pixels scrolled: from the top - with back from the bottom; where it glides to
    int back;
    int off;                     // not shown now: no wheel, no bar
    float total, shown;          // the height of what it holds, of its area (pixels)
    float step;                  // an arrow's click (a line, a row, a button's step: pixels)
    float notch;                 // the wheel's notch, in steps (0: 2)
    float thumb_t, thumb_b;      // the ball as placed (both 0: no bar)
    ee_ui_control *track, *thumb, *up, *down;
    ee_ui_control *frame;        // its frame (the players' (the player 2026-12-12: "maybe the difrent sections should
                                 // get seperator/ a border?"): a dark field with the backdrop's thin light border,
                                 // the bar inside it - as the game's list boxes)
    int (*covered)(const ee_ui_control *c);   // a control it holds about to be drawn, the column's cut set: 1 - not now
                                 // (a box open over it: the texts are drawn after the backgrounds, they would stand in
                                 // the box); it may cut closer (ui_clip_set). NULL: nothing over it
};
// a screen's columns and what the mouse does with them
struct scr_panes {
    ee_ui_form *form;
    struct scr_pane *pane;
    int n;
    void (*moved)(int k);   // column k placed anew where it is scrolled to
    int drag;            // a bar's thumb held: its pane + 1 (0 none)
    float drag_dy;       // ... the mouse's place on it
    int mouse_was;       // the left button down at the last frame
    int rep, rep_dir;    // an arrow held: its pane + 1 (0 none), its way
    uint32_t rep_at;     // ... os_ticks of its next step
    uint32_t glide_at;   // os_ticks of the glides' last frame
};
internal struct {
    ee_bitmap *pic[SCR_PICS];   // the bars' pictures at the scale (the manager's scaled: one each, shared by the bars)
    float pic_base[SCR_PICS];   // ... the manager's own scale
    int pics;                   // ... made
    uint32_t pic_mode;          // a picture button's display mode shown (0: hidden)
} g_scr;

// the pixels a column's top is scrolled down by from what it holds' top
internal float scr_pane_off(const struct scr_pane *p) {
    float room = p->total - p->shown, q = scr_phase();
    float off = room <= 0 ? 0 : p->back ? room - p->pos : p->pos;
    return q > 1 ? floorf(off / q + 0.5f) * q : off;   // (THE PHASE)
}
internal void scr_pane_clamp(struct scr_pane *p) {
    float room = p->total - p->shown;
    if (room < 0) room = 0;
    p->pos = p->pos > room ? room : p->pos < 0 ? 0 : p->pos;
    p->to = p->to > room ? room : p->to < 0 ? 0 : p->to;
}
// scrolled to px at once (no glide)
internal void scr_pane_set(struct scr_pane *p, float px) { p->pos = p->to = px; }
// THE COLUMNS CUT AT THEIR EDGES: what a column holds draws through a copy of its class's vtable made for that column,
// whose draw_polygons and draw_text cut the drawing to the column's frame (game/api/ui.c g_ui_clip) around the class's
// own - a row scrolled half out shows its half, up to the frame's border. Without a renderer that cuts (g_ui_clip.able:
// the own one) a row its edge would cut is left out. Its frame's inside: the column's area and its padding but the
// border's 2 pixels
struct scr_vt { struct scr_pane *pane; void **orig; void *vt[UI_VT_ROOM]; ui_control_draw_polygons_fn polys; ui_control_draw_text_fn text; };
internal struct scr_vt g_scr_vt[20];
internal int g_scr_vt_n;
internal float scr_pane_cut_top(const struct scr_pane *p) { return p->top - scr_px(SCR_PAD - 2); }
internal float scr_pane_cut_bottom(const struct scr_pane *p) { return p->bottom + scr_px(SCR_PAD - 2); }
// a row from t to b shown in the column: inside it - with a renderer that cuts, any part
internal int scr_pane_shows(const struct scr_pane *p, float t, float b) {
    float lo = scr_pane_cut_top(p) - scr_px(0.5f), hi = scr_pane_cut_bottom(p) + scr_px(0.5f);
    return g_ui_clip.able ? b > lo + scr_px(0.5f) && t < hi - scr_px(0.5f) : t >= lo && b <= hi;
}
internal struct scr_vt *scr_vt_of(const ee_ui_control *c) {
    void **v = *(void ***)c;
    for (int i = 0; i < g_scr_vt_n; i++)
        if (v == g_scr_vt[i].vt + 1) return &g_scr_vt[i];
    return NULL;
}
internal void scr_cut(const struct scr_pane *p) {
    float s = scr_px(SCR_PAD - 2);
    ui_clip_set(p->x0 - s, scr_pane_cut_top(p), p->x1 + s, scr_pane_cut_bottom(p));
}
internal int __thiscall scr_draw_polygons(ee_ui_control *c) {
    struct scr_vt *e = scr_vt_of(c);
    if (!e) return 0;
    scr_cut(e->pane);
    int r = e->pane->covered && e->pane->covered(c) ? 1 : e->polys(c);
    ui_clip_off();
    return r;
}
internal int __thiscall scr_draw_text(ee_ui_control *c) {
    struct scr_vt *e = scr_vt_of(c);
    if (!e) return 0;
    scr_cut(e->pane);
    int r = e->pane->covered && e->pane->covered(c) ? 1 : e->text(c);
    ui_clip_off();
    return r;
}
// control c drawn cut to column p (0: no room for another copy)
internal int scr_cut_in(ee_ui_control *c, struct scr_pane *p) {
    if (!c) return 1;
    void **v = *(void ***)c;
    struct scr_vt *e = NULL;
    for (int i = 0; i < g_scr_vt_n && !e; i++)
        if (g_scr_vt[i].orig == v && g_scr_vt[i].pane == p) e = &g_scr_vt[i];
    if (!e) {
        if (g_scr_vt_n >= (int)(sizeof g_scr_vt / sizeof *g_scr_vt)) return 0;
        e = &g_scr_vt[g_scr_vt_n++];
        e->pane = p, e->orig = v;
        ui_control_vtable_copy(e->vt, c);
        e->polys = (ui_control_draw_polygons_fn)*ui_vt_draw_polygons(e->vt);
        e->text = (ui_control_draw_text_fn)*ui_vt_draw_text(e->vt);
        *ui_vt_draw_polygons(e->vt) = (void *)scr_draw_polygons;
        *ui_vt_draw_text(e->vt) = (void *)scr_draw_text;
    }
    *(void ***)c = e->vt + 1;
    return 1;
}
// a column's frame made (the first of its form's controls but the backdrop: the backgrounds are drawn in the order
// made), placed (left, top, right, bottom in the window's pixels)
internal int scr_pane_frame(ee_ui_form *f, int *index, struct scr_pane *p, unsigned group) {
    if (!(p->frame = scr_label(f, index, "", scr_body_font(), group))) return 0;
    ui_control_set_bg_opacity(p->frame, 0.35f);
    return 1;
}
internal void scr_frame_put(struct scr_pane *p, float left, float top, float right, float bottom) {
    if (!p->frame) return;
    scr_put(p->frame, left, top, right, bottom, NULL);
    ui_control_set_border(p->frame, scr_bevel());
}
// a button with a picture hidden by its display mode, not shrunk as the others: it draws its picture at its corner
// at the picture's size whatever its rectangle (the window's top left corner)
internal void scr_pic_show(ee_ui_control *c, int on) {
    uint32_t mode = on ? g_scr.pic_mode : 0;
    if (c && ui_control_get_mode_now(c) != mode) ui_control_set_display_mode(c, mode);
}
// its bar the column's height beside it: the up arrow, the track, the down arrow, the ball where it stands - none
// while all of it fits, or the column is too short for the arrows and the ball
internal void scr_pane_bar(struct scr_pane *p) {
    scr_pane_clamp(p);
    float b = scr_px(SCR_BAR_W), x = p->x1 + scr_px(4), xr = x + b, tt = p->top + b, tb = p->bottom - b;
    int on = p->total > p->shown + scr_px(0.5f) && p->shown > 0 && tb - tt >= b;
    scr_pic_show(p->up, on); scr_pic_show(p->down, on); scr_pic_show(p->thumb, on);
    if (!on) {
        scr_hide(p->track);
        p->thumb_t = p->thumb_b = 0;
        return;
    }
    p->thumb_t = tt + (tb - tt - b) * scr_pane_off(p) / (p->total - p->shown);
    p->thumb_b = p->thumb_t + b;
    scr_put(p->up, x, p->top, xr, tt, NULL);
    scr_put(p->down, x, tb, xr, p->bottom, NULL);
    scr_put(p->track, x, tt, xr, tb, NULL);
    scr_put(p->thumb, x, p->thumb_t, xr, p->thumb_b, NULL);
}
// the bars' pictures at the scale's size: the manager's (20 x 20 at its scale) scaled as UISlider scales its ball
internal void scr_pics_scale(void) {
    for (int i = 0; i < SCR_PICS; i++) {
        float s = g_scr.pic_base[i] * scr_pic_px(i) * 0.05f;
        if (g_scr.pic[i]) bitmap_set_xy_scale(g_scr.pic[i], s, s);
    }
}
// a button that is a picture (pressed: shown while it is held; NULL: none), hidden until scr_pic_show
internal ee_ui_control *scr_pic_button(ee_ui_form *f, int *index, ee_bitmap *pic, ee_bitmap *pressed, unsigned group) {
    ee_ui_control *c = button_new((unsigned long)*index + 100, pic, NULL, pressed, k_scr_none, f, (unsigned long)*index, 0);
    if (!c) return NULL;
    (*index)++;
    ui_form_put_in(f, c, group);
    if (!g_scr.pic_mode) g_scr.pic_mode = ui_control_get_mode_now(c);
    ui_control_set_display_mode(c, 0);
    return c;
}
// the bars' pictures made (once): the UI manager's, copies scaled to the bar (scr_pics_scale)
internal int scr_pics_make(ee_ui_form *f) {
    ee_uim *m = ui_form_get_manager(f);
    if (!m) return 0;
    if (g_scr.pics) return 1;
    ee_bitmap *base[SCR_PICS] = { uim_get_sb_up_normal(m), uim_get_sb_up_pressed(m), uim_get_sb_down_normal(m),
                                  uim_get_sb_down_pressed(m), uim_get_drag_bar(m),
                                  uim_get_sb_down_normal(m), uim_get_check_box_off(m), uim_get_check_box_on(m),
                                  uim_get_check_box_not_pressed(m) };
    for (int i = 0; i < SCR_PICS; i++) {
        float rc[4];
        scr_rect(rc, 0, 0, SCR_BAR_W, SCR_BAR_W);   // (its own size: scaled to the window's by scr_pics_scale)
        g_scr.pic[i] = base[i] ? uim_create_bitmap_for_scaled_control(m, base[i], rc) : NULL;
        g_scr.pic_base[i] = base[i] ? bitmap_get_x_scale(base[i]) : 1;
    }
    g_scr.pics = 1;
    return 1;
}
// a column's scroll bar of the game's pictures: the arrows and the ball flat buttons with their pictures (an arrow's
// pressed one while held, as the game's), the ball over its track (made before it: the pictures and backgrounds are
// drawn in the order made, unlike the texts) - a label, the backdrop's black darker
internal int scr_bar_make(ee_ui_form *f, int *index, struct scr_pane *p, unsigned group) {
    if (!scr_pics_make(f)) return 0;
    if (!(p->track = scr_label(f, index, "", scr_body_font(), group))) return 0;
    ui_control_set_bg_opacity(p->track, 0.55f);
    if (!(p->up = scr_pic_button(f, index, g_scr.pic[SCR_PIC_UP], g_scr.pic[SCR_PIC_UP_DOWN], group))) return 0;
    if (!(p->down = scr_pic_button(f, index, g_scr.pic[SCR_PIC_DOWN], g_scr.pic[SCR_PIC_DOWN_DOWN], group))) return 0;
    return (p->thumb = scr_pic_button(f, index, g_scr.pic[SCR_PIC_BALL], NULL, group)) != NULL;
}

// column k scrolled by px pixels (down: towards its end - a timeline's newest): gliding there, or at once
internal void scr_scroll(struct scr_panes *s, int k, float px, int glide) {
    struct scr_pane *p = &s->pane[k];
    float was = p->pos;
    p->to += p->back ? -px : px;
    if (!glide) p->pos = p->to;
    scr_pane_clamp(p);
    if (p->pos != was) s->moved(k);
}
// the glides a frame on: the way left shrinking by the time since the last frame, the last half pixel at once
internal void scr_glide(struct scr_panes *s) {
    uint32_t now = os_ticks(), dt = s->glide_at ? now - s->glide_at : 16;
    s->glide_at = now;
    float keep = expf(-(float)(dt > 200 ? 200 : dt) / SCR_GLIDE_MS);
    for (int k = 0; k < s->n; k++) {
        struct scr_pane *p = &s->pane[k];
        if (p->pos == p->to) continue;
        float d = p->to - p->pos;
        p->pos = fabsf(d) < 0.5f ? p->to : p->to - d * keep;
        s->moved(k);
    }
}
// the column whose bar (bar) or area is at the form's x, y (-1 none)
internal int scr_pane_at(const struct scr_panes *s, float x, float y, int bar) {
    for (int k = 0; k < s->n; k++) {
        const struct scr_pane *p = &s->pane[k];
        if (p->off || y < p->top || y > p->bottom || x > p->x1 + scr_px(SCR_BAR_W + 6)) continue;
        if (bar ? p->total > p->shown + scr_px(0.5f) && x >= p->x1 + scr_px(2) : x >= p->x0) return k;
    }
    return -1;
}
// the mouse, every frame: a press on a bar - an arrow a step (held: again after 500 ms, then every 100), the ball
// held and dragged, beside it a page that way (what shows but a step) -, the wheel over a column (its notch)
#define SCR_REP_FIRST 500
#define SCR_REP_NEXT 100
internal void scr_mouse(struct scr_panes *s) {
    ee_ui_form *f = s->form;
    ee_input_mouse *ms = input_mouse();
    if (!f || !ms) return;
    int down = input_mouse_buttons_at(ms)[0] & 1;
    float x = ui_form_get_mouse_x(f), y = ui_form_get_mouse_y(f), b = scr_px(SCR_BAR_W);
    uint32_t now = os_ticks();
    if (down && !s->mouse_was) {
        int k = scr_pane_at(s, x, y, 1);
        if (k >= 0) {
            struct scr_pane *p = &s->pane[k];
            int arrow = y < p->top + b ? -1 : y > p->bottom - b ? 1 : 0;
            if (arrow) {
                scr_scroll(s, k, (float)arrow * p->step, 1);
                s->rep = k + 1, s->rep_dir = arrow, s->rep_at = now + SCR_REP_FIRST;
            } else if (y >= p->thumb_t && y <= p->thumb_b) s->drag = k + 1, s->drag_dy = y - p->thumb_t;
            else scr_scroll(s, k, (y < p->thumb_t ? -1.0f : 1.0f) * (p->shown > 2 * p->step ? p->shown - p->step : p->step), 1);
        }
    }
    if (!down) s->drag = s->rep = 0;
    else if (s->rep && (int32_t)(now - s->rep_at) >= 0) {
        scr_scroll(s, s->rep - 1, (float)s->rep_dir * s->pane[s->rep - 1].step, 1);
        s->rep_at = now + SCR_REP_NEXT;
    } else if (s->drag) {
        int k = s->drag - 1;
        struct scr_pane *p = &s->pane[k];
        float h = p->bottom - p->top - 2 * b, th = p->thumb_b - p->thumb_t;   // the track between the arrows
        float room = p->total - p->shown;
        if (h > th && room > 0) {   // the ball under the mouse: the column where it says, at once
            float off = (y - s->drag_dy - p->top - b) / (h - th) * room;
            off = off < 0 ? 0 : off > room ? room : off;
            float was = p->pos;
            scr_pane_set(p, p->back ? room - off : off);
            scr_pane_clamp(p);
            if (p->pos != was) s->moved(k);
        }
    }
    s->mouse_was = down;
    int n = mouse_wheel_notches(), k = n ? scr_pane_at(s, x, y, 0) : -1;
    if (k >= 0) scr_scroll(s, k, -(float)n * (s->pane[k].notch > 0 ? s->pane[k].notch : 2.0f) * s->pane[k].step, 1);   // (a notch up: back)
}
