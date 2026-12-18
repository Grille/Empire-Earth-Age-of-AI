// THE AGE OF AI MAP'S OPTIONS (the player 2026-11-25: the mod's map type one entry, "Age of AI", its options in a
// dialog, with "a preview ... to give a rough idea what the setting will produce"): a Windows dialog over the game until
// 2026-12-17, since then a screen of the game's interface (the player: "what do you think on bringing them into the
// game too?"), of the same parts as the diplomacy screen (screen.c). [random_map]'s keys, a row each - the label its
// key's word, the field its value by its word map_v_<name> (language.eeai), a click on it the list of them - in a
// column that scrolls; right of it the map they make, as large as the window lets it, made anew at each change
// (mapgen_preview, by a worker: the last picture stays until the new one is done), under it New seed and the seed to
// type in. Two places open it (mapgen_ask.c): the game setup screen's options button - "play this map" keeps the seed
// for the next game - and the scenario editor's Create Map with the mod's type, which is made once OK is clicked.
// OK keeps the choices - g_set for the maps to come, and the file: the player's ageofai.ini, a test's own ini
// ([autotest] overrides a row by its name; the test's ageofai.ini is the repository's shipped one, never written).
// Cancel and Escape change nothing: the screen's choices are its own (g_mop.v) until OK.
#define MOP_FIRST MG_OPT_FIRST
#define MOP_ROWS MG_OPTS
#define MOP_HEADS (SETTING_GROUP_N > 0 ? SETTING_GROUP_N : 1)
#define MOP_ITEMS 14      // the list's lines made: as many as it shows and one cut at each end
#define MOP_LIST_MAX 12   // ... shown at most, the rest by its scroll bar
#define MOP_CONTROLS (4 * MOP_ROWS + 2 * MOP_HEADS + 2 * MOP_ITEMS + 40)
// the layout, in the design's pixels (screen.c THE SCALE)
#define MOP_TOP 0.04f     // the panel's place: fractions of the window's height
#define MOP_BOTTOM 0.96f
#define MOP_WIDE 0.98f    // ... its width at most, of the window's
#define MOP_MARGIN 32   // the frame's corner ornaments 28 x 38 in it
#define MOP_GAP 16        // the options to the preview
#define MOP_HEAD_H 48     // the title: the frame's and the preview's top under it
#define MOP_VGAP 10       // rows of buttons apart
#define MOP_OPT_W 560     // the options' column at most, and at least
#define MOP_OPT_MIN 380
#define MOP_LABEL 0.4f    // a row's label: its part of the column
#define MOP_STEP 32   // a row to the next: a multiple of the phase's 4 and 8 (screen.c THE PHASE)
#define MOP_GROUP_GAP 8   // ... under a group's last row
#define MOP_ITEM_H 26     // a line of the list
#define MOP_PIC 1024      // the preview's texture, a side
// the form's groups: the mouse finds a control in the last of them first. The list lies over the options: a click
// beside it - on the shade, which is the whole window - closes it
enum { MOP_G_FRAMES, MOP_G_MAIN, MOP_G_SHADE, MOP_G_PANEL, MOP_G_LIST, MOP_GROUPS };
enum { MOP_P_OPTS, MOP_P_LIST, MOP_PANES };

// a preview made by a worker (mop_render): the map's whole steps, 0.75 s on a Titanic map
struct mop_job {
    int v[MOP_ROWS];   // the choices it is made with
    int n, np, side, ok;
    uint32_t seed, *px;
    char what[200];
    uint32_t ms;
};
internal struct {
    ee_ui_form *form;
    struct scr_panel panel;   // the backdrop: black under the game's frame (the setup screen's options have it), over the editor its parchment
    ee_ui_control *title, *measure;
    struct {
        ee_ui_control *label, *field, *text, *box, *down;   // a choice's field with its text, a number's box to type in, the arrow
        void *field_click;
        char label_text[SCR_TEXT], value_text[SCR_TEXT], was[48];   // was: the box's text as last read
        float y;          // where it goes in the column (design pixels; -1: folded or hidden)
        uint8_t bad, idle;
    } row[MOP_ROWS];
    struct { ee_ui_control *button, *label; void *click; char text[SCR_TEXT]; float y; } head[MOP_HEADS];
    float total;          // the rows' height (design pixels)
    // the list of a row's values
    ee_ui_control *shade;
    void *shade_click;
    struct { ee_ui_control *button, *label; void *click; char text[SCR_TEXT]; int k; } item[MOP_ITEMS];
    int list, list_n;     // the row it is open for (-1: closed), its lines
    float rc[4];          // ... its left, top, right, bottom
    // the preview
    ee_ui_control *pic_frame, *pic;
    ee_bitmap *bitmap;
    ee_texture *texture;
    int pictured;         // a picture of this showing's is on it
    uint32_t *px;         // ... its pixels, px_n x px_n
    int px_n;
    struct mop_job job;
    os_thread worker;
    int working;          // a worker runs, or its picture waits to be taken
    volatile LONG done;   // set by the worker at its end
    int dirty;            // a choice changed meanwhile: made anew once it is done
    int side;             // the picture's side in the window's pixels
    ee_ui_control *reseed, *seed, *tick, *tick_pic[3], *tick_label, *ok, *cancel;   // (tick_pic: not ticked, ticked, can't be)
    void *reseed_click, *tick_click, *ok_click, *cancel_click;
    char seed_was[16];
    uint32_t box_mode;    // a box's display mode shown
    // what is asked for
    int v[MOP_ROWS];      // the choices as they stand
    int n, np, setup, keep;   // the map's tiles a side, its players; setup, keep: mapgen.c g_mapgen_options_open
    uint32_t seed_now;
    mapgen_options_done_fn answer;   // NULL: not asked (the screen is down)
    int w, h;             // the window's size its controls were placed for
    int enter_was;        // Enter down at the last frame
    struct scr_pane pane[MOP_PANES];
    struct scr_panes scroll;
    unsigned opened;
} g_mop = { .list = -1 };
internal void *g_mop_btn_vt[UI_EVENT_SLOTS], *g_mop_update_vt[UI_EVENT_SLOTS], *g_mop_escape_vt[UI_EVENT_SLOTS];
internal float k_mop_bad[3] = { 1, 0.38f, 0.32f };   // a choice that can't be
// its look: the setup screen's, as a menu; the editor's (screen.c THE LOOKS)
internal void mop_look(void) { scr_use(g_mop.setup ? &k_scr_menu : &k_scr_editor); }
// a row's value in its colour: one that can't be red, one that does nothing for the others grey
internal const float *mop_value_color(int row) { return g_mop.row[row].bad ? k_mop_bad : g_mop.row[row].idle ? g_scr_look->idle_value : g_scr_look->text; }

// THE GROUPS (the player 2026-11-28: "maybe time for some grouping ... elements of the same section should have no
// margin to each other"): a heading over the group's rows, its word map_group_<name>; a click folds the group to its
// heading and opens it again (the player 2026-11-29). The groups are random_map.cs's (the player 2026-11-29: "the
// setting app understands the settings cs sections automaticly, maybe the map window should do the same?"): a class in
// the section a group, its keys its rows (rows.h SETTING_GROUPS) - ageofai_config.exe shows the same ones
internal int g_mop_group[MOP_HEADS], g_mop_groups = -1;   // the groups of [random_map]: k_setting_groups' index
internal uint8_t g_mop_fold[MOP_HEADS];   // folded (by that index): kept while the game runs
internal int mop_groups(void) {
    if (g_mop_groups < 0) {
        g_mop_groups = 0;
        for (int g = 0; g < SETTING_GROUP_N; g++)
            if (k_setting_groups[g].first >= MOP_FIRST && k_setting_groups[g].first <= MG_OPT_LAST) g_mop_group[g_mop_groups++] = g;
    }
    return g_mop_groups;
}
#define MOP_GROUP(k) (&k_setting_groups[g_mop_group[k]])
internal int mop_group_of(int row) {   // -1: none
    for (int k = 0; k < mop_groups(); k++)
        if (MOP_FIRST + row >= MOP_GROUP(k)->first && MOP_FIRST + row <= MOP_GROUP(k)->last) return k;
    return -1;
}

// THE VALUES. A row is a choice (its names) or a number (the starting resources' counts; the player 2026-12-05: "a
// dropbox that also acapts typing in? (and red text if the value cant be parsed)"): a box to type in, its list the
// row's range or one of its own
internal const struct setting_row *mop_setting(int row) { return &k_settings[MOP_FIRST + row]; }
internal int mop_is_number(int row) { return mop_setting(row)->kind != SETK_CHOICE; }
internal int *mop_set(int row) { return (int *)((uint8_t *)&g_set + mop_setting(row)->off); }
internal const char *mop_value_word(const char *name) {
    char key[48];
    snprintf(key, sizeof key, "map_v_%s", name);
    return word(key);
}
// a named value ([value_name]: the citizens' per_player) is the list's first line, by its word, and taken typed as the
// word or the name -> its word (*v the value), NULL none
internal const char *mop_named(int row, int *v) {
    const char *name = setting_value_name(mop_setting(row), v);
    return name ? mop_value_word(name) : NULL;
}
// a number whose range is too long to list has a list of its own (the player 2026-12-06: "reduce the citezen dropdown
// to 1,2,3,4,5,10,15,20 and allow manual number up to 100")
internal const struct { int row, n, v[12]; } k_mop_lists[] = { { SETTING_map_start_citizens, 8, { 1, 2, 3, 4, 5, 10, 15, 20 } } };
// the list's line k of a row -> 1, its value and text; 0 past its end
internal int mop_item(int row, int k, int *v, char *text, int cap) {
    const struct setting_row *r = mop_setting(row);
    if (!mop_is_number(row)) {
        char name[40];
        setting_choice_name(r->choices, k, name, sizeof name);
        if (!name[0]) return 0;
        if (!mg_space_here() && ((MOP_FIRST + row == SETTING_map_layout && k >= MG_L_PLANETS) ||   // (the planets, planetfall: Art of Conquest's)
                                 (MOP_FIRST + row == SETTING_map_start && k >= MG_START_PLANETFALL))) return 0;
        *v = k;
        os_strcpyn(text, mop_value_word(name), cap);
        return 1;
    }
    const char *named = mop_named(row, v);
    if (named && !k) { os_strcpyn(text, named, cap); return 1; }
    if (named) k--;
    int own = 0;
    for (int i = 0; i < (int)(sizeof k_mop_lists / sizeof *k_mop_lists); i++)
        if (k_mop_lists[i].row == MOP_FIRST + row) {
            if (k >= k_mop_lists[i].n) return 0;
            *v = k_mop_lists[i].v[k], own = 1;
        }
    if (!own) {
        if (k > r->b - r->a) return 0;
        *v = r->a + k;
    }
    snprintf(text, (size_t)cap, "%d", *v);
    return 1;
}
internal void mop_value_text(int row, int v, char *t, int cap) {   // as its field shows it
    char name[40];
    int named;
    if (mop_is_number(row)) {
        const char *w = mop_named(row, &named);
        if (w && v == named) os_strcpyn(t, w, cap);
        else snprintf(t, (size_t)cap, "%d", v);
        return;
    }
    setting_choice_name(mop_setting(row)->choices, v, name, sizeof name);
    os_strcpyn(t, mop_value_word(name), cap);
}
internal void mop_value_name(int row, int v, char *name, int cap) {   // as the file has it
    if (mop_is_number(row)) setting_text(mop_setting(row), (const uint8_t *)&v, name, cap);
    else setting_choice_name(mop_setting(row)->choices, v, name, cap);
}
internal int mop_parse(int row, const char *t, int *v) {   // a typed number -> 1, *v; 0 none in the row's range
    const struct setting_row *r = mop_setting(row);
    int named;
    const char *w = mop_named(row, &named);
    if (w && (!os_strcmpi(t, w) || !os_strcmpi(t, setting_value_name(r, NULL)))) { *v = named; return 1; }
    char *end;
    long n = strtol(t, &end, 10);
    while (*end == ' ') end++;
    if (end == t || *end || ((n < r->a || n > r->b) && !(w && n == named))) return 0;
    *v = (int)n;
    return 1;
}
// THE STARTING RESOURCES' PRESET (the player 2026-11-30: "id like it back with an added custom option, the other
// fields only apear when custom is selected"): a start's own rows (map_start_forage .. forests) only while it is custom
internal int mop_hidden(int row) {
    if (MOP_FIRST + row < SETTING_map_start_forage || MOP_FIRST + row > SETTING_map_start_forests) return 0;
    char name[40];
    int preset = SETTING_map_start_resources - MOP_FIRST;
    setting_choice_name(mop_setting(preset)->choices, g_mop.v[preset], name, sizeof name);
    return strcmp(name, "custom") != 0;
}

// AN OPTION THAT DOES NOTHING for the other choices is grey (mg_opt_idle: the land maps' sea, a feature's size with the
// feature none - the player 2026-12-02: "steps that wont do anething on the current layout shoudl be grayed out"), its
// choice kept: it counts again once the layout or the feature is back. A START THE LAYOUT CAN'T HAVE (mg_start_avail: at
// sea on Landlocked, from space off the planets) is red and OK refused - never played as another start (the player
// 2026-12-05: "it should be clear from the map layout if a start is availabe")
internal void mop_judge(void) {
    int sr = SETTING_map_start - MOP_FIRST;
    g_mop.row[sr].bad = !mg_start_avail(g_mop.v[SETTING_map_layout - MOP_FIRST], g_mop.v[sr]);
    for (int i = 0; i < MOP_ROWS; i++) g_mop.row[i].idle = (uint8_t)(mg_opt_idle(g_mop.v, i) != 0);
}

// THE LAYOUT in the window's pixels: the panel l .. r, the options' frame o0 .. o1 from ft to the panel's foot, the preview
// a square of side at p0; under it the rows: New seed with the seed, "play this map" (the setup's), OK and Cancel at the
// foot
struct mop_place { float l, r, t, b, o0, o1, ft, fb, p0, side; };
internal struct mop_place mop_layout(void) {
    struct mop_place c;
    float wide = (float)g_mop.w / scr_scale() * MOP_WIDE - 2 * MOP_MARGIN;
    c.t = MOP_TOP * (float)g_mop.h, c.b = MOP_BOTTOM * (float)g_mop.h;
    c.ft = c.t + scr_px(MOP_MARGIN + MOP_HEAD_H), c.fb = c.b - scr_px(MOP_MARGIN);
    int under = g_mop.setup ? 3 : 2;   // rows under the preview
    float side = (c.fb - c.ft) / scr_scale() - (float)under * (SCR_BTN_H + MOP_VGAP), opt = wide - MOP_GAP - side;
    if (opt > MOP_OPT_W) opt = MOP_OPT_W;
    if (opt < MOP_OPT_MIN) opt = MOP_OPT_MIN;
    if (side > wide - MOP_GAP - opt) side = wide - MOP_GAP - opt;
    float inner = opt + MOP_GAP + side;
    c.side = scr_whole(scr_px(side));
    c.l = scr_whole(((float)g_mop.w - scr_px(inner + 2 * MOP_MARGIN)) / 2), c.r = c.l + scr_px(inner + 2 * MOP_MARGIN);
    c.o0 = c.l + scr_px(MOP_MARGIN), c.o1 = c.o0 + scr_px(opt);
    c.p0 = scr_whole(c.r - scr_px(MOP_MARGIN) - c.side);
    return c;
}
// a control hidden whatever it draws: its display mode off (a picture is drawn at its size, a box's text where it was:
// no rectangle takes them away)
internal void mop_show(ee_ui_control *c, int on, uint32_t mode) {
    if (c && ui_control_get_mode_now(c) != (on ? mode : 0)) ui_control_set_display_mode(c, on ? mode : 0);
}
// where the rows and the headings go (design pixels): a folded group's rows and a row hidden nowhere
internal void mop_flow(void) {
    float y = 0;
    for (int i = 0; i < MOP_ROWS; i++) {
        int k = mop_group_of(i), folded = k >= 0 && g_mop_fold[g_mop_group[k]], last = k >= 0 && MOP_FIRST + i == MOP_GROUP(k)->last;
        if (k >= 0 && MOP_FIRST + i == MOP_GROUP(k)->first) g_mop.head[k].y = y, y += MOP_STEP;
        int gone = folded || mop_hidden(i);
        g_mop.row[i].y = gone ? -1 : y;
        if (!gone) y += MOP_STEP;
        if (last) y += MOP_GROUP_GAP;
    }
    g_mop.total = y;
}
// the options' rows placed where the column is scrolled to, their texts and colours
// a row's field in the middle of its height
internal float mop_field_top(float t) { return scr_whole(t + (scr_px(SCR_BTN_H) - scr_px(SCR_FIELD_H)) / 2); }
internal void mop_rows(void) {
    struct scr_pane *p = &g_mop.pane[MOP_P_OPTS];
    float x0 = p->x0, x1 = p->x1, fx = scr_whole(x0 + (x1 - x0) * MOP_LABEL), bh = scr_px(SCR_BTN_H);
    p->total = scr_px(g_mop.total);
    scr_pane_clamp(p);
    float off = scr_pane_off(p), h = scr_pic_px(SCR_PIC_DROP), pad = scr_px(6);   // (h: a field's height, its arrow's side)
    ee_font *body = scr_body_font();
    for (int k = 0; k < mop_groups(); k++) {
        float t = p->top + scr_px(g_mop.head[k].y) - off;
        if (!scr_pane_shows(p, t, t + bh)) { scr_hide(g_mop.head[k].button); scr_hide(g_mop.head[k].label); continue; }
        char key[64], s[SCR_TEXT];
        snprintf(key, sizeof key, "map_group_%s", MOP_GROUP(k)->name);
        snprintf(s, sizeof s, "%s  %s", g_mop_fold[g_mop_group[k]] ? "+" : "\x96", word(key));
        scr_set(g_mop.head[k].label, g_mop.head[k].text, s);
        scr_put(g_mop.head[k].button, x0, t, x1, t + bh, NULL);
        scr_put(g_mop.head[k].label, x0 + pad, t, fx, t + bh, scr_head_font());
    }
    for (int i = 0; i < MOP_ROWS; i++) {
        float t = p->top + scr_px(g_mop.row[i].y) - off;
        int in = g_mop.row[i].y >= 0 && scr_pane_shows(p, t, t + bh), idle = g_mop.row[i].idle, number = mop_is_number(i);
        mop_show(g_mop.row[i].box, in, g_mop.box_mode);
        scr_pic_show(g_mop.row[i].down, in && !idle);
        if (!in) {
            scr_hide(g_mop.row[i].label); scr_hide(g_mop.row[i].field); scr_hide(g_mop.row[i].text);
            scr_hide(g_mop.row[i].down); scr_hide(g_mop.row[i].box);
            continue;
        }
        char s[SCR_TEXT];
        scr_fit(g_mop.measure, s, word(mop_setting(i)->key), fx - x0 - 2 * pad);
        scr_set(g_mop.row[i].label, g_mop.row[i].label_text, s);
        scr_put(g_mop.row[i].label, x0 + pad, t, fx - pad, t + bh, body);
        scr_label_color(g_mop.row[i].label, idle ? g_scr_look->idle : g_scr_look->text);
        // the field (a label's or a box's border: sunken) up to its arrow, an idle one without an arrow; over them, not
        // seen, the button that opens the list - a number's over its arrow alone
        float ft = mop_field_top(t), ax = scr_whole(x1) - h, fr = idle ? scr_whole(x1) : ax;
        scr_put(g_mop.row[i].field, number ? ax : fx, ft, x1, ft + h, NULL);
        if (number) scr_put_edit(g_mop.row[i].box, fx, ft, fr, ft + h);
        else {
            char full[SCR_TEXT];
            mop_value_text(i, g_mop.v[i], full, sizeof full);
            scr_fit(g_mop.measure, s, full, fr - fx - 2 * pad);
            scr_set(g_mop.row[i].text, g_mop.row[i].value_text, s);
            ui_control_set_border(g_mop.row[i].text, scr_bevel());   // (before its place: its text goes inside the border)
            scr_put(g_mop.row[i].text, fx, ft, fr, ft + h, body);
            scr_label_color(g_mop.row[i].text, mop_value_color(i));
        }
        scr_put(g_mop.row[i].down, ax, ft, ax + h, ft + h, NULL);
    }
    scr_pane_bar(p);
}

// THE LIST of a row's values, over the options: under the row's field, or above it where there is more room, at most
// MOP_LIST_MAX lines of it - a longer one scrolls. The one chosen marked; a click on another takes it, one beside the
// list or Escape closes it
internal void mop_list_place(void) {   // its lines where it is scrolled to
    struct scr_pane *p = &g_mop.pane[MOP_P_LIST];
    float ih = scr_px(MOP_ITEM_H), off;
    scr_pane_clamp(p);
    off = scr_pane_off(p);
    int first = (int)(off / ih), row = g_mop.list;
    for (int s = 0; s < MOP_ITEMS; s++) g_mop.item[s].k = -1;
    for (int k = first; k < g_mop.list_n && k < first + MOP_ITEMS; k++) {
        int s = k % MOP_ITEMS, v = 0;
        float t = p->top + (float)k * ih - off;
        char text[SCR_TEXT], fit[SCR_TEXT];
        if (!scr_pane_shows(p, t, t + ih) || !mop_item(row, k, &v, text, sizeof text)) continue;
        g_mop.item[s].k = k;
        scr_fit(g_mop.measure, fit, text, p->x1 - p->x0 - scr_px(8));
        scr_set(g_mop.item[s].label, g_mop.item[s].text, fit);
        scr_put(g_mop.item[s].button, p->x0, t, p->x1, t + ih, NULL);
        scr_put(g_mop.item[s].label, p->x0 + scr_px(4), t, p->x1 - scr_px(4), t + ih, scr_body_font());
        float other[3] = { 0, 0, 0 };
        ui_control_set_bg_color(g_mop.item[s].button, v == g_mop.v[row] && !g_mop.row[row].bad ? (float *)g_scr_look->chosen : other);
        scr_label_color(g_mop.item[s].label, g_scr_look->text);
    }
    for (int s = 0; s < MOP_ITEMS; s++)
        if (g_mop.item[s].k < 0) { scr_hide(g_mop.item[s].button); scr_hide(g_mop.item[s].label); }
    scr_pane_bar(p);
}
internal void mop_list_show(int on) {
    for (unsigned g = MOP_G_SHADE; g <= MOP_G_LIST; g++) ui_form_group_hide(g_mop.form, g, !on);
    g_mop.pane[MOP_P_LIST].off = !on;
    g_mop.pane[MOP_P_OPTS].off = on;   // (the options don't scroll under it)
}
internal void mop_list_close(void) {
    g_mop.list = -1;
    mop_list_show(0);
}
internal void mop_list_open(int row) {
    if (row < 0 || row >= MOP_ROWS || g_mop.row[row].y < 0 || g_mop.row[row].idle) return;
    struct scr_pane *o = &g_mop.pane[MOP_P_OPTS], *p = &g_mop.pane[MOP_P_LIST];
    int n = 0, at = 0, v;
    char text[SCR_TEXT];
    while (n < 1000 && mop_item(row, n, &v, text, sizeof text)) { if (v == g_mop.v[row]) at = n; n++; }
    if (!n) return;
    struct mop_place c = mop_layout();
    float pad = scr_px(SCR_PAD), ih = scr_px(MOP_ITEM_H), h = scr_pic_px(SCR_PIC_DROP);
    float x0 = scr_whole(o->x0 + (o->x1 - o->x0) * MOP_LABEL), x1 = o->x1, t = mop_field_top(o->top + scr_px(g_mop.row[row].y) - scr_pane_off(o)), b = t + h;
    float over = t - c.ft, under = c.b - scr_px(8) - b;
    float want = (float)(n < MOP_LIST_MAX ? n : MOP_LIST_MAX) * ih + 2 * pad;
    int up = want > under && over > under;
    float room = up ? over : under, high = want < room ? want : room;
    g_mop.rc[0] = x0, g_mop.rc[1] = up ? t - high : b, g_mop.rc[2] = x1, g_mop.rc[3] = up ? t : b + high;
    p->x0 = x0 + pad, p->top = g_mop.rc[1] + pad, p->bottom = g_mop.rc[3] - pad;
    p->shown = p->bottom - p->top, p->total = (float)n * ih, p->step = ih;
    p->x1 = x1 - pad - (p->total > p->shown + scr_px(0.5f) ? scr_px(SCR_BAR_W + 4) : 0);
    scr_pane_set(p, ((float)at + 0.5f) * ih - p->shown / 2);   // (the one chosen in its middle, as far as it goes)
    g_mop.list = row, g_mop.list_n = n;
    scr_put(g_mop.shade, 0, 0, (float)g_mop.w, (float)g_mop.h, NULL);
    scr_frame_put(p, g_mop.rc[0], g_mop.rc[1], g_mop.rc[2], g_mop.rc[3]);
    mop_list_show(1);
    mop_list_place();
}
// an option's control under the open list: cut at the list's edge, or not drawn (the texts are drawn after the
// backgrounds, they would stand in the list). A heading's bar, wider than the list, is drawn whole: the list's ground
// covers its part
internal int mop_drawing(const ee_ui_control *c) {   // (the column's covered: called right before c is drawn)
    for (int i = 0; i < MOP_ROWS; i++) {   // a box's text in its colour: set earlier it was white again by its drawing
        if (g_mop.row[i].box != c) continue;
        ee_text *t = ui_edit_box_get_text((const ui_edit_box *)c);
        if (t) text_set_fg_color(t, (float *)mop_value_color(i));
    }
    const float *rc = g_mop.rc;
    if (g_mop.list < 0) return 0;
    float top = ui_control_get_top(c), bottom = ui_control_get_bottom(c), left = ui_control_get_left(c), right = ui_control_get_right(c);
    if (left < rc[0] - 1 || right > rc[2] + 1 || right <= left || bottom <= rc[1] || top >= rc[3]) return 0;
    if (top >= rc[1] - 1 && bottom <= rc[3] + 1) return 1;
    float *cut = g_ui_clip.rc;   // (left, top, right, bottom: the column's, set just before)
    if (top < rc[1]) ui_clip_set(cut[0], cut[1], cut[2], rc[1] < cut[3] ? rc[1] : cut[3]);
    else ui_clip_set(cut[0], rc[3] > cut[1] ? rc[3] : cut[1], cut[2], cut[3]);
    return 0;
}

// THE PREVIEW
internal OS_THREAD(mop_work, arg) {
    struct mop_job *j = arg;
    uint32_t t0 = os_ticks();
    j->ok = j->px && mapgen_preview(j->v, j->n, j->np, j->seed, j->px, j->side, j->what, sizeof j->what);
    j->ms = os_ticks() - t0;
    os_atomic_xchg(&g_mop.done, 1);
    return 0;
}
// the preview made anew for the choices and the seed, by a worker: the screen answers meanwhile. A change while one is
// being made only marks it dirty: the next is made of the choices then, once it is done - none for each step of a
// scroll through a list
internal void mop_render(void) {
    if (g_mop.working) { g_mop.dirty = 1; return; }
    int side = g_mop.side < MOP_PIC ? g_mop.side : MOP_PIC;
    if (side < 16) return;
    struct mop_job *j = &g_mop.job;
    memset(j, 0, sizeof *j);
    memcpy(j->v, g_mop.v, sizeof j->v);
    j->n = g_mop.n, j->np = g_mop.np, j->seed = g_mop.seed_now, j->side = side;
    j->px = malloc((size_t)side * (size_t)side * sizeof *j->px);
    g_mop.done = 0, g_mop.dirty = 0, g_mop.working = 1;
    // (the generator's steps want more stack than a thread's default 1 MB might leave: as the game's main thread's)
    g_mop.worker = os_thread_new_stack(mop_work, j, 8u << 20);
    if (!g_mop.worker) mop_work(j);   // (no thread: made here)
}
internal void mop_picture(void) {   // the picture onto its texture
    if (!g_mop.px || !g_mop.bitmap) return;
    g_mop.pictured = ui_picture_fill(g_mop.bitmap, g_mop.texture, MOP_PIC, g_mop.px, (uint32_t)g_mop.px_n, (float)g_mop.side);
    scr_pic_show(g_mop.pic, g_mop.pictured);
}
// the worker's preview taken: its picture shown, the next made if a choice changed meanwhile. wait: the screen closes -
// waited for and let go
internal void mop_taken(int wait) {
    if (!g_mop.working || (!wait && !g_mop.done)) return;
    if (g_mop.worker) os_thread_join(g_mop.worker);
    g_mop.worker = 0, g_mop.working = 0;
    struct mop_job *j = &g_mop.job;
    if (g_log) log_locked("# mapgen: preview - %d tiles a side, %d players, seed %u: %s (%u ms)\n", j->n, j->np, j->seed, j->ok ? j->what : "no memory", j->ms);
    if (wait || !j->ok) free(j->px);
    else { free(g_mop.px); g_mop.px = j->px, g_mop.px_n = j->side; mop_picture(); }
    j->px = NULL;
    if (!wait && g_mop.dirty) mop_render();
}

// everything placed for the window's size
// the box's picture: the game's red X, pressed in, where it can't be ticked (mop_tick; the player 2026-12-18)
internal void mop_tick_show(void) {
    int shown = g_mop.setup == 2 ? 2 : g_mop.keep;
    for (int k = 0; k < 3; k++) scr_pic_show(g_mop.tick_pic[k], g_mop.setup && k == shown);
}
// every part in the look of now
internal void mop_look_all(void) {
    scr_look_pane(&g_mop.pane[MOP_P_OPTS], 0);
    scr_look_pane(&g_mop.pane[MOP_P_LIST], 1);
    scr_look_title(g_mop.title);
    for (int k = 0; k < mop_groups(); k++) scr_look_bar(g_mop.head[k].button, g_mop.head[k].label);
    for (int i = 0; i < MOP_ROWS; i++) scr_look_field(g_mop.row[i].text), scr_look_edit(g_mop.row[i].box);
    scr_look_button(g_mop.reseed), scr_look_button(g_mop.ok), scr_look_button(g_mop.cancel);
    scr_look_edit(g_mop.seed);
    scr_look_label(g_mop.tick_label, g_mop.setup == 2);
}
internal void mop_place_all(void) {
    ee_window *win = game_window();
    g_mop.w = window_get_width(win), g_mop.h = window_get_height(win);
    ui_form_set_design_size(g_mop.form, g_mop.w, g_mop.h);
    scr_pics_scale();
    mop_list_close();
    mop_look_all();
    struct mop_place c = mop_layout();
    float bh = scr_px(SCR_BTN_H), pad = scr_px(SCR_PAD), m = scr_px(MOP_MARGIN);
    scr_panel_put(&g_mop.panel, c.l, c.t, c.r, c.b);
    scr_cover(g_mop.form, c.l, c.t, c.r, c.b);   // (the list's shade past it, see-through, still takes the clicks)
    scr_put(g_mop.title, c.l + m, c.t + scr_px(16), c.r - m, c.t + scr_px(16 + 40), ui_font_title(scr_font_px(34)));
    struct scr_pane *p = &g_mop.pane[MOP_P_OPTS];
    scr_frame_put(p, c.o0, c.ft, c.o1, c.fb);
    p->x0 = c.o0 + pad, p->x1 = c.o1 - pad - scr_px(SCR_BAR_W + 4), p->top = c.ft + pad, p->bottom = c.fb - pad;
    p->shown = p->bottom - p->top, p->step = scr_px(MOP_STEP);
    mop_rows();
    float edge = (float)scr_bevel(), y = c.ft + c.side + scr_px(MOP_VGAP), gap = scr_px(8), p1 = c.p0 + c.side, mid = scr_whole((c.p0 + p1) / 2);
    scr_put(g_mop.pic_frame, c.p0, c.ft, p1, c.ft + c.side, NULL);
    ui_control_set_border(g_mop.pic_frame, scr_bevel());
    int side = (int)(c.side - 2 * edge), again = side != g_mop.side;
    g_mop.side = side;
    scr_put(g_mop.pic, c.p0 + edge, c.ft + edge, p1 - edge, c.ft + c.side - edge, NULL);
    scr_put_button(g_mop.reseed, c.p0, y, mid - gap / 2, y + bh, scr_btn_font());
    scr_put_edit(g_mop.seed, mid + gap / 2, y, p1, y + bh);
    y = c.fb - bh;
    scr_put_button(g_mop.ok, c.p0, y, mid - gap / 2, y + bh, scr_btn_font());
    scr_put_button(g_mop.cancel, mid + gap / 2, y, p1, y + bh, scr_btn_font());
    if (g_mop.setup) {
        y -= bh + scr_px(MOP_VGAP);
        float h = scr_pic_px(SCR_PIC_TICK_OFF), tt = mop_field_top(y);
        scr_put(g_mop.tick, c.p0, y, p1, y + bh, NULL);   // (a click on its text ticks it too)
        for (int k = 0; k < 3; k++) scr_put(g_mop.tick_pic[k], c.p0, tt, c.p0 + h, tt + h, NULL);
        scr_put(g_mop.tick_label, c.p0 + h + gap, y, p1, y + bh, scr_body_font());
    } else { scr_hide(g_mop.tick); scr_hide(g_mop.tick_label); }
    mop_tick_show();
    if (again && g_mop.answer) mop_render();
}

// a choice taken: what follows of it (grey rows, the custom start's), the preview made anew
internal void mop_changed(void) {
    mop_judge();
    mop_flow();
    mop_rows();
    mop_render();
}
internal void mop_box_set(int row) {   // a number's box as its value is
    char t[48];
    mop_value_text(row, g_mop.v[row], t, sizeof t);
    scr_type(g_mop.row[row].box, t);
    os_strcpyn(g_mop.row[row].was, t, sizeof g_mop.row[row].was);
    g_mop.row[row].bad = 0;
}
internal void mop_pick(int k) {   // the open list's line k
    int row = g_mop.list, v;
    char text[SCR_TEXT];
    if (row < 0 || !mop_item(row, k, &v, text, sizeof text)) return;
    mop_list_close();
    int same = g_mop.v[row] == v && !g_mop.row[row].bad;
    g_mop.v[row] = v;
    if (mop_is_number(row)) mop_box_set(row);
    if (!same) mop_changed();
}
internal void mop_seed_set(uint32_t seed) {
    g_mop.seed_now = seed;
    snprintf(g_mop.seed_was, sizeof g_mop.seed_was, "%u", seed);
    scr_type(g_mop.seed, g_mop.seed_was);
}
// what was typed since the last frame: a number's row - red while it is none in the row's range, the last good one kept
// for the preview -, the seed (0 .. 4294967295, none 0; the player 2026-11-29: "turn that into a writable textbox")
internal void mop_typed(void) {
    for (int i = 0; i < MOP_ROWS; i++) {
        if (!g_mop.row[i].box) continue;
        const char *t = edit_text(g_mop.row[i].box);
        if (!t || !strcmp(t, g_mop.row[i].was)) continue;
        os_strcpyn(g_mop.row[i].was, t, sizeof g_mop.row[i].was);
        int v = g_mop.v[i], good = mop_parse(i, t, &v);
        g_mop.row[i].bad = !good;
        if (good && v != g_mop.v[i]) { g_mop.v[i] = v; mop_changed(); }
        else mop_rows();
    }
    const char *t = edit_text(g_mop.seed);
    if (!t || !strcmp(t, g_mop.seed_was)) return;
    os_strcpyn(g_mop.seed_was, t, sizeof g_mop.seed_was);
    unsigned long long v = strtoull(t, NULL, 10);
    uint32_t seed = v > 0xFFFFFFFFull ? 0xFFFFFFFFu : (uint32_t)v;
    if (seed != g_mop.seed_now) { g_mop.seed_now = seed; mop_render(); }
}
internal void mop_tick(void) {
    if (g_mop.setup != 1) return;   // (not revealed, the setup's map: a game on it would know what its fog hides)
    g_mop.keep = !g_mop.keep;
    mop_tick_show();
}

// the column scrolled so that a row shows; its group opened if it is folded
internal void mop_to_row(int row) {
    struct scr_pane *p = &g_mop.pane[MOP_P_OPTS];
    int k = mop_group_of(row);
    if (k >= 0 && g_mop_fold[g_mop_group[k]]) { g_mop_fold[g_mop_group[k]] = 0; mop_flow(); }
    float y = scr_px(g_mop.row[row].y), h = scr_px(SCR_BTN_H);
    if (y < p->pos) scr_pane_set(p, y);
    else if (y + h > p->pos + p->shown) scr_pane_set(p, y + h - p->shown);
    mop_rows();
}
// the choices into the file: the player's ageofai.ini [random_map], a test's own ini [autotest]
internal void mop_keep(void) {
    for (int i = 0; i < MOP_ROWS; i++) {
        char name[40];
        mop_value_name(i, g_mop.v[i], name, sizeof name);
        os_ini_set(g_autotest ? "autotest" : mop_setting(i)->sec, mop_setting(i)->key, name, g_autotest ? g_ini : g_aimod_ini);
    }
}
// answered: the screen down when it is the top one, who asked told. OK is refused while a choice can't be: its row is
// shown
internal void mop_answer(int ok) {
    mapgen_options_done_fn answer = g_mop.answer;
    if (!answer) return;
    if (ok)
        for (int i = 0; i < MOP_ROWS; i++)
            if (g_mop.row[i].bad && !mop_hidden(i)) { mop_list_close(); mop_to_row(i); return; }
    g_mop.answer = NULL;
    mop_list_close();
    mop_taken(1);
    g_mop.dirty = 0;
    free(g_mop.px);
    g_mop.px = NULL;
    if (ui_current_form(ui_manager()) == g_mop.form) ui_form_hide_top();
    if (ok) {
        for (int i = 0; i < MOP_ROWS; i++) *mop_set(i) = g_mop.v[i];
        mop_keep();
    }
    if (g_log) {
        char line[1600];
        int at = snprintf(line, sizeof line, "# mapgen: the options' screen: %s", ok ? "OK -" : "cancel");
        for (int i = 0; ok && i < MOP_ROWS && at > 0 && at < (int)sizeof line - 60; i++) {
            char name[40];
            mop_value_name(i, g_mop.v[i], name, sizeof name);
            at += snprintf(line + at, sizeof line - (size_t)at, " %s %s", mop_setting(i)->key + 4, name);
        }
        if (ok && at > 0 && at < (int)sizeof line - 40)
            snprintf(line + at, sizeof line - (size_t)at, ", seed %u%s", g_mop.seed_now, !g_mop.setup ? "" : g_mop.keep ? " (to play)" : " (an example)");
        log_locked("%s\n", line);
    }
    answer(ok, g_mop.seed_now, g_mop.keep);
}

internal uint32_t __thiscall mop_on_button(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)form; (void)arg;
    if (!g_mop.answer) return 0;
    if (ev == g_mop.shade_click) { mop_list_close(); return 0; }
    for (int s = 0; s < MOP_ITEMS; s++)
        if (ev == g_mop.item[s].click) { if (g_mop.item[s].k >= 0) mop_pick(g_mop.item[s].k); return 0; }
    if (ev == g_mop.ok_click || ev == g_mop.cancel_click) { mop_answer(ev == g_mop.ok_click); return 0; }
    if (ev == g_mop.tick_click) { mop_tick(); return 0; }
    if (ev == g_mop.reseed_click) {   // as the editor's panel's Random: 0 .. 999999
        uint32_t s = g_mop.seed_now ^ os_ticks() ^ 0x9E3779B9u;
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        mop_seed_set(s % 1000000u);
        mop_render();
        return 0;
    }
    for (int k = 0; k < mop_groups(); k++)
        if (ev == g_mop.head[k].click) {
            g_mop_fold[g_mop_group[k]] ^= 1;
            mop_flow();
            mop_rows();
            return 0;
        }
    for (int i = 0; i < MOP_ROWS; i++)
        if (ev == g_mop.row[i].field_click) { mop_list_open(i); return 0; }
    return 0;
}
// Escape: the list closed while it is open, else Cancel
internal uint32_t __thiscall mop_on_escape(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    if (g_mop.list >= 0) mop_list_close();
    else mop_answer(0);
    return 0;
}
internal void mop_moved(int k) {
    if (k == MOP_P_OPTS) mop_rows();
    else mop_list_place();
}
// what is under the mouse lit up: a field's text, a heading's, a line of the list
internal void mop_hover(void) {
    const ee_ui_form *f = g_mop.form;
    const struct scr_pane *p = &g_mop.pane[g_mop.list >= 0 ? MOP_P_LIST : MOP_P_OPTS];
    float y = ui_form_get_mouse_y(f);
    int in = y >= scr_pane_cut_top(p) && y <= scr_pane_cut_bottom(p);
    if (g_mop.list >= 0) {
        for (int s = 0; s < MOP_ITEMS; s++) {
            if (g_mop.item[s].k < 0) continue;
            int on = in && ui_control_under_mouse(g_mop.item[s].button, f);
            scr_label_color(g_mop.item[s].label, on ? g_scr_look->focus : g_scr_look->text);
        }
        return;
    }
    for (int i = 0; i < MOP_ROWS; i++) {
        if (g_mop.row[i].y < 0 || !g_mop.row[i].text || g_mop.row[i].idle || g_mop.row[i].bad) continue;
        int on = in && ui_control_under_mouse(g_mop.row[i].field, f);
        scr_label_color(g_mop.row[i].text, on ? g_scr_look->focus : g_scr_look->text);
    }
    for (int k = 0; k < mop_groups(); k++) {
        int on = in && ui_control_under_mouse(g_mop.head[k].button, f);
        scr_label_color(g_mop.head[k].label, on ? g_scr_look->focus : g_scr_look->text);
    }
}
// the whole screen drawn anew: the menus draw only what changed, over the last picture - a row scrolled away stayed
// under the next, and a backdrop that can be seen through would show it (in a game the world is drawn under the
// interface each frame). The backdrop is a background, drawn before the controls: the frame's corners lie under them
internal void mop_redraw(void) {
    ui_panel_redraw(g_mop.panel.back, g_mop.form, scr_scale());
    for (unsigned i = 0, n = ui_form_control_count(g_mop.form); i < n; i++) {
        ee_ui_control *c = ui_form_control_at(g_mop.form, i);
        if (c) ui_control_set_dirty(c, 1);
    }
}
// every frame while it is shown: what was typed, the mouse on the columns, the preview's worker, Enter as OK
internal uint32_t __thiscall mop_on_update(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    if (!g_mop.answer) return 0;
    mop_look();
    ee_window *win = game_window();
    if ((int)window_get_width(win) != g_mop.w || (int)window_get_height(win) != g_mop.h) mop_place_all();
    mop_typed();
    scr_mouse(&g_mop.scroll);
    scr_glide(&g_mop.scroll);
    mop_hover();
    mop_taken(0);
    int enter = ui_enter_key_pressed(), pressed = enter && !g_mop.enter_was;
    g_mop.enter_was = enter;
    mop_redraw();
    if (pressed) { if (g_mop.list >= 0) mop_list_close(); else mop_answer(1); }
    return 0;
}

internal ee_ui_control *mop_button(ee_ui_form *f, int *index, const char *text, unsigned group, void **click) {
    return scr_button(f, index, text, scr_btn_font(), group, g_mop_btn_vt, (void *)mop_on_button, click, NULL);
}
internal ee_ui_control *mop_flat(ee_ui_form *f, int *index, unsigned group, void **click, float dark) {   // a button without text or bevel
    ee_ui_control *b = mop_button(f, index, "", group, click);
    if (!b) return NULL;
    ui_control_set_border(b, 0);
    ui_control_set_bg_opacity(b, dark);
    return b;
}
internal int mop_make_rows(ee_ui_form *f, int *index) {
    struct scr_pane *p = &g_mop.pane[MOP_P_OPTS];
    int cut = 1;
    for (int k = 0; k < mop_groups(); k++) {   // (a button before the label over it: the mouse finds the first made)
        if (!(g_mop.head[k].button = mop_flat(f, index, MOP_G_MAIN, &g_mop.head[k].click, 1))) return 0;
        if (!(g_mop.head[k].label = scr_label(f, index, "", scr_head_font(), MOP_G_MAIN))) return 0;
        cut &= scr_cut_in(g_mop.head[k].button, p) & scr_cut_in(g_mop.head[k].label, p);
    }
    for (int i = 0; i < MOP_ROWS; i++) {
        if (!(g_mop.row[i].label = scr_label(f, index, "", scr_body_font(), MOP_G_MAIN))) return 0;
        if (!(g_mop.row[i].field = mop_flat(f, index, MOP_G_MAIN, &g_mop.row[i].field_click, 0))) return 0;
        if (mop_is_number(i)) {
            if (!(g_mop.row[i].box = scr_edit(f, index, 40, MOP_G_MAIN))) return 0;
            g_mop.box_mode = ui_control_get_mode_now(g_mop.row[i].box);
        } else if (!(g_mop.row[i].text = scr_label(f, index, "", scr_body_font(), MOP_G_MAIN))) return 0;
        // (its arrow: a picture over the field, a click on it the field's, which the mouse finds first)
        if (!(g_mop.row[i].down = scr_pic_button(f, index, g_scr.pic[SCR_PIC_DROP], NULL, MOP_G_MAIN))) return 0;
        cut &= scr_cut_in(g_mop.row[i].label, p) & scr_cut_in(g_mop.row[i].field, p) & scr_cut_in(g_mop.row[i].down, p)
               & scr_cut_in(g_mop.row[i].box, p) & scr_cut_in(g_mop.row[i].text, p);
    }
    if (!cut && g_log) log_locked("# map options: not every row is cut at the column's edges (no room for another vtable)\n");
    return 1;
}
// the form made (once): 0 no memory
internal int mop_make(void) {
    if (g_mop.form) return 1;
    ee_ui_form *f = ui_form_new(0, MOP_CONTROLS, MOP_GROUPS);
    if (!f || !scr_pics_make(f)) return 0;
    // its place the panel's (mop_place_all): never the whole window - a form the top one covers as it opens is closed,
    // its controls freed (UIManager::RemoveClippedForms), and built anew after it without what the game sets in them
    // once it has opened it (the setup screen had no lists, ticks and players left, the player 2026-12-17); nor do
    // the texts of a form below get drawn where a form above lies
    int index = 0;
    for (unsigned g = MOP_G_MAIN; g < MOP_GROUPS; g++) ui_form_group_hide(f, g, g != MOP_G_MAIN);   // (a form made shows only its group 0)
    struct scr_pane *opts = &g_mop.pane[MOP_P_OPTS], *list = &g_mop.pane[MOP_P_LIST];
    if (!scr_panel_make(f, &index, &g_mop.panel, MOP_G_FRAMES)) return 0;   // (opaque: mop_redraw)
    if (!scr_pane_frame(f, &index, opts, MOP_G_FRAMES)) return 0;
    if (!(g_mop.pic_frame = scr_label(f, &index, "", scr_body_font(), MOP_G_FRAMES))) return 0;
    ui_control_set_bg_opacity(g_mop.pic_frame, 1);
    if (!(g_mop.measure = scr_label(f, &index, "", scr_body_font(), MOP_G_FRAMES))) return 0;
    if (!(g_mop.title = scr_label(f, &index, word("map_options"), ui_font_title(scr_font_px(34)), MOP_G_MAIN))) return 0;
    g_mop.bitmap = ui_picture_new(f, MOP_PIC, &g_mop.texture);
    if (!g_mop.bitmap && g_log) log_locked("# map options: no texture for the preview\n");
    if (g_mop.bitmap && !(g_mop.pic = scr_pic_button(f, &index, g_mop.bitmap, NULL, MOP_G_FRAMES))) return 0;
    if (!mop_make_rows(f, &index) || !scr_bar_make(f, &index, opts, MOP_G_MAIN)) return 0;
    if (!(g_mop.reseed = mop_button(f, &index, word("map_new_seed"), MOP_G_MAIN, &g_mop.reseed_click))) return 0;
    if (!(g_mop.seed = scr_edit(f, &index, 10, MOP_G_MAIN))) return 0;
    scr_edit_tinted(g_mop.seed);
    if (!(g_mop.tick = mop_flat(f, &index, MOP_G_MAIN, &g_mop.tick_click, 0))) return 0;
    for (int k = 0; k < 3; k++)
        if (!(g_mop.tick_pic[k] = scr_pic_button(f, &index, g_scr.pic[SCR_PIC_TICK_OFF + k], NULL, MOP_G_MAIN))) return 0;
    if (!(g_mop.tick_label = scr_label(f, &index, word("map_keep_seed"), scr_body_font(), MOP_G_MAIN))) return 0;
    if (!(g_mop.ok = mop_button(f, &index, word("ok"), MOP_G_MAIN, &g_mop.ok_click))) return 0;
    if (!(g_mop.cancel = mop_button(f, &index, word("cancel"), MOP_G_MAIN, &g_mop.cancel_click))) return 0;
    // the list, after all it lies over: the backgrounds are drawn in the order made
    if (!(g_mop.shade = mop_flat(f, &index, MOP_G_SHADE, &g_mop.shade_click, 0))) return 0;
    if (!scr_pane_frame(f, &index, list, MOP_G_PANEL)) return 0;
    for (int s = 0; s < MOP_ITEMS; s++) {
        if (!(g_mop.item[s].button = mop_flat(f, &index, MOP_G_LIST, &g_mop.item[s].click, 0.5f))) return 0;
        if (!(g_mop.item[s].label = scr_label(f, &index, "", scr_body_font(), MOP_G_LIST))) return 0;
        scr_cut_in(g_mop.item[s].button, list);
        scr_cut_in(g_mop.item[s].label, list);
    }
    if (!scr_bar_make(f, &index, list, MOP_G_LIST)) return 0;
    void *esc = ui_event_own(g_mop_escape_vt, (void *)mop_on_escape), *up = ui_event_own(g_mop_update_vt, (void *)mop_on_update);
    if (!esc || !up) return 0;
    ui_form_add_press_hotkey(f, 0x01, esc);   // DIK_ESCAPE; the form takes our reference over (no release)
    ui_form_set_form_update_event(f, up);     // (it keeps a reference of its own)
    action_release(up);
    opts->covered = mop_drawing;
    g_mop.scroll = (struct scr_panes){ .form = f, .pane = g_mop.pane, .n = MOP_PANES, .moved = mop_moved };
    g_mop.form = f;
    if (g_log) log_locked("# map options: the screen made (form %p, %d controls)\n", (void *)f, index);
    return 1;
}

// asked for (mapgen.c g_mapgen_options_open): 0 not shown (no memory)
internal int mop_open(int n, int np, uint32_t seed, int setup, mapgen_options_done_fn done) {
    if (g_mop.answer) {   // asked already: a second click before the first is answered - or taken down by the game
        if (ui_current_form(ui_manager()) == g_mop.form) return 1;
        g_mop.answer = NULL;
        mop_taken(1);
    }
    if (!mop_make()) {
        if (g_log) log_locked("# map options: the screen NOT made (no memory)\n");
        return 0;
    }
    g_mop.answer = done;
    g_mop.n = n, g_mop.np = np, g_mop.setup = setup, g_mop.keep = 0;
    for (int i = 0; i < MOP_ROWS; i++) {
        g_mop.v[i] = *mop_set(i);
        g_mop.row[i].bad = 0;
        if (g_mop.row[i].box) mop_box_set(i);
    }
    mop_seed_set(seed);
    g_mop.pictured = 0, g_mop.side = 0;   // (its place renders the first)
    scr_pic_show(g_mop.pic, 0);
    scr_pane_set(&g_mop.pane[MOP_P_OPTS], 0);
    mop_judge();
    mop_flow();
    mop_look();
    mop_place_all();
    g_mop.enter_was = 1;   // (an Enter still down isn't OK's)
    g_mop.opened++;
    ui_form_show(g_mop.form);
    return 1;
}
internal void map_options_install(void) { g_mapgen_options_open = mop_open; }

// mapoptions [rows | set KEY VALUE | type KEY TEXT | open KEY | pick N | fold GROUP | scroll N | seed N | reseed | tick |
// ok | cancel]: without a word the setup screen's options button clicked (its event fired as a click fires it); then
// the screen's parts as clicks and typing use them, VALUE a choice's name - a test's way to it without the mouse
internal int mop_row_named(const char *key) {
    for (int i = 0; i < MOP_ROWS; i++)
        if (!strcmp(mop_setting(i)->key, key) || !strcmp(mop_setting(i)->key + 4, key)) return i;   // (map_land, or land)
    return -1;
}
internal void cmd_mapoptions(char *out, const char *args) {
    char what[16] = "", key[48] = "", val[64] = "";
    sscanf(args, "%15s %47s %63[^\n]", what, key, val);
    if (!what[0]) { cmd_mapbutton(out, args); return; }
    if (!g_mop.answer) { REPLY("error: the options' screen is not open\n"); return; }
    if (!strcmp(what, "rows")) {
        for (int i = 0; i < MOP_ROWS; i++) {
            char name[40];
            int k = mop_group_of(i);
            mop_value_name(i, g_mop.v[i], name, sizeof name);
            if (k >= 0 && MOP_FIRST + i == MOP_GROUP(k)->first) REPLY("[%s]%s\n", MOP_GROUP(k)->name, g_mop_fold[g_mop_group[k]] ? " folded" : "");
            REPLY("  %-22s %-14s%s%s%s%s%s\n", mop_setting(i)->key, name, mop_is_number(i) ? " box " : "", mop_is_number(i) ? g_mop.row[i].was : "",
                  g_mop.row[i].bad ? " BAD" : "", g_mop.row[i].idle ? " grey" : "", g_mop.row[i].y < 0 ? " hidden" : "");
        }
        REPLY("seed %u, %d tiles a side, %d players%s; preview %s %d px; scrolled %.1f of %.1f (%.1f shown)\n", g_mop.seed_now, g_mop.n, g_mop.np,
              g_mop.keep ? ", to play" : "", g_mop.working ? "being made" : g_mop.pictured ? "shown" : "none", g_mop.side,
              g_mop.pane[0].pos, g_mop.pane[0].total, g_mop.pane[0].shown);
        if (g_mop.list >= 0) REPLY("list of %s: %d lines, %.0f,%.0f .. %.0f,%.0f\n", mop_setting(g_mop.list)->key, g_mop.list_n, g_mop.rc[0], g_mop.rc[1], g_mop.rc[2], g_mop.rc[3]);
        return;
    }
    int row = mop_row_named(key);
    if (!strcmp(what, "open") && row >= 0) { mop_to_row(row); mop_list_open(row); REPLY(g_mop.list == row ? "ok: %d lines\n" : "error: not opened (%d)\n", g_mop.list_n); return; }
    if (!strcmp(what, "type") && row >= 0 && g_mop.row[row].box) { scr_type(g_mop.row[row].box, val); mop_typed(); REPLY("ok: %s\n", g_mop.row[row].bad ? "red" : "taken"); return; }
    if (!strcmp(what, "set") && row >= 0) {
        for (int k = 0, v; k < 1000; k++) {
            char text[SCR_TEXT], name[40];
            if (!mop_item(row, k, &v, text, sizeof text)) break;
            mop_value_name(row, v, name, sizeof name);
            if (strcmp(name, val)) continue;
            g_mop.list = row;
            mop_pick(k);
            REPLY("ok: %s %s\n", mop_setting(row)->key, name);
            return;
        }
        REPLY("error: no \"%s\" in the list of %s\n", val, mop_setting(row)->key);
        return;
    }
    if (!strcmp(what, "pick")) { mop_pick(atoi(key)); REPLY("ok\n"); return; }
    if (!strcmp(what, "fold")) {
        for (int k = 0; k < mop_groups(); k++)
            if (!strcmp(MOP_GROUP(k)->name, key)) { mop_on_button(g_mop.head[k].click, NULL, 0); REPLY("ok\n"); return; }
        REPLY("error: no group %s\n", key);
        return;
    }
    if (!strcmp(what, "scroll")) { scr_scroll(&g_mop.scroll, g_mop.list >= 0 ? MOP_P_LIST : MOP_P_OPTS, (float)atof(key) * g_mop.pane[g_mop.list >= 0].step, 0); REPLY("ok\n"); return; }
    if (!strcmp(what, "seed")) { scr_type(g_mop.seed, key); mop_typed(); REPLY("ok: seed %u\n", g_mop.seed_now); return; }
    if (!strcmp(what, "reseed")) { mop_on_button(g_mop.reseed_click, NULL, 0); REPLY("ok: seed %u\n", g_mop.seed_now); return; }
    if (!strcmp(what, "tick")) { mop_tick(); REPLY("ok: play this map %s\n", g_mop.keep ? "ticked" : "not ticked"); return; }
    if (!strcmp(what, "ok") || !strcmp(what, "cancel")) {
        mop_answer(what[0] == 'o');
        REPLY(g_mop.answer ? "error: refused, a choice can't be\n" : "ok: %s\n", what);
        return;
    }
    REPLY("error: mapoptions [rows | set KEY VALUE | type KEY TEXT | open KEY | pick N | fold GROUP | scroll N | seed N | reseed | tick | ok | cancel]\n");
}
