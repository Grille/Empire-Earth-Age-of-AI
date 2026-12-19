// ITS MASTS FALL (the player, 2026-12-19: "what do you think on making the masts of sail ship fall over on death?", then
// "maybe a hinge at the bottom and a floater at the top? that would stop the mast when its top hits water and than slowly
// filly up so it sinks. (just a weak one to influence only the mast)"). A sunk sail ship's masts (ship_masts.c finds them in
// its model, each with its yards, sails and flags) stand until they break, each by its own draw: most some seconds after
// the ship's death (UM_AT, UM_AT_RND), any once the ship heels past its angle (UM_HEEL), those by the place where it
// breaks in two as it breaks; the rest go down standing. A broken one is a pendulum: its foot a hinge on the ship, its top
// a point of its own (Verlet, as the floats: us_step's steps), held at the mast's length from the hinge. Gravity takes it
// over to the side it leans to, a small push at first (UM_PUSH); at the water its top floats - it lifts UM_FLOAT of its
// weight, under water slowed by UM_DRAG - and fills from its first touch over UM_FILL seconds down to UM_SUNK: it lies on the
// water, rises against the ship that goes down under it, and sinks after it. The ground stops it, and the ship's own side:
// over it it lies on the rail, along the ship on the deck (UM_REST over it). The ship feels nothing of it. As it goes over,
// its foot comes up out of the hull to where it stood on the deck (by UM_OUT radians): turning about a foot down at the
// keel it would go through the deck and the side. The hinge resists its turning against the ship (the player, the same day:
// "the hinges should get some resitance i think, elsewise thy flap around to much"): a little as it goes over
// (UM_STIFF), much once it has come down on the ship, the water or the ground (UM_STIFF_DOWN, over UM_STIFFEN s) - torn
// wood and ropes: from then on it goes with the ship's rolling, rises and sinks slowly. Each PC its own picture: nothing of it reaches the game
#define UM_SHARE 0.75f     // of the masts break by themselves
#define UM_AT 1.0f         // s after the death at the earliest, and up to this much later
#define UM_AT_RND 6.0f
#define UM_HEEL 0.5f       // the heel that breaks one (radians), up to UM_HEEL_RND more
#define UM_HEEL_RND 0.35f
#define UM_PUSH 0.25f      // the push over (radians/s)
#define UM_NEAR 0.12f      // a mast this near to the ship's break (a share of its length) goes with it
#define UM_AIR 0.1f        // the air's and the water's drag (1/s)
#define UM_DRAG 2.2f
#define UM_FLOAT 1.8f      // the top's buoyancy fully under (g's), filled
#define UM_SUNK 0.35f
#define UM_FILL 7.0f       // ... over this long (s), up to UM_FILL_RND more
#define UM_FILL_RND 8.0f
#define UM_RANGE 0.12f     // tiles from dry to fully under
#define UM_REST 0.04f      // the least slope over the ship's deck
#define UM_OUT 0.7f
#define UM_STIFF 0.5f      // the hinge's hold (1/s of the turning against the ship)
#define UM_STIFF_DOWN 6.0f
#define UM_STIFFEN 0.6f
internal int g_um_fall;    // the pipe's: 1 every mast breaks, -1 none, 0 drawn
// the masts of ship k set up (its model's m, box lo .. hi; late: met already going down - they break as any)
internal void um_start(uc_corpse *k, ee_model *m, int x_long, const float *lo, const float *hi, float s) {
    k->ship_masts = NULL, k->masts_on = 0, k->masts_s = s;
    if (k->air || k->space || !ud_cuts()) return;   // (drawn by the mod's record draw alone)
    const sm_ship *e = sm_of(m, x_long, lo, hi);
    if (!e) return;
    k->ship_masts = e, k->masts_on = 1;
    uint32_t r = us_seed(k->serial, 0x9E3779B1u);
    for (int i = 0; i < e->n; i++) {
        uc_mast *a = &k->mast[i];
        memset(a, 0, sizeof *a);
        float drawn = us_rnd(&r), at = UM_AT + UM_AT_RND * us_rnd(&r), heel = UM_HEEL + UM_HEEL_RND * us_rnd(&r);
        a->fill = UM_FILL + UM_FILL_RND * us_rnd(&r), a->side = us_rnd(&r) < 0.5f ? -1.0f : 1.0f, a->fore = 0.8f * us_rnd(&r) - 0.4f;
        a->at = g_um_fall < 0 || (!g_um_fall && drawn >= UM_SHARE) ? -1.0f : at;
        a->heel = g_um_fall < 0 ? -2.0f : cosf(heel);   // (broken when its up's height falls under it)
        a->wet_at = -1.0f, a->state = UM_STANDS;
    }
}
// a place of the model (its units) in the world by the ship's pose t
internal void um_world(const uc_corpse *k, const float *t, const float *q, float *w) {
    float s = k->masts_s;
    for (int r = 0; r < 3; r++) w[r] = t[r * 4 + 3] + s * (t[r * 4] * q[0] + t[r * 4 + 1] * q[1] + t[r * 4 + 2] * q[2]);
}
// mast i's line as it stands (the model's axes), its length (the model's units)
internal float um_line(const uc_corpse *k, int i, float *d) {
    const sm_mast *g = &k->ship_masts->mast[i];
    float l = 0.0f;
    for (int j = 0; j < 3; j++) d[j] = g->top[j] - g->foot[j], l += d[j] * d[j];
    l = sqrtf(l);
    for (int j = 0; j < 3; j++) d[j] /= l;
    return l;
}
// where its hinge is now (the model's units): its foot, up to the deck as it goes over
internal void um_hinge(const uc_corpse *k, int i, const float *dir, float *h) {
    const sm_mast *g = &k->ship_masts->mast[i];
    float d[3], c = 0.0f;
    um_line(k, i, d);
    for (int j = 0; j < 3; j++) c += d[j] * dir[j];
    float f = clamp01(acosf(c > 1.0f ? 1.0f : c < -1.0f ? -1.0f : c) / UM_OUT);
    f = f * f * (3.0f - 2.0f * f);
    for (int j = 0; j < 3; j++) h[j] = g->foot[j] + f * (g->hinge[j] - g->foot[j]);
}
// the direction dir (world) in the model's axes, or back
internal void um_turn(const float *t, const float *dir, float *out, int back) {
    for (int c = 0; c < 3; c++) out[c] = back ? t[c * 4] * dir[0] + t[c * 4 + 1] * dir[1] + t[c * 4 + 2] * dir[2] : t[c] * dir[0] + t[4 + c] * dir[1] + t[8 + c] * dir[2];
}
// mast i breaks: its push over, to the side the ship leans (its own draw when it hardly does), a little fore or aft
internal void um_break(uc_corpse *k, int i, const float *t) {
    uc_mast *a = &k->mast[i];
    float d[3], ac[3], al[3], len = um_line(k, i, d) * k->masts_s;
    um_turn(t, k->across, ac, 1), um_turn(t, k->along, al, 1);
    float side = fabsf(ac[2]) > 0.05f ? (ac[2] > 0.0f ? -1.0f : 1.0f) : a->side, v = UM_PUSH * len * (float)US_DT;
    a->state = UM_FALLS;
    memcpy(a->dir, d, sizeof d);
    for (int j = 0; j < 3; j++) a->q[j] -= v * (side * ac[j] + a->fore * al[j]);   // (over its way with the ship: um_step keeps q)
}
// one step of the masts, the ship's own done (t: s after its death)
internal void um_step(uc_corpse *k, float now, const void *mesh) {
    if (!k->masts_on) return;
    float t[16];
    memset(t, 0, sizeof t);
    us_pose(k, t);
    if (t[0] == 0.0f && t[1] == 0.0f && t[2] == 0.0f) return;   // (no pose)
    const float dt = (float)US_DT, s = k->masts_s;
    int going = 0;
    for (int i = 0; i < k->ship_masts->n; i++) {
        uc_mast *a = &k->mast[i];
        if (a->state == UM_STANDS) {
            float top[3];
            um_world(k, t, k->ship_masts->mast[i].top, top);
            memcpy(a->q, a->seen ? a->p : top, sizeof a->q), memcpy(a->p, top, sizeof a->p), a->seen = 1;
            if ((a->at >= 0.0f && now >= a->at) || t[10] < a->heel) um_break(k, i, t);
            going |= !k->stuck || a->at >= 0.0f;
        }
        if (a->state != UM_FALLS) continue;
        going = 1;
        float h[3], hw[3], d[3], len = um_line(k, i, d) * s, v[3], l = 0.0f;
        um_hinge(k, i, a->dir, h), um_world(k, t, h, hw);
        float under = us_water_at(mesh, a->p[0], a->p[1]) ? clamp01(0.5f + (k->zw - a->p[2]) / UM_RANGE) : 0.0f;
        if (under > 0.0f && a->wet_at < 0.0f) a->wet_at = now;
        float full = a->wet_at < 0.0f ? 0.0f : clamp01((now - a->wet_at) / a->fill), drag = expf(-(UM_AIR + (UM_DRAG - UM_AIR) * under) * dt);
        a->lift = UM_FLOAT + (UM_SUNK - UM_FLOAT) * full * full * (3.0f - 2.0f * full);
        for (int j = 0; j < 3; j++) v[j] = (a->p[j] - a->q[j]) * drag;
        v[2] += US_G * (a->lift * under - 1.0f) * dt * dt;
        // ... and the hinge's hold: toward where it would be had it gone with the ship
        float held[3], hold = expf(-(UM_STIFF + (UM_STIFF_DOWN - UM_STIFF) * a->down) * dt);
        um_turn(t, a->dir, held, 1);
        for (int j = 0; j < 3; j++) held[j] = hw[j] + len * held[j], a->q[j] = a->p[j], a->p[j] = held[j] + (a->p[j] + v[j] - held[j]) * hold;
        int met = under > 0.0f;
        a->on_ground = 0;
        if (us_ground_at(mesh, a->p[0], a->p[1])) {
            float g = mesh_z(mesh, a->p[0], a->p[1]);
            if (a->p[2] < g) {   // lying on the ground: dragged along it
                a->p[2] = g, a->on_ground = met = 1;
                for (int j = 0; j < 2; j++) a->q[j] += 0.2f * (a->p[j] - a->q[j]);
            }
        }
        for (int j = 0; j < 3; j++) d[j] = a->p[j] - hw[j], l += d[j] * d[j];
        l = sqrtf(l);
        if (l < 1e-6f) continue;
        for (int j = 0; j < 3; j++) d[j] /= l;
        um_turn(t, d, a->dir, 0);
        float flat = sqrtf(a->dir[0] * a->dir[0] + a->dir[1] * a->dir[1]), over = fabsf(a->dir[0] * k->across[0] + a->dir[1] * k->across[1]);
        float rest = flat > 1e-6f ? atanf(fmaxf(UM_REST, k->ship_masts->mast[i].rail * over / flat)) : 0.0f;   // (across the ship its rail's slope)
        if (a->dir[2] < sinf(rest) && flat > 1e-6f) {   // on the deck or the rail: no further
            for (int j = 0; j < 2; j++) a->dir[j] *= cosf(rest) / flat;
            a->dir[2] = sinf(rest);
            um_turn(t, a->dir, d, 1);
            met = 1;
        }
        if (met || a->down > 0.0f) a->down = fminf(a->down + dt / UM_STIFFEN, 1.0f);
        float way = 0.0f;
        for (int j = 0; j < 3; j++) a->p[j] = hw[j] + len * d[j], way = fmaxf(way, fabsf(a->p[j] - a->q[j]));
        // at rest: the ship is, its float is full (or never met water), and it hardly moved for two seconds
        a->still = k->stuck && (a->wet_at < 0.0f || full >= 1.0f) && way < 0.01f * dt ? a->still + dt : 0.0f;
        if (a->still > 2.0f) a->state = UM_LIES;
    }
    if (!going && k->stuck) k->masts_on = 0;   // (nothing moves any more: their places kept)
}
// the ship broke at cut .. cut2 (tiles along it): this piece keeps the masts of its stretch, those by the break go over
internal void um_snap(uc_corpse *k) {
    if (!k->ship_masts) return;
    float t[16], span = k->ends[1] - k->ends[0], lo = k->half == 2 ? -1e30f : k->half == 1 ? k->cut2 : k->cut, hi = k->half == 1 ? 1e30f : k->half == 2 ? k->cut : k->cut2;
    memset(t, 0, sizeof t);
    us_pose(k, t);
    for (int i = 0; i < k->ship_masts->n; i++) {
        const float *f = k->ship_masts->mast[i].foot;
        float at = k->masts_s * (f[0] * k->along[0] + f[1] * k->along[1] + f[2] * k->along[2]);
        uc_mast *a = &k->mast[i];
        if (at < lo || at >= hi) a->state = UM_AWAY;
        else if (a->state == UM_STANDS && a->seen && g_um_fall >= 0 && fminf(fabsf(at - k->cut), fabsf(at - k->cut2)) < UM_NEAR * span) um_break(k, i, t);
    }
}
// the broken masts' places for its record (render_units.c A FALLEN MAST): each turned from its line as it stood to where it
// points now, the shortest way, its foot at its hinge
internal void um_tag(const void *rec, const uc_corpse *k) {
    if (!k->ship || !k->ship_masts) return;
    int any = k->half != 0;   // (a half always: its model is cut by them)
    for (int i = 0; i < k->ship_masts->n; i++) any |= k->mast[i].state == UM_FALLS || k->mast[i].state == UM_LIES;
    sm_tag *e = any ? sm_tag_new(rec, g_uc_walk_gen, k->ship_masts) : NULL;
    if (!e) return;
    for (int i = 0; i < k->ship_masts->n; i++) {
        const uc_mast *a = &k->mast[i];
        const float *foot = k->ship_masts->mast[i].foot;
        float *m = e->m[i], d[3], h[3], c = 0.0f;
        memset(m, 0, sizeof e->m[i]);
        m[0] = m[5] = m[10] = 1.0f;
        if (a->state != UM_FALLS && a->state != UM_LIES) continue;
        um_line(k, i, d), um_hinge(k, i, a->dir, h);
        for (int j = 0; j < 3; j++) c += d[j] * a->dir[j];
        float x[3] = { d[1] * a->dir[2] - d[2] * a->dir[1], d[2] * a->dir[0] - d[0] * a->dir[2], d[0] * a->dir[1] - d[1] * a->dir[0] };
        float f = 1.0f / fmaxf(1.0f + c, 1e-3f);   // (never half a turn: UM_REST)
        for (int r = 0; r < 3; r++)
            for (int q = 0; q < 3; q++) m[r * 4 + q] = (r == q ? c : 0.0f) + f * x[r] * x[q];
        m[1] -= x[2], m[2] += x[1], m[4] += x[2], m[6] -= x[0], m[8] -= x[1], m[9] += x[0];
        for (int r = 0; r < 3; r++) m[r * 4 + 3] = h[r] - (m[r * 4] * foot[0] + m[r * 4 + 1] * foot[1] + m[r * 4 + 2] * foot[2]);
    }
}
// on the overlay: a broken mast's float, as the ship's (light blue, deep blue filled, green on the ground)
internal void um_overlay(const uc_corpse *k) {
    for (int i = 0; k->ship_masts && i < k->ship_masts->n; i++) {
        const uc_mast *a = &k->mast[i];
        if (a->state != UM_FALLS && a->state != UM_LIES) continue;
        overlay_mark_at((vec3){ a->p[0], a->p[1], a->p[2] }, OVM_CIRCLE, 6.0f,
                        a->on_ground ? 0xFF30E040u : a->wet_at < 0.0f ? 0xFFFFFFFFu : a->lift > 1.0f ? 0xFF80D0FFu : 0xFF1840E0u);
    }
}
