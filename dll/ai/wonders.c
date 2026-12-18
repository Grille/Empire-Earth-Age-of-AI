// THE ANSWER TO ENEMY WONDERS (the player 2026-12-16: "right now the ai has no concept of wonders, neither the enemmy one
// nor trying to build its own" - of the two steps proposed, "yes, start with the answer to enemy wonders / btw enemy
// wonders are always visible and other player sget a notification sound"; before, the game's own answer was only left
// out: attack.c WONDERS). The rule (the game's: EEVCWonder, with the standard victory on): a team - players all allied
// with each other - whose finished Wonders are the setup's "Wonders for victory" wins once the countdown (dbworld record
// 34: 1800 s) has run out, counted from the finishing of the Wonder that made them enough; with one down before that it
// stops. Every player is told of a Wonder and sees it, so an AI knows them all without looking; what defends one it knows
// only as any other place.
// What an AI makes of an enemy side's Wonders, by how near that side is to winning with them:
// - WN_VALUED, two or more short: a Wonder counts WN_WORTH buildings as a target (territories.c etw: the shares, a push's
//   choice among neighbours) and WN_AIR times its price to its bombers - attacked where the fight looks good as any
//   place, no more (the game's AI threw its groups at each one: "it just baits the ai to its death").
// - WN_NEAR, one short (one of them may be going up): one of the side's Wonders, the one going up too, is an attack
//   target as a scenario's (scen_targets.c): its pushes go there, and where they can't yet, the way there - with the
//   strength any push needs.
// - WN_COUNT, the countdown on: its whole force goes at that Wonder (stations.c THE COUNTDOWN): straight into its
//   territory over whatever lies between, the pushes elsewhere on that land called off, and the strength it asks for
//   before it goes and while it fights falls with the time left (wn_bar): WN_CALM s left as any push, none at all from
//   WN_LAST s on - a force kept for later is worth nothing then. Its cavalry rides past the fight at the Wonder itself
//   (stations.c THE RIDE).
// THE TARGET: the side's easiest Wonder - the fewest defenders it knows of, the shortest way, over land rather than
// water, the least hit points left -, looked at every WN_PICK ms and kept until another is clearly easier, with the
// countdown on until it is down (a push on its way was called off for another Wonder 12 tiles further, 8 minutes left).
// DEFENDED: the Wonders of its own side, one short or with the countdown on, are defend targets as a scenario's: a share
// of the main force stands at them.
// DIPLOMACY (its move of the minute, diplo.c diplo_initiative), against any side but its own, one at peace with it too:
// - one short: it says so to the one who owns the most of those Wonders (line wonder_threat), as it does again when the
//   countdown begins; an ally whose Wonders are one short hears that it will help (wonder_help).
// - the countdown on: WAR on whoever holds them if it was at peace with them, whatever it thinks of them - it loses the
//   game otherwise; no peace with them until it is over (wn_win); they are its strongest enemy for its alliances
//   (wn_lead: those it offers are against them).
// - PEACE ELSEWHERE: a war between two who both lose by that countdown is a quiet one (ai/quiet.c), with WN_PEACE more for
//   peace in its scores, so it offers it and takes it.
#define WN_MAX 64
#define WN_EVERY 2000
#define WN_PICK 30000
#define WN_WORTH 3
#define WN_AIR 3.0f
#define WN_AIR_NEAR 6.0f
#define WN_AIR_COUNT 20.0f
#define WN_CALM 1500       // seconds left
#define WN_LAST 900
#define WN_PEACE 60.0f
enum { WN_NONE, WN_VALUED, WN_NEAR, WN_COUNT };
internal const char *const k_wn_phase[] = { "none", "valued", "one short", "countdown" };
struct wn { ee_unit *u; uint32_t id, done_t; ivec2 at; uint8_t owner, built, hp; };   // hp: percent
internal struct wn g_wns[WN_MAX];   // every Wonder on the map, finished or going up
internal int g_wn_n, g_wn_need;    // g_wn_need: the Wonders for victory (0: none, or no standard victory)
internal uint32_t g_wn_t;
internal uint8_t g_wn_type[G_TYPES_N], g_wn_typed;
internal struct wn_ai {   // an AI's view (nothing saved: made anew within WN_EVERY)
    int phase, j, left;         // the enemy side nearest to winning: its phase, one of its players, the seconds left (-1: no countdown)
    uint32_t side, own;         // its players, those of its own side (bits)
    int own_phase;
    int dphase, dj; uint32_t dside;   // DIPLOMACY: the same of any side but its own, at war with it or not: its phase, who owns the most of the Wonders
    int told, told_own;         // the phases it has spoken of
    uint32_t target, pick_t;    // THE TARGET: its id
    ivec2 at;
    uint32_t said_t;
} g_wna[PLAYER_SLOTS];

internal void wonders_new_game(void) { memset(g_wna, 0, sizeof g_wna); g_wn_n = g_wn_need = 0; g_wn_t = 0; g_wn_typed = 0; }
internal int is_wonder(ee_unit *u) { int t = unit_type_id(u); return t >= 0 && t < G_TYPES_N && g_wn_type[t]; }
// the types whose tech is of the category Wonder (4): the game's own test of what counts for the victory
internal void wn_types(ee_player *pl) {
    ee_tech_tree *tt = player_get_tech_tree(pl);
    if (g_wn_typed || !tt) return;
    memset(g_wn_type, 0, sizeof g_wn_type);
    for (int t = 0; t < G_TYPES_N; t++) {
        ee_unit_type *td = type_data(t);
        if (!td || !class_is_building(unit_type_get_class_id(td))) continue;
        ee_tech *k = tech_tree_lookup(tt, unit_type_get_tech(td));
        ee_tech_data *d = k ? tech_get_data(k) : NULL;
        g_wn_type[t] = d && tech_data_get_category(d) == 4;
    }
    g_wn_typed = 1;
}
internal void wn_look(ee_player *pl, uint32_t now) {   // in an AI's turn (every PC alike)
    if (g_wn_t && now >= g_wn_t && now - g_wn_t < WN_EVERY) return;
    g_wn_t = now ? now : 1;
    g_wn_n = 0;
    g_wn_need = world_get_standard_victory(GAME_STATE) ? world_get_wonders_to_win(GAME_STATE) : 0;
    if (g_wn_need < 0) g_wn_need = 0;
    wn_types(pl);
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        ee_player *o = game_player(j);
        if (is_out(o)) continue;
        FOR_PLAYER_UNITS(u, o) {
            if (!is_wonder(u) || !unit_alive(u) || g_wn_n >= WN_MAX) continue;
            int max = unit_hp_max(u);
            g_wns[g_wn_n++] = (struct wn){ u, (uint32_t)unit_get_serial(u), unit_get_wonder_t(u), unit_get_tile(u), (uint8_t)j, (uint8_t)unit_is_built(u),
                                          (uint8_t)(max > 0 ? unit_get_hp(u) * 100 / max : 100) };
        }
    }
}
internal int wn_of(uint32_t side, int built) {   // the side's Wonders (built: the finished ones)
    int n = 0;
    for (int k = 0; k < g_wn_n; k++) n += (side >> g_wns[k].owner & 1) && (!built || g_wns[k].built);
    return n;
}
// player j's team as the victory counts it: j and players allied with it and with each other, those with the most Wonders first
internal uint32_t wn_side(int j) {
    uint32_t side = 1u << j;
    for (;;) {
        int b = 0, bn = -1;
        for (int k = 1; k < nplayers() && k < PLAYER_SLOTS; k++) {
            if ((side >> k & 1) || is_out(player_at(k))) continue;
            int ok = 1, n = wn_of(1u << k, 0);
            for (int m = 1; m < PLAYER_SLOTS && ok; m++) if (side >> m & 1) ok = allied_with(k, m);
            if (ok && n > bn) { b = k; bn = n; }
        }
        if (!b) return side;
        side |= 1u << b;
    }
}
// the seconds until the side wins with its Wonders, -1: it has too few
internal int wn_left(uint32_t side, uint32_t now) {
    uint32_t t[WN_MAX];
    int n = 0;
    for (int k = 0; k < g_wn_n; k++) {
        if (!(side >> g_wns[k].owner & 1) || !g_wns[k].built) continue;
        int i = n++;
        for (; i > 0 && t[i - 1] > g_wns[k].done_t; i--) t[i] = t[i - 1];
        t[i] = g_wns[k].done_t;
    }
    ee_game_data *gd = game_data();
    if (!g_wn_need || n < g_wn_need || !gd) return -1;
    uint32_t last = t[g_wn_need - 1];
    int left = game_data_get_wonder_s(gd) - (int)((now > last ? now - last : 0) / 1000);
    return left > 0 ? left : 0;
}
internal int wn_phase_of(uint32_t side, int left) {
    int built = wn_of(side, 1), all = wn_of(side, 0);
    if (!all) return WN_NONE;
    return !g_wn_need ? WN_VALUED : left >= 0 ? WN_COUNT : built == g_wn_need - 1 || all >= g_wn_need ? WN_NEAR : WN_VALUED;
}
// how hard Wonder w is to bring down, as the AI knows it: the defenders it knows there, the way, its hit points
internal float wn_hard(ee_player *pl, const struct wn *w) {
    ivec2 b;
    float c = 10.0f * (float)w->hp / 100.0f;
    stage_foe(pl, w->at);
    c += (float)g_sgs_foe.n;
    if (ms_base(pl, &b)) {
        c += sqrtf((float)ivec2_dist2(b, w->at)) / 8.0f;
        if (area_id(b, 2) != area_id(w->at, 2)) c += 15.0f;
    }
    return c;
}
internal void wn_pick(ee_player *pl, int idx, struct wn_ai *a, uint32_t now) {
    const struct wn *held = NULL, *best = NULL;
    float hc = 0, bc = 0;
    for (int k = 0; k < g_wn_n; k++) if (g_wns[k].id == a->target && (a->side >> g_wns[k].owner & 1) && relation_of(idx, g_wns[k].owner) == REL_ENEMY) held = &g_wns[k];
    if (held && (a->phase == WN_COUNT || (now >= a->pick_t && now - a->pick_t < WN_PICK))) return;   // the countdown on: no change while a force is on its way
    a->pick_t = now ? now : 1;
    for (int k = 0; k < g_wn_n; k++) {
        const struct wn *w = &g_wns[k];
        if (!(a->side >> w->owner & 1) || relation_of(idx, w->owner) != REL_ENEMY) continue;
        float c = wn_hard(pl, w);
        if (w == held) hc = c;
        if (!best || c < bc) { best = w; bc = c; }
    }
    if (held && best != held && bc > hc * 0.6f) return;
    if (best && best != held && g_log)
        log_locked("# wonder: P%d at %.1f min: its target P%d's %s at %d,%d (%s, %d%% hit points), %.0f hard\n", idx, now / 60000.0, best->owner, g_unit_ident[unit_type_id(best->u)],
                   best->at.x, best->at.y, best->built ? "finished" : "going up", best->hp, (double)bc);
    a->target = best ? best->id : 0;
    a->at = best ? best->at : iv2(-1, -1);
}
internal void wonders_tick(ee_player *pl, uint32_t now) {
    int idx = pslot(player_get_index(pl));
    struct wn_ai *a = &g_wna[idx];
    wn_look(pl, now);
    if (!g_wn_n) { memset(a, 0, sizeof *a); return; }
    int was = a->phase, wasj = a->j;
    a->phase = WN_NONE; a->j = 0; a->left = -1; a->side = 0;
    a->own = wn_side(idx);
    a->own_phase = wn_phase_of(a->own, wn_left(a->own, now));
    a->dphase = WN_NONE; a->dj = 0; a->dside = 0;
    for (int j = 1; j < nplayers() && j < PLAYER_SLOTS; j++) {
        int mine = j != idx && !is_out(player_at(j)) ? wn_of(1u << j, 0) : 0;
        if (!mine) continue;
        uint32_t side = wn_side(j);
        int left = wn_left(side, now), ph = wn_phase_of(side, left);
        if (!(side >> idx & 1) && !(a->own >> j & 1) && (ph > a->dphase || (ph == a->dphase && mine > wn_of(1u << a->dj, 0)))) { a->dphase = ph; a->dj = j; a->dside = side; }
        if (relation_of(idx, j) != REL_ENEMY) continue;
        if (ph > a->phase || (ph == WN_COUNT && a->phase == WN_COUNT && left < a->left)) { a->phase = ph; a->j = j; a->left = left; a->side = side; }
    }
    if (a->phase >= WN_NEAR) wn_pick(pl, idx, a, now); else a->target = 0;
    if (g_log && (a->phase != was || a->j != wasj || (a->phase == WN_COUNT && now - a->said_t >= 120000))) {
        a->said_t = now;
        log_locked("# wonder: P%d at %.1f min: %s - P%d's side has %d finished, %d in all, %d win; %d s left\n", idx, now / 60000.0, k_wn_phase[a->phase], a->j, wn_of(a->side, 1), wn_of(a->side, 0), g_wn_need, a->left);
    }
}
// DIPLOMACY: j's side wins by its Wonders, the countdown on, and AI ai loses by it
internal int wn_win(int ai, int j) { const struct wn_ai *a = &g_wna[pslot(ai)]; return a->dphase == WN_COUNT && (a->dside >> j & 1); }
internal int wn_lead(int ai) { const struct wn_ai *a = &g_wna[pslot(ai)]; return a->dphase == WN_COUNT && relation_of(ai, a->dj) == REL_ENEMY ? a->dj : 0; }
// what the common danger adds to AI ai's will for peace with j, in the scores' points
internal float wn_peace(int ai, int j) { const struct wn_ai *a = &g_wna[pslot(ai)]; return a->dphase == WN_COUNT && j > 0 && !(a->dside >> j & 1) ? WN_PEACE : 0.0f; }
// its move of the minute (1: made)
internal int wn_diplo(ee_player *pl, int ai, uint32_t now) {
    struct wn_ai *a = &g_wna[pslot(ai)];
    if (a->dphase < WN_NEAR) a->told = 0;
    else if (a->dphase > a->told) { a->told = a->dphase; persona_say(pl, L_WONDER_THREAT, player_at(a->dj), NULL); }
    if (a->own_phase < WN_NEAR) a->told_own = 0;
    else if (!a->told_own && wn_of(a->own & ~(1u << ai), 0)) {
        a->told_own = 1;
        for (int j = 1; j < PLAYER_SLOTS; j++) if (j != ai && (a->own >> j & 1) && wn_of(1u << j, 0)) { persona_say(pl, L_WONDER_HELP, player_at(j), NULL); break; }
    }
    for (int j = 1; a->dphase == WN_COUNT && j < nplayers() && j < PLAYER_SLOTS; j++) {
        if (!(a->dside >> j & 1) || !wn_of(1u << j, 0) || relation_of(ai, j) != REL_NEUTRAL) continue;
        if (g_log) log_locked("# wonder: P%d at %.1f min: war on P%d, at peace until now - its side's Wonders are about to win\n", ai, now / 60000.0, j);
        persona_say(pl, L_BREAK_PEACE, player_at(j), NULL);
        declare_war(ai, j, now);
        g_peace_since[ai][j] = 0;
        return 1;
    }
    return 0;
}
// the Wonder the AI wants down now and the seconds left (-1: no countdown); NULL: none
internal ee_unit *wn_target(int idx, ivec2 *at, int *left) {
    const struct wn_ai *a = &g_wna[pslot(idx)];
    for (int i = 0; i < g_wn_n && a->phase >= WN_NEAR && a->target; i++) {
        if (g_wns[i].id != a->target || !unit_alive(g_wns[i].u)) continue;
        *at = g_wns[i].at; *left = a->phase == WN_COUNT ? a->left : -1;
        return g_wns[i].u;
    }
    return NULL;
}
// Wonder k of the list, one of the enemy side's about to win by them (one short, the countdown on): where it stands
internal int wn_enemy_at(int idx, int k, ivec2 *at) {
    const struct wn_ai *a = &g_wna[pslot(idx)];
    if (k < 0 || k >= g_wn_n || a->phase < WN_NEAR || !(a->side >> g_wns[k].owner & 1) || relation_of(idx, g_wns[k].owner) != REL_ENEMY || !unit_alive(g_wns[k].u)) return 0;
    *at = g_wns[k].at;
    return 1;
}
// what an AI still asks of the strength a push needs (its usual measures times this) with so many seconds left
internal float wn_bar(int left) {
    float f = (float)(left - WN_LAST) / (float)(WN_CALM - WN_LAST);
    return left < 0 || f > 1 ? 1.0f : f > 0 ? f : 0.0f;
}
// its attack and defend targets, as scen_targets gives them
internal int wn_targets(int idx, struct scen_target *out, int max) {
    const struct wn_ai *a = &g_wna[pslot(idx)];
    int k = 0;
    for (int i = 0; i < g_wn_n && k < max; i++) {
        const struct wn *w = &g_wns[i];
        int atk = a->phase >= WN_NEAR && w->id == a->target, def = a->own_phase >= WN_NEAR && (a->own >> w->owner & 1);
        if (!atk && !def) continue;
        out[k++] = (struct scen_target){ .at = w->at, .u = w->u, .defend = (uint8_t)def };
    }
    return k;
}
// a target's weight for its bombers (airstrike.c): 1, a Wonder of the enemy's more
internal float wn_air(int idx, ee_unit *u) {
    const struct wn_ai *a = &g_wna[pslot(idx)];
    if (!u || !is_wonder(u)) return 1.0f;
    return !(a->side >> unit_owner_index(u) & 1) ? WN_AIR : a->phase == WN_COUNT ? WN_AIR_COUNT : a->phase == WN_NEAR ? WN_AIR_NEAR : WN_AIR;
}
// territories.c: the enemy's Wonders in its view - known though nobody of its has been there, and worth WN_WORTH buildings
internal void wn_weigh(unsigned idx, struct tv_st *s, const int *aw) {
    for (int i = 0; i < g_wn_n; i++) {
        const struct wn *w = &g_wns[i];
        unsigned r = ter_near(w->at.x, w->at.y);
        if (relation_of((int)idx, w->owner) != REL_ENEMY || r >= (unsigned)s->n) continue;
        if (!s->t[r].tbld) { s->t[r].ebld++; s->t[r].tbld++; s->t[r].etw += aw[w->owner]; }
        s->t[r].etw += (WN_WORTH - 1) * aw[w->owner];
    }
}
// wonders (pipe): every Wonder, the rule, each AI's view - reads only
internal void cmd_wonders(char *out, const char *args) {
    (void)args;
    REPLY("%d Wonders, %d win (%d s)\n", g_wn_n, g_wn_need, game_data() ? game_data_get_wonder_s(game_data()) : 0);
    for (int i = 0; i < g_wn_n; i++) REPLY("  P%d's %s at %d,%d: %s, %d%% hit points\n", g_wns[i].owner, g_unit_ident[unit_type_id(g_wns[i].u)], g_wns[i].at.x, g_wns[i].at.y,
                                          g_wns[i].built ? "finished" : "going up", g_wns[i].hp);
    for (int i = 1; i < PLAYER_SLOTS; i++) {
        const struct wn_ai *a = &g_wna[i];
        if (a->phase || a->own_phase) REPLY("  P%d: the enemy's %s (P%d's side, %d s left), its target at %d,%d; its own side %s\n", i, k_wn_phase[a->phase], a->j, a->left, a->at.x, a->at.y, k_wn_phase[a->own_phase]);
    }
}
