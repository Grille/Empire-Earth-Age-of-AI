// THE AGE OF AI MAP'S OPTIONS (the player 2026-11-25: the mod's map type one entry, "Age of AI", its options in a
// dialog, with "a preview ... to give a rough idea what the setting will produce"): a Windows dialog over the game until
// 2026-12-17, since then a screen of the game's interface (the player: "what do you think on bringing them into the
// game too?"). [random_map]'s keys in a column (options.c); right of it the map they make, as large as the window lets
// it, made anew at each change (mapgen_preview, by a worker: the last picture stays until the new one is done), under it
// New seed and the seed to type in. Two places open it (mapgen_ask.c): the game setup screen's options button - "play
// this map" keeps the seed for the next game - and the scenario editor's Create Map with the mod's type, which is made
// once OK is clicked.
#define MOP_GAP 16        // the options to the preview
#define MOP_OPT_W 560     // the options' column at most, and at least
#define MOP_OPT_MIN 380
#define MOP_PIC 1024      // the preview's texture, a side

// a preview made by a worker (mop_render): the map's whole steps, 0.75 s on a Titanic map
struct mop_job {
    int v[MG_OPTS];   // the choices it is made with
    int n, np, side, ok;
    uint32_t seed, *px;
    char what[200];
    uint32_t ms;
};
internal struct {
    struct opt_screen o;
    // the preview
    float p0, whole;      // its place (its left; its top the column's), its side with its frame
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
    ee_ui_control *reseed, *seed, *tick, *tick_pic[3], *tick_label;   // (tick_pic: not ticked, ticked, can't be)
    void *reseed_click, *tick_click;
    char seed_was[16];
    // what is asked for
    int n, np, setup, keep;   // the map's tiles a side, its players; setup, keep: mapgen.c g_mapgen_options_open
    uint32_t seed_now;
    mapgen_options_done_fn answer;
} g_mop;

// a number whose range is too long to list (the player 2026-12-06: "reduce the citezen dropdown to 1,2,3,4,5,10,15,20
// and allow manual number up to 100")
internal const struct opt_values k_mop_values[] = { { SETTING_map_start_citizens, 8, { 1, 2, 3, 4, 5, 10, 15, 20 } } };
internal int mop_offered(int row, int v) {   // (the planets, planetfall: Art of Conquest's)
    return mg_space_here() || !((MG_OPT_FIRST + row == SETTING_map_layout && v >= MG_L_PLANETS) ||
                                (MG_OPT_FIRST + row == SETTING_map_start && v >= MG_START_PLANETFALL));
}
// THE STARTING RESOURCES' PRESET (the player 2026-11-30: "id like it back with an added custom option, the other
// fields only apear when custom is selected"): a start's own rows (map_start_forage .. forests) only while it is custom
internal int mop_hidden(int row) {
    if (MG_OPT_FIRST + row < SETTING_map_start_forage || MG_OPT_FIRST + row > SETTING_map_start_forests) return 0;
    char name[40];
    int preset = SETTING_map_start_resources - MG_OPT_FIRST;
    setting_choice_name(opt_setting(preset)->choices, g_mop.o.v[preset], name, sizeof name);
    return strcmp(name, "custom") != 0;
}

// AN OPTION THAT DOES NOTHING for the other choices is grey (mg_opt_idle: the land maps' sea, a feature's size with the
// feature none - the player 2026-12-02: "steps that wont do anething on the current layout shoudl be grayed out"), its
// choice kept: it counts again once the layout or the feature is back. A START THE LAYOUT CAN'T HAVE (mg_start_avail: at
// sea on Landlocked, from space off the planets) is red and OK refused - never played as another start (the player
// 2026-12-05: "it should be clear from the map layout if a start is availabe")
internal void mop_judge(void) {
    int sr = SETTING_map_start - MG_OPT_FIRST;
    g_mop.o.row[sr].bad = !mg_start_avail(g_mop.o.v[SETTING_map_layout - MG_OPT_FIRST], g_mop.o.v[sr]);
    for (int i = 0; i < MG_OPTS; i++) g_mop.o.row[i].idle = (uint8_t)(mg_opt_idle(g_mop.o.v, i) != 0);
}

// THE LAYOUT: the options' column, the preview a square right of it; under it the rows: New seed with the
// seed, "play this map" (the setup's), OK and Cancel at the foot
internal struct opt_place mop_layout(void) {
    struct opt_place c;
    float wide = (float)g_mop.o.w / scr_scale() * OPT_WIDE - 2 * OPT_MARGIN;
    c.t = OPT_TOP * (float)g_mop.o.h, c.b = OPT_BOTTOM * (float)g_mop.o.h;
    c.ft = c.t + scr_px(OPT_MARGIN + OPT_HEAD_H), c.fb = c.b - scr_px(OPT_MARGIN);
    int under = g_mop.setup ? 3 : 2;   // rows under the preview
    float side = (c.fb - c.ft) / scr_scale() - (float)under * (g_scr_look->high + OPT_VGAP), opt = wide - MOP_GAP - side;
    if (opt > MOP_OPT_W) opt = MOP_OPT_W;
    if (opt < MOP_OPT_MIN) opt = MOP_OPT_MIN;
    if (side > wide - MOP_GAP - opt) side = wide - MOP_GAP - opt;
    float inner = opt + MOP_GAP + side;
    g_mop.whole = scr_whole(scr_px(side));
    c.l = scr_whole(((float)g_mop.o.w - scr_px(inner + 2 * OPT_MARGIN)) / 2), c.r = c.l + scr_px(inner + 2 * OPT_MARGIN);
    c.o0 = c.l + scr_px(OPT_MARGIN), c.o1 = c.o0 + scr_px(opt);
    g_mop.p0 = scr_whole(c.r - scr_px(OPT_MARGIN) - g_mop.whole);
    return c;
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
    memcpy(j->v, g_mop.o.v, sizeof j->v);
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

// the box's picture: the game's red X, pressed in, where it can't be ticked (mop_tick; the player 2026-12-18)
internal void mop_tick_show(void) {
    int shown = g_mop.setup == 2 ? 2 : g_mop.keep;
    for (int k = 0; k < 3; k++) scr_pic_show(g_mop.tick_pic[k], g_mop.setup && k == shown);
}
internal void mop_look(void) {
    scr_look_button(g_mop.reseed);
    scr_look_edit(g_mop.seed);
    scr_look_label(g_mop.tick_label, g_mop.setup == 2);
}
internal void mop_place(const struct opt_place *c) {
    float bh = scr_px(g_scr_look->high), p0 = g_mop.p0, whole = g_mop.whole;
    float edge = (float)scr_bevel(), y = c->ft + whole + scr_px(OPT_VGAP), gap = scr_px(8), p1 = p0 + whole, mid = scr_whole((p0 + p1) / 2);
    scr_put(g_mop.pic_frame, p0, c->ft, p1, c->ft + whole, NULL);
    ui_control_set_border(g_mop.pic_frame, scr_bevel());
    int side = (int)(whole - 2 * edge), again = side != g_mop.side;
    g_mop.side = side;
    scr_put(g_mop.pic, p0 + edge, c->ft + edge, p1 - edge, c->ft + whole - edge, NULL);
    scr_put_button(g_mop.reseed, p0, y, mid - gap / 2, y + bh, scr_btn_font());
    scr_put_edit(g_mop.seed, mid + gap / 2, y, p1, y + bh);
    y = c->fb - bh;
    opt_put_answers(p0, p1, y);
    if (g_mop.setup) {
        y -= bh + scr_px(OPT_VGAP);
        float h = scr_pic_px(SCR_PIC_TICK_OFF), tt = opt_field_top(y);
        scr_put(g_mop.tick, p0, y, p1, y + bh, NULL);   // (a click on its text ticks it too)
        for (int k = 0; k < 3; k++) scr_put(g_mop.tick_pic[k], p0, tt, p0 + h, tt + h, NULL);
        scr_put(g_mop.tick_label, p0 + h + gap, y, p1, y + bh, scr_body_font());
    } else { scr_hide(g_mop.tick); scr_hide(g_mop.tick_label); }
    mop_tick_show();
    if (again) mop_render();
}
internal void mop_seed_set(uint32_t seed) {
    g_mop.seed_now = seed;
    snprintf(g_mop.seed_was, sizeof g_mop.seed_was, "%u", seed);
    scr_type(g_mop.seed, g_mop.seed_was);
}
internal void mop_typed(void) {   // the seed (0 .. 4294967295, none 0; the player 2026-11-29: "turn that into a writable textbox")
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

internal int mop_clicked(void *ev) {
    if (ev == g_mop.tick_click) { mop_tick(); return 1; }
    if (ev != g_mop.reseed_click) return 0;
    uint32_t s = g_mop.seed_now ^ os_ticks() ^ 0x9E3779B9u;   // as the editor's panel's Random: 0 .. 999999
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    mop_seed_set(s % 1000000u);
    mop_render();
    return 1;
}
internal void mop_update(void) {
    mop_typed();
    mop_taken(0);
}
internal void mop_closing(void) {
    mop_taken(1);
    g_mop.dirty = 0;
    free(g_mop.px);
    g_mop.px = NULL;
}
internal void mop_log(char *out, int cap) {
    snprintf(out, (size_t)cap, ", seed %u%s", g_mop.seed_now, !g_mop.setup ? "" : g_mop.keep ? " (to play)" : " (an example)");
}
internal void mop_answered(int ok) { g_mop.answer(ok, g_mop.seed_now, g_mop.keep); }
internal int mop_make(ee_ui_form *f, int *index) {
    if (!(g_mop.pic_frame = scr_label(f, index, "", scr_body_font(), OPT_G_FRAMES))) return 0;
    ui_control_set_bg_opacity(g_mop.pic_frame, 1);
    g_mop.bitmap = ui_picture_new(f, MOP_PIC, &g_mop.texture);
    if (!g_mop.bitmap && g_log) log_locked("# map options: no texture for the preview\n");
    if (g_mop.bitmap && !(g_mop.pic = scr_pic_button(f, index, g_mop.bitmap, NULL, OPT_G_FRAMES))) return 0;
    if (!(g_mop.reseed = opt_button(f, index, word("map_new_seed"), OPT_G_MAIN, &g_mop.reseed_click))) return 0;
    if (!(g_mop.seed = scr_edit(f, index, 10, OPT_G_MAIN))) return 0;
    scr_edit_tinted(g_mop.seed);
    if (!(g_mop.tick = opt_flat(f, index, OPT_G_MAIN, &g_mop.tick_click, 0))) return 0;
    for (int k = 0; k < 3; k++)
        if (!(g_mop.tick_pic[k] = scr_pic_button(f, index, g_scr.pic[SCR_PIC_TICK_OFF + k], NULL, OPT_G_MAIN))) return 0;
    return (g_mop.tick_label = scr_label(f, index, word("map_keep_seed"), scr_body_font(), OPT_G_MAIN)) != NULL;
}
_Static_assert(MG_OPTS <= OPT_ROWS, "[random_map] has more keys than an options' screen has rows");
internal const struct opt_def k_mop = {
    .first = MG_OPT_FIRST, .last = MG_OPT_LAST, .title = "map_options", .prefix = "map", .what = "mapgen", .values = k_mop_values, .values_n = 1,
    .hidden = mop_hidden, .offered = mop_offered, .judge = mop_judge, .changed = mop_render, .arrange = mop_layout, .make = mop_make, .look = mop_look,
    .place = mop_place, .clicked = mop_clicked, .update = mop_update, .closing = mop_closing, .log = mop_log, .answered = mop_answered,
};

// asked for (mapgen.c g_mapgen_options_open): 0 not shown (no memory)
internal int mop_open(int n, int np, uint32_t seed, int setup, mapgen_options_done_fn done) {
    if (opt_is_open(&g_mop.o)) return 1;   // asked already: a second click before the first is answered
    g_mop.answer = done;
    g_mop.n = n, g_mop.np = np, g_mop.setup = setup, g_mop.keep = 0;
    g_mop.seed_now = seed;
    g_mop.pictured = 0, g_mop.side = 0;   // (its place renders the first)
    if (!opt_open(&g_mop.o, &k_mop, setup ? &k_scr_menu : &k_scr_editor)) return 0;
    scr_pic_show(g_mop.pic, 0);   // (the last showing's)
    mop_seed_set(seed);
    return 1;
}
internal void map_options_install(void) { g_mapgen_options_open = mop_open; }

// mapoptions [rows | set KEY VALUE | type KEY TEXT | open KEY | pick N | fold GROUP | scroll N | seed N | reseed | tick |
// ok | cancel]: without a word the setup screen's options button clicked (its event fired as a click fires it); then
// the screen's parts (options.c opt_cmd)
internal void cmd_mapoptions(char *out, const char *args) {
    char what[16] = "", key[48] = "", val[64] = "";
    sscanf(args, "%15s %47s %63[^\n]", what, key, val);
    if (!what[0]) { cmd_mapbutton(out, args); return; }
    if (!opt_up() || g_opt != &g_mop.o) { REPLY("error: the options' screen is not open\n"); return; }
    if (!strcmp(what, "rows"))
        REPLY("seed %u, %d tiles a side, %d players%s; preview %s %d px\n", g_mop.seed_now, g_mop.n, g_mop.np, g_mop.keep ? ", to play" : "",
              g_mop.working ? "being made" : g_mop.pictured ? "shown" : "none", g_mop.side);
    if (opt_cmd(out, what, key, val)) return;
    if (!strcmp(what, "seed")) { scr_type(g_mop.seed, key); mop_typed(); REPLY("ok: seed %u\n", g_mop.seed_now); return; }
    if (!strcmp(what, "reseed")) { mop_clicked(g_mop.reseed_click); REPLY("ok: seed %u\n", g_mop.seed_now); return; }
    if (!strcmp(what, "tick")) { mop_tick(); REPLY("ok: play this map %s\n", g_mop.keep ? "ticked" : "not ticked"); return; }
    REPLY("error: mapoptions [rows | set KEY VALUE | type KEY TEXT | open KEY | pick N | fold GROUP | scroll N | seed N | reseed | tick | ok | cancel]\n");
}
