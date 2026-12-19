// THE AGE OF AI GAME VARIANT'S RULES (the player 2026-12-19: "an options butten than for custom gamerule settings"):
// [game_rules]'s keys in a column (options.c) in the middle of the setup screen, under it two buttons that set them all
// as one of the game's own variants has them, read from its record (engine/game_rules.c). The setup screen's Options
// button beside its list of variants opens it (engine/mapgen_button.c); OK keeps the rules for the games started from
// now on.
#define RUL_W 576   // the column's width (design pixels)
internal struct {
    struct opt_screen o;
    ee_ui_control *hint, *as[2];   // what 100% is; as Standard, as Tournament
    void *as_click[2];
} g_rul;
internal const int k_rul_as[2] = { GAME_VARIANT_STANDARD, GAME_VARIANT_TOURNAMENT };
internal const struct opt_values k_rul_values[] = {   // (with Tournament's)
    { SETTING_rule_epoch_cost, 12, { 10, 20, 30, 38, 50, 75, 100, 150, 200, 300, 500, 1000 } },
    { SETTING_rule_first_epoch, 10, { 10, 20, 30, 40, 50, 60, 80, 100, 150, 200 } },
    { SETTING_rule_second_epoch, 10, { 10, 20, 30, 40, 50, 60, 80, 100, 150, 200 } },
    { SETTING_rule_gathering_speed, 10, { 25, 50, 75, 100, 125, 150, 166, 200, 300, 500 } },
    { SETTING_rule_tower_cost, 10, { 25, 50, 75, 100, 120, 150, 200, 300, 500, 1000 } },
    { SETTING_rule_building_hp, 10, { 25, 40, 50, 60, 75, 100, 150, 200, 300, 500 } },
    { SETTING_rule_earthquake_damage, 10, { 0, 20, 35, 50, 75, 100, 150, 200, 300, 500 } },
};

#define RUL_HINT 24   // the line under the column
internal struct opt_place rul_layout(void) {
    struct opt_place c;
    float w = (float)g_rul.o.w, h = (float)g_rul.o.h, below = RUL_HINT + 2 * (g_scr_look->high + OPT_VGAP);
    float want = scr_px(OPT_MARGIN + OPT_HEAD_H + opt_column() + 2 * SCR_PAD + below + OPT_MARGIN), most = (OPT_BOTTOM - OPT_TOP) * h;
    if (want > most) want = most;   // (the column scrolls then)
    float wide = scr_px(RUL_W + 2 * OPT_MARGIN);
    c.l = scr_whole((w - wide) / 2), c.r = c.l + wide;
    c.t = scr_whole((h - want) / 2), c.b = c.t + want;
    c.o0 = c.l + scr_px(OPT_MARGIN), c.o1 = c.r - scr_px(OPT_MARGIN);
    c.ft = c.t + scr_px(OPT_MARGIN + OPT_HEAD_H), c.fb = c.b - scr_px(OPT_MARGIN + below);
    return c;
}
internal void rul_look(void) {
    scr_look_label(g_rul.hint, 0);
    for (int i = 0; i < 2; i++) scr_look_button(g_rul.as[i]);
}
internal void rul_place(const struct opt_place *c) {
    float bh = scr_px(g_scr_look->high), gap = scr_px(8), mid = scr_whole((c->o0 + c->o1) / 2), y = c->fb;
    scr_put(g_rul.hint, c->o0 + scr_px(SCR_PAD + 6), y, c->o1, y + scr_px(RUL_HINT), scr_small_font());
    y += scr_px(RUL_HINT + OPT_VGAP);
    scr_put_button(g_rul.as[0], c->o0, y, mid - gap / 2, y + bh, scr_btn_font());
    scr_put_button(g_rul.as[1], mid + gap / 2, y, c->o1, y + bh, scr_btn_font());
    opt_put_answers(c->o0, c->o1, y + bh + scr_px(OPT_VGAP));
}
internal int rul_set_as(int variant) {   // every rule as one of the game's variants has it
    int v[GR_N];
    if (!game_rules_of(variant, v)) return 0;
    for (int i = 0; i < GR_N; i++) { g_rul.o.v[i] = v[i]; if (g_rul.o.row[i].box) opt_box_set(i); }
    opt_changed();
    return 1;
}
internal int rul_clicked(void *ev) {
    for (int i = 0; i < 2; i++) if (ev == g_rul.as_click[i]) return rul_set_as(k_rul_as[i]), 1;
    return 0;
}
internal int rul_make(ee_ui_form *f, int *index) {
    return (g_rul.hint = scr_label(f, index, word("rule_hint"), scr_small_font(), OPT_G_MAIN)) != NULL
           && (g_rul.as[0] = opt_button(f, index, word("rule_as_standard"), OPT_G_MAIN, &g_rul.as_click[0])) != NULL
           && (g_rul.as[1] = opt_button(f, index, word("rule_as_tournament"), OPT_G_MAIN, &g_rul.as_click[1])) != NULL;
}
_Static_assert(GR_N <= OPT_ROWS, "[game_rules] has more keys than an options' screen has rows");
internal const struct opt_def k_rul = {
    .first = GR_FIRST, .last = GR_LAST, .title = "rule_options", .prefix = "rule", .what = "game rules", .values = k_rul_values,
    .values_n = (int)(sizeof k_rul_values / sizeof *k_rul_values), .label = 0.68f, .arrange = rul_layout, .make = rul_make, .look = rul_look,
    .place = rul_place, .clicked = rul_clicked,
};
internal void rul_open(void) { opt_open(&g_rul.o, &k_rul, &k_scr_menu); }
internal void rule_options_install(void) { g_game_rules_open = rul_open; }

// ruleoptions [rows | set KEY VALUE | type KEY TEXT | open KEY | pick N | fold GROUP | scroll N | standard |
// tournament | ok | cancel]: without a word the setup screen's button beside the variants clicked; then the screen's
// parts (options.c opt_cmd)
internal void cmd_ruleoptions(char *out, const char *args) {
    char what[16] = "", key[48] = "", val[64] = "";
    sscanf(args, "%15s %47s %63[^\n]", what, key, val);
    if (!what[0]) { cmd_rulebutton(out); return; }
    if (!opt_up() || g_opt != &g_rul.o) { REPLY("error: the rules' screen is not open\n"); return; }
    if (opt_cmd(out, what, key, val)) return;
    if (!strcmp(what, "standard") || !strcmp(what, "tournament")) { REPLY(rul_set_as(k_rul_as[what[0] == 't']) ? "ok\n" : "error: no such variant\n"); return; }
    REPLY("error: ruleoptions [rows | set KEY VALUE | type KEY TEXT | open KEY | pick N | fold GROUP | scroll N | standard | tournament | ok | cancel]\n");
}
