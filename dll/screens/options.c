// A SCREEN OF OPTIONS (the map options' parts, 2026-12-17; shared since 2026-12-19, when the game rules got a screen of
// the same kind): a section of ageofai.ini's keys, a row each - the label its key's word, the field its value -, under
// headings that fold, in a column that scrolls, a list over it for a row's values, OK and Cancel. What one screen has of
// its own (the map's preview and seed, the rules' presets) it adds itself, through its struct opt_def. The screens:
// map_options.c, rule_options.c. Words (language.eeai): a row's label is its key, a group's <prefix>_group_<name>, a
// choice's value <prefix>_v_<name>. A screen's rows may be its own instead, no keys of the file (struct opt_own: the
// terrain colour screen, terrain_colour.c): a choice each, its values and words the screen's, kept by its answered.
// OK keeps the choices - g_set, and the file: the player's ageofai.ini, a test's own ini ([autotest] overrides a row by
// its name; the test's ageofai.ini is the repository's shipped one, never written). Cancel and Escape change nothing:
// the screen's choices are its own (v) until OK.
#define OPT_ROWS 64       // a screen's rows at most
#define OPT_HEADS (SETTING_GROUP_N > 0 ? SETTING_GROUP_N : 1)
#define OPT_ITEMS 14      // the list's lines made: as many as it shows and one cut at each end
#define OPT_LIST_MAX 12   // ... shown at most, the rest by its scroll bar
// the layout, in the design's pixels (screen.c THE SCALE)
#define OPT_TOP 0.04f     // the panel's place at its largest: fractions of the window's height
#define OPT_BOTTOM 0.96f
#define OPT_WIDE 0.98f    // ... its width at most, of the window's
#define OPT_MARGIN 32     // the frame's corner ornaments 28 x 38 in it
#define OPT_HEAD_H 48     // the title: the column's top under it
#define OPT_VGAP 10       // rows of buttons apart
#define OPT_LABEL 0.4f    // a row's label: its part of the column
#define OPT_GROUP_GAP 8   // under a group's last row (a multiple of 8: screen.c THE PHASE)
// the form's groups: the mouse finds a control in the last of them first. The list lies over the options: a click
// beside it - on the shade, which is the whole window - closes it
enum { OPT_G_FRAMES, OPT_G_MAIN, OPT_G_SHADE, OPT_G_PANEL, OPT_G_LIST, OPT_GROUPS };
enum { OPT_P_OPTS, OPT_P_LIST, OPT_PANES };

// the panel l, t .. r, b, the options' column o0 .. o1 from ft to fb (the window's pixels)
struct opt_place { float l, r, t, b, o0, o1, ft, fb; };
// a number's own list of values, where its range is none to go through
struct opt_values { int row, n, v[12]; };
// A SCREEN'S OWN ROWS: choices that are no keys of ageofai.ini - no groups, nothing written to the file
struct opt_own {
    int rows;
    const char *const *names;   // a row's name: the log's and the pipe's; its label the word <prefix>_<name>
    int (*item)(int row, int k, int *v, char *text, int cap);   // its list's line k -> 1, its value and text; 0 past its end
    void (*init)(int *v);       // the rows' values as the screen opens
};
// WHAT A SCREEN IS: its keys and what it does itself; a function it has no use for NULL. Each is called with the screen
// in g_opt
struct opt_def {
    int first, last;                      // its keys (SETTING_..)
    const struct opt_own *own;            // ... or rows of its own
    const char *title, *prefix, *what;    // the title's word, its words' prefix, its name in the log
    const struct opt_values *values;
    int values_n;
    float label;                          // a row's label: its part of the column (0: OPT_LABEL)
    int (*hidden)(int row);               // not shown for the other choices
    int (*offered)(int row, int v);       // a choice's value in its list
    void (*judge)(void);                  // the rows' bad and idle by the choices
    void (*changed)(void);                // a choice was taken
    struct opt_place (*arrange)(void);
    int (*make)(ee_ui_form *f, int *index);   // its own parts: 0 no memory
    void (*look)(void);                   // ... in the look of now
    void (*place)(const struct opt_place *c);   // ... and OK and Cancel (opt_put_answers) in their places
    int (*clicked)(void *ev);             // a button of its own: 1
    void (*update)(void);                 // every frame while it is shown
    void (*closing)(void);                // answered, before the form goes down
    void (*log)(char *out, int cap);      // what OK's line in the log says after the choices
    void (*answered)(int ok);             // the choices are kept
    void (*listed)(int on);               // a row's list opened over the screen, closed
};
struct opt_screen {
    const struct opt_def *def;
    const struct scr_look *look;   // the one it is opened in
    int rows, open;                // open: asked, not answered yet
    ee_ui_form *form;
    struct scr_panel panel;   // the backdrop: black under the game's frame (the setup screen's options have it), over the editor its parchment
    ee_ui_control *title, *measure;
    struct {
        ee_ui_control *label, *field, *text, *box, *down;   // a choice's field with its text, a number's box to type in, the arrow
        ee_ui_control *tick[2];                             // ... an on/off row's has none of them: a box to tick, its two pictures
        void *field_click;
        char label_text[SCR_TEXT], value_text[SCR_TEXT], was[48];   // was: the box's text as last read
        float y;          // where it goes in the column (design pixels; -1: folded or hidden)
        uint8_t bad, idle;
    } row[OPT_ROWS];
    int group[OPT_HEADS], groups;     // the section's groups: k_setting_groups' index
    uint8_t fold[OPT_HEADS];          // ... folded: kept while the game runs
    struct { ee_ui_control *button, *label; void *click; char text[SCR_TEXT]; float y; } head[OPT_HEADS];
    float total;          // the rows' height (design pixels)
    // the list of a row's values
    ee_ui_control *shade;
    void *shade_click;
    struct { ee_ui_control *button, *label; void *click; char text[SCR_TEXT]; int k; } item[OPT_ITEMS];
    int list, list_n;     // the row it is open for (-1: closed), its lines
    float rc[4];          // ... its left, top, right, bottom
    ee_ui_control *ok, *cancel;
    void *ok_click, *cancel_click;
    uint32_t box_mode;    // a box's display mode shown
    int v[OPT_ROWS];      // the choices as they stand (a factor's in percent)
    int w, h;             // the window's size its controls were placed for
    int enter_was;        // Enter down at the last frame
    struct scr_pane pane[OPT_PANES];
    struct scr_panes scroll;
};
internal struct opt_screen *g_opt;   // the screen shown, or shown last (NULL: none yet)
internal void *g_opt_btn_vt[UI_EVENT_SLOTS], *g_opt_update_vt[UI_EVENT_SLOTS], *g_opt_escape_vt[UI_EVENT_SLOTS];
internal float k_opt_bad[3] = { 1, 0.38f, 0.32f };   // a choice that can't be
internal void opt_look(void) { scr_use(g_opt->look); }
internal int opt_up(void) { return g_opt && g_opt->open; }
// a row's value in its colour: one that can't be red, one that does nothing for the others grey
internal const float *opt_value_color(int row) { return g_opt->row[row].bad ? k_opt_bad : g_opt->row[row].idle ? g_scr_look->idle_value : g_scr_look->text; }

// THE GROUPS (the player 2026-11-28: "maybe time for some grouping ... elements of the same section should have no
// margin to each other"): a heading over the group's rows, its word <prefix>_group_<name>; a click folds the group to its
// heading and opens it again (the player 2026-11-29). The groups are dll_cs/settings/'s (the player 2026-11-29: "the
// setting app understands the settings cs sections automaticly, maybe the map window should do the same?"): a class in
// the section a group, its keys its rows (rows.h SETTING_GROUPS) - ageofai_config.exe shows the same ones
internal void opt_groups_find(void) {
    g_opt->groups = 0;
    for (int g = 0; g < SETTING_GROUP_N && !g_opt->def->own; g++)
        if (k_setting_groups[g].first >= g_opt->def->first && k_setting_groups[g].first <= g_opt->def->last) g_opt->group[g_opt->groups++] = g;
}
#define OPT_GROUP(k) (&k_setting_groups[g_opt->group[k]])
internal int opt_group_of(int row) {   // -1: none
    for (int k = 0; k < g_opt->groups; k++)
        if (g_opt->def->first + row >= OPT_GROUP(k)->first && g_opt->def->first + row <= OPT_GROUP(k)->last) return k;
    return -1;
}

// THE VALUES. A row is on or off (a box to tick, the whole row its button), a choice (its names) or a number (the
// starting resources' counts; the player 2026-12-05: "a dropbox that also acapts typing in? (and red text if the value
// cant be parsed)"): a box to type in, its list the row's range or one of its own
internal const struct setting_row *opt_setting(int row) { return &k_settings[g_opt->def->first + row]; }
internal int opt_is_flag(int row) { return !g_opt->def->own && opt_setting(row)->kind == SETK_FLAG; }
internal int opt_is_number(int row) { return !g_opt->def->own && opt_setting(row)->kind != SETK_CHOICE && !opt_is_flag(row); }
internal int opt_is_percent(int row) { return !g_opt->def->own && (opt_setting(row)->kind == SETK_FACTOR || opt_setting(row)->kind == SETK_SHARE); }
internal const char *opt_key(int row) { return g_opt->def->own ? g_opt->def->own->names[row] : opt_setting(row)->key; }   // (the pipe's, the rows')
internal const char *opt_short(int row) {   // a key without its prefix (map_land: land), for the log and the pipe
    const char *key = opt_key(row), *cut = g_opt->def->own ? NULL : strchr(key, '_');
    return cut ? cut + 1 : key;
}
internal const char *opt_label(int row) {   // its label's word
    char key[48];
    if (!g_opt->def->own) return word(opt_setting(row)->key);
    snprintf(key, sizeof key, "%s_%s", g_opt->def->prefix, opt_key(row));
    return word(key);
}
internal const char *opt_value_word(const char *name) {
    char key[48];
    snprintf(key, sizeof key, "%s_v_%s", g_opt->def->prefix, name);
    return word(key);
}
// a named value ([value_name]: the citizens' per_player) is the list's first line, by its word, and taken typed as the
// word or the name -> its word (*v the value), NULL none
internal const char *opt_named(int row, int *v) {
    const char *name = setting_value_name(opt_setting(row), v);
    return name ? opt_value_word(name) : NULL;
}
// a number whose range is too long to list has a list of its own (the player 2026-12-06: "reduce the citezen dropdown
// to 1,2,3,4,5,10,15,20 and allow manual number up to 100")
// - struct opt_def's values; a factor's is this one, within its range
internal const struct opt_values k_opt_percents = { -1, 12, { 10, 20, 30, 50, 75, 100, 125, 150, 200, 300, 500, 1000 } };
internal const struct opt_values *opt_values(int row) {
    for (int i = 0; i < g_opt->def->values_n; i++)
        if (g_opt->def->values[i].row == g_opt->def->first + row) return &g_opt->def->values[i];
    return opt_is_percent(row) ? &k_opt_percents : NULL;
}
internal void opt_number_text(int row, int v, char *t, int cap) { snprintf(t, (size_t)cap, opt_is_percent(row) ? "%d%%" : "%d", v); }
// the list's line k of a row -> 1, its value and text; 0 past its end
internal int opt_item(int row, int k, int *v, char *text, int cap) {
    if (g_opt->def->own) return g_opt->def->own->item(row, k, v, text, cap);
    const struct setting_row *r = opt_setting(row);
    if (opt_is_flag(row)) return 0;   // (no list)
    if (!opt_is_number(row)) {
        char name[40];
        setting_choice_name(r->choices, k, name, sizeof name);
        if (!name[0]) return 0;
        if (g_opt->def->offered && !g_opt->def->offered(row, k)) return 0;
        *v = k;
        os_strcpyn(text, opt_value_word(name), cap);
        return 1;
    }
    const char *named = opt_named(row, v);
    if (named && !k) { os_strcpyn(text, named, cap); return 1; }
    if (named) k--;
    const struct opt_values *own = opt_values(row);
    if (own) {
        int i = 0;
        while (i < own->n && (own->v[i] < r->a || own->v[i] > r->b || k--)) i++;
        if (i == own->n) return 0;
        *v = own->v[i];
    } else {
        if (k > r->b - r->a) return 0;
        *v = r->a + k;
    }
    opt_number_text(row, *v, text, cap);
    return 1;
}
internal void opt_value_text(int row, int v, char *t, int cap) {   // as its field shows it
    char name[40];
    int named;
    for (int k = 0, w; g_opt->def->own && k < 1000; k++) {   // (its line in the list)
        if (!opt_item(row, k, &w, t, cap)) { snprintf(t, (size_t)cap, "%d", v); return; }
        if (w == v) return;
    }
    if (opt_is_number(row)) {
        const char *w = opt_named(row, &named);
        if (w && v == named) os_strcpyn(t, w, cap);
        else opt_number_text(row, v, t, cap);
        return;
    }
    setting_choice_name(opt_setting(row)->choices, v, name, sizeof name);
    os_strcpyn(t, opt_value_word(name), cap);
}
internal void opt_value_name(int row, int v, char *name, int cap) {   // as the file has it (its own: the value)
    if (g_opt->def->own) snprintf(name, (size_t)cap, "%d", v);
    else if (opt_is_percent(row)) opt_number_text(row, v, name, cap);
    else if (opt_is_number(row) || opt_is_flag(row)) setting_text(opt_setting(row), (const uint8_t *)&v, name, cap);
    else setting_choice_name(opt_setting(row)->choices, v, name, cap);
}
internal int opt_parse(int row, const char *t, int *v) {   // a typed number -> 1, *v; 0 none in the row's range
    const struct setting_row *r = opt_setting(row);
    int named;
    const char *w = opt_named(row, &named);
    if (w && (!os_strcmpi(t, w) || !os_strcmpi(t, setting_value_name(r, NULL)))) { *v = named; return 1; }
    char *end;
    long n = strtol(t, &end, 10);
    while (*end == ' ') end++;
    if (end != t && *end == '%' && opt_is_percent(row)) end++;
    if (end == t || *end || ((n < r->a || n > r->b) && !(w && n == named))) return 0;
    *v = (int)n;
    return 1;
}

// a control hidden whatever it draws: its display mode off (a picture is drawn at its size, a box's text where it was:
// no rectangle takes them away)
internal void opt_show(ee_ui_control *c, int on, uint32_t mode) {
    if (c && ui_control_get_mode_now(c) != (on ? mode : 0)) ui_control_set_display_mode(c, on ? mode : 0);
}
// where the rows and the headings go (design pixels): a folded group's rows and a row hidden nowhere
internal void opt_flow(void) {
    float y = 0;
    for (int i = 0; i < g_opt->rows; i++) {
        int k = opt_group_of(i), folded = k >= 0 && g_opt->fold[k], last = k >= 0 && g_opt->def->first + i == OPT_GROUP(k)->last;
        if (k >= 0 && g_opt->def->first + i == OPT_GROUP(k)->first) g_opt->head[k].y = y, y += g_scr_look->row;
        int gone = folded || (g_opt->def->hidden && g_opt->def->hidden(i));
        g_opt->row[i].y = gone ? -1 : y;
        if (!gone) y += g_scr_look->row;
        if (last) y += OPT_GROUP_GAP;
    }
    g_opt->total = y;
}
internal float opt_column(void) {   // the column's height with every group open and every row shown (design pixels)
    return (float)(g_opt->rows + g_opt->groups) * g_scr_look->row + (float)g_opt->groups * OPT_GROUP_GAP;
}
// the options' rows placed where the column is scrolled to, their texts and colours
// a row's field in the middle of its height
internal float opt_field_top(float t) { return scr_whole(t + (scr_px(g_scr_look->high) - scr_px(SCR_FIELD_H)) / 2); }
internal float opt_field_left(const struct scr_pane *p) {   // ... and where it begins
    return scr_whole(p->x0 + (p->x1 - p->x0) * (g_opt->def->label > 0 ? g_opt->def->label : OPT_LABEL));
}
internal void opt_rows(void) {
    struct scr_pane *p = &g_opt->pane[OPT_P_OPTS];
    float x0 = p->x0, x1 = p->x1, fx = opt_field_left(p), bh = scr_px(g_scr_look->high);
    p->total = scr_px(g_opt->total);
    scr_pane_clamp(p);
    float off = scr_pane_off(p), h = scr_pic_px(SCR_PIC_DROP), pad = scr_px(6);   // (h: a field's height, its arrow's side)
    ee_font *body = scr_body_font();
    for (int k = 0; k < g_opt->groups; k++) {
        float t = p->top + scr_px(g_opt->head[k].y) - off;
        if (!scr_pane_shows(p, t, t + bh)) { scr_hide(g_opt->head[k].button); scr_hide(g_opt->head[k].label); continue; }
        char key[64], s[SCR_TEXT];
        snprintf(key, sizeof key, "%s_group_%s", g_opt->def->prefix, OPT_GROUP(k)->name);
        snprintf(s, sizeof s, "%s  %s", g_opt->fold[k] ? "+" : "\x96", word(key));
        scr_set(g_opt->head[k].label, g_opt->head[k].text, s);
        scr_put(g_opt->head[k].button, x0, t, x1, t + bh, NULL);
        scr_put(g_opt->head[k].label, x0 + pad, t, fx, t + bh, scr_head_font());
    }
    for (int i = 0; i < g_opt->rows; i++) {
        float t = p->top + scr_px(g_opt->row[i].y) - off;
        int in = g_opt->row[i].y >= 0 && scr_pane_shows(p, t, t + bh), idle = g_opt->row[i].idle, number = opt_is_number(i), flag = opt_is_flag(i);
        opt_show(g_opt->row[i].box, in, g_opt->box_mode);
        scr_pic_show(g_opt->row[i].down, in && !idle);
        for (int k = 0; k < 2; k++) scr_pic_show(g_opt->row[i].tick[k], in && k == (g_opt->v[i] != 0));
        if (!in) {
            scr_hide(g_opt->row[i].label); scr_hide(g_opt->row[i].field); scr_hide(g_opt->row[i].text);
            scr_hide(g_opt->row[i].down); scr_hide(g_opt->row[i].box);
            for (int k = 0; k < 2; k++) scr_hide(g_opt->row[i].tick[k]);
            continue;
        }
        char s[SCR_TEXT];
        scr_fit(g_opt->measure, s, opt_label(i), fx - x0 - 2 * pad);
        scr_set(g_opt->row[i].label, g_opt->row[i].label_text, s);
        scr_put(g_opt->row[i].label, x0 + pad, t, fx - pad, t + bh, body);
        scr_label_color(g_opt->row[i].label, idle ? g_scr_look->idle : g_scr_look->text);
        // the field (a label's or a box's border: sunken) up to its arrow, an idle one without an arrow; over them, not
        // seen, the button that opens the list - a number's over its arrow alone
        float ft = opt_field_top(t), ax = scr_whole(x1) - h, fr = idle ? scr_whole(x1) : ax;
        if (flag) {   // the box where the others' fields begin
            float side = scr_pic_px(SCR_PIC_TICK_OFF);
            scr_put(g_opt->row[i].field, x0, t, x1, t + bh, NULL);
            for (int k = 0; k < 2; k++) scr_put(g_opt->row[i].tick[k], fx, ft, fx + side, ft + side, NULL);
            continue;
        }
        scr_put(g_opt->row[i].field, number ? ax : fx, ft, x1, ft + h, NULL);
        if (number) scr_put_edit(g_opt->row[i].box, fx, ft, fr, ft + h);
        else {
            char full[SCR_TEXT];
            opt_value_text(i, g_opt->v[i], full, sizeof full);
            scr_fit(g_opt->measure, s, full, fr - fx - 2 * pad);
            scr_set(g_opt->row[i].text, g_opt->row[i].value_text, s);
            ui_control_set_border(g_opt->row[i].text, scr_bevel());   // (before its place: its text goes inside the border)
            scr_put(g_opt->row[i].text, fx, ft, fr, ft + h, body);
            scr_label_color(g_opt->row[i].text, opt_value_color(i));
        }
        scr_put(g_opt->row[i].down, ax, ft, ax + h, ft + h, NULL);
    }
    scr_pane_bar(p);
}

// THE LIST of a row's values, over the options: under the row's field, or above it where there is more room, at most
// OPT_LIST_MAX lines of it - a longer one scrolls. The one chosen marked; a click on another takes it, one beside the
// list or Escape closes it
internal void opt_list_place(void) {   // its lines where it is scrolled to
    struct scr_pane *p = &g_opt->pane[OPT_P_LIST];
    float ih = scr_px(g_scr_look->line), off;
    scr_pane_clamp(p);
    off = scr_pane_off(p);
    int first = (int)(off / ih), row = g_opt->list;
    for (int s = 0; s < OPT_ITEMS; s++) g_opt->item[s].k = -1;
    for (int k = first; k < g_opt->list_n && k < first + OPT_ITEMS; k++) {
        int s = k % OPT_ITEMS, v = 0;
        float t = p->top + (float)k * ih - off;
        char text[SCR_TEXT], fit[SCR_TEXT];
        if (!scr_pane_shows(p, t, t + ih) || !opt_item(row, k, &v, text, sizeof text)) continue;
        g_opt->item[s].k = k;
        scr_fit(g_opt->measure, fit, text, p->x1 - p->x0 - scr_px(8));
        scr_set(g_opt->item[s].label, g_opt->item[s].text, fit);
        scr_put(g_opt->item[s].button, p->x0, t, p->x1, t + ih, NULL);
        scr_put(g_opt->item[s].label, p->x0 + scr_px(4), t, p->x1 - scr_px(4), t + ih, scr_body_font());
        float other[3] = { 0, 0, 0 };
        ui_control_set_bg_color(g_opt->item[s].button, v == g_opt->v[row] && !g_opt->row[row].bad ? (float *)g_scr_look->chosen : other);
        scr_label_color(g_opt->item[s].label, g_scr_look->text);
    }
    for (int s = 0; s < OPT_ITEMS; s++)
        if (g_opt->item[s].k < 0) { scr_hide(g_opt->item[s].button); scr_hide(g_opt->item[s].label); }
    scr_pane_bar(p);
}
internal void opt_list_show(int on) {
    for (unsigned g = OPT_G_SHADE; g <= OPT_G_LIST; g++) ui_form_group_hide(g_opt->form, g, !on);
    g_opt->pane[OPT_P_LIST].off = !on;
    g_opt->pane[OPT_P_OPTS].off = on;   // (the options don't scroll under it)
    if (g_opt->def->listed) g_opt->def->listed(on);   // (its own texts under it: the texts are drawn after the backgrounds)
}
internal void opt_list_close(void) {
    g_opt->list = -1;
    opt_list_show(0);
}
internal void opt_list_open(int row) {
    if (row < 0 || row >= g_opt->rows || g_opt->row[row].y < 0 || g_opt->row[row].idle) return;
    struct scr_pane *o = &g_opt->pane[OPT_P_OPTS], *p = &g_opt->pane[OPT_P_LIST];
    int n = 0, at = 0, v;
    char text[SCR_TEXT];
    while (n < 1000 && opt_item(row, n, &v, text, sizeof text)) { if (v == g_opt->v[row]) at = n; n++; }
    if (!n) return;
    struct opt_place c = g_opt->def->arrange();
    float pad = scr_px(SCR_PAD), ih = scr_px(g_scr_look->line), h = scr_pic_px(SCR_PIC_DROP);
    float x0 = opt_field_left(o), x1 = o->x1, t = opt_field_top(o->top + scr_px(g_opt->row[row].y) - scr_pane_off(o)), b = t + h;
    float over = t - c.ft, under = c.b - scr_px(8) - b;
    float want = (float)(n < OPT_LIST_MAX ? n : OPT_LIST_MAX) * ih + 2 * pad;
    int up = want > under && over > under;
    float room = up ? over : under, high = want < room ? want : room;
    g_opt->rc[0] = x0, g_opt->rc[1] = up ? t - high : b, g_opt->rc[2] = x1, g_opt->rc[3] = up ? t : b + high;
    p->x0 = x0 + pad, p->top = g_opt->rc[1] + pad, p->bottom = g_opt->rc[3] - pad;
    p->shown = p->bottom - p->top, p->total = (float)n * ih, p->step = ih;
    p->x1 = x1 - pad - (p->total > p->shown + scr_px(0.5f) ? scr_px(SCR_BAR_W + 4) : 0);
    scr_pane_set(p, ((float)at + 0.5f) * ih - p->shown / 2);   // (the one chosen in its middle, as far as it goes)
    g_opt->list = row, g_opt->list_n = n;
    scr_put(g_opt->shade, 0, 0, (float)g_opt->w, (float)g_opt->h, NULL);
    scr_frame_put(p, g_opt->rc[0], g_opt->rc[1], g_opt->rc[2], g_opt->rc[3]);
    opt_list_show(1);
    opt_list_place();
}
// an option's control under the open list: cut at the list's edge, or not drawn (the texts are drawn after the
// backgrounds, they would stand in the list). A heading's bar, wider than the list, is drawn whole: the list's ground
// covers its part
internal int opt_drawing(const ee_ui_control *c) {   // (the column's covered: called right before c is drawn)
    for (int i = 0; i < g_opt->rows; i++) {   // a box's text in its colour: set earlier it was white again by its drawing
        if (g_opt->row[i].box != c) continue;
        ee_text *t = ui_edit_box_get_text((const ui_edit_box *)c);
        if (t) text_set_fg_color(t, (float *)opt_value_color(i));
    }
    const float *rc = g_opt->rc;
    if (g_opt->list < 0) return 0;
    float top = ui_control_get_top(c), bottom = ui_control_get_bottom(c), left = ui_control_get_left(c), right = ui_control_get_right(c);
    if (left < rc[0] - 1 || right > rc[2] + 1 || right <= left || bottom <= rc[1] || top >= rc[3]) return 0;
    if (top >= rc[1] - 1 && bottom <= rc[3] + 1) return 1;
    float *cut = g_ui_clip.rc;   // (left, top, right, bottom: the column's, set just before)
    if (top < rc[1]) ui_clip_set(cut[0], cut[1], cut[2], rc[1] < cut[3] ? rc[1] : cut[3]);
    else ui_clip_set(cut[0], rc[3] > cut[1] ? rc[3] : cut[1], cut[2], cut[3]);
    return 0;
}

// every part in the look of now
internal void opt_look_all(void) {
    scr_look_pane(&g_opt->pane[OPT_P_OPTS], 0);
    scr_look_pane(&g_opt->pane[OPT_P_LIST], 1);
    scr_look_title(g_opt->title);
    for (int k = 0; k < g_opt->groups; k++) scr_look_bar(g_opt->head[k].button, g_opt->head[k].label);
    for (int i = 0; i < g_opt->rows; i++) scr_look_field(g_opt->row[i].text), scr_look_edit(g_opt->row[i].box);
    scr_look_button(g_opt->ok), scr_look_button(g_opt->cancel);
    if (g_opt->def->look) g_opt->def->look();
}
// OK and Cancel side by side from x0 to x1, y their top
internal void opt_put_answers(float x0, float x1, float y) {
    float mid = scr_whole((x0 + x1) / 2), gap = scr_px(8), bh = scr_px(g_scr_look->high);
    scr_put_button(g_opt->ok, x0, y, mid - gap / 2, y + bh, scr_btn_font());
    scr_put_button(g_opt->cancel, mid + gap / 2, y, x1, y + bh, scr_btn_font());
}
// everything placed for the window's size
internal void opt_place_all(void) {
    ee_window *win = game_window();
    g_opt->w = window_get_width(win), g_opt->h = window_get_height(win);
    ui_form_set_design_size(g_opt->form, g_opt->w, g_opt->h);
    scr_pics_scale();
    opt_list_close();
    opt_look_all();
    struct opt_place c = g_opt->def->arrange();
    float pad = scr_px(SCR_PAD), m = scr_px(OPT_MARGIN);
    scr_panel_put(&g_opt->panel, c.l, c.t, c.r, c.b);
    scr_cover(g_opt->form, c.l, c.t, c.r, c.b);   // (the list's shade past it, see-through, still takes the clicks)
    scr_put(g_opt->title, c.l + m, c.t + scr_px(16), c.r - m, c.t + scr_px(16 + 40), scr_title_font());
    struct scr_pane *p = &g_opt->pane[OPT_P_OPTS];
    scr_frame_put(p, c.o0, c.ft, c.o1, c.fb);
    p->x0 = c.o0 + pad, p->top = c.ft + pad, p->bottom = c.fb - pad;
    p->shown = p->bottom - p->top, p->step = scr_px(g_scr_look->row);
    p->x1 = c.o1 - pad - (scr_px(opt_column()) > p->shown + scr_px(0.5f) ? scr_px(SCR_BAR_W + 4) : 0);   // (room for its bar where it can scroll)
    opt_rows();
    g_opt->def->place(&c);
}

// a choice taken: what follows of it (grey rows, the custom start's)
internal void opt_changed(void) {
    if (g_opt->def->judge) g_opt->def->judge();
    opt_flow();
    opt_rows();
    if (g_opt->def->changed) g_opt->def->changed();
}
internal void opt_box_set(int row) {   // a number's box as its value is
    char t[48];
    opt_value_text(row, g_opt->v[row], t, sizeof t);
    scr_type(g_opt->row[row].box, t);
    os_strcpyn(g_opt->row[row].was, t, sizeof g_opt->row[row].was);
    g_opt->row[row].bad = 0;
}
internal void opt_tick(int row) {   // an on/off row clicked
    if (g_opt->row[row].idle) return;
    g_opt->v[row] = !g_opt->v[row];
    opt_changed();
}
internal void opt_pick(int k) {   // the open list's line k
    int row = g_opt->list, v;
    char text[SCR_TEXT];
    if (row < 0 || !opt_item(row, k, &v, text, sizeof text)) return;
    opt_list_close();
    int same = g_opt->v[row] == v && !g_opt->row[row].bad;
    g_opt->v[row] = v;
    if (opt_is_number(row)) opt_box_set(row);
    if (!same) opt_changed();
}

// what was typed since the last frame: a number's row - red while it is none in the row's range, the last good one kept
internal void opt_typed(void) {
    for (int i = 0; i < g_opt->rows; i++) {
        if (!g_opt->row[i].box) continue;
        const char *t = edit_text(g_opt->row[i].box);
        if (!t || !strcmp(t, g_opt->row[i].was)) continue;
        os_strcpyn(g_opt->row[i].was, t, sizeof g_opt->row[i].was);
        int v = g_opt->v[i], good = opt_parse(i, t, &v);
        g_opt->row[i].bad = !good;
        if (good && v != g_opt->v[i]) { g_opt->v[i] = v; opt_changed(); }
        else opt_rows();
    }
}
// the column scrolled so that a row shows; its group opened if it is folded
internal void opt_to_row(int row) {
    struct scr_pane *p = &g_opt->pane[OPT_P_OPTS];
    int k = opt_group_of(row);
    if (k >= 0 && g_opt->fold[k]) { g_opt->fold[k] = 0; opt_flow(); }
    float y = scr_px(g_opt->row[row].y), h = scr_px(g_scr_look->high);
    if (y < p->pos) scr_pane_set(p, y);
    else if (y + h > p->pos + p->shown) scr_pane_set(p, y + h - p->shown);
    opt_rows();
}
// the choices into the file: the player's ageofai.ini (the section), a test's own ini [autotest]
internal void opt_keep(void) {
    for (int i = 0; i < g_opt->rows && !g_opt->def->own; i++) {
        char name[40];
        opt_value_name(i, g_opt->v[i], name, sizeof name);
        os_ini_set(g_autotest ? "autotest" : opt_setting(i)->sec, opt_setting(i)->key, name, g_autotest ? g_ini : g_aimod_ini);
    }
}
// answered: the screen down when it is the top one, who asked told. OK is refused while a choice can't be: its row is
// shown
internal void opt_answer(int ok) {
    const struct opt_def *d = g_opt->def;
    if (!g_opt->open) return;
    if (ok)
        for (int i = 0; i < g_opt->rows; i++)
            if (g_opt->row[i].bad && !(d->hidden && d->hidden(i))) { opt_list_close(); opt_to_row(i); return; }
    g_opt->open = 0;
    opt_list_close();
    if (d->closing) d->closing();
    if (ui_current_form(ui_manager()) == g_opt->form) ui_form_hide_top();
    if (ok) {
        for (int i = 0; i < g_opt->rows && !d->own; i++) setting_whole_set(d->first + i, g_opt->v[i]);
        opt_keep();
    }
    if (g_log) {
        char line[1600];
        int at = snprintf(line, sizeof line, "# %s: the options' screen: %s", d->what, ok ? "OK -" : "cancel");
        for (int i = 0; ok && i < g_opt->rows && at > 0 && at < (int)sizeof line - 60; i++) {
            char name[40];
            opt_value_name(i, g_opt->v[i], name, sizeof name);
            at += snprintf(line + at, sizeof line - (size_t)at, " %s %s", opt_short(i), name);
        }
        if (ok && d->log && at > 0 && at < (int)sizeof line - 40) d->log(line + at, (int)sizeof line - at);
        log_locked("%s\n", line);
    }
    if (d->answered) d->answered(ok);
}

internal uint32_t __thiscall opt_on_button(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)form; (void)arg;
    if (!opt_up()) return 0;
    if (ev == g_opt->shade_click) { opt_list_close(); return 0; }
    for (int s = 0; s < OPT_ITEMS; s++)
        if (ev == g_opt->item[s].click) { if (g_opt->item[s].k >= 0) opt_pick(g_opt->item[s].k); return 0; }
    if (ev == g_opt->ok_click || ev == g_opt->cancel_click) { opt_answer(ev == g_opt->ok_click); return 0; }
    if (g_opt->def->clicked && g_opt->def->clicked(ev)) return 0;
    for (int k = 0; k < g_opt->groups; k++)
        if (ev == g_opt->head[k].click) {
            g_opt->fold[k] ^= 1;
            opt_flow();
            opt_rows();
            return 0;
        }
    for (int i = 0; i < g_opt->rows; i++)
        if (ev == g_opt->row[i].field_click) { if (opt_is_flag(i)) opt_tick(i); else opt_list_open(i); return 0; }
    return 0;
}
// Escape: the list closed while it is open, else Cancel
internal uint32_t __thiscall opt_on_escape(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    if (!opt_up()) return 0;
    if (g_opt->list >= 0) opt_list_close();
    else opt_answer(0);
    return 0;
}
internal void opt_moved(int k) {
    if (k == OPT_P_OPTS) opt_rows();
    else opt_list_place();
}
// what is under the mouse lit up: a field's text, a heading's, a line of the list
internal void opt_hover(void) {
    const ee_ui_form *f = g_opt->form;
    const struct scr_pane *p = &g_opt->pane[g_opt->list >= 0 ? OPT_P_LIST : OPT_P_OPTS];
    float y = ui_form_get_mouse_y(f);
    int in = y >= scr_pane_cut_top(p) && y <= scr_pane_cut_bottom(p);
    if (g_opt->list >= 0) {
        for (int s = 0; s < OPT_ITEMS; s++) {
            if (g_opt->item[s].k < 0) continue;
            int on = in && ui_control_under_mouse(g_opt->item[s].button, f);
            scr_label_color(g_opt->item[s].label, on ? g_scr_look->focus : g_scr_look->text);
        }
        return;
    }
    for (int i = 0; i < g_opt->rows; i++) {
        ee_ui_control *lit = opt_is_flag(i) ? g_opt->row[i].label : g_opt->row[i].text;
        if (g_opt->row[i].y < 0 || !lit || g_opt->row[i].idle || g_opt->row[i].bad) continue;
        int on = in && ui_control_under_mouse(g_opt->row[i].field, f);
        scr_label_color(lit, on ? g_scr_look->focus : g_scr_look->text);
    }
    for (int k = 0; k < g_opt->groups; k++) {
        int on = in && ui_control_under_mouse(g_opt->head[k].button, f);
        scr_label_color(g_opt->head[k].label, on ? g_scr_look->focus : g_scr_look->text);
    }
}
// the whole screen drawn anew: the menus draw only what changed, over the last picture - a row scrolled away stayed
// under the next, and a backdrop that can be seen through would show it (in a game the world is drawn under the
// interface each frame). The backdrop is a background, drawn before the controls: the frame's corners lie under them
internal void opt_redraw(void) {
    ui_panel_redraw(g_opt->panel.back, g_opt->form, scr_scale());
    for (unsigned i = 0, n = ui_form_control_count(g_opt->form); i < n; i++) {
        ee_ui_control *c = ui_form_control_at(g_opt->form, i);
        if (c) ui_control_set_dirty(c, 1);
    }
}
// every frame while it is shown: what was typed, the mouse on the columns, what the screen does itself, Enter as OK
internal uint32_t __thiscall opt_on_update(void *ev, ee_ui_form *form, uint32_t arg) {
    (void)ev; (void)form; (void)arg;
    if (!opt_up()) return 0;
    opt_look();
    ee_window *win = game_window();
    if ((int)window_get_width(win) != g_opt->w || (int)window_get_height(win) != g_opt->h) opt_place_all();
    opt_typed();
    scr_mouse(&g_opt->scroll);
    scr_glide(&g_opt->scroll);
    opt_hover();
    if (g_opt->def->update) g_opt->def->update();
    int enter = ui_enter_key_pressed(), pressed = enter && !g_opt->enter_was;
    g_opt->enter_was = enter;
    opt_redraw();
    if (pressed) { if (g_opt->list >= 0) opt_list_close(); else opt_answer(1); }
    return 0;
}

internal ee_ui_control *opt_button(ee_ui_form *f, int *index, const char *text, unsigned group, void **click) {
    return scr_button(f, index, text, scr_btn_font(), group, g_opt_btn_vt, (void *)opt_on_button, click, NULL);
}
internal ee_ui_control *opt_flat(ee_ui_form *f, int *index, unsigned group, void **click, float dark) {   // a button without text or bevel
    ee_ui_control *b = opt_button(f, index, "", group, click);
    if (!b) return NULL;
    ui_control_set_border(b, 0);
    ui_control_set_bg_opacity(b, dark);
    return b;
}
internal int opt_make_rows(ee_ui_form *f, int *index) {
    struct scr_pane *p = &g_opt->pane[OPT_P_OPTS];
    int cut = 1;
    for (int k = 0; k < g_opt->groups; k++) {   // (a button before the label over it: the mouse finds the first made)
        if (!(g_opt->head[k].button = opt_flat(f, index, OPT_G_MAIN, &g_opt->head[k].click, 1))) return 0;
        if (!(g_opt->head[k].label = scr_label(f, index, "", scr_head_font(), OPT_G_MAIN))) return 0;
        cut &= scr_cut_in(g_opt->head[k].button, p) & scr_cut_in(g_opt->head[k].label, p);
    }
    for (int i = 0; i < g_opt->rows; i++) {
        // (the button first: an on/off row's lies under its label, the mouse finds the first made)
        if (!(g_opt->row[i].field = opt_flat(f, index, OPT_G_MAIN, &g_opt->row[i].field_click, 0))) return 0;
        if (!(g_opt->row[i].label = scr_label(f, index, "", scr_body_font(), OPT_G_MAIN))) return 0;
        cut &= scr_cut_in(g_opt->row[i].label, p) & scr_cut_in(g_opt->row[i].field, p);
        if (opt_is_flag(i)) {
            for (int k = 0; k < 2; k++) {
                if (!(g_opt->row[i].tick[k] = scr_pic_button(f, index, g_scr.pic[k ? SCR_PIC_TICK_ON : SCR_PIC_TICK_OFF], NULL, OPT_G_MAIN))) return 0;
                cut &= scr_cut_in(g_opt->row[i].tick[k], p);
            }
            continue;
        }
        if (opt_is_number(i)) {
            if (!(g_opt->row[i].box = scr_edit(f, index, 40, OPT_G_MAIN))) return 0;
            g_opt->box_mode = ui_control_get_mode_now(g_opt->row[i].box);
        } else if (!(g_opt->row[i].text = scr_label(f, index, "", scr_body_font(), OPT_G_MAIN))) return 0;
        // (its arrow: a picture over the field, a click on it the field's, which the mouse finds first)
        if (!(g_opt->row[i].down = scr_pic_button(f, index, g_scr.pic[SCR_PIC_DROP], NULL, OPT_G_MAIN))) return 0;
        cut &= scr_cut_in(g_opt->row[i].down, p) & scr_cut_in(g_opt->row[i].box, p) & scr_cut_in(g_opt->row[i].text, p);
    }
    if (!cut && g_log) log_locked("# options: not every row is cut at the column's edges (no room for another vtable)\n");
    return 1;
}
// the form made (once): 0 no memory
internal int opt_make(void) {
    if (g_opt->form) return 1;
    ee_ui_form *f = ui_form_new(0, 4 * g_opt->rows + 2 * OPT_HEADS + 2 * OPT_ITEMS + 40, OPT_GROUPS);
    if (!f || !scr_pics_make(f)) return 0;
    // its place the panel's (opt_place_all): never the whole window - a form the top one covers as it opens is closed,
    // its controls freed (UIManager::RemoveClippedForms), and built anew after it without what the game sets in them
    // once it has opened it (the setup screen had no lists, ticks and players left, the player 2026-12-17); nor do
    // the texts of a form below get drawn where a form above lies
    int index = 0;
    for (unsigned g = OPT_G_MAIN; g < OPT_GROUPS; g++) ui_form_group_hide(f, g, g != OPT_G_MAIN);   // (a form made shows only its group 0)
    struct scr_pane *opts = &g_opt->pane[OPT_P_OPTS], *list = &g_opt->pane[OPT_P_LIST];
    if (!scr_panel_make(f, &index, &g_opt->panel, OPT_G_FRAMES)) return 0;   // (opaque: opt_redraw)
    if (!scr_pane_frame(f, &index, opts, OPT_G_FRAMES)) return 0;
    if (!(g_opt->measure = scr_label(f, &index, "", scr_body_font(), OPT_G_FRAMES))) return 0;
    if (!(g_opt->title = scr_label(f, &index, word(g_opt->def->title), scr_title_font(), OPT_G_MAIN))) return 0;
    if (!opt_make_rows(f, &index) || !scr_bar_make(f, &index, opts, OPT_G_MAIN)) return 0;
    if (!g_opt->def->make(f, &index)) return 0;
    if (!(g_opt->ok = opt_button(f, &index, word("ok"), OPT_G_MAIN, &g_opt->ok_click))) return 0;
    if (!(g_opt->cancel = opt_button(f, &index, word("cancel"), OPT_G_MAIN, &g_opt->cancel_click))) return 0;
    // the list, after all it lies over: the backgrounds are drawn in the order made
    if (!(g_opt->shade = opt_flat(f, &index, OPT_G_SHADE, &g_opt->shade_click, 0))) return 0;
    if (!scr_pane_frame(f, &index, list, OPT_G_PANEL)) return 0;
    for (int s = 0; s < OPT_ITEMS; s++) {
        if (!(g_opt->item[s].button = opt_flat(f, &index, OPT_G_LIST, &g_opt->item[s].click, 0.5f))) return 0;
        if (!(g_opt->item[s].label = scr_label(f, &index, "", scr_body_font(), OPT_G_LIST))) return 0;
        scr_cut_in(g_opt->item[s].button, list);
        scr_cut_in(g_opt->item[s].label, list);
    }
    if (!scr_bar_make(f, &index, list, OPT_G_LIST)) return 0;
    void *esc = ui_event_own(g_opt_escape_vt, (void *)opt_on_escape), *up = ui_event_own(g_opt_update_vt, (void *)opt_on_update);
    if (!esc || !up) return 0;
    ui_form_add_press_hotkey(f, 0x01, esc);   // DIK_ESCAPE; the form takes our reference over (no release)
    ui_form_set_form_update_event(f, up);     // (it keeps a reference of its own)
    action_release(up);
    opts->covered = opt_drawing;
    g_opt->scroll = (struct scr_panes){ .form = f, .pane = g_opt->pane, .n = OPT_PANES, .moved = opt_moved };
    g_opt->form = f;
    if (g_log) log_locked("# %s: the options' screen made (form %p, %d controls)\n", g_opt->def->what, (void *)f, index);
    return 1;
}

// the screen o asked for: what it has of its own is set already. 2 open already (a second click before the first is
// answered), 0 not shown (no memory)
internal int opt_is_open(const struct opt_screen *o) { return o->open && ui_current_form(ui_manager()) == o->form; }
internal int opt_open(struct opt_screen *o, const struct opt_def *def, const struct scr_look *look) {
    if (opt_up() && opt_is_open(g_opt)) return 2;
    if (opt_up()) {   // taken down by the game unanswered
        g_opt->open = 0;
        if (g_opt->def->closing) g_opt->def->closing();
    }
    g_opt = o;
    o->def = def, o->look = look, o->rows = def->own ? def->own->rows : def->last - def->first + 1;
    if (o->rows > OPT_ROWS) return 0;
    opt_groups_find();
    opt_look();
    if (!opt_make()) {
        if (g_log) log_locked("# %s: the options' screen NOT made (no memory)\n", def->what);
        return 0;
    }
    o->open = 1;
    if (def->own) def->own->init(o->v);
    for (int i = 0; i < o->rows; i++) {
        if (!def->own) o->v[i] = setting_whole(def->first + i);
        o->row[i].bad = 0;
        if (o->row[i].box) opt_box_set(i);
    }
    scr_pane_set(&o->pane[OPT_P_OPTS], 0);
    if (def->judge) def->judge();
    opt_flow();
    opt_place_all();
    o->enter_was = 1;   // (an Enter still down isn't OK's)
    ui_form_show(o->form);
    return 1;
}

// the pipe's way to the screen's parts, as clicks and typing use them - a test's without the mouse: rows | set KEY VALUE
// (a choice's name, 0 or 1) | type KEY TEXT | open KEY | pick N | fold GROUP | scroll N | ok | cancel. 1: one of them
internal int opt_row_named(const char *key) {
    for (int i = 0; i < g_opt->rows; i++)
        if (!strcmp(opt_key(i), key) || !strcmp(opt_short(i), key)) return i;   // (map_land, or land)
    return -1;
}
internal int opt_cmd(char *out, const char *what, const char *key, const char *val) {
    if (!strcmp(what, "rows")) {
        for (int i = 0; i < g_opt->rows; i++) {
            char name[40];
            int k = opt_group_of(i);
            opt_value_name(i, g_opt->v[i], name, sizeof name);
            if (k >= 0 && g_opt->def->first + i == OPT_GROUP(k)->first) REPLY("[%s]%s\n", OPT_GROUP(k)->name, g_opt->fold[k] ? " folded" : "");
            REPLY("  %-22s %-14s%s%s%s%s%s\n", opt_key(i), name, opt_is_number(i) ? " box " : "", opt_is_number(i) ? g_opt->row[i].was : "",
                  g_opt->row[i].bad ? " BAD" : "", g_opt->row[i].idle ? " grey" : "", g_opt->row[i].y < 0 ? " hidden" : "");
        }
        REPLY("scrolled %.1f of %.1f (%.1f shown)\n", g_opt->pane[0].pos, g_opt->pane[0].total, g_opt->pane[0].shown);
        if (g_opt->list >= 0) REPLY("list of %s: %d lines, %.0f,%.0f .. %.0f,%.0f\n", opt_key(g_opt->list), g_opt->list_n, g_opt->rc[0], g_opt->rc[1], g_opt->rc[2], g_opt->rc[3]);
        return 1;
    }
    int row = opt_row_named(key);
    if (row >= 0 && opt_is_flag(row) && (!strcmp(what, "open") || !strcmp(what, "set"))) {   // (a click on it, or the value asked for)
        opt_to_row(row);
        if (what[0] == 'o' || (atoi(val) != 0) != (g_opt->v[row] != 0)) opt_on_button(g_opt->row[row].field_click, g_opt->form, 0);
        REPLY("ok: %s %d\n", opt_key(row), g_opt->v[row]);
        return 1;
    }
    if (!strcmp(what, "open") && row >= 0) { opt_to_row(row); opt_list_open(row); REPLY(g_opt->list == row ? "ok: %d lines\n" : "error: not opened (%d)\n", g_opt->list_n); return 1; }
    if (!strcmp(what, "type") && row >= 0 && g_opt->row[row].box) { scr_type(g_opt->row[row].box, val); opt_typed(); REPLY("ok: %s\n", g_opt->row[row].bad ? "red" : "taken"); return 1; }
    if (!strcmp(what, "set") && row >= 0) {
        for (int k = 0, v; k < 1000; k++) {
            char text[SCR_TEXT], name[40];
            if (!opt_item(row, k, &v, text, sizeof text)) break;
            opt_value_name(row, v, name, sizeof name);
            if (strcmp(name, val)) continue;
            g_opt->list = row;
            opt_pick(k);
            REPLY("ok: %s %s\n", opt_key(row), name);
            return 1;
        }
        REPLY("error: no \"%s\" in the list of %s\n", val, opt_key(row));
        return 1;
    }
    if (!strcmp(what, "pick")) { opt_pick(atoi(key)); REPLY("ok\n"); return 1; }
    if (!strcmp(what, "fold")) {
        for (int k = 0; k < g_opt->groups; k++)
            if (!strcmp(OPT_GROUP(k)->name, key)) { opt_on_button(g_opt->head[k].click, g_opt->form, 0); REPLY("ok\n"); return 1; }
        REPLY("error: no group %s\n", key);
        return 1;
    }
    if (!strcmp(what, "scroll")) { scr_scroll(&g_opt->scroll, g_opt->list >= 0 ? OPT_P_LIST : OPT_P_OPTS, (float)atof(key) * g_opt->pane[g_opt->list >= 0].step, 0); REPLY("ok\n"); return 1; }
    if (!strcmp(what, "ok") || !strcmp(what, "cancel")) {
        opt_answer(what[0] == 'o');
        REPLY(g_opt->open ? "error: refused, a choice can't be\n" : "ok: %s\n", what);
        return 1;
    }
    return 0;
}
