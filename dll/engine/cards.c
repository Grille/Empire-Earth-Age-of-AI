// THE SELECTION'S CARDS BY KIND ([general] selection_cards_by_kind, default 1 - the player, 2026-11-23: "right now every
// selected unit gets its own card in the bottom left, that gets unreadable quickly. how about instead each unit type gets
// a card with a number for the count? with the health bar being their average"). The game's unit cards
// (EEUICUnitIconBar) are a card a selected unit, squeezed together to fit the bar. Now a card a kind:
// - refresh's cards (an icon and a health a unit, in the UI's group's order) are folded right after it into the
//   first card of each kind: its icon, the kind's average health. Refresh's step is the bar's width over the cards'
//   number (A / (n - 1), at most 1, n at most 35), so the same width over k cards is step x (n - 1) / (k - 1).
// - the control's draw_text (UIControl's own, which draws nothing) draws the number of each kind of more than one onto
//   its card's corner: a GEText a card in the font of the main group's numbers, as the attributes draw theirs.
// - a left click keeps the card's kind alone selected, a right click takes it out of the selection (EEMSelectTheseUnits,
//   as the control-click sends for a kind; shift and control change nothing then: the game's shift-drag over the
//   cards would add the units at the cards' places in the selection, not theirs). The units inside one selected
//   transport or building (refresh's inside) stay a card each - a click lets that one out.
// - a kind is a unit type, but male and female citizens are one: the game makes either at random from one button, and
//   two cards for them halved the citizens' number (the player, 2026-12-26: "male and female citezens should colapse
//   into a single card"). The card shows the first one's picture.
// The folded cards (g_cards) are the bar's on this PC - one bar, the main game screen's; the selection they were
// folded from is read again at a click, so a unit gone since is not sent.
#define CARDS_MAX 64       // kinds folded: a selection of more kinds keeps a card a unit
#define CARDS_DRAWN 35     // the bar draws at most this many cards (its draw_polygons)
internal struct {
    icon_bar_refresh_fn refresh;
    int n;                       // the cards as folded by the last refresh; 0 not folded (off, inside, nothing selected)
    int kind[CARDS_MAX];         // a card's kind (cards_kind: its unit type's id)
    int count[CARDS_MAX];        // its units
    ee_text *text[CARDS_MAX];    // its number, made when first drawn
    int shown[CARDS_MAX];        // the number in it
    ee_font *font;
    unsigned long font_h;
    ee_text *queue_text;         // the production buttons' numbers (one for all)
    int queue_shown;             // the number in it, -1 none yet
    ee_font *queue_font;
    unsigned long queue_font_h;
} g_cards;

// the local player's selection as the cards show it: the UI's copy (ui_group), which refresh reads - a new selection
// is there steps before it reaches selected_group, and the cards read from that stayed a card a unit until it did
// (the player, 2026-11-23: "it takes a second for the cards to collapse"); NULL none
internal void *cards_group(void) {
    ee_player *pl = local_player();
    return pl ? player_get_ui_group(pl) : NULL;
}
// a unit's kind on the cards: its type's id, a female citizen's the citizen's
internal int cards_kind(const ee_unit *u) {
    int t = unit_type_id(u);
    return t >= 0 && t == UT(FEMALE_CITIZEN) ? UT(CITIZEN) : t;
}
internal int cards_find(int k, int kind) {
    int c = 0;
    while (c < k && g_cards.kind[c] != kind) c++;
    return c;
}

internal void __thiscall cards_refresh(ee_icon_bar *bar) {
    g_cards.refresh(bar);
    g_cards.n = 0;
    if (!g_set.selection_cards_by_kind || icon_bar_get_inside(bar)) return;
    void *grp = cards_group();
    void **icon = icon_bar_get_icons_begin(bar);
    float *hp = icon_bar_get_health_begin(bar);
    unsigned n = grp ? group_count(grp) : 0;
    if (!n || !icon || !hp || icon_bar_get_icons_end(bar) - icon != (ptrdiff_t)n || icon_bar_get_health_end(bar) - hp != (ptrdiff_t)n)
        return;
    int k = 0;   // the kinds first: more than CARDS_MAX leaves the cards as they are
    for (unsigned i = 0; i < n; i++) {
        int kind = cards_kind(group_get(grp, i)), c = cards_find(k, kind);
        if (c < k) continue;
        if (k == CARDS_MAX) return;
        g_cards.kind[k++] = kind;
    }
    float sum[CARDS_MAX] = { 0 };
    memset(g_cards.count, 0, sizeof g_cards.count);
    for (unsigned i = 0; i < n; i++) {   // a card's place is never after its first unit's: folded in place
        int c = cards_find(k, cards_kind(group_get(grp, i)));
        if (!g_cards.count[c]) icon[c] = icon[i];
        g_cards.count[c]++;
        sum[c] += hp[i];
    }
    for (int c = 0; c < k; c++) hp[c] = sum[c] / (float)g_cards.count[c];
    icon_bar_set_icons_end(bar, icon + k);
    icon_bar_set_health_end(bar, hp + k);
    float step = icon_bar_get_step(bar);
    int n0 = n < CARDS_DRAWN ? (int)n : CARDS_DRAWN, k0 = k < CARDS_DRAWN ? k : CARDS_DRAWN;
    if (step < 1.0f && n0 > 1) {
        step = k0 > 1 ? step * (float)(n0 - 1) / (float)(k0 - 1) : 1.0f;
        icon_bar_set_step(bar, step < 1.0f ? step : 1.0f);
    }
    g_cards.n = k;
}

// a number's left edge in a card or button at x, w wide: an eighth of a digit (about half the font's height wide) inside
// its frame (3 pixels of a 50-pixel card, 0.06 of its width; the player, 2026-11-24: "give the number an 1/8 char
// margin from the left")
internal float cards_margin(float x, float w, unsigned long fh) { return x + w * 0.06f + (float)fh * 0.5f / 8.0f; }
// the number t holds drawn at x, y in rect (bottom, left, right, top) for the control: white on a solid black shadow up
// to 2 pixels down and right (the number at six offsets - one at 1 and 2 alone left a hairline; the player, 2026-11-23:
// "with a black drop shadow"); GDI draws each at once
internal void cards_number(ee_ui_form *form, void *control, ee_text *t, const float rect[4], float x, float y) {
    static const float k_shadow[][2] = { { 2, 2 }, { 1, 2 }, { 2, 1 }, { 1, 1 }, { 0, 1 }, { 1, 0 }, { 0, 0 } };
    for (int pass = 0; pass < (int)(sizeof k_shadow / sizeof k_shadow[0]); pass++) {
        float v = k_shadow[pass][0] || k_shadow[pass][1] ? 0.0f : 1.0f;
        text_set_x(t, x + k_shadow[pass][0]);
        text_set_y(t, y + k_shadow[pass][1]);
        text_set_red(t, v);
        text_set_green(t, v);
        text_set_blue(t, v);
        ui_form_draw_clipped_text(form, rect, t, control);
    }
}

internal int __thiscall cards_draw_text(ee_icon_bar *bar) {
    int r = icon_bar_draw_text(bar);
    int k = g_cards.n;
    void **drawn = icon_bar_get_drawn_begin(bar);
    ee_ui_form *form = icon_bar_get_form(bar);
    if (!k || !drawn || !form || icon_bar_get_drawn_end(bar) - drawn != k) return r;   // the cards drawn are copy_data's of the folded
    float iw = icon_bar_get_icon_right(bar) - icon_bar_get_icon_left(bar), ih = icon_bar_get_icon_bottom(bar) - icon_bar_get_icon_top(bar);
    float step = iw * icon_bar_get_drawn_step(bar) + 1.0f, left = icon_bar_get_screen_left(bar), top = icon_bar_get_screen_top(bar);
    unsigned long fh = (unsigned long)(ih * 0.4f);
    if (fh < 10) fh = 10;
    if (!g_cards.font || g_cards.font_h != fh) {
        ee_font *f = ui_font_numbers(fh);
        if (!f) return r;
        g_cards.font = f;
        g_cards.font_h = fh;
        for (int c = 0; c < CARDS_MAX; c++)
            if (g_cards.text[c]) { text_set_font(g_cards.text[c], f); g_cards.shown[c] = 0; }
    }
    for (int c = 0; c < k && c < CARDS_DRAWN; c++) {
        int n = g_cards.count[c];
        if (n < 2) continue;
        if (!g_cards.text[c] && !(g_cards.text[c] = text_new(g_cards.font))) return r;
        ee_text *t = g_cards.text[c];
        if (g_cards.shown[c] != n) { text_set_number(t, n); g_cards.shown[c] = n; }
        float x = left + (float)c * step, w = step - 1.0f < iw ? step - 1.0f : iw;
        const float rect[4] = { top + ih, x, x + w, top };
        // the top left corner of the picture, under the health bar (draw_polygons draws the bar from 0.09 to 0.19 of the
        // control's height, the picture from 0.28; the player, 2026-11-23: "move the text into the top left with a black
        // drop shadow")
        cards_number(form, bar, t, rect, cards_margin(x, iw, fh), top + (icon_bar_get_screen_bottom(bar) - top) * 0.2f);
    }
    return r;
}

// THE QUEUE'S NUMBERS ([general] queue_numbers, default 1 - the player, 2026-11-24: "could you replace the queued units
// number with the ones you used for unit cards?"): a production button (EEUIFMGStatusButton) draws the number of its
// units queued (its queue_text, the game's font and place) in its draw_text; with the setting that draw is left out
// (queue_shown off for the call) and the number drawn as the cards draw theirs: at the top left, an eighth of a digit
// inside the frame, its height 0.4 of the button's, on the black drop shadow. One GEText for every button: GDI draws it
// at once. The game's number leaves out the unit in the making, and showed nothing for it alone: a 0 then (the player,
// 2026-11-24: "could you also display a 0 for what in production right now?") - a selected building of the local
// player's making the button's tech.
internal int cards_making(int tech) {
    void *grp = cards_group();
    ee_player *me = local_player();
    for (unsigned i = 0, n = grp ? group_count(grp) : 0; i < n && i < 256; i++) {
        ee_unit *u = group_get(grp, i);
        if (u && unit_get_owner(u) == me && unit_get_producing(u) == tech) return 1;
    }
    return 0;
}
internal int __thiscall cards_queue_text(ee_status_button *b) {
    int n = status_button_get_queued(b), shown = status_button_get_queue_shown(b);
    if (!g_set.queue_numbers || status_button_get_no_tech(b)) return status_button_draw_text(b);
    if (n <= 0 && !cards_making(status_button_get_tech(b))) return status_button_draw_text(b);
    if (n < 0) n = 0;
    status_button_set_queue_shown(b, 0);
    int r = status_button_draw_text(b);
    status_button_set_queue_shown(b, (uint8_t)shown);
    ee_ui_form *form = status_button_get_form(b);
    float left = status_button_get_left(b), top = status_button_get_top(b);
    float w = status_button_get_right(b) - left, h = status_button_get_bottom(b) - top;
    unsigned long fh = (unsigned long)(h * 0.4f);
    if (fh < 10) fh = 10;
    if (!form || w <= 0 || h <= 0) return r;
    if (!g_cards.queue_font || g_cards.queue_font_h != fh) {
        ee_font *f = ui_font_numbers(fh);
        if (!f) return r;
        g_cards.queue_font = f;
        g_cards.queue_font_h = fh;
        if (g_cards.queue_text) text_set_font(g_cards.queue_text, f);
        g_cards.queue_shown = -1;
    }
    if (!g_cards.queue_text) {
        if (!(g_cards.queue_text = text_new(g_cards.queue_font))) return r;
        g_cards.queue_shown = -1;
    }
    if (g_cards.queue_shown != n) { text_set_number(g_cards.queue_text, n); g_cards.queue_shown = n; }
    const float rect[4] = { top + h, left, left + w, top };
    cards_number(form, b, g_cards.queue_text, rect, cards_margin(left, w, fh), top + h * 0.06f);
    return r;
}

// the selected units of the kind (keep: alone; else: all but them - none when it is the only kind) sent as the
// selection; 0 not sent
internal int cards_select(int kind, int keep) {
    void *grp = cards_group();
    unsigned n = grp ? group_count(grp) : 0, m = 0;
    uint32_t *ids = n ? (uint32_t *)malloc(n * sizeof *ids) : NULL;
    if (!ids) return 0;
    for (unsigned i = 0; i < n; i++) {
        ee_unit *u = group_get(grp, i);
        if (u && (cards_kind(u) == kind) == keep) ids[m++] = (uint32_t)unit_get_serial(u);
    }
    int sent = (m || !keep) && select_these_send(ids, m);
    free(ids);
    return sent;
}
// a click on a folded card: its kind kept (left) or taken out (right); else the game's
internal int cards_click(ee_icon_bar *bar, int keep) {
    if (!g_cards.n || !g_set.selection_cards_by_kind || icon_bar_get_inside(bar) || icon_bar_get_shift_drag(bar)) return 0;
    unsigned c = icon_bar_card_at_mouse(bar);
    if (c >= (unsigned)g_cards.n) return 0;
    if (!cards_select(g_cards.kind[c], keep)) return 0;
    ui_control_release_captured_mouse((ee_ui_control *)bar);
    return 1;
}
internal int __thiscall cards_left_up(ee_icon_bar *bar) { return cards_click(bar, 1) ? 0 : icon_bar_mouse_l_button_up(bar); }
internal int __thiscall cards_right_up(ee_icon_bar *bar) { return cards_click(bar, 0) ? 0 : icon_bar_mouse_r_button_up(bar); }

internal void cards_install(void) {
    int ok = 0;
    if (patch_icon_bar_refresh(cards_refresh, &g_cards.refresh)) {
        ok = 1;
        ok += patch_icon_bar_draw_text(cards_draw_text);
        ok += patch_icon_bar_left_up(cards_left_up);
        ok += patch_icon_bar_right_up(cards_right_up);
    }
    int q = patch_status_button_draw_text(cards_queue_text);
    if (g_log) fprintf(g_log, "# selection: the cards by kind (selection_cards_by_kind=%d): hooks %d/4; the queue's numbers (queue_numbers=%d): %s\n",
                       g_set.selection_cards_by_kind, ok, g_set.queue_numbers, q ? "hooked" : "FAILED");
}
