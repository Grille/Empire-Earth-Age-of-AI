// THE WINGMEN ([autotest] v_wingmen; WM_ON, airstrike.c - ON since 2026-12-14, the player's call). The player, 2026-12-14,
// after the atomic bomber's decoys (atomic.c THE DECOYS): "the fighters might also be worth adding to normal bombing
// wings? pure fighter could escort against enemy fighter planes". A wing's ESCORT: pure fighters (airguard.c AGR_AIR -
// they hurt aircraft only, the sweeps have no land target for them) that come over a wing's position just behind its
// first bomber, take on the enemy's aircraft there and stay until its bombers are out.
// - WHO: its pure fighters beyond the guard (airguard.c g_wm_keep: those stay for INTERCEPT), ready in an Airport with
//   90% of their hit points, within their flight of the position, WM_STAY_S over it and home; one type a wing, at most
//   WM_MAX. Of its fighters' share (airguard.c THE AIR FORCE'S SIZE) as many more are pure fighters as the enemy's
//   fighters the picture knows - without that every pure fighter it has is the guard's (10 whole games, 20 AIs with
//   the escort on: none flown).
// - WHEN: the value wing's worth with nd of them (airstrike.c dct_ev -> wm_reckon) - as many as the fighters the
//   picture knows in the cover the wing flies through, or none: fewer are an uneven fight under the enemy's guns.
//   Then those fighters are off the bombers (dct_total_esc); the fight is taken as even - WM_ESC_LOSS of them lost, as
//   many of the enemy's down, at one price no cost; the guns that reach their orbit find one of them at a look with nd
//   of n + nd, the bombers the rest - the escorts expected down so are a cost at their price. The wing whose worth is
//   highest with them - WM_GAIN the worth without, where that is a gain - takes them.
// - HOW (wm_watch, every AT_WATCH; the timing is the atomic bomber's, by where the planes are and head): they gather
//   at a point short of the guns' reach on the wing's way in (at_stage); where their way is the longer one the wing
//   waits in its Airports until they are in the air (WMP_GATHER, the look after: the wing launched as weighed then,
//   with those there), else they go up when the first bomber is as far from that reach as they and AT_STAGE_S; each
//   goes in over the position when the first bomber heading for its target is WM_ESC_LAG nearer that reach than it -
//   a gun without a target takes the first aircraft in its range and stays on it (atomic.c THE DECOYS): the first look
//   is not theirs. In the air each goes at the nearest of the enemy's aircraft seen within WM_ESC_R of the position,
//   their stage or a bomber of the wing, two on one at most, and back to its point when that is down or gone. Home
//   when none of the wing's bombers is in the air within WM_ESC_NEAR of the guns' reach any more (its targets down or
//   15 s after the first went in), or WM_STAY_S after the first went in.
// - THE WAY HOME (airstrike.c dct_home) reckons a wing's bomber on its way to its target without the enemy's fighters
//   its escort keeps off while that is out.
// NOT AS DECOYS: fighters in ahead of a wing to draw the guns, as with the atomic bomber, were built and measured
// first (tests/probes/wing_wingmen.eeai, 2026-12-14, 4 P-51s forced on a wing of 9 B-17s at an outpost): 3 88mm guns -
// 1 fighter lost, no bomber lost with or without (2 and 3 runs); 8 guns - 3, 4 and 4 of the 4 lost, bombers lost 1, 2,
// 1 against 1, 1 without. A wing's bombers share the guns' fire and bring the guns down themselves; a fighter under
// several guns is down before the bombers are there (632 hit points, 30 a second a gun). The worth reckoned so too -
// with one decoy below the worth without in every look. Dropped.
// MEASURED 2026-12-14. The probe (tests/probes/wing_wingmen.eeai: a wing of 9 B-17s at an outpost with 3 88mm guns,
// P3 with 6 P-51s, P2 with 10): the wing took 6 escorts by its worth in every run (the worth with them about 1.5 x) -
// bombers lost of the wing 0.44 with them (9 runs: 0 0 2 1 0 1 0 0 0), 3.4 without (8 runs: 3 2 4 3 3 3 5 4), escorts
// lost 1.9 of 6. A first form - 4 against the 6, in ahead of the bombers as the decoys - lost 3 to 4 of them and no
// bomber fewer (3 runs): hence as many as the enemy's, and behind the first bomber. Whole games (h2h.sh air_rich,
// Continental 101, 4 AIs, start_epoch=10, 60 min, 10 mirrored games, v_wingmen=1 on two AIs): an escort is rare - 9
// wings with one in the 20 AIs' hours (4 of the AIs; 19 fighters sent, 1 lost), bombers lost a sortie 0.29 with the
// key, 0.33 without, the game's counts within their noise (alive +0.05, se 0.05; soldiers +5.6, se 7.6; workers -6,
// se 15). No gain shown in whole games, none lost. ON: the player, 2026-12-14, to that - "Turn it on".
// "# wingmen:" at each step, the counts in the air force's line a minute.
#define WM_MAX 6
#define WM_READY 48
#define WM_STAY_S 60.0f      // over the position at most, and their flight's reach: there, this long, home
#define WM_FAIL_MS 60000     // after a wing given up for its escort: none asked this long
#define WM_OUT_MS 150000
#define WM_ESC_R 10.0f       // the enemy's aircraft within this of the position, their stage or a bomber of the wing are theirs
#define WM_ESC_LAG 2.0f      // they come into the guns' reach this long after the wing's first bomber
#define WM_ESC_NEAR 4.0f     // a bomber of the wing in the air within this of the guns' reach: they stay
enum { WMP_NONE, WMP_GATHER, WMP_OUT };
struct wm_fit { ivec2 q; float ein, fhp, fsp, fprice; int nmax, ri[WM_MAX]; uint8_t cov[AD_THREATS]; };
internal struct wm_st {
    uint8_t phase, n, need, push, up, go, in[WM_MAX];   // WMP_*; those alive, those its wing was weighed with; the force's position; off to their point; (gathering) in the air and near: the wing's look; each: in over the position
    int id[WM_MAX], type;
    ivec2 pos, stage, from;          // the wing's position (they circle over it), the point they gather at, where the wing starts
    float ein, w, lb, td;            // tiles from pos where the guns' reach begins; the position's weight; the wing's way to that reach, their seconds from their Airports until in place
    uint32_t t0, go_t, o_t, in_t, fail_t, watch_t;
    int wb[AF_WING_MAX]; int nwb;    // the wing's bombers (its first look out: those with a target)
    unsigned wings, sent, lost, gave_up, fights;   // wings with an escort, fighters sent, lost, wings not flown for them, orders at an enemy aircraft
} g_wm[PLAYER_SLOTS];
// a look's: its fighters ready (one type), each gun's fire at one; the fit of the position weighed
internal ee_unit *g_wm_r[WM_READY];
internal int g_wm_nr, g_wm_type;
internal float g_wm_fd[AD_THREATS], g_wm_fhp, g_wm_fsp, g_wm_fprice, g_wm_freach;
internal struct wm_fit g_wm_fit;

internal void wm_fd(ee_player *pl, unsigned idx, struct dct_st *d, int type) {   // each gun's fire at a fighter of type a second (all of it: the one plane)
    for (int k = 0; k < d->n; k++) {
        int o = d->t[k].owner, t = d->t[k].type > 0 ? d->t[k].type : d->aatype[o];
        ee_unit_type *gtd = t > 0 ? type_data(t) : NULL;
        g_wm_fd[k] = gtd && type >= 0 ? dct_dps(gtd, o, type_data(type), st_rec(pl, type), (int)idx, NULL) / AD_HIT : 0.0f;
    }
}
// its pure fighters ready for a wing at this look: those beyond the guard
internal void wm_ready(ee_player *pl, unsigned idx, struct dct_st *d, uint32_t now) {
    struct wm_st *w = &g_wm[idx];
    g_wm_nr = 0; g_wm_type = -1;
    if (!WINGMEN(idx) || d->ref < 0 || !d->nport || w->phase || (w->fail_t && now >= w->fail_t && now - w->fail_t < WM_FAIL_MS)) return;
    ag_types();
    int keep = g_wm_keep[idx];
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        int t = td ? unit_type_get_id(td) : -1;
        if (g_wm_nr >= WM_READY || !td || ag_fighter(t) != AGR_AIR || !unit_alive(u) || unit_on_map(u) || unit_get_goal(u) || (g_wm_type >= 0 && t != g_wm_type)) continue;
        if (unit_get_hp(u) * 10 < unit_type_hp_max(td, unit_get_stats(u)) * 9 || dct_port(d, u) < 0 || !cl_may(u, CLP_TASK, CLW_BOMBERS)) continue;
        if (keep > 0) { keep--; continue; }   // the guard's (airguard.c INTERCEPT)
        if (g_wm_type < 0) {
            g_wm_type = t;
            g_wm_fhp = (float)unit_type_hp_max(td, unit_get_stats(u)); g_wm_fsp = unit_speed(u); g_wm_fprice = at_price(pl, t); g_wm_freach = as_reach(idx, u, 1);
            if (g_wm_fsp < 0.2f) g_wm_fsp = 1.0f;
        }
        g_wm_r[g_wm_nr++] = u;
    }
    wm_fd(pl, idx, d, g_wm_type);
}
// the guns that reach an escort's orbit over pos (f->cov) and where their reach begins (f->ein)
internal void wm_point(struct dct_st *d, ivec2 pos, struct wm_fit *f) {
    f->q = pos; f->ein = 0;
    for (int k = 0; k < d->n; k++) {
        f->cov[k] = (uint8_t)at_covered(&d->t[k], pos);
        float e = sqrtf((float)ivec2_dist2(d->t[k].at, pos)) + d->t[k].r;
        if (f->cov[k] && e > f->ein) f->ein = e;
    }
}
// the escort a wing at pos could take: how many (0: none - *out NULL), and their fit
internal int wm_fit_at(unsigned idx, struct dct_st *d, ivec2 pos, struct wm_fit **out) {
    struct wm_fit *f = &g_wm_fit;
    (void)idx;
    *out = NULL; f->nmax = 0;
    if (!g_wm_nr) return 0;
    wm_point(d, pos, f);
    f->fhp = g_wm_fhp; f->fsp = g_wm_fsp; f->fprice = g_wm_fprice;
    for (int i = 0; i < g_wm_nr && f->nmax < WM_MAX; i++) {
        int pk = dct_port(d, g_wm_r[i]);
        if (pk >= 0 && 2.0f * sqrtf((float)ivec2_dist2(d->port[pk], f->q)) + WM_STAY_S * f->fsp <= g_wm_freach) f->ri[f->nmax++] = i;
    }
    if (f->nmax) *out = f;
    return f->nmax;
}
// a wing gathering its escort: 0 none, 1 wait, 2 they are there - the wing's look: its position in *at, *wt, *push, how
// many in *nd and their fit in *out
internal int wm_pending(ee_player *pl, unsigned idx, struct dct_st *d, ivec2 *at, float *wt, int *push, int *nd, struct wm_fit **out) {
    struct wm_st *w = &g_wm[idx];
    struct wm_fit *f = &g_wm_fit;
    if (w->phase != WMP_GATHER) return 0;
    if (!w->go) return 1;
    *at = w->pos; *wt = w->w; *push = w->push; *nd = w->n; *out = f;
    wm_fd(pl, idx, d, w->type);
    f->nmax = w->n; f->fsp = 1.0f;
    wm_point(d, w->pos, f);
    ee_unit_type *td = type_data(w->type);
    f->fhp = td ? (float)unit_type_hp_max(td, st_rec(pl, w->type)) : 1.0f; f->fprice = at_price(pl, w->type);
    return 2;
}
// THE GUNS and THE ENEMY'S FIGHTERS with nd escorts and n bombers: tk, each gun's seconds with the wing in its reach,
// cut to the share of them it is on a bomber; *esc the enemy's fighters kept off; returns the escorts' cost
internal float wm_reckon(struct dct_st *d, const struct wm_fit *f, int nd, int n, float *tk, const float *tin, float *esc) {
    float foes = 0, hpl = 0, sh = (float)nd / (float)(n + nd);
    *esc = 0;
    for (int o = 0; o < PLAYER_SLOTS; o++) if (tin[o] > 0) foes += d->nf[o];
    if (foes <= 0 || (float)nd < foes) return 1.0e9f;   // (no fighters to keep off, or fewer than those: no escort)
    for (int k = 0; k < d->n; k++) if (f->cov[k] && tk[k] > 0) { hpl += tk[k] * g_wm_fd[k] * sh; tk[k] *= 1.0f - sh; }
    hpl /= f->fhp > 1 ? f->fhp : 1.0f;
    *esc = (float)nd;
    return (hpl < (float)nd ? hpl : (float)nd) * f->fprice;
}
internal void wm_release(ee_player *pl, unsigned idx, uint32_t now, const char *why) {   // home, each to its Airport
    struct wm_st *w = &g_wm[idx];
    struct dct_st *d = &g_dct[idx];
    for (int i = 0; i < w->n; i++) {
        ee_unit *f = unit_by_id((unsigned)w->id[i]);
        if (!unit_same(f, w->id[i]) || !unit_alive(f) || unit_get_owner(f) != pl) continue;
        int pk = dct_port(d, f);
        if (unit_on_map(f) && pk >= 0) as_rebase(pl, w->id[i], (unsigned)d->port_id[pk]);
        cl_end(f, CLW_BOMBERS);
    }
    if (g_log && w->phase) log_locked("# wingmen: P%u at %.1f min: its %d escorts home - %s (the wing's position %d,%d)\n", idx, now / 60000.0, w->n, why, w->pos.x, w->pos.y);
    w->phase = WMP_NONE; w->n = 0; w->go = 0;
}
internal void wm_cancel(ee_player *pl, unsigned idx, uint32_t now, const char *why) {   // the wing not flown for them
    struct wm_st *w = &g_wm[idx];
    w->gave_up++; w->fail_t = now ? now : 1;
    wm_release(pl, idx, now, why);
}
// the wing at pos takes nd of the ready that reach it (f: wm_fit_at's): claimed; from where the wing starts, in_port
// whether its first bomber starts in an Airport. 1: the wing waits for them (WMP_GATHER), 0: it goes now and they
// follow (WMP_OUT), -1: none taken
internal int wm_begin(ee_player *pl, unsigned idx, struct dct_st *d, const struct wm_fit *f, ivec2 pos, float wt, int push, int nd, int must, ivec2 from, int in_port, uint32_t now) {
    struct wm_st *w = &g_wm[idx];
    float tfm = 0;
    w->n = 0;
    for (int j = 0; j < f->nmax && w->n < nd; j++) {
        ee_unit *u = g_wm_r[f->ri[j]];
        int pk = dct_port(d, u);
        if (pk < 0 || !cl_take(u, CLP_TASK, CLW_BOMBERS, 3 * AS_EVERY)) continue;
        float t = sqrtf((float)ivec2_dist2(d->port[pk], f->q));
        t = (t > f->ein ? t - f->ein : 0.0f) / f->fsp;
        if (t > tfm) tfm = t;
        w->in[w->n] = 0; w->id[w->n++] = unit_get_serial(u);
    }
    if (w->n < nd) { wm_release(pl, idx, now, ""); return -1; }
    float lall = sqrtf((float)ivec2_dist2(from, f->q));
    w->need = (uint8_t)nd; w->push = (uint8_t)push; w->type = g_wm_type;
    w->pos = pos; w->from = from; w->ein = f->ein; w->w = wt;
    w->lb = lall > f->ein ? lall - f->ein : 0.0f;
    w->td = tfm + AT_DECOY_UP + AT_DECOY_NEXT * (float)(nd - 1);
    w->stage = at_stage(d, from, f->q, f->ein);
    w->t0 = now ? now : 1; w->go_t = now + (uint32_t)((w->td + AT_WAIT_S) * 1000.0f); w->o_t = 0; w->in_t = 0; w->up = 0; w->go = 0; w->nwb = 0;
    int wait = in_port && w->td + AT_STAGE_S >= w->lb / d->speed + AT_UP_S;
    w->phase = wait ? WMP_GATHER : WMP_OUT;
    w->wings++;
    if (g_log) log_locked("# wingmen: P%u at %.1f min: %d escorts (type %d, %.0f hit points, %.0f each) for the wing at %d,%d - the guns reach %.1f tiles from there; they gather at %d,%d, %s%s\n", idx, now / 60000.0, nd,
                          g_wm_type, f->fhp, f->fprice, pos.x, pos.y, f->ein, w->stage.x, w->stage.y,
                          wait ? "the wing waits in its Airports until they are in the air" : "the wing goes first", must ? "; no gain without them" : "");
    return wait;
}
internal void wm_launched(unsigned idx, uint32_t now) {   // the wing they gathered for is off
    struct wm_st *w = &g_wm[idx];
    w->phase = WMP_OUT; w->go = 0; w->t0 = now ? now : 1; w->nwb = 0;
}
// the enemy's fighters its escort keeps off the wing's bombers now (0: none out with it)
internal float wm_esc(unsigned idx) { struct wm_st *w = &g_wm[idx]; return w->phase == WMP_OUT && w->up ? (float)w->n : 0.0f; }
// every AT_WATCH while a wing has an escort
internal void wm_watch(ee_player *pl, unsigned idx, struct as_st *s, uint32_t now) {
    struct wm_st *w = &g_wm[idx];
    struct dct_st *d = &g_dct[idx];
    int m = 0;
    for (int i = 0; i < w->n; i++) {   // the lost out
        ee_unit *f = unit_by_id((unsigned)w->id[i]);
        if (!unit_same(f, w->id[i]) || !unit_alive(f) || unit_get_owner(f) != pl) { w->lost += w->up; continue; }
        w->id[m] = w->id[i]; w->in[m++] = w->in[i];
    }
    w->n = (uint8_t)m;
    float sp = d->speed > 0.2f ? d->speed : 1.0f, sx = (float)w->stage.x + 0.5f, sy = (float)w->stage.y + 0.5f, qx = (float)w->pos.x + 0.5f, qy = (float)w->pos.y + 0.5f;
    if (w->phase == WMP_GATHER && (w->n < w->need || now >= w->go_t)) { wm_cancel(pl, idx, now, w->n < w->need ? "one of them lost or taken" : "not in the air in time"); return; }
    // the wing's first bomber: its seconds from the guns' reach (heading for its target); its bombers in the air: where, and those by that reach
    float remb = -1.0f, bx[AF_WING_MAX], by[AF_WING_MAX];
    int nout = 0, first = w->phase == WMP_OUT && !w->nwb, nbm = 0, nearb = 0;
    for (int k = 0; w->phase == WMP_OUT && k < s->nh; k++) {
        if (!s->held[k].tgt || s->held[k].har) continue;
        nout++;
        if (first && w->nwb < AF_WING_MAX) w->wb[w->nwb++] = s->held[k].id;
        ee_unit *u = unit_by_id((unsigned)s->held[k].id), *t = unit_by_id((unsigned)s->held[k].tgt);
        if (!unit_same(u, s->held[k].id) || !unit_alive(u) || !unit_on_map(u)) continue;
        vec3 p = unit_get_pos(u), tp = unit_same(t, s->held[k].tgt) ? unit_get_pos(t) : v3(qx, qy, 0);
        float dd = sqrtf((p.x - qx) * (p.x - qx) + (p.y - qy) * (p.y - qy)), turn = at_turn_s(u, tp.x, tp.y);
        if (turn > AT_COURSE_S || !unit_get_goal(u)) continue;   // (off its runway still, or on its way home)
        float r = (dd > w->ein ? dd - w->ein : 0.0f) / sp + turn;
        if (remb < 0 || r < remb) remb = r;
    }
    for (int k = 0; w->phase == WMP_OUT && k < w->nwb; k++) {   // (with a target still or not)
        ee_unit *u = unit_by_id((unsigned)w->wb[k]);
        if (!unit_same(u, w->wb[k]) || !unit_alive(u) || !unit_on_map(u)) continue;
        vec3 p = unit_get_pos(u);
        bx[nbm] = p.x; by[nbm++] = p.y;
        nearb += (p.x - qx) * (p.x - qx) + (p.y - qy) * (p.y - qy) <= (w->ein + WM_ESC_NEAR) * (w->ein + WM_ESC_NEAR);
    }
    if (w->phase == WMP_OUT) {
        const char *why = w->in_t && now - w->in_t >= (uint32_t)(WM_STAY_S * 1000.0f) ? "over the position long enough" : (!nout || (w->in_t && now - w->in_t >= 15000)) && !nearb ? "the wing's bombers out of the enemy's reach" :
                          now - w->t0 >= WM_OUT_MS ? "out too long" : !w->n ? "all of them lost" : NULL;
        if (why) { wm_release(pl, idx, now, why); return; }
    }
    // off to their point: at once when the wing waits for them, else when its first bomber is as far from the guns' reach as they and AT_STAGE_S
    float est = remb >= 0 ? remb : w->lb / sp + AT_UP_S - (float)(now - w->t0) / 1000.0f;
    int up = !w->up && (w->phase == WMP_GATHER || est <= w->td + AT_STAGE_S), again = w->up && now - w->o_t >= 2000, off = 0, there = w->n >= w->need;
    // the enemy's aircraft seen near the position, the stage or a bomber of the wing, and how many of the escort are on each
    static ee_unit **foe;
    static uint8_t *fon;
    int nfoe = 0;
    if (w->up && again) {
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && list_room(foe, nfoe + 1) && list_room(fon, nfoe + 1); ) {
            ee_unit *u = it.u;
            ee_player *o = unit_get_owner(u);
            if (!o || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(u) || !is_air_class(unit_type_get_class_id(it.td)) || !unit_on_map(u) || !seen_by(u, pl)) continue;
            vec3 p = unit_get_pos(u);
            int by_it = (p.x - qx) * (p.x - qx) + (p.y - qy) * (p.y - qy) <= WM_ESC_R * WM_ESC_R || (p.x - sx) * (p.x - sx) + (p.y - sy) * (p.y - sy) <= WM_ESC_R * WM_ESC_R;
            for (int k = 0; k < nbm && !by_it; k++) by_it = (p.x - bx[k]) * (p.x - bx[k]) + (p.y - by[k]) * (p.y - by[k]) <= WM_ESC_R * WM_ESC_R;
            if (by_it) { fon[nfoe] = 0; foe[nfoe++] = u; }
        }
        for (int i = 0; i < w->n; i++) {
            ee_unit *t = fl_target_of(unit_by_id((unsigned)w->id[i]));
            for (int j = 0; t && j < nfoe; j++) if (foe[j] == t) fon[j]++;
        }
    }
    m = 0;
    for (int i = 0; i < w->n; i++) {
        ee_unit *f = unit_by_id((unsigned)w->id[i]);
        int pk = dct_port(d, f), in = w->in[i], air = unit_on_map(f);
        if (up && !as_order(f, goal_move(sx, sy))) { cl_end(f, CLW_BOMBERS); continue; }   // (not in its Airport any more: not its escort)
        off += up;
        float fx = pk >= 0 ? (float)d->port[pk].x : sx, fy = pk >= 0 ? (float)d->port[pk].y : sy, fs = unit_speed(f);
        if (air) { vec3 q = unit_get_pos(f); fx = q.x; fy = q.y; }
        if (fs < 0.2f) fs = 1.0f;
        float dt = sqrtf((fx - qx) * (fx - qx) + (fy - qy) * (fy - qy)), ti = (dt > w->ein ? dt - w->ein : 0.0f) / fs + (air ? at_turn_s(f, qx, qy) : AT_DECOY_UP);
        float tin = ti - WM_ESC_LAG > 0.5f ? ti - WM_ESC_LAG : 0.5f;   // (after the first bomber)
        if (!air || tin > w->lb / sp + AT_UP_S) there = 0;   // (gathering: in the air where the wing's way is no shorter than its)
        if (!in && (w->up || up) && w->phase == WMP_OUT && remb >= 0 && remb <= tin) {
            in = air ? unit_goal(f, goal_move(qx, qy), 0, 0x1F40) != 0 : as_order(f, goal_move(qx, qy)) != 0;
            if (in && !w->in_t) w->in_t = now ? now : 1;
            if (in && g_log && g_autotest) log_locked("# wingmen:   one in over %d,%d: it %.1f s from the guns' reach%s, the wing's first bomber %.1f s\n", w->pos.x, w->pos.y, ti, air ? "" : " (in its Airport)", remb);
        } else if (again && air) {   // at one of the enemy's aircraft, else kept at its point: a plane there flies on
            ee_unit *t = nfoe ? fl_target_of(f) : NULL, *tg = NULL;
            float bd = 0;
            int bj = -1, has = 0;
            for (int j = 0; t && j < nfoe; j++) has |= foe[j] == t;
            for (int j = 0; !has && j < nfoe; j++) {
                ee_player *fo = unit_get_owner(foe[j]);
                vec3 p = unit_get_pos(foe[j]);
                float dd = (p.x - fx) * (p.x - fx) + (p.y - fy) * (p.y - fy);
                if (fon[j] < 2 && (!tg || dd < bd) && st_shot_t(unit_get_type_data(f), unit_get_stats(f), (int)idx, unit_get_type_data(foe[j]), unit_get_stats(foe[j]), fo ? player_get_index(fo) : 0) > 0) { tg = foe[j]; bd = dd; bj = j; }
            }
            float px = in ? qx : sx, py = in ? qy : sy, r = in ? AT_DECOY_ORBIT : AT_STAGE_R;
            if (tg && unit_goal(f, goal_attack(f, tg), 0, 0x1F40)) { fon[bj]++; w->fights++; }
            else if (!has && (fx - px) * (fx - px) + (fy - py) * (fy - py) > r * r) unit_goal(f, goal_move(px, py), 0, 0x1F40);
        }
        cl_take(f, CLP_TASK, CLW_BOMBERS, 3 * AS_EVERY);
        w->id[m] = w->id[i]; w->in[m++] = (uint8_t)in;
    }
    w->n = (uint8_t)m;
    if (again) w->o_t = now;
    if (up) {
        w->up = 1; w->o_t = now; w->sent += (unsigned)off;
        if (g_log) log_locked("# wingmen: P%u at %.1f min: %d fighters off to %d,%d, short of the guns round %d,%d\n", idx, now / 60000.0, off, w->stage.x, w->stage.y, w->pos.x, w->pos.y);
    }
    if (w->phase == WMP_GATHER && w->up && there && !w->go) { w->go = 1; s->t = 0; }   // in the air and near: the wing's look now
}
internal void wm_tick(ee_player *pl, unsigned idx, struct as_st *s, uint32_t now) {
    struct wm_st *w = &g_wm[idx];
    if (!w->phase || (now >= w->watch_t && now - w->watch_t < AT_WATCH)) return;
    w->watch_t = now;
    wm_watch(pl, idx, s, now);
}
internal void wm_line(unsigned idx, char *b, size_t n) {   // the air force's line a minute
    struct wm_st *w = &g_wm[idx];
    snprintf(b, n, "escorts (%d): %u wings with them, %u sent, %u lost, %u wings not flown for them, %u orders at enemy aircraft", WINGMEN(idx), w->wings, w->sent, w->lost, w->gave_up, w->fights);
}
internal void wingmen_new_game(void) { memset(g_wm, 0, sizeof g_wm); memset(g_wm_keep, 0, sizeof g_wm_keep); }
