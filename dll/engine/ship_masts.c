// A SHIP'S MODEL TAKEN APART: its hull, its masts with what hangs on them (the wrecks: collect_remains_physics.c ITS
// HULL'S BEAM and ITS MASTS FALL, drawn by render_units.c A FALLEN MAST). A model says nothing of its parts, but nearly
// all of a ship's are pieces of the mesh of their own: the vertices welded by place and joined by the triangles give the
// hull, each oar bank, mast, yard, sail and flag (a frigate 20 pieces, the Victory 39). No renderer here: the physics
// has it on every system.

// THE PIECES of a model's root at a frame: g_smp filled, the vertices material by material as the model has them; their
// count, 0 when the mesh can't be read (its vertices not plain, more than SP_VERTS). weld: places closer than this are
// one. The walk's thread alone (it sets the wrecks up)
#define SP_VERTS 4096
#define SP_MATS 16
#define SP_WELD 0.005f   // (a share of its length)
internal struct {
    int n, nm;
    int base[SP_MATS + 1];   // a material's first vertex here
    int up[SP_VERTS], piece[SP_VERTS];   // a vertex's piece (its root's number); a piece: how many triangles (at its root; -1 none there)
    int tris[SP_VERTS];
    float p[SP_VERTS][3], box[SP_VERTS][6];   // the places; a piece's box (at its root)
    const WORD *idx[SP_MATS]; uint32_t ni[SP_MATS];   // the full detail's triangles, in the material's own vertex numbers
} g_smp;
internal int sp_read(ee_model *m, int frame, float weld) {
    ee_vertices **fr = m ? model_get_vertices(m) : NULL;
    if (!fr || frame < 0 || !fr[frame] || vertices_get_type(fr[0])) return 0;
    const float *V = (const float *)vertices_get_data(fr[frame]);
    const WORD *I = polygons_get_indices(model_get_polygons(m)[0]);
    ee_material **mats = model_get_materials(m);
    int n = 0, nm = (int)model_get_material_count(m);
    if (nm > SP_MATS) return 0;
    for (int i = 0; i < nm; i++) {
        uint32_t vf = material_get_vertex_first(mats[i]), nv = material_get_vertex_count(mats[i]);
        if (n + (int)nv > SP_VERTS) return 0;
        g_smp.base[i] = n, g_smp.idx[i] = I + material_lod_first(mats[i], 0) * 3, g_smp.ni[i] = material_lod_count(mats[i], 0) * 3;
        for (uint32_t j = 0; j < nv; j++, n++) memcpy(g_smp.p[n], V + (vf + j) * 8, sizeof g_smp.p[n]), g_smp.up[n] = n;
    }
    g_smp.n = n, g_smp.nm = nm, g_smp.base[nm] = n;
    for (int i = 0; i < n; i++)   // welded by place
        for (int j = 0; j < i; j++)
            if (fabsf(g_smp.p[i][0] - g_smp.p[j][0]) < weld && fabsf(g_smp.p[i][1] - g_smp.p[j][1]) < weld && fabsf(g_smp.p[i][2] - g_smp.p[j][2]) < weld)
                g_smp.up[uf_find(g_smp.up, i)] = uf_find(g_smp.up, j);
    for (int i = 0; i < nm; i++) {   // joined by its triangles
        int nv = g_smp.base[i + 1] - g_smp.base[i];
        for (uint32_t t = 0; t + 2 < g_smp.ni[i]; t += 3) {
            const WORD *c = g_smp.idx[i] + t;
            if (c[0] >= nv || c[1] >= nv || c[2] >= nv) continue;
            for (int k = 1; k < 3; k++) g_smp.up[uf_find(g_smp.up, g_smp.base[i] + c[0])] = uf_find(g_smp.up, g_smp.base[i] + c[k]);
        }
    }
    for (int i = 0; i < n; i++) g_smp.tris[i] = -1;
    for (int i = 0; i < n; i++) {   // each piece's box
        int r = g_smp.piece[i] = uf_find(g_smp.up, i);
        float *b = g_smp.box[r];
        if (g_smp.tris[r] < 0) g_smp.tris[r] = 0, b[0] = b[1] = b[2] = 1e30f, b[3] = b[4] = b[5] = -1e30f;
        for (int j = 0; j < 3; j++) b[j] = fminf(b[j], g_smp.p[i][j]), b[3 + j] = fmaxf(b[3 + j], g_smp.p[i][j]);
    }
    for (int i = 0; i < nm; i++)
        for (uint32_t t = 0; t + 2 < g_smp.ni[i]; t += 3)
            if (g_smp.idx[i][t] < g_smp.base[i + 1] - g_smp.base[i]) g_smp.tris[g_smp.piece[g_smp.base[i] + g_smp.idx[i][t]]]++;
    return n;
}
// the hull among them: the longest piece that crosses the box's middle line low down (its lowest point in the box's
// lowest third: no yard or sail; an oar bank or a side rudder doesn't cross the middle); -1 none. a, l: across, along
internal int sp_hull(int a, int l, const float *lo, const float *hi) {
    float mid = 0.5f * (lo[a] + hi[a]), zlow = lo[2] + (hi[2] - lo[2]) / 3.0f, best = 0.0f;
    int at = -1;
    for (int i = 0; i < g_smp.n; i++) {
        const float *b = g_smp.box[i];
        if (g_smp.tris[i] >= 0 && b[a] < mid && b[3 + a] > mid && b[2] < zlow && b[3 + l] - b[l] > best) best = b[3 + l] - b[l], at = i;
    }
    return at;
}

// A MODEL'S MASTS, found once and kept for good. A mast: a thin steep piece on the hull's middle line - a quarter of the
// model's height, a fifth of its length tall at least (a flagpole less; a steamer's masts are shorter), no rope (a stay is
// a flat strip) -, its foot in the hull; one that starts over the deck with no mast under it has its lower part in the
// hull's piece (the Golden Hind's mainmast) and is taken down to the deck along its line. What hangs on it: each piece
// with its middle over the hull's sides there, by the nearest point of its edges to a mast's line (a lateen yard's
// corners are far from the mast it crosses); not what stands low on the deck, a bowsprit (its foot in the hull) or
// what is far from every mast (a flagpole); a shroud - its top on a mast - always, also one welded to the hull (the
// Golden Hind's, the gunboat's): its vertices up at the mast are the mast's, the triangle with them. Over the 54 ship
// models of the 2017 update: the masts of 27 of the 28 sail and oar ships (not the copper transport's, two crossed poles),
// their rigging whole, and of no steamer but a fishing boat's one (2026-12-19; the rules tried out on the model files)
#define SM_MASTS 5
#define SM_MODELS 128
typedef struct { float foot[3], hinge[3], top[3], rail; } sm_mast;   // (the model's units; hinge: on its line at the deck; rail: how steeply
                                                                    // the ship's side rises from there - sm_deck)
typedef struct {
    ee_model *m;
    uint32_t sum;   // of its mesh: another model at the same address is not it
    int n, nm, nv;
    sm_mast mast[SM_MASTS];
    ee_material *mat[SP_MATS]; int base[SP_MATS];
    uint8_t *group;   // each vertex's mast + 1 (the materials' one after the other), 0 the ship's
    WORD *list[SP_MATS][SM_MASTS + 1]; uint32_t ni[SP_MATS][SM_MASTS + 1], cap_at[SP_MATS];   // render_units.c's: the triangles by group
    uint8_t listed[SP_MATS];
} sm_ship;
internal sm_ship g_sm[SM_MODELS];
internal int g_sm_n;
// the distance of x from the line a .. b seen from the side (along, up), b's end and a's kept to
internal float sm_off(const float *x, const float *a, const float *b, int l) {
    float d[3], dd = 0.0f, s = 0.0f;
    for (int j = 0; j < 3; j++) d[j] = b[j] - a[j], dd += d[j] * d[j], s += (x[j] - a[j]) * d[j];
    s = dd > 0.0f ? clamp01(s / dd) : 0.0f;
    float u = x[l] - a[l] - s * d[l], w = x[2] - a[2] - s * d[2];
    return sqrtf(u * u + w * w);
}
// the height of the hull's sides at y (along): its vertices off the middle (shrouds welded to it end over its middle)
internal float sm_side(int hull, int a, int l, float y, float len) {
    const float *b = g_smp.box[hull];
    float mid = 0.5f * (b[a] + b[3 + a]), beam = b[3 + a] - b[a], z = -1e30f;
    for (int i = 0; i < g_smp.n; i++)
        if (g_smp.piece[i] == hull && fabsf(g_smp.p[i][a] - mid) > 0.25f * beam && fabsf(g_smp.p[i][l] - y) < 0.12f * len) z = fmaxf(z, g_smp.p[i][2]);
    return z > -1e30f ? z : 0.5f * (b[2] + b[5]);
}
// mast s's hinge, where its line goes through the deck, and its rail: the ship's own triangles alone (no corner of a mast's:
// a shroud). The rail is the hull's highest place off its middle in the cut across it at the mast, over the deck, by its
// distance. The deck: the highest hit no higher than that or the foot (a boom crosses the line too), the foot's height
// when there is none. (By the highest of the hull's sides within an eighth of the length at first: the bulwarks, a castle beside
// the mast - the frigate's mainmast turned at 0.25 of its height over a deck at 0.10, the carrack's at 0.38 over 0.20; the
// player, 2026-12-19: "for many ship the hinge dosnt seem to sit where the mast sits on the deck? it rotates floating a
// bit above the deck")
internal void sm_deck(const sm_ship *e, sm_mast *s, int hull, int a, int l, float H) {
    const float *hb = g_smp.box[hull];
    float mid = 0.5f * (hb[a] + hb[3 + a]), beam = hb[3 + a] - hb[a], rail = -1e30f, off = 1.0f, deck = -1e30f, o[3], d[3];
    for (int j = 0; j < 3; j++) d[j] = 1.15f * (s->top[j] - s->foot[j]), o[j] = s->top[j] - d[j];   // (from a little under its foot: it may stand right on the deck)
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < g_smp.nm; i++)
            for (uint32_t t = 0; t + 2 < g_smp.ni[i]; t += 3) {
                int nv = g_smp.base[i + 1] - g_smp.base[i], v[3], ours = 1;
                for (int k = 0; k < 3; k++) {
                    ours &= g_smp.idx[i][t + k] < nv;
                    v[k] = ours ? g_smp.base[i] + g_smp.idx[i][t + k] : 0;
                    ours = ours && !e->group[v[k]];
                }
                if (!ours) continue;
                if (!pass) {   // the cut across the hull
                    for (int k = 0; k < 3 && g_smp.piece[v[0]] == hull; k++) {
                        const float *p = g_smp.p[v[k]], *q = g_smp.p[v[(k + 1) % 3]];
                        if ((p[l] < s->foot[l]) == (q[l] < s->foot[l])) continue;
                        float u = (s->foot[l] - p[l]) / (q[l] - p[l]), x = fabsf(p[a] + u * (q[a] - p[a]) - mid), z = p[2] + u * (q[2] - p[2]);
                        if (x > 0.25f * beam && z > rail) rail = z, off = x;
                    }
                    continue;
                }
                const float *p0 = g_smp.p[v[0]], *p1 = g_smp.p[v[1]], *p2 = g_smp.p[v[2]];   // the line through the triangle
                float e1[3], e2[3], c[3], w[3], x[3], det = 0.0f, f = 0.0f, g = 0.0f, u = 0.0f;
                for (int j = 0; j < 3; j++) e1[j] = p1[j] - p0[j], e2[j] = p2[j] - p0[j], w[j] = o[j] - p0[j];
                c[0] = d[1] * e2[2] - d[2] * e2[1], c[1] = d[2] * e2[0] - d[0] * e2[2], c[2] = d[0] * e2[1] - d[1] * e2[0];
                x[0] = w[1] * e1[2] - w[2] * e1[1], x[1] = w[2] * e1[0] - w[0] * e1[2], x[2] = w[0] * e1[1] - w[1] * e1[0];
                for (int j = 0; j < 3; j++) det += e1[j] * c[j], f += w[j] * c[j], g += d[j] * x[j], u += e2[j] * x[j];
                if (fabsf(det) < 1e-12f) continue;
                f /= det, g /= det, u /= det;
                if (f < -1e-3f || g < -1e-3f || f + g > 1.002f) continue;
                float z = o[2] + u * d[2];
                if (u >= 0.0f && z > deck && z <= fmaxf(rail, s->foot[2]) + 0.05f * H) deck = z;
            }
    float f = clamp01((deck - s->foot[2]) / (s->top[2] - s->foot[2]));
    for (int j = 0; j < 3; j++) s->hinge[j] = s->foot[j] + f * (s->top[j] - s->foot[j]);
    s->rail = rail > s->hinge[2] ? (rail - s->hinge[2]) / off : 0.0f;
}
internal void sm_make(sm_ship *e, int a, int l, const float *lo, const float *hi) {
    float H = hi[2] - lo[2], len = hi[l] - lo[l];
    int hull = sp_hull(a, l, lo, hi), cand[16], nc = 0;
    if (hull < 0 || H <= 0.0f || len <= 0.0f) return;
    const float *hb = g_smp.box[hull];
    float mid = 0.5f * (hb[a] + hb[3 + a]), beam = hb[3 + a] - hb[a], end[16][2][3];
    static int8_t of[SP_VERTS];   // a piece's mast (at its root), -1 the ship's
    memset(of, -1, sizeof of);
    for (int i = 0; i < g_smp.n && nc < 16; i++) {   // the masts' candidates
        const float *b = g_smp.box[i];
        if (g_smp.tris[i] < 4 || i == hull) continue;
        float ex = b[3 + a] - b[a], ey = b[3 + l] - b[l], ez = b[5] - b[2];
        if (ez < 0.25f * H || ez < 0.21f * len || ex > 0.2f * ez || ex < 0.012f * ez || ey > 0.75f * ez || b[2] <= hb[2]) continue;
        float n[2] = { 0, 0 };
        memset(end[nc], 0, sizeof end[nc]);
        for (int v = 0; v < g_smp.n; v++) {   // its ends: its lowest and highest vertices' means
            if (g_smp.piece[v] != i) continue;
            int k = g_smp.p[v][2] < b[2] + 0.1f * ez ? 0 : g_smp.p[v][2] > b[5] - 0.1f * ez ? 1 : -1;
            if (k >= 0) { n[k]++; for (int j = 0; j < 3; j++) end[nc][k][j] += g_smp.p[v][j]; }
        }
        for (int k = 0; k < 2; k++) for (int j = 0; j < 3; j++) end[nc][k][j] /= n[k];
        if (fabsf(end[nc][0][a] - mid) >= 0.25f * beam) continue;
        cand[nc++] = i;
    }
    for (uint32_t done = 0; e->n < SM_MASTS;) {   // the lowest first: a topmast belongs to the mast under it
        int c = -1;
        for (int i = 0; i < nc; i++) if (!(done >> i & 1) && (c < 0 || g_smp.box[cand[i]][2] < g_smp.box[cand[c]][2])) c = i;
        if (c < 0) break;
        done |= 1u << c;
        float foot[3], *top = end[c][1], side = sm_side(hull, a, l, end[c][0][l], len), z0 = end[c][0][2];
        memcpy(foot, end[c][0], sizeof foot);
        if (g_smp.box[cand[c]][2] >= side + 0.04f * H) {
            for (int j = 0; j < 3; j++) foot[j] += (top[j] - foot[j]) * (side - z0) / (top[2] - z0);
            int under = 0;
            for (int i = 0; i < e->n; i++) under |= fabsf(foot[l] - e->mast[i].foot[l]) < 0.06f * len;
            if (under) continue;
        }
        sm_mast *s = &e->mast[e->n];
        memcpy(s->foot, foot, sizeof s->foot), memcpy(s->top, top, sizeof s->top);
        of[cand[c]] = (int8_t)e->n++;
    }
    if (!e->n) return;
    static float off[SP_VERTS][SM_MASTS];   // a piece's nearest to each mast's line
    for (int i = 0; i < g_smp.n; i++) for (int k = 0; k < e->n; k++) off[i][k] = 1e30f;
    for (int i = 0; i < g_smp.nm; i++)
        for (uint32_t t = 0; t < g_smp.ni[i]; t++) {
            int nv = g_smp.base[i + 1] - g_smp.base[i], c0 = g_smp.idx[i][t], c1 = g_smp.idx[i][t % 3 == 2 ? t - 2 : t + 1];
            if (c0 >= nv || c1 >= nv) continue;
            const float *p = g_smp.p[g_smp.base[i] + c0], *q = g_smp.p[g_smp.base[i] + c1];
            int r = g_smp.piece[g_smp.base[i] + c0];
            if (r == hull || of[r] >= 0) continue;
            for (int u = 0; u < 12; u++) {
                float x[3];
                for (int j = 0; j < 3; j++) x[j] = p[j] + (q[j] - p[j]) * (float)u / 11.0f;
                for (int k = 0; k < e->n; k++) off[r][k] = fminf(off[r][k], sm_off(x, e->mast[k].foot, e->mast[k].top, l));
            }
        }
    for (int i = 0; i < g_smp.n; i++) {   // each other piece's mast
        const float *b = g_smp.box[i];
        if (g_smp.tris[i] <= 0 || i == hull || of[i] >= 0) continue;
        float side = sm_side(hull, a, l, 0.5f * (b[l] + b[3 + l]), len) + 0.04f * H, cz = 0.5f * (b[2] + b[5]);
        int hi_v = -1, lo_v = -1, hangs = 0, near_m = 0;
        for (int v = 0; v < g_smp.n; v++)
            if (g_smp.piece[v] == i) {
                if (hi_v < 0 || g_smp.p[v][2] > g_smp.p[hi_v][2]) hi_v = v;
                if (lo_v < 0 || g_smp.p[v][2] < g_smp.p[lo_v][2]) lo_v = v;
            }
        const float *tp = g_smp.p[hi_v];
        for (int k = 0; k < e->n; k++) {
            hangs |= sm_off(tp, e->mast[k].foot, e->mast[k].top, l) < 0.05f * len;
            if (off[i][k] < off[i][near_m]) near_m = k;
        }
        hangs = hangs && tp[2] > sm_side(hull, a, l, tp[l], len) + 0.14f * H;   // (a shroud, a stay)
        int tall = b[5] > side + 0.35f * H && cz > side + 0.12f * H;            // (a sail down to the deck, no bowsprit)
        int foot_in = b[2] < sm_side(hull, a, l, g_smp.p[lo_v][l], len) + 0.04f * H && b[3 + a] - b[a] < 0.2f * beam;
        if (!hangs && !tall && (cz <= side || foot_in || b[5] < side + 0.11f * H)) continue;
        if (off[i][near_m] < 0.12f * len) of[i] = (int8_t)near_m;
    }
    for (int i = 0; i < g_smp.n; i++) {
        int r = g_smp.piece[i], g = of[r];
        const float *p = g_smp.p[i];
        if (r == hull && fabsf(p[a] - mid) < 0.06f * H && p[2] > sm_side(hull, a, l, p[l], len) + 0.14f * H)   // (a shroud's of the hull's piece)
            for (int k = 0; k < e->n && g < 0; k++)
                if (sm_off(p, e->mast[k].foot, e->mast[k].top, l) < 0.05f * len) g = k;
        e->group[i] = (uint8_t)(g + 1);
    }
    for (int k = 0; k < e->n; k++) sm_deck(e, &e->mast[k], hull, a, l, H);
}
// the model's masts (its box lo, hi; x_long: its length along x), NULL when it has none or can't be read
internal const sm_ship *sm_of(ee_model *m, int x_long, const float *lo, const float *hi) {
    ee_vertices **fr = m ? model_get_vertices(m) : NULL;
    int a = x_long ? 1 : 0, l = x_long ? 0 : 1;
    if (!fr || !fr[0] || vertices_get_type(fr[0])) return NULL;
    int nv = (int)vertices_get_count(fr[0]);
    const uint32_t *d = (const uint32_t *)vertices_get_data(fr[0]);
    uint32_t sum = 2166136261u ^ (uint32_t)nv;
    for (int i = 0; i < nv * 8; i += 7) sum = (sum ^ d[i]) * 16777619u;
    for (int i = 0; i < g_sm_n; i++) if (g_sm[i].m == m && g_sm[i].sum == sum) return g_sm[i].n ? &g_sm[i] : NULL;
    if (g_sm_n == SM_MODELS || !sp_read(m, 0, SP_WELD * (hi[l] - lo[l]))) return NULL;
    sm_ship *e = &g_sm[g_sm_n];
    memset(e, 0, sizeof *e);
    e->group = calloc((size_t)g_smp.n + 1, 1);
    if (!e->group) return NULL;
    e->m = m, e->sum = sum, e->nm = g_smp.nm, e->nv = g_smp.n;
    for (int i = 0; i < g_smp.nm; i++) e->mat[i] = model_get_materials(m)[i], e->base[i] = g_smp.base[i];
    sm_make(e, a, l, lo, hi);
    g_sm_n++;
    if (g_log) log_locked("# wrecks: a ship's model (%d vertices) has %d masts\n", e->nv, e->n);
    return e->n ? e : NULL;
}
// a material's vertices' groups (NULL: not of the ship's root)
internal const uint8_t *sm_groups(const sm_ship *e, const ee_material *mat) {
    for (int i = 0; i < e->nm; i++) if (e->mat[i] == mat) return e->group + e->base[i];
    return NULL;
}

// THE FALLEN MASTS' PLACES, by the walk's record (as ud_clip_tag's): each mast's turn and shift in the model's units, 3 x 4
// by row. A tank's turret off its hull too (collect_remains_machines.c ITS TURRET; ship NULL): the part's model and the
// pose of a hull it would sit on
#define SM_TAGS 1024
typedef struct { const void *rec; uint32_t gen; const sm_ship *ship; float m[SM_MASTS][12]; const ee_model *part; float seat[16]; } sm_tag;
internal sm_tag g_sm_tag[SM_TAGS];
internal uint32_t sm_hash(const void *rec) { return ((uint32_t)(uintptr_t)rec >> 3) * 2654435761u & (SM_TAGS - 1); }
// the record's tag to fill in, NULL when its place in the table is taken
internal sm_tag *sm_tag_new(const void *rec, uint32_t gen, const sm_ship *ship) {
    uint32_t h = sm_hash(rec);
    for (int n = 0; n < 16; n++, h = (h + 1) & (SM_TAGS - 1))
        if (g_sm_tag[h].rec == rec || g_sm_tag[h].gen != gen) {
            g_sm_tag[h].rec = rec, g_sm_tag[h].gen = gen, g_sm_tag[h].ship = ship;
            return &g_sm_tag[h];
        }
    return NULL;
}
internal const sm_tag *sm_tag_of(const void *rec, uint32_t gen) {
    uint32_t h = sm_hash(rec);
    for (int n = 0; n < 16; n++, h = (h + 1) & (SM_TAGS - 1)) {
        if (g_sm_tag[h].gen != gen) return NULL;
        if (g_sm_tag[h].rec == rec) return &g_sm_tag[h];
    }
    return NULL;
}
