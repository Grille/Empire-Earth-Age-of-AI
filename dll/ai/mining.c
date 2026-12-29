// MINING RIGHTS: A VASSAL WORKS A MINE OF ITS LORD'S (the player 2026-12-29, to "letting a vassal work one of its lord's
// mines": "yes, but it should pull back when the lord places citzens there and also ask before for mining rights so the
// player can decide wether to allow it"). Supplies (ai/supplies.c) help a vassal of a strong lord alone: one without a mine
// stays without income. Included by eeaimod.c after landclaim.c.
// WHAT IT ASKS (mr_treaty): one mine a request (TI_MINE: the resource, the mine's tile), of the resource its citizens
// find no place for (landclaim.c short_min, the most wanted first) with none left it could settle itself: the nearest to a
// drop site of its that its lord holds (lc_holder), on its land and in its citizens' reach, that no citizen of the lord works
// or walks to. A human lord gets the request on the diplomacy screen, with one flare at the mine, TRADE_ANSWER_MS to
// answer, and not within any trade offer's time (ai/trade.c TRADE_HUMAN_ANY_MS).
// THE ANSWER of an AI lord (mr_points, treaty_score): its personality's attitude.mining_rights in points - nothing while it
// has not the places of that mine to spare beyond the citizens it wants at them.
// WHAT IT MAY THEN: its citizens at that one mine (work.c wk_site_cost, counted to the territory of its own nearest to it),
// a Settlement within MR_DROP of it (build.c) - no tower, no fort (defence.c sf_pick), nothing else: the ground stays its lord's, the Settlement holds no
// land (territories.c) and is never filled up to a Town Center (garrison.c). An AI lord keeps its citizens off a mine it lent.
// IT PULLS BACK: as soon as a citizen of the lord's gathers there or is sent to, its own leave, for other work or home
// (line leave_mine, once a right). Gone for MR_REST_MS: they come again. There for MR_TAKEN_MS: the right is over, the
// Settlement taken down - as when an AI lord has been short of places itself that long, and when the service ends (not at
// war). That mine is not asked for again for MR_AGAIN_MS.
// AGAIN: MR_NEXT_MS after a yes, MR_ASK_MS after a no, twice and four times that after more of them.
// Lines: ask_mine, they_grant_mine, they_refuse_mine, leave_mine; the lord's grant_mine, refuse_mine.
// Tests: diplo mine V [RES]; "# mining:" in the log.
#define MR_MAX 6                 // LIMIT: a vassal's rights (and mines given back lately) - a mine is 6 citizens' work
#define MR_DROP 8                // its Settlement by the mine: build.c BD_DROP
#define MR_REST_MS 60000u
#define MR_TAKEN_MS 180000u
#define MR_AGAIN_MS 1800000u
#define MR_ASK_MS 600000u
#define MR_NEXT_MS 300000u
enum { MR_NONE, MR_LENT, MR_OVER };
struct mr_right { uint8_t state, lord, res, told; short x, y, ox, oy; uint32_t since, there, last, wants, until; };   // there: since when the lord's citizens are at it (0: not), last: seen there last; wants: since when an AI lord is short itself; until: MR_OVER's end; ox, oy: a Settlement of its own that stood there before (-1 none): that one stays its own
internal struct { struct mr_right r[MR_MAX]; uint32_t next; uint8_t refused, pad[3]; } g_mr[PLAYER_SLOTS];   // [vassal]; next: it asks again from then on (saved with the game)
internal unsigned g_mr_n[4];   // asked, granted, refused, given back (the pipe)
internal int mr_guest(ee_player *pl, int o, ee_unit *site);
internal void mining_new_game(void) { memset(g_mr, 0, sizeof g_mr); memset(g_mr_n, 0, sizeof g_mr_n); g_site_guest = mr_guest; }
internal struct mr_right *mr_at(unsigned v, ivec2 p) {
    struct mr_right *r = g_mr[pslot(v)].r;
    for (int k = 0; k < MR_MAX; k++) if (r[k].state && r[k].x == p.x && r[k].y == p.y) return &r[k];
    return NULL;
}
internal int mr_open(unsigned v, ivec2 p) { struct mr_right *r = mr_at(v, p); return r && r->state == MR_LENT && !r->there; }   // its citizens may work the mine at p
internal int mr_shut(unsigned v, ivec2 p) { struct mr_right *r = mr_at(v, p); return r && (r->state != MR_LENT || r->there); }   // ... no longer
internal int mr_lent(unsigned l, ivec2 p) {   // lord l has lent the mine at p
    for (int v = 1; v < PLAYER_SLOTS; v++) {
        if (g_lord[v] != (int)l) continue;
        struct mr_right *r = mr_at((unsigned)v, p);
        if (r && r->state == MR_LENT && r->lord == l) return 1;
    }
    return 0;
}
// p is by a mine v has the right to: its Settlement's ground (open: its citizens may work there now)
internal int mr_ground(unsigned v, ivec2 p, int open) {
    const struct mr_right *r = g_mr[pslot(v)].r;
    for (int k = 0; k < MR_MAX; k++)
        if (r[k].state == MR_LENT && !(open && r[k].there) && (r[k].ox != p.x || r[k].oy != p.y) && ivec2_dist2(iv2(r[k].x, r[k].y), p) <= MR_DROP * MR_DROP) return 1;
    return 0;
}
// where the citizens for a mine it has the right to come from: the nearest territory it holds on that land (-1 none)
internal int mr_home(struct tv_st *s, ivec2 p) {
    unsigned land = area_id(p, 2);
    int best = -1, bd = 0;
    for (int r = 0; r < s->n; r++) {
        if (g_ter.t[r].water || s->t[r].role == TVR_NONE || !wk_cost(s, (unsigned)r) || area_id(g_ter.t[r].c, 2) != land) continue;
        int d = ivec2_dist2(g_ter.t[r].c, p);
        if (best < 0 || d < bd) best = r, bd = d;
    }
    return best;
}
internal ee_unit *mr_mine(ivec2 p, int res) {
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    return p.x >= 0 && p.y >= 0 && p.x < size && p.y < size ? wk_tile_site(map, size, p.x, p.y, res) : NULL;
}
// o's citizens are at the mine only by pl's leave (engine/work_places.c, a click on it: a mine full of the vassal's six
// took none of its lord's, so none came the vassal could have made room for)
internal int mr_guest(ee_player *pl, int o, ee_unit *site) {
    const struct mr_right *r = g_mr[pslot(o)].r;
    for (int k = 0; k < MR_MAX; k++)
        if (r[k].state == MR_LENT && r[k].lord == player_get_index(pl) && g_lord[pslot(o)] == r[k].lord && mr_mine(iv2(r[k].x, r[k].y), r[k].res) == site) return 1;
    return 0;
}
internal int mr_workers(ee_player *pl, ee_unit *mine) {   // pl's citizens gathering at the mine or on their way
    int n = 0;
    FOR_PLAYER_UNITS(u, pl) {
        if (!unit_alive(u) || !is_citizen_type(unit_type_id(u))) continue;
        ee_goal *g = unit_get_goal(u);
        n += g && goal_is_gather(g) && goal_get_site(g) == mine;
    }
    return n;
}
// AI lord l has a mine's places of resource res to spare beyond the citizens it wants there
internal int mr_spare(int l, int res) {
    const struct wk_st *w = &g_wk[pslot(l)];
    return !w->mine_short_of[res] && w->places[res] - w->want[res] >= (int)table_value(0x16);
}
// me.mines_short: of the citizens its needs want at the mines, the part that has found no place for LC_MIN minutes
internal float mines_short(int ai) {
    float w = 0, n = 0;
    if (!mod_ai(ai)) return 0;
    for (int r = 4; r < 7; r++) {
        int s = g_lc[pslot(ai)].short_min[r] >= LC_MIN ? g_wk[pslot(ai)].mine_short_of[r] : 0;
        n += (float)s, w += (float)(s + g_wk[pslot(ai)].want[r]);
    }
    return n > 0 ? n / w : 0;
}
// the mine of resource res to ask lord l for (0: none); *seen: those of the lord's in its citizens' reach
internal int mr_pick(ee_player *pl, int ai, int l, int res, ivec2 *at, int *seen) {
    ee_player *ph = player_at(l);
    ivec2 home = iv2(-1, -1);
    int best = 0, bd = 0, pi = player_get_index(pl);
    for (int k = 0; k < g_ter.nsite; k++) {
        ivec2 p = iv2(g_ter.site[k].x, g_ter.site[k].y);
        if (g_ter.site[k].res != res || mr_at((unsigned)ai, p) || mr_lent((unsigned)l, p) || lc_holder((unsigned)ai, p) != l) continue;
        ee_unit *u = mr_mine(p, res);
        if (!u || !explored_by(u, pl) || wk_danger((unsigned)ai, p)) continue;
        int d = 0x7FFFFFFF;
        for (int q = 0; q < g_tv_odrop_n[ai]; q++) {   // its nearest drop site on that land
            if (area_id(g_tv_odrop[ai][q], 2) != area_id(p, 2)) continue;
            int e = ivec2_dist2(g_tv_odrop[ai][q], p);
            if (e < d) d = e, home = g_tv_odrop[ai][q];
        }
        if (d == 0x7FFFFFFF || mr_home(&g_tv[ai], p) < 0) continue;
        struct rm_round way, town;   // its citizens can walk from there to it
        rm_round_unit(&way, pi, u);
        rm_round_box(&town, pi, iv2(home.x - 3, home.y - 3), iv2(home.x + 3, home.y + 3));
        int walks = !town.n;
        for (int q = 0; q < town.n && !walks; q++) walks = rm_round_has(&way, town.reg[q]);
        if (!walks) continue;
        ++*seen;
        if ((best && d >= bd) || mr_workers(ph, u)) continue;
        best = 1, bd = d, *at = p;
    }
    return best;
}
// vassal ai's request to its lord now (*t); why there is none, NULL: there is. only: that resource, short of it or not
internal const char *mr_treaty(int ai, int only, struct treaty *t) {
    int l = g_lord[pslot(ai)], tried[7] = { 0 }, room = 0, seen = 0, left_any = 0;
    memset(t, 0, sizeof *t);
    if (!mod_ai(ai) || !is_vassal(ai)) return "no vassal of anyone's";
    ee_player *pl = player_at(ai);
    struct tv_st *s = &g_tv[ai];
    if (GAME_AI(ai) || !ter_ready() || !s->n || s->version != g_ter.version) return "its territories aren't known yet";
    if (threat_open(ai, l) || threat_open(l, ai)) return "a threat between the two stands";
    if (g_tr_pend[l][ai].at || g_tr_pend[ai][l].at) return "a proposal between the two waits for an answer";
    uint32_t now = game_time(), at = g_trade.human_at[pslot(l)];
    if (!only && !mod_ai(l) && at && now >= at && now - at < TRADE_HUMAN_ANY_MS) return "its lord was asked for something by an AI lately";
    for (int k = 0; k < MR_MAX; k++) room += !g_mr[ai].r[k].state;
    if (!room) return "it has all the rights it can hold";
    lc_holders(pl);
    lc_reach(s);
    for (int round = 0; round < 3; round++) {
        int res = 0, left = 0;
        for (int r = 4; r < 7; r++)
            if (!tried[r] && (only ? r == only : g_lc[ai].short_min[r] >= LC_MIN && g_wk[ai].mine_short_of[r] > 0) &&
                (!res || g_wk[ai].mine_short_of[r] > g_wk[ai].mine_short_of[res])) res = r;
        if (!res) break;
        tried[res] = 1;
        ivec2 p = iv2(0, 0);
        lc_look(pl, ai, res, 0, &left, &p);
        if (left && !only) { left_any = 1; continue; }
        if (mod_ai(l) && !only && !mr_spare(l, res)) { seen |= 0x10000; continue; }
        if (!mr_pick(pl, ai, l, res, &p, &seen)) continue;
        t->from = (uint8_t)ai, t->to = (uint8_t)l, t->op = TR_PROPOSE, t->n = 1;
        t->item[0].kind = TI_MINE, t->item[0].by = (uint8_t)l, t->item[0].res = (uint8_t)res;
        t->item[0].amount = p.y * (int)map_get_size(game_map()) + p.x + 1;
        const char *bad = treaty_check(t);
        return bad ? word(bad) : NULL;
    }
    if (!tried[4] && !tried[5] && !tried[6]) return "it has places enough at its mines";
    return seen & 0xFFFF ? "its lord works every mine in its reach" : seen ? "its lord has no places to spare at its mines" : left_any ? "a mine is left to settle" : "its lord holds no mine in its reach";
}
internal ivec2 mr_tile(int amount) {
    ee_map *map = game_map();
    int size = map ? (int)map_get_size(map) : 0;
    return size && amount > 0 ? iv2((amount - 1) % size, (amount - 1) / size) : iv2(-1, -1);
}
internal int mr_asked(const struct treaty *t) {   // treaty t is a vassal's request for a mine
    return t->n == 1 && t->item[0].kind == TI_MINE && t->item[0].by == t->to && is_vassal(t->from) && g_lord[pslot(t->from)] == t->to;
}
internal int mr_valid(int l, int v, int res, int amount) {   // lord l can lend its vassal v that mine: not lent to another vassal meanwhile
    ivec2 p = mr_tile(amount);
    return res >= 4 && res <= 6 && is_vassal(v) && g_lord[pslot(v)] == l && !mr_lent((unsigned)l, p) && mr_mine(p, res) != NULL;
}
// what the right to a mine is worth to AI ai, in points: given by it to its vassal h, got from its lord h
internal float mr_points(const struct treaty_item *it, int ai, int h) {
    double d = 0;
    if (it->by != ai) return g_wk[pslot(ai)].mine_short_of[it->res & 7] > 0 ? 20 : 5;
    if (!mr_spare(ai, it->res & 7)) return -40;
    return persona_value(player_at(ai), player_at(h), "attitude.mining_rights", &d, NULL, 0) == 1 ? (float)(d * 100) : 0;
}
internal void mr_grant(int l, int v, int res, int amount) {
    ivec2 p = mr_tile(amount);
    uint32_t now = game_time() ? game_time() : 1;
    struct mr_right *r = mr_at((unsigned)v, p);
    for (int k = 0; k < MR_MAX && !r; k++) if (!g_mr[pslot(v)].r[k].state) r = &g_mr[pslot(v)].r[k];
    if (!r) return;
    memset(r, 0, sizeof *r);
    r->lord = (uint8_t)l, r->res = (uint8_t)res, r->x = (short)p.x, r->y = (short)p.y, r->ox = r->oy = -1, r->since = now;
    int od = MR_DROP * MR_DROP + 1;
    FOR_PLAYER_UNITS(u, player_at(v)) {
        ivec2 q = unit_get_tile(u);
        int d = ivec2_dist2(q, p);
        if (d < od && unit_alive(u) && unit_type_id(u) == UT(B_SETTLEMENT) && !mr_ground((unsigned)v, q, 0)) od = d, r->ox = (short)q.x, r->oy = (short)q.y;
    }
    r->state = MR_LENT;
    g_mr[pslot(v)].next = now + MR_NEXT_MS;
    g_mr[pslot(v)].refused = 0;
    g_mr_n[1]++;
    if (g_log) fprintf(g_log, "# mining: P%d may work the %d mine at %d,%d of its lord P%d from %.1f min on\n", v, res, p.x, p.y, l, now / 60000.0);
}
internal void mr_refused(const struct treaty *t, float points) {   // refused, or unanswered (points: what that costs its lord)
    int v = pslot(t->from), n = g_mr[v].refused;
    if (!mod_ai(v)) return;
    g_mr[v].next = game_time() + (MR_ASK_MS << (n < 2 ? n : 2));
    if (n < 250) g_mr[v].refused++;
    g_mr_n[2]++;
    op_event(OP_REFUSED, v, t->to, points, 0);
    if (g_log) fprintf(g_log, "# mining: P%d gets no right to a mine of its lord P%d at %.1f min (refused %d times)\n", v, t->to, game_time() / 60000.0, g_mr[v].refused);
}
internal const char *mr_wont(int ai) {   // why AI ai can't ask now, nothing done (ai/deeds.c)
    struct treaty t;
    return game_time() < g_mr[pslot(ai)].next ? "it asked for a mine lately" : mr_treaty(ai, 0, &t);
}
// vassal ai asks its lord now: 1 done (answered at once by an AI, waiting for a human), 0 not - *why (may be NULL)
internal int mr_make(int ai, int only, uint32_t now, const char **why) {
    struct treaty t;
    const char *no = mr_treaty(ai, only, &t);
    if (why) *why = no;
    if (no) return 0;
    int l = t.to, res = t.item[0].res;
    ivec2 p = mr_tile(t.item[0].amount);
    ee_player *pl = player_at(ai), *ph = player_at(l);
    if (!only && say_first(pl, L_ASK_MINE, ph, NULL, deed_again, DEED_MINE, l, 0)) return 1;
    g_mr[ai].next = now + MR_ASK_MS;
    g_mr_n[0]++;
    if (g_log) fprintf(g_log, "# mining: P%d at %.1f min asks its lord P%d (%s) for the %d mine at %d,%d: %d citizens without a place at its own; opinion %.0f, its lord's of it %.0f\n",
                       ai, now / 60000.0, l, mod_ai(l) ? "AI" : "human", res, p.x, p.y, g_wk[ai].mine_short_of[res], g_opinion[ai][l], g_opinion[l][ai]);
    if (!mod_ai(l)) {
        int at[2] = { p.x, p.y };
        g_trade.human_at[l] = now ? now : 1;
        treaty_proposed(&t);
        flare_add(player_flares_at(ph), at, 3, ph, -1, 1);
        return 1;
    }
    const char *hard = NULL;
    float s = treaty_score(&t, l, &hard);
    persona_say(ph, s > 0 ? L_GRANT_MINE : L_REFUSE_MINE, pl, NULL);
    if (s > 0) treaty_carry_out(&t); else mr_refused(&t, -3);
    return 1;
}
// vassal v gives the mine back: its Settlement by it taken down (not at war with who was its lord)
internal void mr_end(ee_player *pl, int v, struct mr_right *r, uint32_t now, const char *why) {
    static ee_unit **go;
    int n = 0, war = relation_of(v, r->lord) == REL_ENEMY || relation_of(r->lord, v) == REL_ENEMY;
    ivec2 p = iv2(r->x, r->y);
    r->state = MR_OVER, r->until = now + MR_AGAIN_MS;
    g_mr_n[3]++;
    if (!war)
        FOR_PLAYER_UNITS(u, pl) {
            ivec2 q = unit_get_tile(u);
            if (!unit_alive(u) || unit_type_id(u) != UT(B_SETTLEMENT) || ivec2_dist2(q, p) > MR_DROP * MR_DROP || (q.x == r->ox && q.y == r->oy) || mr_ground((unsigned)v, q, 0)) continue;   // (by another mine it still works)
            list_add(go, n, u);
        }
    if (g_log) fprintf(g_log, "# mining: P%d gives the %d mine at %d,%d back to P%d at %.1f min after %.1f min: %s - %d Settlements taken down\n", v, r->res, p.x, p.y, r->lord,
                       now / 60000.0, (now - r->since) / 60000.0, why, n);
    if (war) memset(r, 0, sizeof *r);
    for (int k = 0; k < n; k++) if (unit_is_built(go[k])) unit_destroy(go[k], 1, 0, 0); else foundation_take_up(go[k]);
}
// each look of an AI's work (work.c work_tick), before its sites are listed: who is at the mines it has the right to
internal void mr_look(ee_player *pl, int v, uint32_t now) {
    static uint32_t log_t[PLAYER_SLOTS];
    int lent = 0, own = 0, minute = g_log && (!log_t[v] || now < log_t[v] || now - log_t[v] >= 60000);
    for (int k = 0; k < MR_MAX; k++) {
        struct mr_right *r = &g_mr[v].r[k];
        if (r->state == MR_OVER && now >= r->until) memset(r, 0, sizeof *r);
        if (r->state != MR_LENT) continue;
        ivec2 p = iv2(r->x, r->y);
        int l = r->lord;
        ee_player *ph = player_at(l);
        ee_unit *u = mr_mine(p, r->res);
        if (!is_vassal(v) || g_lord[v] != l || !ph || is_out(ph)) { mr_end(pl, v, r, now, "no longer its lord's vassal"); continue; }
        if (!u) { mr_end(pl, v, r, now, "the mine is empty"); continue; }
        if (mr_workers(ph, u)) {
            if (!r->there) {
                r->there = now ? now : 1;
                if (!r->told) persona_say(pl, L_LEAVE_MINE, ph, NULL);
                r->told = 1;
                if (g_log) fprintf(g_log, "# mining: P%d's lord P%d has citizens at the %d mine at %d,%d at %.1f min - its own leave\n", v, l, r->res, p.x, p.y, now / 60000.0);
            }
            r->last = now;
        } else if (r->there && now - r->last >= MR_REST_MS) r->there = 0;
        if (r->there && r->last - r->there >= MR_TAKEN_MS) { mr_end(pl, v, r, now, "its lord works it itself"); continue; }
        if (mod_ai(l) && g_wk[l].mine_short_of[r->res] > 0) {
            if (!r->wants) r->wants = now ? now : 1;
            if (now - r->wants >= MR_TAKEN_MS) { mr_end(pl, v, r, now, "its lord needs it itself"); continue; }
        } else r->wants = 0;
        lent++;
        if (minute) own += mr_workers(pl, u);
    }
    if (!minute || !lent) return;
    log_t[v] = now ? now : 1;
    fprintf(g_log, "# mining: P%d at %.1f min works %d mines of its lord P%d with %d citizens\n", v, now / 60000.0, lent, g_lord[v], own);
}
// ... after its citizens got their work: those still at a mine it may no longer work go home
internal void mr_leave(unsigned v, ee_unit *u) {
    ivec2 q = unit_get_tile(u), d = iv2(0, 0);
    int bd = 0x7FFFFFFF;
    for (int k = 0; k < g_tv_odrop_n[v]; k++) { int e = ivec2_dist2(g_tv_odrop[v][k], q); if (area_id(g_tv_odrop[v][k], 2) == area_id(q, 2) && e < bd) bd = e, d = g_tv_odrop[v][k]; }
    if (bd < 0x7FFFFFFF) unit_goal(u, goal_move((float)d.x + 0.5f, (float)d.y + 0.5f), 0, 0x1F40);
}
// diplo mine V [RES]: vassal V asks its lord for a mine now, whatever its rules say; RES: of that resource, short of it or not
internal int mr_cmd(char *out, const char *args) {
    int a = 0, res = 0;
    const char *why = NULL;
    if (sscanf(args, "mine %d %d", &a, &res) < 1) return 0;
    if (res && (res < 4 || res > 6)) { REPLY("error: diplo mine V [RES] - 4 stone, 5 gold, 6 iron\n"); return 1; }
    if (!mr_make(pslot(a), res, game_time(), &why)) REPLY("P%d doesn't ask for a mine: %s", a, why ? why : "?");
    else REPLY("P%d asks P%d for a mine", a, g_lord[pslot(a)]);
    REPLY(" (short %.2f; asked %u, granted %u, refused %u, given back %u)\n", mines_short(a), g_mr_n[0], g_mr_n[1], g_mr_n[2], g_mr_n[3]);
    for (int k = 0; k < MR_MAX; k++) {
        const struct mr_right *r = &g_mr[pslot(a)].r[k];
        ee_unit *u = r->state ? mr_mine(iv2(r->x, r->y), r->res) : NULL;
        if (r->state) REPLY("  the %d mine at %d,%d of P%d: %s, its citizens there %d, the lord's %d\n", r->res, r->x, r->y, r->lord, r->state == MR_OVER ? "given back" : r->there ? "left to its lord" : "worked",
                            u ? mr_workers(player_at(a), u) : 0, u && player_at(r->lord) ? mr_workers(player_at(r->lord), u) : 0);
    }
    return 1;
}
