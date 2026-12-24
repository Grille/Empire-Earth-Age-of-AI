// A MACHINE'S WRECK (collect_remains.c includes it): a tank, gun or truck that dies without an animation of its own - how
// it comes to lie, how it rolls on, its turret blown off.
// A MACHINE THAT DIES STILL (the player, 2026-11-15: "there a certain units like hercules PA that just frezze on death,
// they need a burnt death texture model. also tanks even with death texture just frezze, maybe a small random rotation
// and sink into ground (both instant) could make it look better?"). A graphics names per animation its frames and its
// texture: 4 the dying, 5 the dead (logged over the retail types: a Howitzer's 6 - 9 and 9, an Ares' dead 0 - 15). A
// tank's dying has no frames and its dead is the standing model in textures\gen_deathT (a Panzer, a Sherman, the AA
// tank, the Colossus); the Hercules and Thor AT guns, the Cargo Truck and the Staff Car have neither frames nor that
// texture - they stood as they lived. A machine whose dying and dead have no frames is turned a little and let down
// into the ground at its death (UC_SETTLE_*: a yaw, a lean each way, sunk by a share of its radius, by its id so a look
// again gives the same), one with no texture of its own for its death drawn burnt too (SIL_BURNT, render_units.c: the
// death texture, its parts kept - a helicopter's wreck has its rotors shrunk, SIL_WRECK). The machines: by family.
// NOT STILL ANY MORE (the player, 2026-12-19: "next the tanks, they are still very static, what do you think of making
// their turret fly off on death?", then "yes, go ahead" to the rest): the turn and the sinking are a spring's over the
// first half second, with a little jump of what blows up (UC_JOLT); one killed driving rolls on until it has slowed
// down (UC_COAST) and slews a little, but into nothing that stands in its way; it lies as the ground does where it ends.
// And ITS TURRET (below). All of it a picture of this PC's: the game's corpse stays where it died, nothing reads this
#define UC_SETTLE_YAW 0.14f     // radians either way (8 degrees)
#define UC_SETTLE_LEAN 0.03f    // ... the least lean each way, and up to
#define UC_SETTLE_LEAN_RND 0.07f   //  this more (2 - 6 degrees), either side
#define UC_SETTLE_SINK 0.04f    // its radius' share down, and up to
#define UC_SETTLE_SINK_RND 0.05f   //  this more
#define UC_SETTLE_FAST 7.0f     // how fast it settles (1/s), and how it rocks meanwhile (radians/s)
#define UC_SETTLE_ROCK 13.0f
#define UC_JOLT 0.45f           // the jump up (tiles/s)
#define UC_G 1.8f               // what it falls by (tiles/s2)
#define UC_COAST 0.3f           // how fast one that drove slows down (tiles/s2; a tank drives 0.4 - 0.8 tiles/s)
#define UC_DRAG 0.15f           // ... and by its speed's square (1/tiles): one of 50 tiles/s rolls 24 tiles in 7 s, not 4000
#define UC_CRASH 1.0f           // still this fast (tiles/s) at what stands in its way: it stops dead there
#define UC_COAST_LEAST 0.08f    // ... less than this: it stops where it is
#define UC_SLEW 0.5f            // it slews by up to this (radians, over half a tile and more)
#define UC_LATE 1000.0          // met this long after its death (ms): it lies as it ended, nothing seen of the way
#define UC_HULL_S 1.5f          // s until its hull lies still, one that rolls on later (its `took`)
// ITS TURRET: the model the game turns as its first part (draw_record_part_models; a Sherman's and a Mk V's is part of the
// hull's mesh: none). By the wreck's id a third is blown off, a third only comes off its ring and lies crooked in it, the
// rest stay. One blown off is a body of its own until it lies: its corners (the model's outermost points, UT_PTS) against
// the ground and against the hull's box under its ring, with a little bounce and much drag; a spin, a way to any side. It
// goes at the tank's own explosion, or up to UT_LATER s after with a blast of its own (a tank's rounds burning off)
#define UT_OFF 0.35f            // the share blown off, ... lying crooked
#define UT_CROOKED 0.3f
#define UT_NOW 0.65f            // of those blown off: at once
#define UT_LATER 2.5f
#define UT_UP 1.9f              // thrown up by (tiles/s), up to this much more: 1 - 1.9 tiles high
#define UT_UP_RND 0.7f
#define UT_SIDE 0.25f           // ... sideways
#define UT_SIDE_RND 0.45f
#define UT_SPIN 2.5f            // ... spinning (radians/s)
#define UT_SPIN_RND 4.0f
#define UT_BOUNCE 0.25f
#define UT_RUB 0.5f
#define UT_LONGEST 12.0f        // s in the air and rolling at most
#define UT_TRIS 12              // a part of fewer triangles is no turret (an A7V's is one, of no size)
internal int g_ut_mode;         // the pipe's (wreck turrets): 1 all blown off, 2 all crooked, -1 none, 0 drawn
// HOW FAST IT DROVE: kept while it lives, by its serial - the game stops a unit within the step it dies in, so that step's
// way gave a tank of 0.8 tiles/s 0.1 - 0.3, and the roll goes by its square: most rolled not at all, the rest a little and
// after a stop (the player, the same day: "the roll dosnt seem to work, never seen a tank roll on"; traced frame by frame).
// And where it was last drawn alive, and when: one that drove rolls on from there, without the stop of that step. What was a
// jump goes by its own top speed (us_fastest): over a fixed 3 tiles/s one of the scenario editor's speed 1000 (50 tiles/s)
// stopped dead (the player, the same day: "the tanks going speed 1000 dont seem to make it happy")
#define UC_DRIVES 1024
#define UC_DRIVE_MS 1500.0      // how old it may be at the death (a step is 0.2 - 0.6 s by the game's speed)
typedef struct { int32_t serial; double at; float v[2], p[2]; } uc_drive;
internal uc_drive g_uc_drive[UC_DRIVES];
internal void uc_machine_alive(const uc_obj *o, const float *t) {   // (a living machine's, at each walk; t: its record's pose)
    uc_drive *a = &g_uc_drive[(uint32_t)o->serial % UC_DRIVES];
    float dt = (o->ms[0] - o->ms[1]) / 1000.0f;
    const float *now = (const float *)o->pm;
    a->serial = o->serial, a->at = g_uc_now, a->v[0] = a->v[1] = 0.0f, a->p[0] = t[3], a->p[1] = t[7];
    if (!o->has_was || dt <= 0.0f || dt > 1.0f) return;
    float x = (now[3] - o->was[3]) / dt, y = (now[7] - o->was[7]) / dt;
    float fast = us_fastest(o);
    if (x * x + y * y < fast * fast) a->v[0] = x, a->v[1] = y;
}
internal int uc_machine(int f) {
    return f == KIND_TANK || f == KIND_TANK_STRONG || f == KIND_ANTI_TANK || f == KIND_MACHINES || f == KIND_LAND_AA ||
           f == KIND_SIEGE || f == KIND_ARTILLERY || f == KIND_RAM || f == KIND_MEDIEVAL_FIELD_WEAPON ||
           f == KIND_MECH_MINOTAUR || f == KIND_MECH_MEDIUM || f == KIND_MECH_ZEUS || f == KIND_MECH_CYCLOPS ||
           f == KIND_MECH_APOLLO;
}
internal int uc_explodes(int f) {   // (one of these jumps and rolls on)
    return f == KIND_TANK || f == KIND_TANK_STRONG || f == KIND_LAND_AA || f == KIND_ANTI_TANK || f == KIND_MACHINES;
}
// a texture's name is the game's death texture's (its file textures\gen_death*; the rest name the type's own or are empty)
internal int uc_death_named(ee_ustring *n) {
    const char *s = n ? ustring_get_text(n) : NULL, *f = s ? strrchr(s, '\\') : NULL;
    f = f ? f + 1 : s;
    return f && !os_strnicmp(f, "gen_death", 9);
}
// the 3 x 3 of t turned about the world's axis a (unit) by the angle w
internal void uc_turn_about(float *t, const float *a, float w) {
    float c = cosf(w), s = sinf(w);
    for (int j = 0; j < 3; j++) {
        float v[3] = { t[j], t[4 + j], t[8 + j] }, d = (1.0f - c) * (a[0] * v[0] + a[1] * v[1] + a[2] * v[2]);
        float q[3] = { a[1] * v[2] - a[2] * v[1], a[2] * v[0] - a[0] * v[2], a[0] * v[1] - a[1] * v[0] };
        for (int r = 0; r < 3; r++) t[r * 4 + j] = c * v[r] + s * q[r] + d * a[r];
    }
}
// up from the ground at x, y, over about a tank's length (0: no ground there)
internal int uc_ground_up(const void *mesh, float x, float y, float *n) {
    const float e = 0.3f;
    if (!us_ground_at(mesh, x - e, y) || !us_ground_at(mesh, x + e, y) || !us_ground_at(mesh, x, y - e) || !us_ground_at(mesh, x, y + e)) return 0;
    n[0] = (mesh_z(mesh, x - e, y) - mesh_z(mesh, x + e, y)) / (2.0f * e), n[1] = (mesh_z(mesh, x, y - e) - mesh_z(mesh, x, y + e)) / (2.0f * e), n[2] = 1.0f;
    float l = 1.0f / sqrtf(n[0] * n[0] + n[1] * n[1] + 1.0f);
    for (int j = 0; j < 3; j++) n[j] *= l;
    return 1;
}
// how far it has rolled s seconds on (tiles), and how fast it still goes: slowed by a->slow + a->drag x its speed's square
internal float uc_rolled(const uc_machine_wreck *a, float s, float *speed) {
    if (speed) *speed = 0.0f;
    if (s >= a->took) return a->way;
    float first = atanf(a->v0 * sqrtf(a->drag / a->slow)), now = first - sqrtf(a->slow * a->drag) * s;
    if (speed) *speed = sqrtf(a->slow / a->drag) * tanf(now);
    return fminf(logf(cosf(now) / cosf(first)) / a->drag, a->way);
}
// its roll from the speed v with `open` tiles free before it: to its end, dead at what it runs into fast, else so much harder
// slowed down that it ends short of it
internal void uc_roll_plan(uc_machine_wreck *a, float v, float open) {
    float all = logf(1.0f + UC_DRAG * v * v / UC_COAST) / (2.0f * UC_DRAG), harder = 1.0f;
    float left = (v * v + UC_COAST / UC_DRAG) * expf(-2.0f * UC_DRAG * open) - UC_COAST / UC_DRAG;   // its speed's square there
    int crash = open < all && left > UC_CRASH * UC_CRASH;
    if (open < all && !crash) harder = all / open;
    a->v0 = v, a->way = fminf(all, open), a->slow = UC_COAST * harder, a->drag = UC_DRAG * harder;
    float first = atanf(v * sqrtf(a->drag / a->slow)), last = crash ? acosf(fminf(cosf(first) * expf(a->drag * open), 1.0f)) : 0.0f;
    a->took = (first - last) / sqrtf(a->slow * a->drag);
}
// the hull's pose s seconds on, from the one it died in (a->died_at)
internal void uc_hull_at(const uc_corpse *k, const void *mesh, float s, float *t) {
    static const float ex[3] = { 1, 0, 0 }, ey[3] = { 0, 1, 0 }, ez[3] = { 0, 0, 1 };
    const uc_machine_wreck *a = &k->mw;
    memcpy(t, a->died_at, sizeof a->died_at);
    t[12] = t[13] = t[14] = 0.0f, t[15] = 1.0f;
    float way = uc_rolled(a, s, NULL);
    float x0 = t[3], y0 = t[7], f = 1.0f - expf(-UC_SETTLE_FAST * s) * cosf(UC_SETTLE_ROCK * s), n[3];
    t[3] += a->dir[0] * way, t[7] += a->dir[1] * way;
    if (way > 0.0f && us_ground_at(mesh, x0, y0) && us_ground_at(mesh, t[3], t[7])) t[11] += mesh_z(mesh, t[3], t[7]) - mesh_z(mesh, x0, y0);
    if (uc_ground_up(mesh, t[3], t[7], n)) {   // as the ground lies
        float u[3] = { t[2], t[6], t[10] }, x[3] = { u[1] * n[2] - u[2] * n[1], u[2] * n[0] - u[0] * n[2], u[0] * n[1] - u[1] * n[0] };
        float l = sqrtf(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
        if (l > 1e-4f && u[2] > 0.5f) {
            for (int j = 0; j < 3; j++) x[j] /= l;
            uc_turn_about(t, x, fminf(asinf(fminf(l, 1.0f)), 0.6f) * f);
        }
    }
    if (a->way > 0.0f) uc_turn_about(t, ez, a->slew * way / a->way);
    uc_turn_about(t, ez, a->lean[2] * f), uc_turn_about(t, ey, a->lean[1] * f), uc_turn_about(t, ex, a->lean[0] * f);
    t[11] -= a->sink * f;
    float up = a->jolt, at = s;   // its jump, and a smaller one after
    for (int i = 0; i < 2 && up > 0.0f; i++, up *= 0.35f) {
        float over = 2.0f * up / UC_G;
        if (at < over) { t[11] += at * (up - 0.5f * UC_G * at); break; }
        at -= over;
    }
}
// how far a tree stands off the line from x, y along d (it stands on its tile by its id, as the walk draws it: collect.c)
internal float uc_tree_off(const uc_obj *b, float x, float y, const float *d) {
    float size = (float)unit_type_get_size(b->ty), shift = (float)tree_shift();
    float tx = b->x + size * (0.5f + (float)(b->serial % 3 - 1) * shift), ty = b->y + size * (0.5f + (float)(b->serial / 3 % 3 - 1) * shift);
    return fabsf((tx - x) * d[1] - (ty - y) * d[0]);
}
// how far it may roll along d from x, y (tiles, at most `most`): up to another tile that it can't stand on or with something on
// it that stays there - a building (no foundation: it is driven over, another player's not even seen), a mine, a tree it
// would touch (not one beside its way) -, the water, a step in the ground, the copy's edge. reach: its front before its middle, about half its width too
internal float uc_coast_free(const uc_copy *c, const uc_obj *o, const void *mesh, float x, float y, const float *d, float reach, float most) {
    float z = mesh_z(mesh, x, y);
    int sx = (int)floorf(x), sy = (int)floorf(y);
    for (float s = 0.1f; s <= most + reach; s += 0.1f) {
        float px = x + s * d[0], py = y + s * d[1], free_way = fmaxf(s - 0.1f - reach, 0.0f);
        int tx = (int)floorf(px), ty = (int)floorf(py), cx = tx - c->x0, cy = ty - c->y0;
        if (cx < 0 || cy < 0 || cx >= c->w || cy >= c->h || !us_ground_at(mesh, px, py)) return free_way;
        float pz = mesh_z(mesh, px, py);
        const uc_ctile *ct = &c->tiles[cy * c->w + cx];
        int other = tx != sx || ty != sy, stop = pz < 0.0f || fabsf(pz - z) > 0.12f || !ct->t || (other && !unit_type_terrain_ok(o->ty, tile_get_kind(ct->t)));
        for (uint32_t i = 0; other && i < ct->n_obj && !stop; i++) {
            const uc_obj *b = &c->objs[c->seq[ct->obj_at + i]];
            int beside = b->tree && uc_tree_off(b, x, y, d) > reach;
            stop = !b->rotting && !b->dead && !b->foundation && !beside && (b->tree || class_is_building(unit_type_get_class_id(b->ty)) || unit_type_get_family(b->ty) == KIND_RESOURCE);
        }
        if (stop) return free_way;
        z = pz;
    }
    return most;
}
// a part's model's place on the record's (its axes, its size): the root's frame and the part's, the part turned by yaw - as
// PrepareTransforms makes them; the root's own without a part
internal void ut_place(const uc_corpse *k, ee_model *root, ee_model *part, float yaw, float *out) {
    float a[16], l[16], y[16], own[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    memcpy(a, model_get_frame_transforms(root) + k->frame * 16, sizeof a);
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) a[r * 4 + c] *= k->scale;
    if (!part) { memcpy(out, a, sizeof a); return; }
    own[0] = own[5] = cosf(yaw), own[4] = sinf(yaw), own[1] = -own[4];
    g_mt_apply(model_get_frame_transforms(part) + k->frame * 16, own, y);
    float s = model_get_scale(part);
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) y[r * 4 + c] *= s;
    y[12] = y[13] = y[14] = 0.0f, y[15] = 1.0f;
    g_mt_apply(model_outer_at(part), y, l);
    g_mt_apply(a, l, out);
}
internal void ut_put(const float *m, const float *v, float *out) {   // the place v by m (3 x 4 by row)
    for (int r = 0; r < 3; r++) out[r] = m[r * 4] * v[0] + m[r * 4 + 1] * v[1] + m[r * 4 + 2] * v[2] + m[r * 4 + 3];
}
// the turret's faces walked: pass 0 their places' sum by their areas (a->mid) and the outermost points `out` in the 26 ways
// `to`; pass 1 how far they lie round its middle. Its triangles
internal uint32_t ut_faces(uc_machine_wreck *a, ee_model *m, const float *V, const float *at, int pass, const float (*to)[3], float (*out)[3], float *sum, float *around) {
    const WORD *I = polygons_get_indices(model_get_polygons(m)[0]);
    uint32_t tris = 0;
    float best[26];
    for (int d = 0; d < 26; d++) best[d] = -1e30f;
    for (uint32_t i = 0; i < model_get_material_count(m); i++) {
        ee_material *mat = model_get_materials(m)[i];
        uint32_t nv = material_get_vertex_count(mat), n = material_lod_count(mat, 0);
        const float *v = V + material_get_vertex_first(mat) * 8;
        const WORD *ix = I + material_lod_first(mat, 0) * 3;
        for (uint32_t t = 0; t < n; t++, ix += 3) {
            if (ix[0] >= nv || ix[1] >= nv || ix[2] >= nv) continue;
            float p[3][3], e[3], f[3], c[3];
            for (int j = 0; j < 3; j++) ut_put(at, v + ix[j] * 8, p[j]);
            for (int j = 0; j < 3; j++) e[j] = p[1][j] - p[0][j], f[j] = p[2][j] - p[0][j], c[j] = (p[0][j] + p[1][j] + p[2][j]) / 3.0f;
            float x = e[1] * f[2] - e[2] * f[1], y = e[2] * f[0] - e[0] * f[2], z = e[0] * f[1] - e[1] * f[0], area = sqrtf(x * x + y * y + z * z);
            tris++;
            if (pass) {
                for (int j = 0; j < 3; j++) *around += area * (c[j] - a->mid[j]) * (c[j] - a->mid[j]);
                continue;
            }
            *sum += area;
            for (int j = 0; j < 3; j++) a->mid[j] += area * c[j];
            for (int q = 0; q < 3; q++)
                for (int d = 0; d < 26; d++) {
                    float w = to[d][0] * p[q][0] + to[d][1] * p[q][1] + to[d][2] * p[q][2];
                    if (w > best[d]) best[d] = w, memcpy(out[d], p[q], sizeof out[d]);
                }
        }
    }
    return tris;
}
// its graphics' first part's model, the turret's when it has one (NULL: none of its root's children)
internal ee_model *ut_part(const uc_corpse *k) {
    ee_model *root = ((ee_model **)dmg_model_anim_model_at(k->gfx))[k->anim];
    if (!root || k->n_parts < 1) return NULL;
    ee_model *part = *(ee_model **)(*type_stats_game((uint8_t *)k->gfx + 4, 0) + 0x4C);
    for (uint32_t i = 0; i < model_get_child_count(root); i++) if (model_get_children(root)[i] == part) return part;
    return NULL;
}
// the turret measured: its middle (by its faces' areas: the gun weighs little), how hard it is to turn, its outermost points,
// the hull's box up to its ring; 0: no turret
internal int ut_shape(uc_corpse *k, float yaw) {
    uc_machine_wreck *a = &k->mw;
    ee_model *root = ((ee_model **)dmg_model_anim_model_at(k->gfx))[k->anim], *m = NULL;
    if (!root || !g_mt_apply || k->n_parts < 1 || !ud_cuts()) return 0;   // (drawn by the mod's record draw alone)
    m = ut_part(k);
    if (!m || !model_get_frame_transforms(root) || !model_get_frame_transforms(m)) return 0;
    ee_vertices **fr = model_get_vertices(m);
    if (!fr || !fr[k->frame] || vertices_get_type(fr[0])) return 0;
    const float *V = (const float *)vertices_get_data(fr[k->frame]);
    float at[16], to[26][3], out[26][3], sum = 0.0f, around = 0.0f, ring = 1e30f;
    ut_place(k, root, m, yaw, at);
    for (int i = 0, d = 0; i < 27; i++) {
        if (i == 13) continue;
        to[d][0] = (float)(i % 3 - 1), to[d][1] = (float)(i / 3 % 3 - 1), to[d][2] = (float)(i / 9 - 1), d++;
    }
    memset(a->mid, 0, sizeof a->mid);
    if (ut_faces(a, m, V, at, 0, to, out, &sum, &around) < UT_TRIS || sum < 1e-8f) return 0;
    for (int j = 0; j < 3; j++) a->mid[j] /= sum;
    ut_faces(a, m, V, at, 1, to, out, &sum, &around);
    a->round = around / sum, a->np = 0;
    for (int d = 0; d < 26; d++) {
        int have = 0;
        ring = fminf(ring, out[d][2]);
        for (int i = 0; i < a->np && !have; i++) have = fabsf(a->pt[i][0] - out[d][0]) + fabsf(a->pt[i][1] - out[d][1]) + fabsf(a->pt[i][2] - out[d][2]) < 0.01f;
        if (!have && a->np < UT_PTS) memcpy(a->pt[a->np++], out[d], sizeof out[d]);
    }
    const ee_box *b = model_box(root, (uint32_t)k->frame);
    vec3 lo = box_get_min(b), hi = box_get_max(b);
    ut_place(k, root, NULL, 0.0f, at);
    for (int j = 0; j < 3; j++) a->box[0][j] = 1e30f, a->box[1][j] = -1e30f;
    for (int i = 0; i < 8; i++) {
        float v[3] = { i & 1 ? lo.x : hi.x, i & 2 ? lo.y : hi.y, i & 4 ? lo.z : hi.z }, p[3];
        ut_put(at, v, p);
        for (int j = 0; j < 3; j++) a->box[0][j] = fminf(a->box[0][j], p[j]), a->box[1][j] = fmaxf(a->box[1][j], p[j]);
    }
    a->box[1][2] = ring;
    a->turret = m;
    return 1;
}
// what its turret does, by the stream s
internal void ut_plan(uc_corpse *k, uint32_t *s) {
    uc_machine_wreck *a = &k->mw;
    float drawn = us_rnd(s), later = us_rnd(s), yaw;
    int mode = g_ut_mode < 0 ? UT_STAYS : g_ut_mode == 1 ? UT_FLIES : g_ut_mode == 2 ? UT_LEANS : drawn < UT_OFF ? UT_FLIES : drawn < UT_OFF + UT_CROOKED ? UT_LEANS : UT_STAYS;
    memcpy(&yaw, &k->part[0], sizeof yaw);
    if (mode == UT_STAYS || !ut_shape(k, yaw)) return;
    a->mode = (uint8_t)mode;
    float after = 0.5f + (UT_LATER - 0.5f) * us_rnd(s), dir = 6.2831853f * us_rnd(s), side = UT_SIDE + UT_SIDE_RND * us_rnd(s);
    if (mode == UT_FLIES) {
        float spin = UT_SPIN + UT_SPIN_RND * us_rnd(s), tip = 6.2831853f * us_rnd(s);
        a->at = later < UT_NOW ? 0.0f : after;
        a->v[0] = side * cosf(dir), a->v[1] = side * sinf(dir), a->v[2] = UT_UP + UT_UP_RND * us_rnd(s);
        a->w[0] = spin * cosf(tip), a->w[1] = spin * sinf(tip), a->w[2] = 2.0f * us_rnd(s) - 1.0f;
        return;
    }
    // crooked: to where its gun points two times in three, else any way, by 7 - 14 degrees about the edge of its ring there
    float longest = 0.0f, gun[2] = { 1, 0 };
    for (int i = 0; i < a->np; i++) {
        float x = a->pt[i][0] - a->mid[0], y = a->pt[i][1] - a->mid[1], l = sqrtf(x * x + y * y);
        if (l > longest) longest = l, gun[0] = x / l, gun[1] = y / l;
    }
    if (us_rnd(s) < 0.33f) gun[0] = cosf(dir), gun[1] = sinf(dir);
    a->v[0] = gun[0], a->v[1] = gun[1], a->v[2] = 0.75f + 0.4f * us_rnd(s);
    a->w[0] = 0.12f + 0.13f * us_rnd(s), a->w[1] = 0.9f * (us_rnd(s) - 0.5f);
}
// a machine's corpse met first (d: ms since its death): how it will lie, how far it rolls, what its turret does
internal void uc_machine_look(uc_corpse *k, const uc_copy *c, const uc_obj *o, double d) {
    uc_machine_wreck *a = &k->mw;
    k->settle_seen = 1;
    if (!k->ty || !k->gfx || !uc_machine(unit_type_get_family(k->ty)) || uc_game_sinks(k->ty)) return;
    const int32_t *fa = (const int32_t *)dmg_model_anim_first_at(k->gfx), *la = (const int32_t *)dmg_model_anim_last_at(k->gfx);
    if (fa[4] != la[4] || fa[5] != la[5]) return;   // it plays a death
    ee_ustring *const *names = (ee_ustring *const *)dmg_model_anim_texture_names_at(k->gfx);
    ee_model *m = ((ee_model **)dmg_model_anim_model_at(k->gfx))[k->anim];
    float r = m ? model_get_radii(m)[k->frame] * k->scale : 0.0f;
    uint32_t h = (uint32_t)k->serial * 2654435761u + 0x9E3779B9u;
    a->lean[2] = (2.0f * us_rnd(&h) - 1.0f) * UC_SETTLE_YAW;
    for (int i = 0; i < 2; i++) a->lean[i] = (UC_SETTLE_LEAN + UC_SETTLE_LEAN_RND * us_rnd(&h)) * (us_rnd(&h) < 0.5f ? -1.0f : 1.0f);
    a->sink = r * (UC_SETTLE_SINK + UC_SETTLE_SINK_RND * us_rnd(&h));
    k->settled = uc_death_named(names[4]) || uc_death_named(names[5]) ? 1 : 2;
    a->born = d > UC_LATE ? g_uc_now - d : g_uc_now;
    memcpy(a->died_at, k->t, sizeof a->died_at);
    if (!uc_explodes(unit_type_get_family(k->ty))) return;
    uint32_t s = us_seed(k->serial, 0x7F4A7C15u);
    const void *mesh = map_mesh_at(game_map());
    const uc_drive *b = &g_uc_drive[(uint32_t)k->serial % UC_DRIVES];
    float v[2] = { 0, 0 }, slew = (2.0f * us_rnd(&s) - 1.0f) * UC_SLEW;
    if (b->serial == k->serial && g_uc_now >= b->at && g_uc_now - b->at <= UC_DRIVE_MS) memcpy(v, b->v, sizeof v);   // (not an earlier game's)
    a->jolt = UC_JOLT * (0.7f + 0.3f * us_rnd(&s));
    float fast = sqrtf(v[0] * v[0] + v[1] * v[1]);
    if (fast > 0.01f && us_ground_at(mesh, k->t[3], k->t[7]) && us_ground_at(mesh, b->p[0], b->p[1])) {
        a->dir[0] = v[0] / fast, a->dir[1] = v[1] / fast;
        float way = uc_coast_free(c, o, mesh, b->p[0], b->p[1], a->dir, 0.6f * r, logf(1.0f + UC_DRAG * fast * fast / UC_COAST) / (2.0f * UC_DRAG));
        if (way >= UC_COAST_LEAST) {
            uc_roll_plan(a, fast, way);
            a->slew = slew * fminf(2.0f * way, 1.0f) * fmaxf(way / 2.0f, 1.0f), a->born = b->at;   // (a long way: round and round)
            a->died_at[3] = b->p[0], a->died_at[7] = b->p[1], a->died_at[11] += mesh_z(mesh, b->p[0], b->p[1]) - mesh_z(mesh, k->t[3], k->t[7]);
        }
    }
    ut_plan(k, &s);
}
// a crooked turret's pose - the record's whose hull it would still sit on - s seconds on, the hull at p
internal void ut_lean_at(const uc_machine_wreck *a, float s, const float *p, float *q) {
    static const float ez[3] = { 0, 0, 1 };
    float over = 2.0f * a->v[2] / UC_G, f = clamp01(s / over), edge = 0.9f * sqrtf(a->round), up = s < over ? s * (a->v[2] - 0.5f * UC_G * s) : 0.0f;
    const float ax[3] = { -a->v[1], a->v[0], 0.0f };
    f = f * f * (3.0f - 2.0f * f);
    float l[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }, g[16], gl[16], m[3];
    const float piv[3] = { a->mid[0] + edge * a->v[0], a->mid[1] + edge * a->v[1], a->box[1][2] };
    memcpy(g, l, sizeof g);
    uc_turn_about(l, ez, a->w[1] * f);   // about its own middle
    ut_put(l, a->mid, m);
    for (int j = 0; j < 2; j++) l[j * 4 + 3] = a->mid[j] - m[j];
    uc_turn_about(g, ax, a->w[0] * f);   // then over the ring's edge
    ut_put(g, piv, m);
    for (int j = 0; j < 3; j++) g[j * 4 + 3] = piv[j] - m[j];
    g[3] += 0.06f * f * a->v[0], g[7] += 0.06f * f * a->v[1], g[11] += up;
    g_mt_apply(g, l, gl), g_mt_apply(p, gl, q);
}
// ... of one blown off: from where it sat as it went, turned since about its middle
internal void ut_fly_at(const uc_machine_wreck *a, float *q) {
    float m[3];
    memset(q, 0, 16 * sizeof(float));
    q[15] = 1.0f;
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) q[r * 4 + c] = a->r[r * 4] * a->from[c] + a->r[r * 4 + 1] * a->from[4 + c] + a->r[r * 4 + 2] * a->from[8 + c];
    ut_put(q, a->mid, m);
    for (int r = 0; r < 3; r++) q[r * 4 + 3] = a->c[r] - m[r];
}
// a touch of the turret at the point x (world), pushed along n: its speed there taken back, with a little bounce and its rub
internal void ut_touch(uc_machine_wreck *a, const float *x, const float *n) {
    float r[3], vn = 0.0f, vt = 0.0f, hard = 0.0f, in = 1.0f / fmaxf(a->round, 1e-4f), way[2][3];
    for (int j = 0; j < 3; j++) r[j] = x[j] - a->c[j];
    float v[3] = { a->v[0] + a->w[1] * r[2] - a->w[2] * r[1], a->v[1] + a->w[2] * r[0] - a->w[0] * r[2], a->v[2] + a->w[0] * r[1] - a->w[1] * r[0] };
    for (int j = 0; j < 3; j++) vn += v[j] * n[j];
    if (vn >= 0.0f) return;
    for (int j = 0; j < 3; j++) way[0][j] = n[j], way[1][j] = v[j] - vn * n[j], vt += way[1][j] * way[1][j];
    vt = sqrtf(vt);
    for (int j = 0; j < 3; j++) way[1][j] = vt > 1e-6f ? -way[1][j] / vt : 0.0f;
    for (int i = 0; i < 2; i++) {
        const float *u = way[i];
        float rn[3] = { r[1] * u[2] - r[2] * u[1], r[2] * u[0] - r[0] * u[2], r[0] * u[1] - r[1] * u[0] };
        float heavy = 1.0f + in * (rn[0] * rn[0] + rn[1] * rn[1] + rn[2] * rn[2]);
        float push = i ? fminf(vt / heavy, UT_RUB * hard) : -vn * (1.0f + (vn < -0.35f ? UT_BOUNCE : 0.0f)) / heavy;
        if (!i) hard = push;
        for (int j = 0; j < 3; j++) a->v[j] += push * u[j], a->w[j] += push * in * rn[j];
    }
}
// how deep the point x (world) is in the hull's box, the hull at p: the nearest way out n (world); 0 outside
internal float ut_in_hull(const uc_machine_wreck *a, const float *p, const float *x, float *n) {
    float y[3], to = 1.0f, d;
    int side = 2;
    for (int c = 0; c < 3; c++) y[c] = p[c] * (x[0] - p[3]) + p[4 + c] * (x[1] - p[7]) + p[8 + c] * (x[2] - p[11]);
    for (int j = 0; j < 3; j++) if (y[j] <= a->box[0][j] || y[j] >= a->box[1][j]) return 0.0f;
    d = a->box[1][2] - y[2];
    for (int i = 0; i < 4; i++) {
        float w = fabsf(y[i / 2] - a->box[i % 2][i / 2]);
        if (w < d) d = w, side = i / 2, to = i % 2 ? 1.0f : -1.0f;
    }
    for (int r = 0; r < 3; r++) n[r] = to * p[r * 4 + side];
    return d;
}
// a step of the flying turret, the hull at p (seen: not caught up on)
internal void ut_step(uc_corpse *k, const void *mesh, const float *p, int seen) {
    uc_machine_wreck *a = &k->mw;
    const float dt = (float)US_DT;
    float turn = sqrtf(a->w[0] * a->w[0] + a->w[1] * a->w[1] + a->w[2] * a->w[2]), deep = 0.0f, out[3] = { 0, 0, 0 }, q[16], up[3];
    a->v[2] -= UC_G * dt;
    float thin = 1.0f / (1.0f + UC_DRAG * sqrtf(a->v[0] * a->v[0] + a->v[1] * a->v[1]) * dt);   // (off a fast one: no further than its hull)
    if (!us_ground_at(mesh, a->c[0] + a->v[0] * dt, a->c[1] + a->v[1] * dt)) thin = 0.0f;   // (the map's edge)
    a->v[0] *= thin, a->v[1] *= thin;
    for (int j = 0; j < 3; j++) a->c[j] += a->v[j] * dt;
    if (turn > 1e-5f) {
        const float ax[3] = { a->w[0] / turn, a->w[1] / turn, a->w[2] / turn };
        uc_turn_about(a->r, ax, turn * dt);
    }
    ut_fly_at(a, q);
    if (!uc_ground_up(mesh, a->c[0], a->c[1], up)) up[0] = up[1] = 0.0f, up[2] = 1.0f;
    int met = 0;
    for (int i = 0; i < a->np; i++) {
        float x[3], n[3], d = 0.0f;
        ut_put(q, a->pt[i], x);
        if (us_ground_at(mesh, x[0], x[1])) d = (mesh_z(mesh, x[0], x[1]) - x[2]) * up[2], memcpy(n, up, sizeof n);
        if (d <= 0.0f) d = ut_in_hull(a, p, x, n);
        if (d <= 0.0f) continue;
        met = 1;
        ut_touch(a, x, n);
        if (d > deep) deep = d, memcpy(out, n, sizeof out);
    }
    a->still = met ? a->still + dt : 0.0f;
    if (!met) return;
    float v = expf(-0.8f * dt), w = expf(-2.5f * dt), fast = 0.0f;
    for (int j = 0; j < 3; j++) a->c[j] += 0.4f * deep * out[j], a->v[j] *= v, a->w[j] *= w, fast += a->v[j] * a->v[j] + 0.06f * a->w[j] * a->w[j];
    if (fast > 0.005f) a->still = 0.0f;
    if (!a->down && seen) k->pt_due |= 1 << 5, memcpy(k->pt_at[5], a->c, sizeof k->pt_at[5]);   // its dust
    a->down = 1;
    if (a->still > 0.4f) a->state = UT_LIES;
}
// the wreck on to now: its turret's steps, its hull's pose
internal void uc_machine_run(uc_corpse *k) {
    uc_machine_wreck *a = &k->mw;
    if (a->done) return;   // (it lies: nothing of it changes)
    const void *mesh = map_mesh_at(game_map());
    float now = fmaxf((float)((g_uc_now - a->born) / 1000.0), 0.0f), lies = fmaxf(UC_HULL_S, a->took), p[16];
    while (a->mode == UT_FLIES && a->state != UT_LIES && a->s + (float)US_DT <= now) {
        a->s += (float)US_DT;
        int seen = now - a->s < 0.5f;
        if (a->s < a->at) continue;
        uc_hull_at(k, mesh, fminf(a->s, lies), p);
        if (a->state == UT_SITS) {
            float on;
            uc_rolled(a, a->s, &on);
            a->state = UT_IN_AIR;
            memcpy(a->from, p, sizeof a->from), ut_put(p, a->mid, a->c);
            memset(a->r, 0, sizeof a->r), a->r[0] = a->r[5] = a->r[10] = 1.0f;
            a->v[0] += on * a->dir[0], a->v[1] += on * a->dir[1];
            if (a->at > 0.0f && seen) k->pt_due |= 1, memcpy(k->pt_at[0], a->c, sizeof k->pt_at[0]);   // its own blast
        }
        ut_step(k, mesh, p, seen);
        if (a->s > a->at + UT_LONGEST) a->state = UT_LIES;
    }
    float s = fminf(now, lies);
    uc_hull_at(k, mesh, s, a->pose);
    if (a->mode == UT_LEANS) ut_lean_at(a, s, a->pose, a->seat);
    else if (a->state != UT_SITS) ut_fly_at(a, a->seat);
    a->done = now >= lies && (a->mode != UT_FLIES || a->state == UT_LIES);
}
// its pose for its record
internal void uc_machine_pose(uc_corpse *k, float *t) {
    if (!k->settled) return;
    uc_machine_run(k);
    memcpy(t, k->mw.pose, sizeof k->mw.pose);
}
// its turret's for the record's draw (render_instance.c A TURRET OFF ITS HULL), down with its age d as the hull
internal void uc_machine_tag(const void *rec, const uc_corpse *k, double d) {
    const uc_machine_wreck *a = &k->mw;
    if (!k->settled || !(a->mode == UT_LEANS || (a->mode == UT_FLIES && a->state != UT_SITS))) return;
    sm_tag *e = sm_tag_new(rec, g_uc_walk_gen, NULL);
    if (!e) return;
    e->part = a->turret;
    memcpy(e->seat, a->seat, sizeof e->seat);
    e->seat[11] -= uc_sunk(k->gfx, k->anim, k->frame, k->scale, d);
}
