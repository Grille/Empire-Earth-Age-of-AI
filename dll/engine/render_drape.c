// DRAPED ON THE GROUND (the player, 2026-12-16: "placing a building (and flattening the ground) still dosnt update meshes
// fitted to the ground"). A flat mesh laid on the ground with only its corners at the ground's height - an earthquake's
// strip of cracks (a corner a tile, its own way across the tiles), a destroyed building's debris (a few triangles over up
// to 4 x 4 tiles) - lies under the ground wherever that bulges up between the corners: whole stretches of a crack and
// most of a debris were missing on a hillside, and beside a building's levelled ground, whose edges are the sharpest
// there are, they looked cut off as if made for the ground before. Here each triangle is cut along the lines the drawn
// ground has its edges on - the tiles' sides and the diagonal each tile is split by (render_ground.c rg_tile_tris: from
// (x, y) to (x + 1, y + 1)) - and every corner of the pieces put at the ground's height there: a piece lies on one
// triangle of the ground, so all of it is on it.
#define DR_MAX MO_MAX_VERTS   // a draped mesh's corners at most (three a triangle, none shared)
#define DR_POLY 16            // a piece's corners: a triangle's 3 and one more a cut that bounds it, two a direction
#define DR_EPS 1e-3f          // a corner this near a line (tiles) is on it
typedef struct { float v[8], x, y; } dr_vert;   // a D3DVERTEX (place, normal, texture) and where it stands on the map
internal struct { dr_vert v[DR_MAX]; uint32_t n; int over; } g_dr;   // the mesh being cut (the render thread's)
internal LONG g_dr_strips, g_dr_made, g_dr_over;   // cracks' strips drawn so, debris parts made, meshes too large for it

// the drawn ground's height at a point: its tile's triangle there (ground_at's is the four corners' mix, off the drawn
// ground inside a twisted tile); NAN off the map
internal float dr_ground(const ee_map *map, float x, float y) {
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float u = x - (float)ix, v = y - (float)iy;
    float z00 = ground_corner(map, ix, iy), z10 = ground_corner(map, ix + 1, iy), z01 = ground_corner(map, ix, iy + 1), z11 = ground_corner(map, ix + 1, iy + 1);
    return v >= u ? z00 + v * (z01 - z00) + u * (z11 - z01) : z00 + u * (z10 - z00) + v * (z11 - z10);
}
// which of the ground's lines a corner is at, in the direction: the tiles' sides (0 x, 1 y), their diagonals (2)
internal inline float dr_at(const dr_vert *a, int dir) { return dir == 0 ? a->x : dir == 1 ? a->y : a->x - a->y; }
// a convex piece cut along the lines of the directions from dir on, then into triangles onto g_dr
internal void dr_cut(const dr_vert *p, int n, int dir) {
    for (; dir < 3; dir++) {
        float lo = 1e30f, hi = -1e30f;
        for (int i = 0; i < n; i++) { float f = dr_at(&p[i], dir); lo = fminf(lo, f); hi = fmaxf(hi, f); }
        float first = ceilf(lo + DR_EPS), last = floorf(hi - DR_EPS);
        if (!(first <= last) || n >= DR_POLY - 1) continue;
        float c = floorf((first + last) * 0.5f);   // the middle line: the cuts of a large triangle stay few deep
        dr_vert side[2][DR_POLY];
        int ns[2] = { 0, 0 };
        for (int i = 0; i < n; i++) {
            const dr_vert *a = &p[i], *b = &p[(i + 1) % n];
            float fa = dr_at(a, dir) - c, fb = dr_at(b, dir) - c;
            if (fa <= 0) side[0][ns[0]++] = *a;
            if (fa >= 0) side[1][ns[1]++] = *a;
            if (!((fa < 0 && fb > 0) || (fa > 0 && fb < 0))) continue;
            float k = fa / (fa - fb);
            dr_vert m;
            for (int j = 0; j < 8; j++) m.v[j] = a->v[j] + (b->v[j] - a->v[j]) * k;
            m.x = a->x + (b->x - a->x) * k;
            m.y = a->y + (b->y - a->y) * k;
            if (dir == 0) m.x = c;   // on the line exactly: the pieces beside it meet there
            else if (dir == 1) m.y = c;
            else m.x = m.y + c;
            side[0][ns[0]++] = m; side[1][ns[1]++] = m;
        }
        for (int s = 0; s < 2; s++) if (ns[s] >= 3) dr_cut(side[s], ns[s], dir);
        return;
    }
    for (int i = 1; i + 1 < n; i++) {
        if (g_dr.n + 3 > DR_MAX) { g_dr.over = 1; return; }
        g_dr.v[g_dr.n++] = p[0]; g_dr.v[g_dr.n++] = p[i]; g_dr.v[g_dr.n++] = p[i + 1];
    }
}
internal void dr_begin(void) { g_dr.n = 0; g_dr.over = 0; }
// the indices of a draped mesh: 0, 1, 2 ... - one list for all of them
internal const WORD *dr_order(void) {
    static WORD order[DR_MAX];
    if (!order[1]) for (int i = 0; i < DR_MAX; i++) order[i] = (WORD)i;
    return order;
}

// An earthquake's strip as the device gets it from the display DLL (EEE3DEarthquake: fitted to the ground by the game at
// every frame, a corner a tile, 0.01 over it): drawn in the shadows' render object, its depth not written, alpha tested
// (the only such draw there - render_shadows.c rd3_shadow_role). Draped into a buffer of its own; 0: drawn as it came
#define DR_LIFT 0.01f   // the game's height over the ground
internal rd_vb *dr_strip(const rd_device *d, D3DPRIMITIVETYPE type, const rd_vb *vb, DWORD start, DWORD nv, const WORD *idx, DWORD ni) {
    static uint8_t mem[DR_MAX * 36];
    static rd_vb out;
    if (g_ro_cur != RO_SHADOWS || type != D3DPT_TRIANGLELIST || vb->fvf != 0x152 || vb->stride != 36 ||
        d->rs[D3DRENDERSTATE_ZWRITEENABLE] || !d->rs[D3DRENDERSTATE_ALPHAREF]) return NULL;
    const D3DMATRIX *w = &d->world;
    const ee_map *map = game_map();
    if (!map || fabsf(w->_13) > 1e-4f || fabsf(w->_23) > 1e-4f || fabsf(w->_33) < 1e-3f) return NULL;   // (level: its z is the world's)
    dr_begin();
    DWORD col = 0xFFFFFFFF;
    for (DWORD i = 0; i + 2 < ni; i += 3) {
        dr_vert t[3];
        for (int k = 0; k < 3; k++) {
            if (idx[i + (DWORD)k] >= nv) return NULL;
            const float *s = (const float *)(vb->mem + (size_t)(start + idx[i + (DWORD)k]) * 36);
            memcpy(t[k].v, s, 24);   // place and normal, the colour, the texture's place
            memcpy(t[k].v + 6, s + 7, 8);
            if (!i && !k) memcpy(&col, s + 6, 4);
            t[k].x = s[0] * w->_11 + s[1] * w->_21 + w->_41;
            t[k].y = s[0] * w->_12 + s[1] * w->_22 + w->_42;
        }
        dr_cut(t, 3, 0);
    }
    if (g_dr.over) { g_dr_over++; return NULL; }
    if (!g_dr.n) return NULL;
    for (uint32_t i = 0; i < g_dr.n; i++) {
        dr_vert *v = &g_dr.v[i];
        float g = dr_ground(map, v->x, v->y), *o = (float *)(mem + (size_t)i * 36);
        if (g == g) v->v[2] = (g + DR_LIFT - w->_43) / w->_33;
        memcpy(o, v->v, 24);
        memcpy(o + 6, &col, 4);
        memcpy(o + 7, v->v + 6, 8);
    }
    out = *vb;
    out.mem = mem;
    out.n = out.room = g_dr.n;
    g_dr_strips++;
    return &out;
}

// a model's material draped at the transformation t (its 3 x 4, level): from the frame's vertices, each corner as high
// over the ground as the model has it over its own foot; the vertices (g_dr.n of them, to be freed), NULL for none or too
// many. Its full detail whatever the size on the screen
internal float *dr_material(ee_model *m, ee_material *mat, uint32_t f, const float *t) {
    ee_vertices *a = model_get_vertices(m)[f];
    const ee_map *map = game_map();
    uint32_t first = material_get_vertex_first(mat), nv = material_get_vertex_count(mat), ni = material_lod_count(mat, 0) * 3;
    const WORD *idx = polygons_get_indices(model_get_polygons(m)[0]) + material_lod_first(mat, 0) * 3;
    ee_vertex *data = vertices_get_data(a);
    if (!map || !data || !ni || first + nv > vertices_get_count(a) || fabsf(t[10]) < 1e-3f) return NULL;
    dr_begin();
    for (uint32_t i = 0; i < ni; i += 3) {
        dr_vert c[3];
        for (int k = 0; k < 3; k++) {
            if (idx[i + (uint32_t)k] >= nv) return NULL;
            const float *v = (const float *)vertex_at(data, first + idx[i + (uint32_t)k]);
            memcpy(c[k].v, v, 32);
            c[k].x = t[0] * v[0] + t[1] * v[1] + t[2] * v[2] + t[3];
            c[k].y = t[4] * v[0] + t[5] * v[1] + t[6] * v[2] + t[7];
        }
        dr_cut(c, 3, 0);
    }
    if (g_dr.over) { g_dr_over++; return NULL; }
    float *out = g_dr.n ? malloc((size_t)g_dr.n * 32) : NULL;
    if (!out) return NULL;
    for (uint32_t i = 0; i < g_dr.n; i++) {
        dr_vert *v = &g_dr.v[i];
        float g = dr_ground(map, v->x, v->y);
        if (g == g) v->v[2] += (g - t[11]) / t[10];
        memcpy(out + i * 8, v->v, 32);
    }
    g_dr_made++;
    return out;
}
