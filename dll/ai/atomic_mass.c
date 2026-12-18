// THE MASS ([autotest] v_atomic_mass; ATM_ON, airstrike.c - OFF until it is measured in whole games or the player's
// call). The player, 2026-12-14: "in mp its a classic to build up 100 or so nuclear bombers and overun the enemy".
// atomic.c flies one bomber a sortie and only where it comes back: everything worth a bomb behind a ring of guns stays
// ("the guns on the way" - against AIs every blast worth a sortie from minute 26 on, atomic.c MEASURED). What many at
// once do there (tests/probes/atomic_mass.eeai, B-29s by a script at nine Houses ringed by 88mm AA Guns, each bomber at
// a gun of its own, 2026-12-14): 10 strung out against 8 guns all lost for 3 guns; 10 in together 7 lost, 6 guns and
// every House gone; 16 together 8 lost, 16 against 4 guns 2 lost, everything gone both times. The guns' fire is the
// same however many come - each gun on one aircraft at a time, 60 a second at a B-29's 750 hit points, from when the
// first is in its reach until a bomb has fallen on it (its reach's flight and the bomb's fall: 11 to 12.5 s of the
// eight guns' whole fire) - about a bomber a gun at most; a bomber shot down takes its bomb with it, so the guns it
// was for stand and go on. So a strike is laid as a whole:
// - THE STRIKE (atm_plan, every AT_EVERY after the lone sorties): round a blast the lone bomber does not fly at
//   (atomic.c's candidates "the guns on the way" and "none worth it": the ATM_MAINS most worth, ATM_ZONE apart) up to
//   ATM_VAL blasts within ATM_ZONE of it (atm_blasts: the most worth first, each ATM_MORE_X a bomber's price, no two
//   within two blasts' radius - the candidates are a cell's best, and the best middle may lie beside it); THE GUNS it bombs: those it sees (the picture's seen ones: a bomb needs a unit to fall
//   on) that reach a bomber's way to one of those or to one of the guns themselves - within ATM_ZONE and their reach of
//   the first, and further out on the way each whose fire while it is bombed (its reach's flight and ATM_FIRE_S) is
//   less than its fire at the bombers passing in and out (all but one the way only grazes): the strike bombs its way
//   in, the nearest first - the bombers enter the first reach together and fly on, each gun's bomber with the others
//   when its reach begins; a bomb for each blast and for each such gun no other bomb takes with it (AT_BLAST_IN inside a blast).
//   What it expects to lose: each gun bombed its fire for its reach's flight and ATM_FIRE_S, every other gun on the way
//   (remembered, assumed, not round the target) its fire the way in and out, the enemy's fighters a fight each - over
//   a bomber's hit points, all of it on one bomber after the other as the guns aim (the most it loses: fire spread
//   over several brings them home damaged). It needs a bomber a bomb and ATM_SPARE x those lost more (the bombs of the
//   lost: the spare ones double the guns, the nearest first), flies where what the bombs take - the blasts, a gun's
//   price for each bombed - is worth ATM_GO_X x the bombers lost, never with its own side in a blast (a gun's too).
// - TOGETHER (atm_begin, atm_watch every AT_WATCH): the bombers ready whose flight reaches (the way to the point, the
//   wait for the last, in - a B-29 flies 100 s, 76 tiles by the bombers' reach: an Airport sends up one plane every
//   AT_DECOY_NEXT s, so the first of ten in one Airport has circled a third of its flight before the last is up; the
//   player, 2026-12-14: "thats why mass strikes like this needs multiple airfields" - while one's flight does not hold
//   the last one up stays home, THE AIRFIELDS) fly to a point out of every known gun's reach on the way in (at_stage) and
//   are kept there (a plane at its point flies on); all there, or ATM_GATHER_S after the last one's reckoned way with
//   as many as it needs - else called off, home with their bombs -, each is sent at its target when it is as far from
//   the guns' reach as the farthest of them was at that look, its turn counted (at_turn_s): into that reach together.
//   From there THE LAST LOOK's rules but two: no bomber turns for its hit points or its blast's worth (the strike was
//   reckoned with its losses; one that turns under the guns is lost for nothing). Its target gone (another's bomb took
//   it): at the strike's next that stands, the one with the fewest bombs on their way, a gun first (atm_retarget); none
//   left: home with its bomb. Their bombs gone they fly home, are armed again, and what the guns covered is the lone
//   sortie's from then on.
// - THE STOCK (atm_train): beyond the lone sortie's AT_MAX one more is bought while a strike worth ATM_BUY_X its losses
//   needs more than it has, ATM_MAX at most - only out of what its stock holds beyond the savings and the buildings laid
//   (never saved for: a fleet of them is what is left over, not the army's money), an Airport more asked for with
//   every ATM_PER_PORT of them and when its Airports are full.
// MEASURED 2026-12-14 (tests/probes/atomic_mass_ai.eeai: 16 B-29s, an outpost of 36 Houses in four blocks and 4 guns):
// seven strikes flown, 1 to 3 bombers lost each (3.9 expected), every target down each time, a bomber whose target
// another's bomb took at the next standing gun; the survivors ready again (armed at take-off, atomic.c). 8 guns there:
// "not worth the bombers it would lose" (worth 8920 against 7.7 bombers); 10 bombers: "too few ready" (it needs 11
// to 13). Buying them (30000 of everything, three Airports): a B-29 takes 150 s an Airport, a strike of 9 flew at 11
// min. Whole games (air_rich, Continental, 4 AIs, epoch 10, 60 min, 10 mirrored, two AIs with it): no bomber bought,
// no strike - a town's blasts there are worth about 3500 behind one gun round them and 3 to 5 more on the way, which
// it did not bomb then (beyond ATM_ZONE) and reckoned at their fire in and out: 18 to 32 bombers lost. Since then
// the guns on the way are bombed too (THE STRIKE) - and by price even that pays only where much stands behind few
// guns: a fleet that ends a game is worth more than its targets' prices (THE FLEET).
// - THE FLEET ([autotest] v_atomic_fleet, ATF_ON - off until measured; the player 2026-12-14, asked whether an AI
//   should save up for such a fleet as a way to end a game, a strategy some personalities pick: "yes"): an AI whose
//   plan plays the air ATF_AIR_F or more (plans.c: air power, or its personality leaning far to the air) saves for
//   the bombers of the best strike it knows (savings.c SV_AIR, as the lone sortie's: a bomber's price held from its
//   other military orders; no more ordered than its Airports build at once) and flies it for what it opens, not its
//   targets' prices: a blast's buildings and citizens ATF_ECON_X their price (the player 2026-12-14: "even if many
//   bombers are lost, the economic demage is potentialy severe, disrupting infrastructure isnt only the resources,
//   but also the tim it will take to repair"), worth ATF_X x the bombers lost, and at most ATF_LOSE of the bombers it
//   needs lost (he, to 18 to 33 bombers losing 10 to 20 at a town: "sounds resonable", two full Airports). A gun on the
//   way that it does not see - remembered, assumed by a town it has not looked at, where a bomber was lost - does not
//   stop it (whole games, 2026-12-14: "1 gun, 7 more on the way not bombed", 38 bombers reckoned lost - a base's
//   guns are mostly out of its sight): a bomber more for each, its fire ATF_SEE_S longer; those go in at the guns it
//   knows, and a gun that shows as the strike goes in is its target from the next look on (atm_tick), the next
//   free bomber's. What the guns covered is the lone sorties' after it - bombers that fly again and again.
//   MEASURED 2026-12-14: the probe with a gun on the way (FAR 75, WAY 1, 20 B-29s): 17 and 20 sent, 5 guns and 4
//   blasts all down, 5 and 6 bombers lost (4.8 and 4.2 expected). Whole games (as above, v_atomic_fleet=2 on two AIs,
//   twice 10): no bomber bought - the strikes it could lay there need 18 to 33 bombers and lose 10 to 20 of them to
//   the AIs' guns (20 to 36 anti-air buildings an AI) and fighters: beyond ATF_LOSE; B - A noise (alive -0.15 both
//   times with nothing bought, se 0.08 and 0.13). Saving in the probe's start economy (BUY, GIFT 0): stalled at 0 to
//   15% six times in 30 min - research and buildings spend what it saves (savings.c: not held from those). NOT
//   measured: a saving in a grown economy, a strike into guns that show only as it goes in.
//   With ATF_ECON_X 3 and ATF_LOSE 0.7 (20 more whole games, seeds 1-10): a town's strike worth 12000 to 19000 (3500
//   to 4400 by price), "too few bombers ready" most of the time - the saving stalls, research and buildings take
//   the money first: 0 to 3 bombers bought an AI, no strike flown. B - A seeds 1-5 alive +0.15 (se 0.08), workers
//   +24 (12), losses -25 (8.4); seeds 6-10 alive 0, workers -2 (11), losses -11 (11), razed -7 (4) - without a
//   strike flown, the saving's hold on the other military orders at most.
// No escort of its own yet (airguard.c sw_escort is the lone sortie's). "# atomic mass:" at each strike laid, in,
// called off and over, and a line a minute: the strike it knows (blasts, guns, bombers expected lost, worth, bombers
// needed), what keeps it from flying, strikes, bombers sent and lost, bombs, targets down.
#define ATM_TG 24            // a strike's bombs' targets at most
#define ATM_VAL 10           // ... of them blasts as the lone sortie's
#define ATM_MORE_X 0.5f      // a blast beyond the first: worth this x a bomber's price
#define ATM_SEEN 320         // units round the first weighed as such a blast's middle
#define ATM_MAINS 4          // strikes weighed a look: at the first so many blasts behind guns
#define ATM_ZONE 16.0f       // those lie within this of the first, the guns bombed within this and their reach
#define ATM_FIRE_S 1.0f      // a gun bombed fires its reach's flight and this long (MEASURED: 11 to 12.5 s at a reach of 9.5 and 0.9 tiles a second)
#define ATM_SPARE 1.25f      // bombers beyond a bomb a target: this x those it expects to lose
#define ATM_GO_X 1.0f        // flown where what the bombs take is worth this x the bombers lost (what the guns covered is open after)
#define ATM_BUY_X 1.5f       // ... a bomber bought for one worth this
#define ATF_AIR_F 1.4f       // THE FLEET: an AI whose plan plays the air this much (plans.c plan_f: air power, or a personality leaning far to it)
#define ATF_X 0.5f           // ... flies and buys for a strike worth this x the bombers lost
#define ATF_LOSE 0.7f        // ... that loses at most this share of the bombers it needs
#define ATF_ECON_X 3.0f      // ... a blast's buildings and citizens at this x their price: rebuilt (its price and its builders' time again) and what they
                             //     would have made meanwhile - an estimate (the data's build times are 30-45 s whatever builds it), measured in whole games
#define ATF_SEE_S 3.0f       // ... a gun it does not see: bombed this much later than one it aimed at from the start
#define ATM_MAX 24           // bombers it buys for a strike at most (AT_N holds them)
#define ATM_PER_PORT 4       // ... an Airport asked for with every so many (their take-offs: 16 s)
#define ATM_STAGE_R 10.0f    // gathered: within this of the point ...
#define ATM_KEEP_R 6.0f      // ... ordered back to it beyond this
#define ATM_GATHER_S 25.0f   // waited for the last this long beyond its reckoned way
#define ATM_WAIT_S 8.0f      // a bomber's flight must reach: the way to the point, the wait for the last there and this long (their turns in), the way in
#define ATM_AGAIN_MS 60000   // a strike called off: none for this long
enum { ATMP_NONE, ATMP_GATHER, ATMP_IN, ATMP_TALLY };   // (ATMP_TALLY: every bomb gone, the last ones falling)
enum { ATMW_NONE, ATMW_PLAN, ATMW_WORTH, ATMW_FEW, ATMW_REACH, ATMW_WAIT, ATMW_GO, ATMW_N };
internal const char *const k_atmw[ATMW_N] = { "no strike to lay (nothing behind guns it sees, its own side in a blast, no point to gather at)", "-", "not worth the bombers it would lose", "too few bombers ready",
                                            "beyond their reach", "one called off a minute ago", "flown" };
struct atm_tg { int id; float x, y, w; uint8_t gun; };   // a bomb's target: its serial, its middle, its blast's worth, a gun
struct atm_plan { ivec2 at, stage, from; float ein, lose, worth; int need, ntg, ngun, nv, loose, nexp, owner; struct atm_tg tg[ATM_TG]; };   // (nv: the first of tg are the blasts; loose: guns on the way it does not bomb)
internal struct atm_st {
    uint8_t phase; int why;
    ivec2 at, stage; float ein, lose, worth;   // the strike out: its first blast, the point, from `at` where the guns' reach begins
    int need, n, id[AT_N], ntg, ngun; struct atm_tg tg[ATM_TG];
    uint32_t t0, go_t, arrive_t, order_t, off_t, end_t, log_t, reach_t;
    int want;                                  // THE STOCK: bombers the strike worth buying for needs (0 none)
    struct { ivec2 at; int ntg, ngun, need, loose; float lose, worth; } known;   // the best strike it could lay at the last look
    unsigned strikes, off, sent, in, bombs, lost, took, tg_all, tg_down, retargets, bought, ports, shown, whys[ATMW_N], looks;
    unsigned bombs0;                           // the bombs' count when the strike out began
} g_atm[PLAYER_SLOTS];
internal void atomic_mass_new_game(void) { memset(g_atm, 0, sizeof g_atm); }
internal void atm_note(unsigned idx, int what) {
    struct atm_st *m = &g_atm[pslot(idx)];
    if (what == ATMN_BOMB) m->bombs++;
    else if (what == ATMN_LOST) m->lost++;
}
internal float atm_d(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
// a strike at the blasts val[0 .. nv) from the Airport at `from`: THE GUNS, the bombs' targets, what it expects
// to lose, what the bombs take, the point to gather at, the bombers it needs; 0: none to lay (no gun it sees in the
// way, its own side in a gun's blast, more targets than ATM_TG, no point out of the guns' reach)
internal int atm_fleet(unsigned idx);
internal int atm_eval(ee_player *pl, unsigned idx, struct at_st *s, struct dct_st *a, ee_unit_type *atd, ee_unit_stats *ast, const struct at_cand *val, int nv, ivec2 from, struct atm_plan *p) {
    static float tk[AD_THREATS], t1[AD_THREATS];
    static uint8_t in[AD_THREATS], done[AD_THREATS];
    float tf[PLAYER_SLOTS] = { 0 }, tfx[PLAYER_SLOTS] = { 0 };
    const struct at_cand *g0 = &val[0];
    ivec2 at = iv2((int)g0->x, (int)g0->y);
    int o0 = (int)pslot(g0->owner);
    memset(p, 0, sizeof *p);
    p->at = at; p->from = from; p->nv = nv; p->owner = o0;
    memset(tk, 0, (size_t)a->n * sizeof *tk); memset(in, 0, (size_t)a->n); memset(done, 0, (size_t)a->n);
    for (int j = 0; j < nv; j++) {   // each gun's longest time on a bomber's way in
        memset(t1, 0, (size_t)a->n * sizeof *t1);
        dct_leg(a, from, iv2((int)val[j].x, (int)val[j].y), t1, j ? tfx : tf);
        for (int k = 0; k < a->n; k++) if (t1[k] > tk[k]) tk[k] = t1[k];
    }
    for (int more = 1, round = 0; more && round < 8; round++) {   // THE GUNS: seen, on a bomber's way - to a blast or to one of them -, round the target or cheaper bombed than passed
        more = 0;
        for (int k = 0; k < a->n; k++) {
            struct dct_threat *e = &a->t[k];
            if (in[k] || tk[k] <= 0 || e->kind || !unit_same(e->u, a->tid[k]) || !unit_alive(e->u) || !unit_on_map(e->u)) continue;
            if (sqrtf((float)ivec2_dist2(e->at, at)) > ATM_ZONE + e->r && e->r / a->speed + ATM_FIRE_S >= 2.0f * tk[k]) continue;   // (far out and only grazed: passed)
            in[k] = 1; more = 1;
            memset(t1, 0, (size_t)a->n * sizeof *t1);
            dct_leg(a, from, e->at, t1, tfx);
            for (int i = 0; i < a->n; i++) if (t1[i] > tk[i]) tk[i] = t1[i];
        }
    }
    float dmg = 0;
    int fleet = atm_fleet(idx);
    for (int k = 0; k < a->n; k++) {
        struct dct_threat *e = &a->t[k];
        if (tk[k] <= 0) continue;
        if (!in[k] && fleet && e->r / a->speed + ATM_FIRE_S + ATF_SEE_S < 2.0f * tk[k]) {   // THE FLEET: one it does not see (remembered, assumed) - a bomber more, at it when it shows
            float d = sqrtf((float)ivec2_dist2(e->at, at)) + e->r;
            dmg += e->dps * (e->r / a->speed + ATM_FIRE_S + ATF_SEE_S); p->nexp++;
            if (d > p->ein) p->ein = d;
            continue;
        }
        if (!in[k]) { dmg += e->dps * 2.0f * tk[k]; p->loose++; continue; }   // not bombed: its fire the way in and out
        float d = sqrtf((float)ivec2_dist2(e->at, at)) + e->r;
        dmg += e->dps * (e->r / a->speed + ATM_FIRE_S);
        if (d > p->ein) p->ein = d;
    }
    if (a->has_aa[o0] && !ah_looked(pl, at)) dmg += a->aadps[o0] * (2.0f * a->aar[o0] / a->speed + AT_OVER_S);   // (a gun assumed where it hasn't looked, as the lone sortie's way)
    struct dct_acc acc;
    memset(&acc, 0, sizeof acc);
    for (int o = 0; o < PLAYER_SLOTS; o++) acc.tin[o] = 2.0f * tf[o];
    dmg += dct_total(a, &acc);
    p->lose = dmg / (a->maxhp > 1.0f ? a->maxhp : 1.0f);
    int n = 0;
    float rin = s->area - AT_BLAST_IN;
    for (int j = 0; j < nv; j++) {
        const struct at_cand *g = &val[j];
        p->tg[n++] = (struct atm_tg){ g->id, g->x, g->y, g->w, 0 };
        p->worth += g->w;
    }
    for (;;) {   // a bomb for each gun no other bomb takes with it, the nearest to its Airport first
        int bk = -1, cov = 0, lone = 1, fr = 0;
        for (int k = 0; k < a->n; k++) if (in[k] && !done[k] && (bk < 0 || ivec2_dist2(a->t[k].at, from) < ivec2_dist2(a->t[bk].at, from))) bk = k;
        if (bk < 0) break;
        done[bk] = 1;
        vec3 q = unit_get_pos(a->t[bk].u);
        for (int i = 0; i < n; i++) {
            float d = atm_d(p->tg[i].x, p->tg[i].y, q.x, q.y);
            cov |= d <= rin; lone &= d > 2.0f * s->area;
        }
        if (cov) continue;
        float w = at_blast(pl, idx, atd, ast, NULL, q.x, q.y, s->area, AT_SAFE, &fr, NULL), gw = dct_worth(pl, a->t[bk].type) + 100.0f;
        if (fr || n >= ATM_TG) return 0;
        p->tg[n++] = (struct atm_tg){ a->tid[bk], q.x, q.y, w, 1 };
        p->worth += lone && w > gw ? w : gw;   // (a blast that overlaps another's: the gun alone)
        p->ngun++;
    }
    if (!p->ngun && !p->nexp) return 0;   // no gun it sees in the way: the lone sortie's (or guns it must look at first)
    p->stage = at_stage(a, from, at, p->ein);
    for (int k = 0; k < a->n; k++) if (sqrtf((float)ivec2_dist2(a->t[k].at, p->stage)) <= a->t[k].r + 2.0f) return 0;
    p->ntg = n;
    p->need = n + p->nexp + (int)ceilf(p->lose * ATM_SPARE);
    if (p->need < n + p->nexp + 1) p->need = n + p->nexp + 1;
    return 1;
}
// the blasts of a strike round g0 (within ATM_ZONE), the most worth first - any unit of the enemy's it sees as a
// middle but a citizen, none of its own side in the blast, no two within two blasts' radius, each worth ATM_MORE_X a
// bomber's price (the guns' fire is the same for one bomb more: a blast the lone sortie leaves is worth one)
internal int atm_blasts(ee_player *pl, unsigned idx, struct at_st *s, ee_unit_type *atd, ee_unit_stats *ast, const struct at_cand *g0, struct at_cand *val) {
    int fleet = atm_fleet(idx);
    static struct at_cand e[ATM_SEEN];
    int n = 0, nv = 0;
    for (struct grid_it it = grid_it_box((int)g0->x, (int)g0->y, (int)ATM_ZONE, 1); grid_it_next(&it) && n < ATM_SEEN; ) {
        ee_unit *u = it.u;
        ee_player *o = it.td ? unit_get_owner(u) : NULL;
        int c = it.td ? unit_type_get_class_id(it.td) : 0, t = it.td ? unit_type_get_id(it.td) : -1, fr = 0;
        if (!o || !(pslot(player_get_index(o))) || !is_enemy(pl, o) || !unit_alive(u) || !unit_on_map(u) || !seen_by(u, pl)) continue;
        if (is_air_class(c) || is_wall(t) || is_citizen_type(t) || c == CLS_PROJECTILE || c == CLS_BOMB || c == CLS_MISSILE || c == CLS_TORPEDO) continue;
        vec3 q = unit_get_pos(u);
        float wm = 0, w = at_blast(pl, idx, atd, ast, NULL, q.x, q.y, s->area, AT_SAFE, &fr, &wm);
        if (fleet) w = wm + (w - wm) * ATF_ECON_X;   // THE FLEET: the economy it disrupts
        if (fr || w < ATM_MORE_X * s->price) continue;
        e[n++] = (struct at_cand){ u, unit_get_serial(u), pslot(player_get_index(o)), 0, q.x, q.y, class_is_building(c) ? w : w * AT_STILL, wm };
    }
    while (nv < ATM_VAL) {
        int b = -1;
        for (int i = 0; i < n; i++) {
            int ok = e[i].w > 0 && (b < 0 || e[i].w > e[b].w);
            for (int j = 0; ok && j < nv; j++) ok = atm_d(e[i].x, e[i].y, val[j].x, val[j].y) > 2.0f * s->area;
            if (ok) b = i;
        }
        if (b < 0) break;
        val[nv++] = e[b]; e[b].w = 0;
    }
    return nv;
}
// THE STRIKE: the one to fly with `have` bombers ready, the one a bomber is bought for, the best it could lay at all
// (ntg 0: none); bit 0: one to lay, bit 1: one worth flying
// THE FLEET: its plan's choice, or a test's
internal int atm_fleet(unsigned idx) {
    int v = PV(idx, g_v_atomic_fleet, ATF_ON);
    return v == 2 || (v == 1 && plan_f(idx, LN_AIR) >= ATF_AIR_F);
}
internal int atm_plan(ee_player *pl, unsigned idx, struct at_st *s, struct dct_st *a, ee_unit_type *atd, ee_unit_stats *ast, const struct at_cand *cand, int nc, const uint8_t *cwhy, int have, struct atm_plan *fly, struct atm_plan *buy,
                     struct atm_plan *any) {
    int fleet = atm_fleet(idx);
    float gx = fleet ? ATF_X : ATM_GO_X, bx = fleet ? ATF_X : ATM_BUY_X;
    static struct atm_plan p;
    ivec2 mains[ATM_MAINS];
    int r = 0, nm = 0;
    float fg = 0, bg = 0, ag = 0;
    fly->ntg = buy->ntg = any->ntg = 0;
    for (int c0 = 0; c0 < nc; c0++) {
        if ((cwhy[c0] != ATW_GUNS && cwhy[c0] != ATW_WORTH) || cand[c0].friends) continue;   // (one the lone sortie flies at or is out at: its)
        static struct at_cand val[ATM_VAL];
        int nv, pk = 0, same = 0;
        ivec2 at = iv2((int)cand[c0].x, (int)cand[c0].y);
        for (int i = 0; i < nm; i++) same |= ivec2_dist2(mains[i], at) <= (long)(ATM_ZONE * ATM_ZONE);   // (weighed with that one)
        if (same || nm >= ATM_MAINS) continue;
        mains[nm++] = at;
        nv = atm_blasts(pl, idx, s, atd, ast, &cand[c0], val);
        for (int k = 1; k < a->nport; k++) if (ivec2_dist2(a->port[k], at) < ivec2_dist2(a->port[pk], at)) pk = k;
        for (int j = 1; j <= nv; j++) {
            if (!atm_eval(pl, idx, s, a, atd, ast, val, j, a->port[pk], &p)) continue;
            r |= 1;
            float cost = p.lose * s->price, gain = p.worth - cost;
            if (!any->ntg || gain > ag) { *any = p; ag = gain; }
            if (fleet && p.lose > ATF_LOSE * (float)p.need) continue;   // (THE FLEET: by what comes home, not by prices alone)
            if (p.worth >= gx * cost) r |= 2;
            if (p.need <= have && p.worth >= gx * cost && (!fly->ntg || gain > fg)) { *fly = p; fg = gain; }
            if (p.need <= ATM_MAX && p.worth >= bx * cost && (!buy->ntg || gain > bg)) { *buy = p; bg = gain; }
        }
    }
    return r;
}
// one of a strike not in after all: home with its bomb - in the air at once, still in its Airport by its point when it is off
internal void atm_home(ee_player *pl, unsigned idx, struct at_st *s, struct atm_st *m, struct at_bomber *b, ee_unit *u, uint32_t now) {
    if (unit_on_map(u)) { b->wpd = 0; at_turn(pl, idx, s, &g_dct[idx], b, u, ATA_MASS, now); return; }
    b->state = ATS_BACK; b->wpd = 1; b->wp = m->stage; b->back_t = b->t0 = now ? now : 1; b->out = 0; b->tgt = 0;
    s->turned[ATA_MASS]++;
}
internal void atm_off(ee_player *pl, unsigned idx, struct at_st *s, const char *why, uint32_t now) {
    struct atm_st *m = &g_atm[idx];
    int n = 0;
    for (int k = 0; k < s->nb; k++) {
        struct at_bomber *b = &s->b[k];
        ee_unit *u = unit_by_id((unsigned)b->id);
        if (!b->mass || b->state != ATS_MASS || !unit_same(u, b->id) || !unit_alive(u)) continue;
        atm_home(pl, idx, s, m, b, u, now);
        n++;
    }
    m->phase = ATMP_NONE; m->off++; m->off_t = now ? now : 1;
    if (g_log) log_locked("# atomic mass: P%u at %.1f min: the strike at %d,%d called off after %u s - %s (%d bombers home with their bombs; it needs %d)\n", idx, now / 60000.0, m->at.x, m->at.y, (now - m->t0) / 1000, why, n, m->need);
}
// its target gone: the strike's next that stands - the one with the fewest bombs on their way (two: enough), a gun
// first, the nearest - where none of its own side is in the blast; 0: none
internal int atm_retarget(ee_player *pl, unsigned idx, struct at_st *s, struct at_bomber *b, ee_unit *u, uint32_t now) {
    struct atm_st *m = &g_atm[idx];
    if (!m->phase || !unit_on_map(u)) return 0;
    vec3 p = unit_get_pos(u);
    int best = -1, bn = 0, fr = 0;
    float bd = 0;
    for (int i = 0; i < m->ntg; i++) {
        ee_unit *t = unit_by_id((unsigned)m->tg[i].id);
        if (!unit_same(t, m->tg[i].id) || !unit_alive(t) || !unit_on_map(t)) continue;
        int n = 0;
        for (int k = 0; k < s->nb; k++) n += s->b[k].mass && &s->b[k] != b && s->b[k].tgt == m->tg[i].id && s->b[k].loaded && (s->b[k].state == ATS_MASS || s->b[k].state == ATS_ATTACK);
        if (n >= 2) continue;
        vec3 q = unit_get_pos(t);
        float d = atm_d(p.x, p.y, q.x, q.y);
        if (best < 0 || n < bn || (n == bn && (m->tg[i].gun > m->tg[best].gun || (m->tg[i].gun == m->tg[best].gun && d < bd)))) { best = i; bn = n; bd = d; }
    }
    if (best < 0) return 0;
    ee_unit *t = unit_by_id((unsigned)m->tg[best].id);
    vec3 q = unit_get_pos(t);
    float w = at_blast(pl, idx, unit_get_type_data(u), unit_get_stats(u), u, q.x, q.y, s->area, AT_SAFE_LAST, &fr, NULL);
    if (fr || !at_order(u, t, unit_get_tile(u))) return 0;
    b->tgt = m->tg[best].id; b->tx = q.x; b->ty = q.y; b->worth = b->last_w = w; b->state = ATS_ATTACK;
    m->retargets++;
    if (g_log && g_autotest) log_locked("# atomic mass: P%u at %.1f min: a bomber's target gone - at the strike's %s at %.0f,%.0f now (%d bombs on their way to it, %.0f tiles off)\n", idx, now / 60000.0, m->tg[best].gun ? "gun" : "blast",
                                        q.x, q.y, bn, bd);
    return 1;
}
// seconds until u is in the reach of the strike's guns: its way to there, its turn towards its target
internal float atm_eta(const struct atm_st *m, const struct at_bomber *b, ee_unit *u, float sp) {
    vec3 q = unit_get_pos(u);
    float d = atm_d(q.x, q.y, (float)m->at.x + 0.5f, (float)m->at.y + 0.5f);
    return (d > m->ein ? d - m->ein : 0.0f) / sp + at_turn_s(u, b->tx, b->ty);
}
// TOGETHER (every AT_WATCH while a strike is out)
internal void atm_watch(ee_player *pl, unsigned idx, struct at_st *s, uint32_t now) {
    struct atm_st *m = &g_atm[idx];
    if (!m->phase) return;
    float sp = g_atd[idx].speed > 0.2f ? g_atd[idx].speed : 1.0f, sx = (float)m->stage.x + 0.5f, sy = (float)m->stage.y + 0.5f, emax = 0;
    int gath = 0, there = 0, in = 0, again = now < m->order_t || now - m->order_t >= 2000;
    for (int k = 0; k < s->nb; k++) {
        struct at_bomber *b = &s->b[k];
        ee_unit *u = unit_by_id((unsigned)b->id);
        if (!b->mass || !unit_same(u, b->id) || !unit_alive(u)) continue;
        if (b->state == ATS_ATTACK || b->state == ATS_OUT) { in++; continue; }
        if (b->state != ATS_MASS) continue;
        gath++;
        cl_take(u, CLP_TASK, CLW_BOMBERS, 3 * AT_EVERY);
        if (!unit_on_map(u)) continue;
        b->out = 1;
        vec3 q = unit_get_pos(u);
        float d = atm_d(q.x, q.y, sx, sy), eta = atm_eta(m, b, u, sp);
        if (m->phase == ATMP_IN) {   // off at its target: as far from the guns' reach as the farthest was
            if (now + (uint32_t)(eta * 1000.0f) < m->arrive_t) continue;
            ee_unit *t = unit_by_id((unsigned)b->tgt);
            int tok = unit_same(t, b->tgt) && unit_alive(t) && unit_on_map(t);
            if (tok && at_order(u, t, unit_get_tile(u))) { b->state = ATS_ATTACK; b->t0 = now ? now : 1; }
            else if (tok || !atm_retarget(pl, idx, s, b, u, now)) atm_home(pl, idx, s, m, b, u, now);
            else b->t0 = now ? now : 1;
            gath--; in += b->state == ATS_ATTACK;
            continue;
        }
        if (d <= ATM_STAGE_R) { there++; if (eta > emax) emax = eta; }
        if (again && d > ATM_KEEP_R) unit_goal(u, goal_move(sx, sy), 0, 0x1F40);   // (a plane at its point flies on)
    }
    if (again) m->order_t = now;
    if (m->phase == ATMP_IN) {   // every bomber's bomb gone, or it home or lost: over once the last bombs have fallen
        if (!gath && !in) { m->phase = ATMP_TALLY; m->end_t = now ? now : 1; }
        return;
    }
    if (m->phase == ATMP_TALLY) {
        if (now >= m->end_t && now - m->end_t < AT_TALLY_MS) return;
        int stand = 0, guns = 0, dead = 0;
        float took = 0;   // (its targets' blasts as laid: two bombs on one count once)
        for (int i = 0; i < m->ntg; i++) {
            ee_unit *t = unit_by_id((unsigned)m->tg[i].id);
            int up = unit_same(t, m->tg[i].id) && unit_alive(t);
            stand += up; guns += up && m->tg[i].gun;
            if (!up) took += m->tg[i].w;
        }
        for (int i = 0; i < m->n; i++) {
            ee_unit *u = unit_by_id((unsigned)m->id[i]);
            dead += !unit_same(u, m->id[i]) || !unit_alive(u);
        }
        m->phase = ATMP_NONE; m->tg_all += (unsigned)m->ntg; m->tg_down += (unsigned)(m->ntg - stand); m->took += (unsigned)took;
        if (g_log) log_locked("# atomic mass: P%u at %.1f min: the strike at %d,%d over, %u s after it began: of %d bombers %d lost (expected %.1f), %u bombs gone; of its %d targets %d stand (%d of %d guns), the blasts of those down worth %.0f of %.0f\n", idx, now / 60000.0,
                              m->at.x, m->at.y, (now - m->t0) / 1000, m->n, dead, m->lose, m->bombs - m->bombs0, m->ntg, stand, guns, m->ngun, took, m->worth);
        return;
    }
    if (gath < m->need) { atm_off(pl, idx, s, "too few of them left", now); return; }
    if (there < gath && now < m->go_t) return;
    if (there < m->need) { atm_off(pl, idx, s, "not gathered in time", now); return; }
    int late = 0;
    for (int k = 0; k < s->nb; k++) {   // IN: those not there stay out of it
        struct at_bomber *b = &s->b[k];
        ee_unit *u = unit_by_id((unsigned)b->id);
        if (!b->mass || b->state != ATS_MASS || !unit_same(u, b->id) || !unit_alive(u)) continue;
        vec3 q = unit_get_pos(u);
        if (unit_on_map(u) && atm_d(q.x, q.y, sx, sy) <= ATM_STAGE_R) continue;
        atm_home(pl, idx, s, m, b, u, now);
        late++;
    }
    m->phase = ATMP_IN; m->in += (unsigned)there;
    m->arrive_t = now + (uint32_t)((emax + 0.5f) * 1000.0f);
    if (g_log) log_locked("# atomic mass: P%u at %.1f min: the strike at %d,%d goes in, %u s after it began: %d bombers at %d,%d (%d not there: home), in the guns' reach in %.1f s\n", idx, now / 60000.0, m->at.x, m->at.y, (now - m->t0) / 1000,
                          there, m->stage.x, m->stage.y, late, emax + 0.5f);
}
// a strike begins: the bombers ready whose flight reaches - to the point, the wait for the last, in -
// off to the point, each with its target: the guns first (the nearest first), then the blasts, then the guns again
internal int atm_begin(ee_player *pl, unsigned idx, struct at_st *s, struct dct_st *a, const struct atm_plan *p, ee_unit **bomb, int nb, uint32_t now) {
    struct atm_st *m = &g_atm[idx];
    static ee_unit *go[AT_N]; static struct at_bomber *gb[AT_N]; static float tgo[AT_N], wgo[AT_N], rgo[AT_N]; static int8_t gp[AT_N];
    int ng = 0, all, nmax = 2 * p->ntg + (int)ceilf(p->lose), sent = 0, ord[ATM_TG], no = 0;
    float past = 0, tall = 0;
    for (int i = 0; i < p->ntg; i++) { float d = atm_d((float)p->stage.x, (float)p->stage.y, p->tg[i].x, p->tg[i].y) + 3.0f; if (d > past) past = d; }   // from the point to the farthest target, the run at it
    if (nmax < p->need) nmax = p->need;
    for (int i = 0; i < nb && ng < AT_N; i++) {
        int k = 0;
        while (k < s->nb && s->b[k].id != unit_get_serial(bomb[i])) k++;
        int pk = k < s->nb && at_ready(bomb[i], &s->b[k]) ? dct_port(a, bomb[i]) : -1;
        if (pk < 0) continue;
        wgo[ng] = sqrtf((float)ivec2_dist2(dct_start(a, bomb[i]), p->stage)); rgo[ng] = as_reach(idx, bomb[i], 0);
        if (wgo[ng] + ATM_WAIT_S * a->speed + past > rgo[ng]) continue;   // (beyond its flight whoever comes with it)
        gp[ng] = unit_on_map(bomb[i]) ? -1 : (int8_t)pk;   // (one in the air with no order - a test's: from where it is)
        go[ng] = bomb[i]; gb[ng++] = &s->b[k];
    }
    all = ng;
    // THE AIRFIELDS: an Airport sends up one plane at a time - each one's flight must hold its way to the point, its wait
    // there for the last one up, and the way in; while one's does not (or more are ready than the strike takes), the
    // last one up stays home: the bombers of several Airports are up together, those of one a string
    for (;;) {
        int cnt[16] = { 0 }, last = -1, bad = 0;
        for (int i = 0; i < ng; i++) {
            tgo[i] = wgo[i] / a->speed + (gp[i] < 0 ? 0.0f : (float)cnt[gp[i]]++ * AT_DECOY_NEXT + AT_UP_S);
            if (last < 0 || tgo[i] > tgo[last]) last = i;
        }
        tall = last >= 0 ? tgo[last] : 0.0f;
        for (int i = 0; i < ng && !bad; i++) bad = wgo[i] + (tall - tgo[i] + ATM_WAIT_S) * a->speed + past > rgo[i];
        if (!bad && ng <= nmax) break;
        if (--ng < p->need) break;
        for (int i = last; i < ng; i++) { go[i] = go[i + 1]; gb[i] = gb[i + 1]; wgo[i] = wgo[i + 1]; rgo[i] = rgo[i + 1]; gp[i] = gp[i + 1]; }
    }
    if (ng < p->need) {
        if (g_log && g_autotest && (!m->reach_t || now < m->reach_t || now - m->reach_t >= 60000)) {
            int by[16] = { 0 }, up = 0;
            m->reach_t = now ? now : 1;
            for (int i = 0; i < nb; i++) { int pk = dct_port(a, bomb[i]); if (unit_on_map(bomb[i])) up++; else if (pk >= 0) by[pk]++; }
            log_locked("# atomic mass: P%u at %.1f min: a strike at %d,%d needs %d bombers together, its flights hold %d of the %d ready within reach: the point at %d,%d, %.0f tiles in from there; its atomic bombers by Airport", idx, now / 60000.0,
                       p->at.x, p->at.y, p->need, ng, all, p->stage.x, p->stage.y, past);
            for (int k = 0; k < a->nport; k++) log_locked(" %d", by[k]);
            log_locked(", %d in the air\n", up);
        }
        return 0;
    }
    for (int i = p->nv; i < p->ntg; i++) ord[no++] = i;
    for (int i = 0; i < p->nv; i++) ord[no++] = i;
    m->at = p->at; m->stage = p->stage; m->ein = p->ein; m->lose = p->lose; m->worth = p->worth; m->need = p->need; m->ntg = p->ntg; m->ngun = p->ngun; m->n = 0;
    memcpy(m->tg, p->tg, sizeof m->tg);
    for (int i = 0; i < ng; i++) {
        ee_unit *u = go[i];
        struct at_bomber *b = gb[i];
        int pk = dct_port(a, u);
        if (!cl_take(u, CLP_TASK, CLW_BOMBERS, 3 * AT_EVERY)) continue;
        if (!at_order(u, NULL, p->stage)) { cl_end(u, CLW_BOMBERS); continue; }
        const struct atm_tg *t = &p->tg[ord[sent % no]];
        b->state = ATS_MASS; b->mass = 1; b->tgt = t->id; b->tx = t->x; b->ty = t->y; b->worth = b->last_w = t->w;
        b->home = a->port_id[pk]; b->from = a->port[pk]; b->t0 = now ? now : 1; b->out = 0; b->drop_t = 0; b->loaded = 1; b->wpd = 0; b->wp = p->stage;
        b->dmg0 = 0; b->past = 0; b->hp0 = b->hp_seen = unit_get_hp(u); b->ndec = b->dec_need = b->dec_sent = b->in = 0; b->ein = p->ein; b->stage = p->stage;
        m->id[sent++] = b->id;
    }
    m->n = sent; m->phase = ATMP_GATHER; m->t0 = now ? now : 1; m->order_t = now; m->go_t = now + (uint32_t)((tall + ATM_GATHER_S) * 1000.0f);
    m->bombs0 = m->bombs;
    m->strikes++; m->sent += (unsigned)sent;
    if (sent < p->need) { atm_off(pl, idx, s, "orders refused", now); return 0; }
    if (g_log) log_locked("# atomic mass: P%u at %.1f min: a strike of %d atomic bombers at %d,%d (P%d) - %d targets: %d blasts and %d guns, %d more guns expected unseen, %d guns on the way not bombed; what the bombs take worth %.0f, %.1f bombers expected lost (their price %.0f), "
                          "it needs %d; they gather at %d,%d, %.0f tiles short of the guns' reach, by %.0f s\n", idx, now / 60000.0, sent, p->at.x, p->at.y, p->owner, p->ntg, p->nv, p->ngun, p->nexp, p->loose,
                          p->worth, p->lose, p->lose * s->price, p->need, p->stage.x, p->stage.y, sqrtf((float)ivec2_dist2(p->stage, p->at)) - p->ein, tall + ATM_GATHER_S);
    for (int i = 0; g_log && g_autotest && i < p->ntg; i++)
        log_locked("# atomic mass:   a target: %s at %.0f,%.0f, its blast worth %.0f\n", p->tg[i].gun ? "a gun" : "a blast", p->tg[i].x, p->tg[i].y, p->tg[i].w);
    return 1;
}
// every AT_EVERY after the lone sorties: the strike it knows flown where it has the bombers; the bombers to have for
// the one worth buying them for
internal int atm_tick(ee_player *pl, unsigned idx, struct at_st *s, struct dct_st *a, ee_unit_type *atd, ee_unit_stats *ast, const struct at_cand *cand, int nc, const uint8_t *cwhy, ee_unit **bomb, int nb, uint32_t now) {
    struct atm_st *m = &g_atm[idx];
    static struct atm_plan fly, buy, any;
    int ready = 0, r = 0, nout = 0, nbomb = 0, ngoal = 0, nhurt = 0, by[16] = { 0 }, up = 0;   // (those not ready: out, no bomb aboard, an order, hurt; where they stand)
    for (int i = 0; i < nb; i++) {
        int k = 0, pk = dct_port(a, bomb[i]);
        while (k < s->nb && s->b[k].id != unit_get_serial(bomb[i])) k++;
        ready += k < s->nb && at_ready(bomb[i], &s->b[k]);
        if (unit_on_map(bomb[i])) up++; else if (pk >= 0) by[pk]++;
        if (k >= s->nb || s->b[k].state != ATS_IDLE) nout++;
        else if (!at_armed(bomb[i])) nbomb++;
        else if (unit_get_goal(bomb[i])) ngoal++;
        else if (!at_ready(bomb[i], &s->b[k])) nhurt++;
    }
    if (!m->phase) {
        m->want = 0; m->why = ATMW_NONE; m->known.ntg = 0;
        if (a->nport && s->area > 0) r = atm_plan(pl, idx, s, a, atd, ast, cand, nc, cwhy, ready, &fly, &buy, &any);
        if (r) {
            m->why = !(r & 2) ? ATMW_WORTH : ATMW_FEW;
            if (any.ntg) { m->known.at = any.at; m->known.ntg = any.ntg; m->known.ngun = any.ngun; m->known.need = any.need; m->known.loose = any.loose; m->known.lose = any.lose; m->known.worth = any.worth; }
            if (buy.ntg) m->want = buy.need;
            if (fly.ntg) m->why = m->off_t && now >= m->off_t && now - m->off_t < ATM_AGAIN_MS ? ATMW_WAIT : atm_begin(pl, idx, s, a, &fly, bomb, nb, now) ? ATMW_GO : ATMW_REACH;
        }
        m->looks++; m->whys[m->why]++;
    } else if (m->phase == ATMP_IN) {   // the guns that show as it goes in: the strike's targets too (THE FLEET's bombers for the unseen; any spare one's next)
        for (int k = 0; k < a->n && m->ntg < ATM_TG; k++) {
            struct dct_threat *e = &a->t[k];
            int has = 0;
            if (e->kind || !unit_same(e->u, a->tid[k]) || !unit_alive(e->u) || !unit_on_map(e->u) || sqrtf((float)ivec2_dist2(e->at, m->at)) > m->ein) continue;
            for (int i = 0; i < m->ntg; i++) has |= m->tg[i].id == a->tid[k];
            if (has) continue;
            vec3 q = unit_get_pos(e->u);
            m->tg[m->ntg++] = (struct atm_tg){ a->tid[k], q.x, q.y, dct_worth(pl, e->type) + 100.0f, 1 };
            m->ngun++; m->shown++;
            if (g_log && g_autotest) log_locked("# atomic mass: P%u at %.1f min: a gun shows at %.0f,%.0f - the strike's target %d now\n", idx, now / 60000.0, q.x, q.y, m->ntg);
        }
    }
    if (g_log && g_autotest && (!m->log_t || now < m->log_t || now - m->log_t >= 60000)) {
        m->log_t = now ? now : 1;
        log_locked("# atomic mass: P%u at %.1f min: its atomic bombers by Airport", idx, now / 60000.0);
        for (int k = 0; k < a->nport; k++) log_locked(" %d", by[k]);
        log_locked(", %d in the air; not ready: %d out, %d without a bomb, %d with an order, %d hurt\n", up, nout, nbomb, ngoal, nhurt);
        log_locked("# atomic mass: P%u at %.1f min: %d atomic bombers, %d ready, wanted for a strike %d | %s | the best strike it could lay: at %d,%d %d targets (%d guns, %d more on the way not bombed), worth %.0f, %.1f bombers expected lost, "
                   "it needs %d | so far %u strikes begun (%u called off), %u bombers sent, %u in, %u bombs, %u lost, worth taken %u, targets down %u of %u, %u bombers at a second target | bought for it %u, Airports asked %u | "
                   "of %u looks: %u none to lay, %u not worth it, %u too few, %u beyond reach, %u waited, %u flown\n", idx, now / 60000.0, nb, ready, m->want,
                   m->phase == ATMP_GATHER ? "a strike gathers" : m->phase ? "a strike is in" : k_atmw[m->why], m->known.at.x, m->known.at.y, m->known.ntg, m->known.ngun, m->known.loose, m->known.worth, m->known.lose, m->known.need,
                   m->strikes, m->off, m->sent, m->in, m->bombs, m->lost, m->took, m->tg_down, m->tg_all, m->retargets, m->bought, m->ports,
                   m->looks, m->whys[ATMW_NONE], m->whys[ATMW_WORTH], m->whys[ATMW_FEW], m->whys[ATMW_REACH], m->whys[ATMW_WAIT], m->whys[ATMW_GO]);
    }
    return m->want;
}
// THE STOCK: one more, out of what its stock holds beyond the savings and the buildings laid; its Airports full: one more asked for
internal void atm_train(ee_player *pl, unsigned idx, struct at_st *s, int type, int have, uint32_t now) {
    struct atm_st *m = &g_atm[idx];
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    int building, ap = um ? af_airports(um, &building) : 0, held[7] = { 0 }, fleet = atm_fleet(idx);
    if (!ap) return;
    if (fleet) {   // THE FLEET: saved for (savings.c: its price held from the other military orders) - no more in its Airports' queues than they build at once
        float share = 1.0f;
        if (s->asked >= ap) return;
        for (int r = 2; r < 7; r++) {
            int c = unit_cost(pl, type, r);
            if (c > 0 && (float)player_get_stock(pl, r) / (float)c < share) share = (float)player_get_stock(pl, r) / (float)c;
        }
        if (share < 1.0f) { sv_want(idx, SV_AIR, type, share, base_threatened(idx)); return; }
    } else {
        for (int g = 0; g < SV_N; g++) sv_held(pl, idx, g, type, held);
        for (int r = 2; r < 7; r++) {
            int c = unit_cost(pl, type, r);
            if (c > 0 && player_get_stock(pl, r) - g_bd_com[idx][r] - held[r] < c) return;
        }
    }
    // THE AIRFIELDS: an Airport for every ATM_PER_PORT of them (the player, 2026-12-14: "thats why mass strikes like this
    // needs multiple airfields")
    if (!GAME_AI(idx) && have + 1 > (ap + building) * ATM_PER_PORT && ap + building < AF_AIRPORTS && ut_has(UT(B_AIRPORT))) {
        g_bd_airport[idx] = now ? now : 1;
        if (g_bd_airport_n[idx] < ap + building + 1) { g_bd_airport_n[idx] = ap + building + 1; m->ports++; }
    }
    int req[4] = { type, 1, 0, 0 };
    unsigned got = 0;
    g_priority_mil = 1;
    hook_train_units(um, req, (uintptr_t)&got);
    g_priority_mil = 0;
    if (!got) {   // its money is there: no room?
        if (fleet) sv_want(idx, SV_AIR, type, 1.0f, base_threatened(idx));   // (the rows above the order: its price stays held)
        ee_unit_type *ptd = type_data(UT(B_AIRPORT));
        int holds = ptd && unit_type_get_transport_capacity(ptd) > 0 ? unit_type_get_transport_capacity(ptd) : AF_PER_AIRPORT, air = 0;
        FOR_PLAYER_UNITS(u, pl) {
            ee_unit_type *td = unit_get_type_data(u);
            air += td && unit_alive(u) && unit_type_get_class_id(td) == CLS_AIRPLANE;
        }
        if (!GAME_AI(idx) && air >= ap * holds && !building && ap < AF_AIRPORTS && ut_has(UT(B_AIRPORT))) {
            g_bd_airport[idx] = now ? now : 1;
            if (g_bd_airport_n[idx] < ap + 1) g_bd_airport_n[idx] = ap + 1;
            m->ports++;
        }
        return;
    }
    s->trained += got; s->asked += (int)got; s->asked_t = now ? now : 1; m->bought += got;
    if (g_log) log_locked("# atomic mass: P%u at %.1f min: an atomic bomber (type %d) ordered for a strike - it has %d of the %d the strike at %d,%d needs (worth %.0f, %.1f bombers expected lost)\n", idx, now / 60000.0, type, have, m->want,
                          m->known.at.x, m->known.at.y, m->known.worth, m->known.lose);
}
