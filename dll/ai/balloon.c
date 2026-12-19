// THE BALLOON - a look at the enemy's land from the air. Included by eeaimod.c after airguard.c.
// The player 2026-12-19, to building up anti-air ahead once an enemy airport or bombers are seen ("yes"). It knew of
// none: in tests/scenarios/air_raid_grown.eeai (Small Islands, P2's two airports standing 16 minutes, its 30 B-17s
// coming two at a time over 12) P3 had none of them in its memory when the first bombs fell, 6 games of 6 - nothing of
// its looks at an enemy across the water before it lands there or has fighters (airguard.c LOOK).
// So once an enemy has reached World War I it keeps one balloon - the Observation Balloon, the Hot Air Balloon of an
// epoch before it (100 wood and 100 gold at a Town Center or Capitol, no weapon, sight 11, over land and water, to the
// Modern Age) -, from BL_CITS citizens on, the economy's money (priority.c's row "scout" holds it). One lost: the next after BL_AGAIN, twice as long each
// time (BL_AGAIN_MAX at most).
//   ITS ROUND - the middles of the BL_CELL x BL_CELL tiles cells of land that is not its own, the one not looked at for
//     longest for the way (BL_FRESH at least): those by enemy buildings it remembers count BL_KNOWN times, they are
//     where an airport goes up. Over the middle, or up to BL_ASIDE beside it.
//   THE DARK - (the player 2026-12-19: "the ballon has good use to explore the land") it is ordered for the unexplored
//     alone too, while BL_DARK_SHARE of the map is, whatever the enemies' epoch: from the Hot Air Balloon's on. A cell
//     counts by its share unexplored, the nearest to its base first; what lies there - land or sea - it sees only then.
//     The fighters look at the same land (airguard.c LOOK): whatever one looked at in BL_FRESH it leaves.
//   ONLY WHERE IT CAN STOP - the game sends no balloon onto ground that is neither land nor sea (cliffs, mountains): it
//     stays where it is or stops short, and the first version hung there, 40% of its minutes on islands. No such place
//     is chosen; one it stands still on the way to (BL_STILL_MS) is left for BL_BAD_MS.
//   OUT OF REACH - no place and no way through the reach of an anti-air gun or unit it remembers (intel.c; BL_MARGIN
//     tiles more); none left: it waits by its base. Hit on its way it turns home, and the place it was hit at counts as
//     a gun's for BL_HIT_MS.
// What it sees is what every part knows then (intel.c), the anti-air's size for an airport or bombers known first of all
// (defence.c aa_strong: 2 guns and 4 units while it knew of none, 5.5 and 8 when the first raid came). "# balloon:" lines.
// MEASURED (air_raid_grown.eeai, 70 minutes, 40 games each, without / with): citizens killed from the air 94 (se 6) / 49
// (6), citizens at minute 29 82 / 77, 38 57 / 78, 45 72 (5) / 89 (4), towns dead at the end 7 / 1. Tried and left out: more
// anti-air yet for each airport known (8 for one, 18 for two) with the row "air" only until 6 stand - 62 citizens
// killed, fewer guns standing at minute 30 (3.2 for 5.5) as they waited behind the other rows.
// Without raids (air_rich, Continental large from epoch 10, 60 minutes, 16 mirrored games, one AI of four without it
// against the same seat with it): soldiers +4 (7), kills -18 (17), losses +5 (15) - level: it costs nothing there.
// THE DARK MEASURED (the map unexplored, reveal_map=0, large, from epoch 8, 70 minutes, 10 games = 40 AIs each, without a
// balloon / with): land unexplored at minute 30 / 60 Continental 67, 41% / 40, 3%, Small Islands 88, 50% / 56, 18%; mines
// known at minute 40 57 / 89% and 36 / 61%; citizens at minute 40 127 / 129 and 114 / 123; settlements and islands held
// the same - knowing the mines is not what holds its expansion back. air_raid_grown with it, 30 new seeds: citizens
// killed from the air 86 / 40, dead towns 4 / 0. Left out: the enemy's land to the fighters alone once it has two - they
// hardly ever look (airguard.c), the land would go unseen.
#define BL_EVERY 3000
#define BL_CELL 12
#define BL_CELLS (600 / BL_CELL)
#define BL_CITS 25
#define BL_AGAIN 180000
#define BL_AGAIN_MAX 1200000
#define BL_FRESH 180000
#define BL_OLD 1800000
#define BL_KNOWN 4.0f
#define BL_ASIDE 5
#define BL_MARGIN 3.0f
#define BL_HIT_R 13.0f
#define BL_HIT_MS 600000
#define BL_LEG_MS 240000
#define BL_GUNS 512
#define BL_HITS 8
#define BL_DARK_W 2.0f      // a cell all unexplored counts as that many of one not looked at for BL_OLD
#define BL_DARK_MIN 0.2f     // a cell less unexplored is none
#define BL_DARK_SHARE 0.25f  // of the map unexplored: a balloon for that alone
#define BL_STILL_MS 9000     // not a tile further in this long: it stands
#define BL_BAD 16
#define BL_BAD_R 2
#define BL_BAD_MS 600000
internal int g_balloon = 3, g_v_balloon = -1;   // [autotest] balloon, v_balloon: 1 the balloon, 2 THE DARK
#define BALLOON(idx) PV(idx, g_v_balloon, g_balloon)
internal struct bl_st {
    uint32_t t, ask_t, leg_t, lost_t, log_t;
    int id, hp, home;        // the balloon's serial (0 none), its hit points at the last look, on its way home
    ivec2 at, to;            // where it was; where it is going
    struct { ivec2 p; uint32_t t; } hit[BL_HITS]; int nhit;
    ivec2 was; uint32_t was_t;   // the tile it was on when it last moved, when
    struct { ivec2 p; uint32_t t; } bad[BL_BAD]; unsigned nbad;   // places it did not get to
    unsigned legs, lost, hits, held, dark;   // dark: the legs to the unexplored
} g_bl[PLAYER_SLOTS];
internal int bl_type(int t) { return t == UT(A_BALLOON10_OBSERVATION_BALLOON) || t == UT(A_BALLOON09_HOT_AIR_BALLOON); }
internal int scout_type(int t) { return t == UT(DOMESTIC_WOLF) || bl_type(t); }   // trained as citizens are: the economy's money, a Town Center's queue (econ.c)
struct bl_gun { vec2 p; float r; };
internal int bl_guns(unsigned idx, const struct bl_st *b, uint32_t now, struct bl_gun *g) {
    const struct intel *in = &g_intel[idx];
    int n = 0;
    for (int k = 0; k < in->n && n < BL_GUNS; k++) {
        const struct intel_rec *r = &in->r[k];
        ee_unit_type *td = r->x >= 0 && r->hp > 0 ? type_data(r->type) : NULL;
        ee_player *o = td ? player_at(r->owner) : NULL;
        if (!o || !ah_aa(td) || unit_type_get_class_id(td) == CLS_AIRPLANE || unit_type_get_class_id(td) == CLS_PLANET_SPACESHIP) continue;
        g[n].p = v2((float)r->x, (float)r->y); g[n++].r = unit_type_get_range(td) + BL_MARGIN;
    }
    for (int k = 0; k < b->nhit && n < BL_GUNS; k++)
        if (now >= b->hit[k].t && now - b->hit[k].t < BL_HIT_MS) { g[n].p = v2((float)b->hit[k].p.x, (float)b->hit[k].p.y); g[n++].r = BL_HIT_R; }
    return n;
}
// the way from a to c (a its place now: guns it stands under already don't hold it) passes no gun's reach
internal int bl_clear(const struct bl_gun *g, int n, ivec2 a, ivec2 c) {
    for (int k = 0; k < n; k++) {
        float r2 = g[k].r * g[k].r;
        ivec2 q = iv2((int)g[k].p.x, (int)g[k].p.y);
        if ((float)ivec2_dist2(c, q) <= r2) return 0;
        if ((float)ivec2_dist2(a, q) > r2 && ivec2_seg_dist2(q, a, c) <= r2) return 0;
    }
    return 1;
}
// the share of cell x, y (BL_CELL) player idx hasn't explored
internal float bl_dark(unsigned idx, ee_tile **tiles, int size, int x, int y) {
    int n = 0, all = 0;
    for (int b = y * BL_CELL; b < (y + 1) * BL_CELL && b < size; b += 2)
        for (int a = x * BL_CELL; a < (x + 1) * BL_CELL && a < size; a += 2) {
            ee_tile *t = tiles[b * size + a];
            if (!t) continue;
            all++; n += !xp_known(t, idx);
        }
    return all ? (float)n / (float)all : 0;
}
// the share of the map it hasn't explored (explore.c's count)
internal float bl_dark_map(unsigned idx) {
    const struct xp_st *e = &g_xp[idx];
    if (!e->left || e->map != game_map() || e->size <= 0) return 0;
    int n = 0;
    for (int c = 0; c < e->n * e->n; c++) n += e->left[c] == 0xFFFF ? XP_CELL * XP_CELL : e->left[c];
    return (float)n / ((float)e->size * (float)e->size);
}
internal int bl_bad(const struct bl_st *b, ivec2 q, uint32_t now) {
    for (unsigned k = 0; k < b->nbad && k < BL_BAD; k++)
        if (now - b->bad[k].t < BL_BAD_MS && ivec2_dist2(q, b->bad[k].p) <= BL_BAD_R * BL_BAD_R) return 1;
    return 0;
}
internal int bl_next(ee_player *pl, unsigned idx, const struct bl_gun *g, int ng, ivec2 from, ivec2 base, ivec2 *out) {
    static uint8_t known[BL_CELLS][BL_CELLS];
    const struct intel *in = &g_intel[idx];
    struct tv_st *tv = &g_tv[idx];
    ee_map *map = game_map();
    ee_tile **tiles = map_tile_table();
    int bits = BALLOON(idx);
    int size = map ? (int)map_get_size(map) : 0, tvn = tv->version == g_ter.version ? tv->n : 0, found = 0;
    memset(known, 0, sizeof known);
    for (int k = 0; k < in->n; k++) {   // the cells by an enemy building it remembers
        const struct intel_rec *r = &in->r[k];
        ee_player *o = r->kind == 0 && r->x >= 0 ? player_at(r->owner) : NULL;
        if (!o || !is_enemy(pl, o)) continue;
        for (int x = r->x / BL_CELL - 1; x <= r->x / BL_CELL + 1; x++)
            for (int y = r->y / BL_CELL - 1; y <= r->y / BL_CELL + 1; y++)
                if (x >= 0 && y >= 0 && x < BL_CELLS && y < BL_CELLS) known[x][y] = 1;
    }
    float best = 0;
    for (int x = 0; x < BL_CELLS && x * BL_CELL < size; x++)
        for (int y = 0; y < BL_CELLS && y * BL_CELL < size; y++) {
            ivec2 c = iv2(x * BL_CELL + BL_CELL / 2, y * BL_CELL + BL_CELL / 2);
            if (c.x >= size || c.y >= size) continue;
            float dark = bits & 2 && tiles ? bl_dark(idx, tiles, size, x, y) : 0;
            if (dark < BL_DARK_MIN) dark = 0;
            if (!dark && !area_id(c, 2)) continue;   // the sea is looked at once
            unsigned r = ter_near(c.x, c.y);
            if (r < (unsigned)tvn && tv->t[r].role != TVR_NONE && !known[x][y] && !dark) continue;   // its own
            uint32_t ago = intel_looked_ago(pl, c.x, c.y);
            if (ago < BL_FRESH && !dark) continue;
            float v = (float)(ago < BL_OLD ? ago : BL_OLD) * (known[x][y] ? BL_KNOWN : 1.0f) / (30.0f + sqrtf((float)ivec2_dist2(from, c)));
            if (dark) {   // THE DARK: nearest its base first
                float w = BL_DARK_W * dark * (float)BL_OLD / (30.0f + sqrtf((float)ivec2_dist2(from, c)) + 0.5f * sqrtf((float)ivec2_dist2(base, c)));
                if (w > v) v = w;
            }
            if (v <= best) continue;
            static const int d[9][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 1, 1 }, { -1, -1 }, { 1, -1 }, { -1, 1 } };
            for (int k = 0; k < 9; k++) {
                ivec2 q = iv2(c.x + d[k][0] * (k > 4 ? BL_ASIDE * 7 / 10 : BL_ASIDE), c.y + d[k][1] * (k > 4 ? BL_ASIDE * 7 / 10 : BL_ASIDE));
                if (q.x < 2 || q.y < 2 || q.x >= size - 2 || q.y >= size - 2 || (!area_id(q, 2) && !area_id(q, 1)) || bl_bad(&g_bl[idx], q, game_time()) || !bl_clear(g, ng, from, q)) continue;
                best = v; *out = q; found = dark ? 3 : 1 + known[x][y];
                break;
            }
        }
    return found;
}
internal void balloon_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pslot(player_get_index(pl));
    struct bl_st *b = &g_bl[idx];
    if (now < b->t) { memset(b, 0, sizeof *b); g_bl_want[idx] = 0; }   // a new game
    if (!BALLOON(idx) || (b->t && now - b->t < BL_EVERY)) return;
    b->t = now ? now : 1;
    ee_unit *u = NULL;
    FOR_PLAYER_UNITS(q, pl) if (bl_type(unit_type_id(q)) && unit_alive(q) && unit_on_map(q) && (!u || unit_get_serial(q) == b->id)) u = q;
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!build_mgr_has_base(bm) || !um) return;
    ivec2 base = build_mgr_get_base(bm);
    if (b->id && (!u || unit_get_serial(u) != b->id)) {
        b->id = 0; b->lost++; b->lost_t = now ? now : 1;
        b->hit[b->nhit % BL_HITS].p = b->at; b->hit[b->nhit % BL_HITS].t = now; if (b->nhit < BL_HITS) b->nhit++;
        if (g_log) log_locked("# balloon: P%u at %.1f min: lost at %d,%d (%u so far)\n", idx, now / 60000.0, b->at.x, b->at.y, b->lost);
    }
    g_bl_want[idx] = 0;
    if (!u) {
        int air = 0, bits = BALLOON(idx);
        for (int o = 1; o < PLAYER_SLOTS && !air; o++) { ee_player *op = player_at(o); air = op && op != pl && is_enemy(pl, op) && current_epoch(op) + 1 >= 10; }
        uint32_t wait = BL_AGAIN;
        for (unsigned k = 1; k < b->lost && wait < BL_AGAIN_MAX; k++) wait *= 2;
        int t = ut_has(UT(A_BALLOON10_OBSERVATION_BALLOON)) && prio_buildable(pl, UT(A_BALLOON10_OBSERVATION_BALLOON)) ? UT(A_BALLOON10_OBSERVATION_BALLOON)
              : ut_has(UT(A_BALLOON09_HOT_AIR_BALLOON)) && prio_buildable(pl, UT(A_BALLOON09_HOT_AIR_BALLOON)) ? UT(A_BALLOON09_HOT_AIR_BALLOON) : 0;
        if (g_autotest && g_log && now - b->log_t >= 60000) {   // DIAG
            b->log_t = now ? now : 1;
            log_locked("# balloon: P%u at %.1f min: none - enemy epoch %d, type %d, %d citizens, %u lost, last asked %u\n", idx, now / 60000.0, air, t, unit_mgr_citizens(um), b->lost, b->ask_t);
        }
        if (!air && !(bits & 2 && bl_dark_map(idx) >= BL_DARK_SHARE)) return;
        if (!t || unit_mgr_citizens(um) < BL_CITS || (b->lost_t && now - b->lost_t < wait) || (b->ask_t && now - b->ask_t < 120000)) return;
        g_bl_want[idx] = t;
        int req[4] = { t, 1, 0, 0 };
        unsigned got = 0;
        hook_train_units(um, req, (uintptr_t)&got);
        b->ask_t = got ? now : 0;   // ordered: 2 minutes for it to come (45 s of training, after the citizens queued before it); refused: asked again the next round, its price held meanwhile (priority.c's row "scout")
        if (got) g_bl_want[idx] = 0;
        if (got && g_log) log_locked("# balloon: P%u at %.1f min: a type %d ordered\n", idx, now / 60000.0, t);
        return;
    }
    ivec2 p = unit_get_tile(u);
    int hp = unit_get_hp(u);
    if (!b->id) { b->id = unit_get_serial(u); b->hp = hp; b->leg_t = 0; b->home = 0; }
    b->at = p;
    if (!cl_take(u, CLP_TASK, CLW_EXPLORE, 60000)) return;
    if (hp < b->hp && !b->home) {   // hit: home
        int k = b->nhit < BL_HITS ? b->nhit++ : (int)(b->hits % BL_HITS);
        b->hit[k].p = p; b->hit[k].t = now; b->hits++; b->home = 1; b->leg_t = now ? now : 1; b->to = base;
        as_order(u, goal_move((float)base.x + 0.5f, (float)base.y + 0.5f));
    }
    b->hp = hp;
    int there = ivec2_dist2(p, b->to) <= (b->home ? 10 * 10 : 2 * 2);
    if (ivec2_dist2(p, b->was) > 0 || !b->was_t || now < b->was_t) { b->was = p; b->was_t = now ? now : 1; }
    if (b->leg_t && !there && now - b->leg_t >= BL_STILL_MS && now - b->was_t >= BL_STILL_MS) {   // it stands: the place can't be reached
        b->bad[b->nbad % BL_BAD].p = b->to; b->bad[b->nbad++ % BL_BAD].t = now;
        if (g_autotest && g_log) {
            ee_tile *q = map_tile_at(b->to.x, b->to.y);
            log_locked("# balloon: P%u at %.1f min: stands at %d,%d, %d,%d not reached (explored %d, land %u, sea %u; here land %u)\n", idx, now / 60000.0, p.x, p.y, b->to.x, b->to.y, q && xp_known(q, idx), area_id(b->to, 2), area_id(b->to, 1), area_id(p, 2));
        }
        there = 1; b->was_t = now ? now : 1;
    }
    if (!b->leg_t || there || now - b->leg_t > BL_LEG_MS) {
        static struct bl_gun g[BL_GUNS];
        int ng = bl_guns(idx, b, now, g), kind;
        ivec2 q;
        if ((kind = bl_next(pl, idx, g, ng, p, base, &q)) != 0) {
            b->home = 0; b->to = q; b->leg_t = now ? now : 1; b->legs++; b->dark += kind == 3;
            as_order(u, goal_move((float)q.x + 0.5f, (float)q.y + 0.5f));
        } else if (!b->home && ivec2_dist2(p, base) > 12 * 12) {   // nothing to look at, or all of it under guns
            b->held++; b->home = 1; b->to = base; b->leg_t = now ? now : 1;
            as_order(u, goal_move((float)base.x + 0.5f, (float)base.y + 0.5f));
        }
    }
    if (g_log && (!b->log_t || now - b->log_t >= 60000)) {
        b->log_t = now ? now : 1;
        log_locked("# balloon: P%u at %.1f min: at %d,%d (%d hit points) %s %d,%d; so far %u legs (%u to the unexplored, %.0f%% of the map still), hit %u times, %u lost, waited %u times\n",
                   idx, now / 60000.0, p.x, p.y, hp, b->home ? "home to" : "on its way to", b->to.x, b->to.y, b->legs, b->dark, 100.0f * bl_dark_map(idx), b->hits, b->lost, b->held);
    }
}
internal void balloon_install(const char *autotest_ini) {
    if (autotest_ini) { g_balloon = ini_int("autotest", "balloon", g_balloon, autotest_ini); g_v_balloon = ini_int("autotest", "v_balloon", -1, autotest_ini); }
}
