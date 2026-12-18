// WALLS ON SLOPES (`improved_walls`): the wall's layout (unit_functions.wall_piece 0x638628, for every piece it lays or
// joins anew) turns a piece and picks its model by its place in the wall - straight (anim 9), diagonal (10), the
// round post at an end or a corner (11) - and leaves it flat at the height of its tile's corner x, y: on a hill one
// end floats, the other sinks, and neighbours at other heights stick out of each other in steps. Its sloped pieces
// (6 straight, 3 diagonal) have one slope built in (0.42 over a piece) and come only where the ground between two
// tiles rises 0.4 or more - on Highlands 90% of the neighbouring corners differ by less than 0.27; the corners it
// counts for them (0x517C10) it never reads. Here a piece leans onto the ground instead: its matrix (unit +0x130, the
// engine's GETransformation - drawn, saved and loaded as written, damage leaves it, 2026-11-03) gets a shear along its
// length, z rising with the ground from one end to the other (its sides stay upright), its bottom on that line. And
// it spans its tile exactly, into a post beside it: the meshes are longer than the pieces' spacing (straight
// 1.00 .. 1.06 on 1, diagonal 1.58 .. 1.71 on 1.41), so neighbours overlapped - the faces in one plane flickered, and
// pieces leaning apart stuck out of each other at every bend (the player, 2026-11-03: "the overlap becomes even more
// noticeable now, and it flickers ... instead make the overlap targeted like extending into the round connector
// pieces"). A sloped piece becomes the plain one first. A post stands on the ground at its tile's middle. Where the
// ground falls away below a piece (across its thickness, a bump between its ends, a post's lower corners) its skirt
// fills the gap: the wall's models are drawn reaching WS_SKIRT further down (below). The layout's last step
// (wall_joints) makes a piece where walls meet a post anew, flat:
// the wall's pieces are fitted again after it, with all their neighbours there. Pieces laid before (a loaded game, a
// scenario's) are fitted at the game's first step (wall_start_fit: else they stay as made). A gate laid into a fitted wall takes its pieces upright, as the game's (its
// middle kept a fitted piece's matrix: drawn shortened and sheared). A piece's collapse when destroyed turns it by its
// sheared length (EEPMBuilding::vf12) - it tips over as it sinks.
#define WS_SLOPE_DIAG 3     // the layout's animations (0x63842B): a diagonal piece with its slope built in
#define WS_SLOPE 6          //   a straight one with its slope
#define WS_STRAIGHT 9
#define WS_DIAG 10
#define WS_POST 11
#define WS_OVERLAP 0.01f    // every other overlapping piece this much thicker and taller (below)
#define WS_INTO_POST 0.3f   // a piece's end into a post beside it (the posts' sides 0.49 .. 0.66 from their middle)
#define WS_ACROSS 0.4f      // barbed wire's lean across: the ground this far to either side of its middle
#define WS_JOG_HALF 0.559017f   // half a jog's length (below, wj_jog): from the middle of one link to the next, sqrt(5) / 4

internal int g_ws_on, g_ws_start, g_ws_fitted_game;
internal unsigned g_ws_pieces, g_ws_posts, g_ws_unsloped, g_ws_skipped, g_ws_no_model;
#define WS_GFX_MAX 256   // the walls' and their towers' of every era and player, with room
internal ee_dmg_model *g_ws_gfx[WS_GFX_MAX];   // the graphics the fit took a user of this game (one each, kept)
internal int g_ws_gfx_n;

// a user of the wall's graphics, once a game: their models loaded and kept while the game runs. The fit's (simulation
// thread) and a wall's load's (PART OF THE MESH: whichever thread loads it) - the list under its own lock, never held
// through the acquire (one waiting there for a wall being finished, the finishing one waiting for the list)
internal os_lock g_ws_gfx_cs;
internal void ws_acquire(ee_dmg_model *gfx) {
    os_lock_enter(&g_ws_gfx_cs);
    int have = g_ws_gfx_n >= WS_GFX_MAX;
    for (int i = 0; i < g_ws_gfx_n && !have; i++) have = g_ws_gfx[i] == gfx;
    if (!have) g_ws_gfx[g_ws_gfx_n++] = gfx;
    os_lock_leave(&g_ws_gfx_cs);
    if (have) return;
    int r = dmg_model_acquire(gfx);
    log_locked("# walls: the graphics %p loaded for the fit (%d)\n", (void *)gfx, r);
}

// a piece's model by its animation (a sloped one's: the plain one's). Its graphics', not the one it is drawn with:
// a piece laid out is a building site and draws the site's until built. The game loads a graphics' models when a
// first user needs them, and a doppelganger (the fog of war's last-seen copy) is one - on each PC by what its player
// saw: a wall's are often not there yet when its first pieces are laid out (none in the first game minutes). The
// matrix is the game's state (the unit's position, its points), so the fit takes a user of its own, the same step on
// every PC, and has the same model everywhere
internal ee_model *ws_model(ee_dmg_model *gfx, int anim) {
    int ma = anim == WS_SLOPE ? WS_STRAIGHT : anim == WS_SLOPE_DIAG ? WS_DIAG : anim;
    ee_model *mdl = gfx ? ((ee_model **)dmg_model_anim_model_at(gfx))[ma] : NULL;
    if (gfx && !mdl) {
        ws_acquire(gfx);
        mdl = ((ee_model **)dmg_model_anim_model_at(gfx))[ma];
    }
    return mdl;
}

// WALL SKIRTS: a piece set into the ground deep enough to touch it everywhere hid its lower part - a side slope took
// a whole band of it, the player's colour with it (the player, 2026-11-04: "it hides the player color for some wall
// pieces ... instead of sinking the mesh its possible to extrude from the wall pieces downwards?"). So a piece stands
// on the ground and its model reaches below it: every triangle with two corners on the mesh's bottom (its lowest
// point, WS_SKIRT_EDGE) goes on downwards WS_SKIRT deep, in the triangle's winding - into the ground where it is
// level, filling the gap where it falls away. Its face is the foundation of the tower of the wall's era (the player:
// "the streched down skirt dosnt look great yet, and is fully broken on copper age wall because of alpha ... reusing
// the towers foundation texture with the propper uv mapping"): the towers reach 0.47 .. 0.84 below their base, their
// foundation a patch of the same texture sheet the era's walls draw from (the game gives one sheet to an era's walls,
// posts and tower - the model files' texture names are not the ones drawn), so the skirt is laid in the wall's
// material with the tower's texture, the patch of the tower's largest foundation face (its corners' texture
// coordinates, which way runs along and which down) tiled over it at the tower's scale: a tile the face's width
// along the edge, its height down. A wall with no such material (none seen) or no tower (barbed wire, no skirt)
// draws its own bottom row down instead. A model is the engine's (GEModel, one for every piece of that kind and
// era): each material a run of its vertices and of each level of detail's triangles, indices counted from the run's
// first (spec GEMaterial) - its arrays made anew larger by the display DLL (DX7Rasterizer.create_vertex_array,
// create_polygon_array), each material's run followed by its skirt. The renderer copies a material's vertices into
// its vertex buffer every time it draws it (CopyStdVertices).
// PART OF THE MESH (the player 2026-11-19: "shouldnt they just be part of the wall mesh?"): the skirt is made as the
// wall's graphics load (EEGraphicObject.acquire, its first user: drawlist.c's hook, the others asking for it waiting
// meanwhile as the game's own wait while it loads - ws_gfx_loaded), so no one has drawn or kept a piece's model
// before it has its skirt. It was made at the model's first draw, asked for by the fit: a model that changed its
// shape in a running game, and the units' kept records and copies (render_units.c) made before held the old arrays -
// a test game crashed reading past one at its fourth skirt (2026-11-19, render_morph.c mo_run_of). The arrays come
// from the active rasterizer, as the engine's own load takes them. The old arrays stay (a few KB a model). Only the
// picture: the pieces' places and the game state are the fit's.
#define WS_SKIRT 1.0f            // how far below its bottom a model reaches
#define WS_SKIRT_EDGE 0.02f      // a vertex this close above the mesh's lowest point is on its bottom
#define WS_TOWER_ANIMS 16        // a tower's graphics: its first model among these animations (its idle ones)
#define WS_UV_MARGIN 0.008f      // a bottom edge's texture coordinates at least this far inside the sheet (2 texels of 256)
typedef ee_rasterizer *(__cdecl *ws_active_ras_fn)(void);
internal ws_active_ras_fn g_ws_active_ras;   // GERasterizer::GetActiveRasterizer (Low-Level Engine.dll)
#ifdef _WIN32   // the display DLLs' model draws (BENT OBJECTS' hooks below): Linux and macOS have no such DLLs
internal rasterizer_draw_model_hierarchy_fn g_ws_draw[2];
#endif

// the tower of a wall's era (UT_WALL_LINE's i-th is UT_TOWER_LINE's i+1-th: the towers start in the Stone Age), from
// the wall's player's graphics of it - loaded for the skirt and held for the game as the wall's are (a graphics' last
// user going frees its models, dmg_model.release: the skirt read at the wall's draw once called through a freed
// vertex array, the player's game 2026-11-15); NULL for barbed wire and any wall of no line
internal ee_model *ws_tower_model(int t, ee_player *pl) {
    static const enum ut_name walls[] = { UT_WALL_LINE }, towers[] = { UT_TOWER_LINE };
    for (int i = 0; i < (int)(sizeof walls / sizeof *walls); i++) {
        if (g_ut[walls[i]] != t) continue;
        int tt = g_ut[towers[i + 1]];
        if (!pl || tt < 0 || (unsigned)tt >= type_stats_count(pl)) return NULL;
        ee_unit_stats **sp = type_stats(pl, tt), *st = sp ? *sp : NULL;
        ee_dmg_model *gfx = st ? unit_stats_get_gfx(st) : NULL;
        if (!gfx) return NULL;
        ws_acquire(gfx);
        ee_model **am = (ee_model **)dmg_model_anim_model_at(gfx);
        for (int a = 0; a < WS_TOWER_ANIMS; a++) if (am[a]) return am[a];
        return NULL;
    }
    return NULL;
}

// PART OF THE MESH: g a wall's graphics of a line with a tower (barbed wire: none) - *t its type, *pl a player whose
// it is. Read under the graphics lock (drawlist.c), at a graphics' first load only
internal int ws_gfx_wall(ee_dmg_model *g, int *t, ee_player **pl) {
    static const enum ut_name walls[] = { UT_WALL_LINE };
    ee_player **ps = game_players();
    for (unsigned p = 1, np = game_player_count(); ps && p < np && p < PLAYER_SLOTS; p++) {
        ee_player *o = ps[p];
        if (!o) continue;
        for (int i = 0; i < (int)(sizeof walls / sizeof *walls); i++) {
            int w = g_ut[walls[i]];
            if (w < 0 || (unsigned)w >= type_stats_count(o)) continue;
            ee_unit_stats **sp = type_stats(o, w), *st = sp ? *sp : NULL;
            if (st && unit_stats_get_gfx(st) == g) { *t = w; *pl = o; return 1; }
        }
    }
    return 0;
}
// PART OF THE MESH: a wall's graphics just loaded (drawlist.c's acquire hook, the others asking for it waiting): the
// models its pieces are drawn with (the straight, the diagonal, the post, and the game's sloped ones: without
// improved_walls the layout still lays them - the player 2026-11-28: "the games own, sloped wall pieces should also get
// the skirt") skirted. A model is the engine's, one per file: two walls' graphics can hold the same (walls.scn: types
// 468 and 469), and the second's load skirted it again below its skirt - each skirted one is kept with its new
// vertex array and count (a model loaded anew at the same address has the file's count, fewer)
#define WS_SKIRTED_MAX 512
internal struct { ee_model *m; ee_vertices *va; uint32_t nv; } g_ws_done[WS_SKIRTED_MAX];
internal int g_ws_done_n;
internal int ws_skirted_before(ee_model *m) {
    for (int i = 0; i < g_ws_done_n; i++)
        if (g_ws_done[i].m == m && g_ws_done[i].va == model_get_vertices(m)[0] && g_ws_done[i].nv == model_get_vertex_count(m)) return 1;
    return 0;
}
internal unsigned g_ws_skirted, g_ws_unskirted;
internal int ws_skirt_make(ee_rasterizer *ras, ee_model *m, ee_model *tower, unsigned *edges_out);
struct wx_model;
internal const struct wx_model *wx_of(const ee_model *m);
internal int wx_make(ee_rasterizer *ras, ee_model *m, uint32_t *made);
internal void ws_gfx_loaded(ee_dmg_model *g, int t, ee_player *pl) {
    static const int anims[5] = { WS_STRAIGHT, WS_DIAG, WS_POST, WS_SLOPE, WS_SLOPE_DIAG };
    ee_model **am = (ee_model **)dmg_model_anim_model_at(g);
    ee_rasterizer *ras = g_ws_active_ras ? g_ws_active_ras() : NULL;
    ee_model *tower = ws_tower_model(t, pl);
    for (int a = 0; a < 5; a++) {
        ee_model *m = am[anims[a]];
        int seen = 0;
        for (int b = 0; b < a; b++) seen |= am[anims[b]] == m;
        if (!m || seen) continue;
        if (ws_skirted_before(m) || wx_of(m)) {
            log_locked("# walls: model %p of type %d skirted before (another wall's graphics hold it too)\n", (void *)m, t);
            continue;
        }
        unsigned edges = 0;
        int r = ras && tower ? ws_skirt_make(ras, m, tower, &edges) : -1;
        if (r > 0) g_ws_skirted++; else g_ws_unskirted++;
        if (r > 0) {
            int i = 0;   // its old place if the model was freed and another loaded there, else a new one
            while (i < g_ws_done_n && g_ws_done[i].m != m) i++;
            if (i < WS_SKIRTED_MAX) {
                g_ws_done[i].m = m; g_ws_done[i].va = model_get_vertices(m)[0]; g_ws_done[i].nv = model_get_vertex_count(m);
                if (i == g_ws_done_n) g_ws_done_n++;
            }
        }
        log_locked("# walls: model %p of type %d %s (%u bottom edges, %u vertices, %u materials, %u lods; tower %p) as it loaded\n", (void *)m, t,
                   r == 2 ? "skirted with its tower's foundation" : r == 1 ? "skirted with its own bottom row (no material with its tower's texture)" :
                   r == 0 ? "has no bottom edge" : !ras ? "NOT skirted: no active rasterizer" : !tower ? "NOT skirted: no tower" : "CAN'T be skirted", edges,
                   model_get_vertex_count(m), model_get_material_count(m), model_get_lods(m), (void *)tower);
        if (a > 1 || !ras) continue;   // HALVES: the straight and the diagonal piece's (the game's sloped ones are fitted as those)
        uint32_t made = 0;
        int h = wx_make(ras, m, &made);
        for (int i = 0; h > 0 && i < g_ws_done_n; i++)   // its arrays anew: a second load of it is told by them
            if (g_ws_done[i].m == m) { g_ws_done[i].va = model_get_vertices(m)[0]; g_ws_done[i].nv = model_get_vertex_count(m); }
        log_locked("# walls: model %p of type %d %s (%u vertices of its halves, %u loops of its cut closed)\n", (void *)m, t,
                   h > 0 ? "has its halves" : h == 0 ? "has no halves: no length" : "CAN'T have its halves", made & 0xFFFF, made >> 16);
    }
}

// a texture coordinate on (or a hair over) the sheet's border drawn inside it: the sheets wrap, so the filtering at
// the border blends in the opposite one - the Copper Age sheet's bottom row (its walls' bottom edges, v 0.99 .. 1.00)
// with its top rows, transparent: a pale seam where the wall meets its skirt (the player, 2026-11-04: "the alpha
// blending bleeding in, betwen the wall and the skirt"; below the ground in the game's own walls)
internal float ws_uv_in(float x) {
    return x > 1 - WS_UV_MARGIN && x < 1 + WS_UV_MARGIN ? 1 - WS_UV_MARGIN : x > -WS_UV_MARGIN && x < WS_UV_MARGIN ? WS_UV_MARGIN : x;
}

internal int ws_cmp_first(const void *a, const void *b) {
    uint32_t x = material_get_vertex_first(*(ee_material *const *)a), y = material_get_vertex_first(*(ee_material *const *)b);
    return x < y ? -1 : x > y;
}

// a model's arrays as the skirt reads them: standard vertices in every frame, a triangle array for lod 0
internal int ws_model_ok(ee_model *m) {
    uint32_t nf = model_get_frames(m), nl = model_get_lods(m), nm = model_get_material_count(m), nv = model_get_vertex_count(m);
    ee_vertices **va = model_get_vertices(m);
    ee_polygons **pa = model_get_polygons(m);
    if (!nf || !nl || !nm || !nv || nf > 256 || nl > 16 || nm > 256 || !va || !pa || !pa[0] || !model_get_materials(m)) return 0;
    for (uint32_t f = 0; f < nf; f++)
        if (!va[f] || vertices_get_type(va[f]) != 0 || vertices_get_count(va[f]) < nv) return 0;
    return 1;
}
internal float ws_lowest(ee_model *m) {
    ee_vertex *v0 = vertices_get_data(model_get_vertices(m)[0]);
    float zmin = 1e9f;
    for (uint32_t i = 0; i < model_get_vertex_count(m); i++) { float z = vertex_point_at(vertex_at(v0, i))->z; if (z < zmin) zmin = z; }
    return zmin;
}
// a piece's bottom: z = z0 + (y - y0) * k along its length (the model's y) - the plain pieces' flat at their lowest
// point, the game's sloped ones (bld_wall_angle_*, its slope 0.3 .. 0.41 a unit) on the line through the lowest
// vertex at either end (the bottoms of all 20 pieces' models of the five eras lie on it, data.ssa 2026-11-28)
#define WS_END_BAND 0.05f        // a vertex this close to the length's end is at it
#define WS_SLOPED 0.05f          // a bottom rising more than this a unit is sloped (the plain: 0.002 and less)
internal void ws_bottom(ee_model *m, float *z0, float *y0, float *k) {
    ee_vertex *v0 = vertices_get_data(model_get_vertices(m)[0]);
    uint32_t nv = model_get_vertex_count(m);
    float ylo = 1e9f, yhi = -1e9f;
    for (uint32_t i = 0; i < nv; i++) { float y = vertex_point_at(vertex_at(v0, i))->y; if (y < ylo) ylo = y; if (y > yhi) yhi = y; }
    vec3 a = { 0, 0, 1e9f }, b = { 0, 0, 1e9f };   // the lowest at the low end and at the high end
    for (uint32_t i = 0; i < nv; i++) {
        vec3 p = *vertex_point_at(vertex_at(v0, i));
        if (p.y <= ylo + WS_END_BAND && p.z < a.z) a = p;
        if (p.y >= yhi - WS_END_BAND && p.z < b.z) b = p;
    }
    *z0 = ws_lowest(m); *y0 = 0; *k = 0;
    if (b.y - a.y < 0.5f) return;   // a post: no length
    float s = (b.z - a.z) / (b.y - a.y);
    if (fabsf(s) > WS_SLOPED) { *z0 = a.z; *y0 = a.y; *k = s; }
}

// a tower's foundation: the face of the largest triangle below its base reaching its lowest point - its material and
// texture, its width along (w) and height down (h), the texture coordinates of its top corner (u0, v0) and their step
// across the face along (su, sv) and down it (tu, tv)
struct ws_found { int mat; float w, h, u0, v0, su, sv, tu, tv; };
internal int ws_found_of(ee_model *t, struct ws_found *f) {
    if (!ws_model_ok(t)) return 0;
    ee_vertex *v0 = vertices_get_data(model_get_vertices(t)[0]);
    ee_material **mat = model_get_materials(t);
    const uint16_t *ix = polygons_get_indices(model_get_polygons(t)[0]);
    float zmin = ws_lowest(t), best = 0;
    for (uint32_t k = 0; k < model_get_material_count(t); k++) {
        if (!mat[k]) continue;
        uint32_t vf = material_get_vertex_first(mat[k]), vc = material_get_vertex_count(mat[k]);
        uint32_t pf = material_lod_first(mat[k], 0), pc = material_lod_count(mat[k], 0);
        for (uint32_t i = pf; i < pf + pc; i++) {
            ee_vertex *p[3];
            float z[3];
            int ok = 1;
            for (int j = 0; j < 3; j++) {
                if (ix[i * 3 + j] >= vc) { ok = 0; break; }
                p[j] = vertex_at(v0, vf + ix[i * 3 + j]);
                z[j] = vertex_point_at(p[j])->z;
                if (z[j] > 0.01f) ok = 0;
            }
            if (!ok || fminf(z[0], fminf(z[1], z[2])) > zmin + 0.01f) continue;
            // two corners at one height (its edge along), the third above or below one of them
            int a = -1;
            for (int j = 0; j < 3; j++) if (fabsf(z[j] - z[(j + 1) % 3]) < 0.01f) a = j;
            if (a < 0) continue;
            int b = (a + 1) % 3, c = (a + 2) % 3;
            vec3 pa = *vertex_point_at(p[a]), pb = *vertex_point_at(p[b]), pc3 = *vertex_point_at(p[c]);
            float w = sqrtf((pb.x - pa.x) * (pb.x - pa.x) + (pb.y - pa.y) * (pb.y - pa.y)), h = fabsf(pc3.z - pa.z);
            if (w * h <= best || h < 0.1f) continue;
            // q: the one of the pair under (or over) the third, r the other
            float da = (pc3.x - pa.x) * (pc3.x - pa.x) + (pc3.y - pa.y) * (pc3.y - pa.y);
            float db = (pc3.x - pb.x) * (pc3.x - pb.x) + (pc3.y - pb.y) * (pc3.y - pb.y);
            ee_vertex *q = da <= db ? p[a] : p[b], *r = da <= db ? p[b] : p[a], *top = p[c], *bot = q;
            if (pc3.z < pa.z) { top = q; bot = p[c]; }   // the pair on top
            best = w * h;
            *f = (struct ws_found){ (int)k, w, h, vertex_get_u(top), vertex_get_v(top),
                                    vertex_get_u(r) - vertex_get_u(q), vertex_get_v(r) - vertex_get_v(q),
                                    vertex_get_u(bot) - vertex_get_u(top), vertex_get_v(bot) - vertex_get_v(top) };
        }
    }
    return best > 0;
}

// a vertex of the skirt: at s of the way from old vertex a to b (their normals too), d below; its texture coordinates
struct ws_rv { uint32_t a, b, k, i; float s, d, u, v; };   // k, i: its material (sorted) and its place in its skirt
struct ws_tri { uint16_t l, k, i[3]; };            // a skirt triangle: its lod, its material (sorted), its corners
struct ws_edge { uint32_t a, b, first, n; };       // an edge's skirt: its vertices' first (its material's own) and count
struct ws_build { struct ws_rv *rv; struct ws_tri *tri; struct ws_edge *edge; uint32_t rv_n, rv_cap, tri_n, tri_cap, edge_n, edge_cap; };
#define WS_GROW(p, n, cap) ((n) < (cap) || ws_grow((void **)&(p), &(cap), sizeof *(p)))
internal int ws_grow(void **p, uint32_t *cap, size_t size) {
    uint32_t c = *cap ? *cap * 2 : 64;
    void *q = realloc(*p, c * size);
    if (!q) return 0;
    *p = q; *cap = c;
    return 1;
}

// the skirt of m (the graphics thread, before its draw): 2 made with the tower's foundation, 1 made with its own
// bottom row, 0 none (no bottom edge), -1 a model it can't take (another vertex kind, materials not in runs one after
// another, a material beyond the vertex buffer) - left as it is
internal int ws_skirt_make(ee_rasterizer *ras, ee_model *m, ee_model *tower, unsigned *edges_out) {
    if (!ws_model_ok(m)) return -1;
    uint32_t nf = model_get_frames(m), nl = model_get_lods(m), nm = model_get_material_count(m), nv = model_get_vertex_count(m);
    ee_vertices **va = model_get_vertices(m);
    ee_polygons **pa = model_get_polygons(m);
    ee_material **mat = model_get_materials(m);
    // the materials in the order of their vertices: one run after another from 0 to nv, and each lod's triangles too
    ee_material *ord[256];
    for (uint32_t k = 0; k < nm; k++) { ord[k] = mat[k]; if (!ord[k]) return -1; }
    qsort(ord, nm, sizeof *ord, ws_cmp_first);
    uint32_t at = 0;
    for (uint32_t k = 0; k < nm; k++) {
        if (material_get_vertex_first(ord[k]) != at) return -1;
        at += material_get_vertex_count(ord[k]);
    }
    if (at != nv) return -1;
    for (uint32_t l = 0; l < nl; l++) {
        uint32_t pat = 0;
        for (uint32_t k = 0; k < nm; k++) {
            uint32_t pc = material_lod_count(ord[k], l);
            if (!pc) continue;
            if (!pa[l] || material_lod_first(ord[k], l) != pat) return -1;
            pat += pc;
        }
        if (pa[l] && pat > polygons_get_count(pa[l])) return -1;
    }
    // the tower's foundation, and the material here with its texture (the tower's own index first: the plain and the
    // player's colour share one sheet) - told by the texture's file name: a tower none of which is on the map has its
    // names but no textures, and the skirt was the wall's own bottom row drawn down for the whole game (the player,
    // 2026-11-08: "the skirts are broken, they are pure extrude without proper uv mapping")
    struct ws_found fd = { 0 };
    int kt = -1;
    const char *fname = tower && ws_found_of(tower, &fd) ? model_texture_name(tower, (uint32_t)fd.mat) : "";
    if (*fname) {
        if ((uint32_t)fd.mat < nm && !os_stricmp(model_texture_name(m, (uint32_t)fd.mat), fname)) kt = fd.mat;
        for (uint32_t k = 0; kt < 0 && k < nm; k++)
            if (!os_stricmp(model_texture_name(m, k), fname)) kt = (int)k;
    }
    if (kt >= 0)
        for (uint32_t k = 0; k < nm; k++) if (ord[k] == mat[kt]) { kt = (int)k; break; }   // its place in ord
    ee_vertex *v0 = vertices_get_data(va[0]);
    float zb, yb, kb;   // its bottom (ws_bottom)
    ws_bottom(m, &zb, &yb, &kb);
    uint32_t *extra = calloc(nm, sizeof *extra);   // [k]: its skirt's vertices
    struct ws_build bd = { 0 };
    unsigned edges = 0;
    int ok = extra != NULL;
    for (uint32_t l = 0; ok && l < nl; l++)
        for (uint32_t k = 0; ok && k < nm; k++) {
            uint32_t vf = material_get_vertex_first(ord[k]), vc = material_get_vertex_count(ord[k]);
            uint32_t pf = material_lod_first(ord[k], l), pc = material_lod_count(ord[k], l);
            const uint16_t *ix = pc ? polygons_get_indices(pa[l]) : NULL;
            for (uint32_t t = pf; ok && t < pf + pc; t++) {
                uint16_t c[3] = { ix[t * 3], ix[t * 3 + 1], ix[t * 3 + 2] };
                int low[3], lows = 0;
                for (int j = 0; j < 3; j++) {
                    if (c[j] >= vc) { ok = 0; break; }
                    vec3 p = *vertex_point_at(vertex_at(v0, vf + c[j]));
                    low[j] = p.z <= zb + (p.y - yb) * kb + WS_SKIRT_EDGE;
                    lows += low[j];
                }
                if (!ok || lows != 2) continue;
                // the edge a -> b in the triangle's order; below it each tile (b side, a side, a side down), (b side,
                // a side down, b side down), the same way round
                int j = low[0] && low[1] ? 0 : low[1] && low[2] ? 1 : 2;
                uint32_t a = vf + c[j], b = vf + c[(j + 1) % 3];
                uint32_t to = kt >= 0 ? (uint32_t)kt : k;   // the material it goes into
                struct ws_edge *e = NULL;
                for (uint32_t i = 0; i < bd.edge_n; i++) if (bd.edge[i].a == a && bd.edge[i].b == b) { e = &bd.edge[i]; break; }
                int segs = 1, rows = 1;
                float last = 1;   // the last row's share of a tile
                if (kt >= 0) {
                    vec3 pa3 = *vertex_point_at(vertex_at(v0, a)), pb3 = *vertex_point_at(vertex_at(v0, b));
                    float len = sqrtf((pb3.x - pa3.x) * (pb3.x - pa3.x) + (pb3.y - pa3.y) * (pb3.y - pa3.y) + (pb3.z - pa3.z) * (pb3.z - pa3.z));
                    segs = (int)(len / fd.w + 0.5f);
                    if (segs < 1) segs = 1;
                    if (segs > 8) segs = 8;
                    rows = (int)ceilf(WS_SKIRT / fd.h - 0.01f);
                    if (rows > 8) rows = 8;
                    last = (WS_SKIRT - (float)(rows - 1) * fd.h) / fd.h;
                }
                if (!e) {   // its vertices: four a tile (the texture starts anew in each)
                    if (!WS_GROW(bd.edge, bd.edge_n, bd.edge_cap)) { ok = 0; break; }
                    e = &bd.edge[bd.edge_n++];
                    *e = (struct ws_edge){ a, b, extra[to], (uint32_t)(segs * rows * 4) };
                    if (kt < 0) e->n = 4;
                    for (int sg = 0; sg < (kt >= 0 ? segs : 1); sg++)
                        for (int rw = 0; rw < rows; rw++)
                            for (int corner = 0; corner < 4; corner++) {
                                if (!WS_GROW(bd.rv, bd.rv_n, bd.rv_cap)) { ok = 0; break; }
                                int along = corner & 1, down = corner >> 1;
                                struct ws_rv *r = &bd.rv[bd.rv_n++];
                                r->a = a; r->b = b; r->k = to; r->i = extra[to]++;
                                r->s = ((float)sg + (float)along) / (float)segs;
                                if (kt >= 0) {
                                    float dt = rw == rows - 1 && down ? last : (float)down;
                                    r->d = ((float)rw + dt) * fd.h;
                                    if (r->d > WS_SKIRT) r->d = WS_SKIRT;
                                    r->u = fd.u0 + fd.su * (float)along + fd.tu * dt;
                                    r->v = fd.v0 + fd.sv * (float)along + fd.tv * dt;
                                } else {   // its own bottom row drawn down
                                    ee_vertex *src = vertex_at(v0, along ? b : a);
                                    r->d = down ? WS_SKIRT : 0;
                                    r->u = ws_uv_in(vertex_get_u(src)); r->v = ws_uv_in(vertex_get_v(src));
                                }
                            }
                    if (!ok) break;
                }
                // its triangles at this lod, into its material's run after its own vertices
                uint32_t base = material_get_vertex_count(ord[to]) + e->first;
                for (uint32_t cell = 0; cell < e->n / 4; cell++) {
                    uint32_t q = base + cell * 4;   // a, b side above; a, b side below
                    uint16_t tris[2][3] = { { (uint16_t)(q + 1), (uint16_t)q, (uint16_t)(q + 2) },
                                            { (uint16_t)(q + 1), (uint16_t)(q + 2), (uint16_t)(q + 3) } };
                    for (int h = 0; h < 2; h++) {
                        if (!WS_GROW(bd.tri, bd.tri_n, bd.tri_cap)) { ok = 0; break; }
                        bd.tri[bd.tri_n++] = (struct ws_tri){ (uint16_t)l, (uint16_t)to, { tris[h][0], tris[h][1], tris[h][2] } };
                    }
                }
                if (!l) edges++;
            }
        }
    for (uint32_t k = 0; ok && k < nm; k++)
        if (material_get_vertex_count(ord[k]) + extra[k] > display_vb_vertices() || material_get_vertex_count(ord[k]) + extra[k] > 0xFFFF) ok = 0;
    int r = !ok ? -1 : !edges ? 0 : kt >= 0 ? 2 : 1;
    if (r > 0) {
        // the new arrays: each frame's (one for the frames that shared one), each lod's
        uint32_t nv2 = nv + bd.rv_n;
        ee_vertices *nva[256] = { 0 };
        ee_polygons *npa[16] = { 0 };
        uint32_t start[256];   // [k]: its run's first in the new arrays
        for (uint32_t k = 0, s = 0; k < nm; k++) { start[k] = s; s += material_get_vertex_count(ord[k]) + extra[k]; }
        for (uint32_t f = 0; r > 0 && f < nf; f++) {
            uint32_t g = 0;
            while (g < f && va[g] != va[f]) g++;
            if (g < f) { nva[f] = nva[g]; continue; }
            if (!(nva[f] = rasterizer_create_vertex_array(ras, 0, nv2))) { r = -1; break; }
            ee_vertex *src = vertices_get_data(va[f]), *dst = vertices_get_data(nva[f]);
            for (uint32_t k = 0; k < nm; k++)
                memcpy(vertex_at(dst, start[k]), vertex_at(src, material_get_vertex_first(ord[k])), (size_t)material_get_vertex_count(ord[k]) * vertex_size());
            for (uint32_t i = 0; i < bd.edge_n; i++)   // the edges' own corners off the sheet's border (ws_uv_in)
                for (int e = 0; e < 2; e++) {
                    uint32_t old = e ? bd.edge[i].b : bd.edge[i].a, k = 0;
                    while (k + 1 < nm && old >= material_get_vertex_first(ord[k]) + material_get_vertex_count(ord[k])) k++;
                    ee_vertex *d = vertex_at(dst, start[k] + old - material_get_vertex_first(ord[k]));
                    vertex_set_u(d, ws_uv_in(vertex_get_u(d)));
                    vertex_set_v(d, ws_uv_in(vertex_get_v(d)));
                }
            for (uint32_t i = 0; i < bd.rv_n; i++) {
                const struct ws_rv *rv = &bd.rv[i];
                ee_vertex *d = vertex_at(dst, start[rv->k] + material_get_vertex_count(ord[rv->k]) + rv->i);
                ee_vertex *pa1 = vertex_at(src, rv->a), *pb1 = vertex_at(src, rv->b);
                memcpy(d, pa1, vertex_size());
                vec3 p = *vertex_point_at(pa1), q = *vertex_point_at(pb1), n = *vertex_normal_at(pa1), n2 = *vertex_normal_at(pb1);
                *vertex_point_at(d) = (vec3){ p.x + (q.x - p.x) * rv->s, p.y + (q.y - p.y) * rv->s, p.z + (q.z - p.z) * rv->s - rv->d };
                *vertex_normal_at(d) = (vec3){ n.x + (n2.x - n.x) * rv->s, n.y + (n2.y - n.y) * rv->s, n.z + (n2.z - n.z) * rv->s };
                vertex_set_u(d, rv->u);
                vertex_set_v(d, rv->v);
            }
        }
        for (uint32_t l = 0; r > 0 && l < nl; l++) {
            if (!pa[l]) continue;
            uint32_t add = 0;
            for (uint32_t i = 0; i < bd.tri_n; i++) add += bd.tri[i].l == l;
            uint32_t n2 = polygons_get_count(pa[l]) + add;
            if (!(npa[l] = rasterizer_create_polygon_array(ras, n2))) { r = -1; break; }
            const uint16_t *src = polygons_get_indices(pa[l]);
            uint16_t *dst = polygons_get_indices(npa[l]);
            uint32_t to = 0, own = 0;
            for (uint32_t k = 0; k < nm; k++) {
                uint32_t pf = material_lod_first(ord[k], l), pc = material_lod_count(ord[k], l);
                memcpy(dst + to * 3, src + pf * 3, (size_t)pc * 3 * sizeof *dst);
                to += pc; own += pc;
                for (uint32_t i = 0; i < bd.tri_n; i++)
                    if (bd.tri[i].l == l && bd.tri[i].k == k) { memcpy(dst + to * 3, bd.tri[i].i, 3 * sizeof *dst); to++; }
            }
            // a lod's triangles beyond its materials' (none seen) stay at its end
            memcpy(dst + to * 3, src + own * 3, (size_t)(polygons_get_count(pa[l]) - own) * 3 * sizeof *dst);
        }
        if (r > 0) {   // the model onto them: the runs moved by the skirts before them
            for (uint32_t f = 0; f < nf; f++) va[f] = nva[f];
            for (uint32_t l = 0; l < nl; l++) if (npa[l]) pa[l] = npa[l];
            uint32_t pto[16] = { 0 };
            for (uint32_t k = 0; k < nm; k++) {
                for (uint32_t l = 0; l < nl; l++) {
                    uint32_t add = 0, pc = material_lod_count(ord[k], l);
                    for (uint32_t i = 0; i < bd.tri_n; i++) add += bd.tri[i].l == l && bd.tri[i].k == k;
                    if (!pc && !add) continue;
                    material_set_lod_first(ord[k], l, pto[l]);
                    material_set_lod_count(ord[k], l, pc + add);
                    pto[l] += pc + add;
                }
                material_set_vertex_first(ord[k], start[k]);
                material_set_vertex_count(ord[k], material_get_vertex_count(ord[k]) + extra[k]);
            }
            model_set_vertex_count(m, nv2);
            if (npa[0]) model_set_polygon_count(m, polygons_get_count(npa[0]));
        }
    }
    free(extra); free(bd.rv); free(bd.tri); free(bd.edge);
    *edges_out = edges;
    return r;
}

// HALVES (the player, 2026-12-09: "what do you think on taking a wall piece, cutting it in half, and using the 2 half
// models as extension where apropriate?" - "we need to keep both halfes from a split pices, used based on context, or
// else battlements etc wont match"): a piece whose end reaches into a post, a tower or a gate (ws_end, a jog's ends)
// was stretched over the reach - its battlements, windows and a laser wall's half posts with it, 1.6 times beside a
// gate. So the straight and the diagonal model get both halves of themselves appended as they load (after the skirt:
// theirs with them): the half from the middle to the high end, to go on past the low end - in a wall that runs on the
// next piece's high half lies there -, and the half from the low end to the middle, past the high end. The pattern
// carries on as if another piece stood there, and the half's cut end lies inside what the piece reaches into. The
// halves' vertices are folded to one point in the model (a draw that doesn't unfold them draws nothing of them), their
// places kept here; a piece's draw (END CUTS' bend, wc_bend_at) draws the piece at its own length over its span and
// unfolds the half at each end that reaches in. A triangle across the middle is cut there: its corners on the cut
// at the point between theirs (their texture coordinates and normals too)
#define WX_MAX 256
struct wx_model { ee_model *m; ee_vertices *va; uint32_t n; uint32_t *idx; float *pos; uint8_t *end; float lb; };   // end: 1 past the low end (the high half), 2 past the high end; lb: the model's length (the halves' shift)
internal struct wx_model g_wx[WX_MAX];
internal volatile LONG g_wx_n;
internal const struct wx_model *wx_of(const ee_model *m) {
    LONG n = g_wx_n;
    for (LONG i = 0; m && i < n; i++)
        if (g_wx[i].m == m && g_wx[i].va == model_get_vertices(m)[0]) return &g_wx[i];
    return NULL;
}
struct wx_v { uint8_t side; uint16_t a, b; float s; int ci; };   // a new vertex: its half, between its run's a and b at s (a == b: a itself); ci: a cap's (CAPS), its place in their vertices, else -1
struct wx_t { uint16_t l, k, i[3]; };                    // a new triangle: its lod, its material (sorted), its corners (the run's)
// the new vertex of material k's half side at a (b, s): found or added; its place in the material's new ones
internal int wx_vertex(struct wx_v **v, uint32_t *n, uint32_t *cap, int side, uint16_t a, uint16_t b, float s) {
    if (s <= 1e-6f) b = a, s = 0;
    else if (s >= 1 - 1e-6f) a = b, s = 0;
    if (b < a) { uint16_t t = a; a = b; b = t; s = 1 - s; }
    for (uint32_t i = 0; i < *n; i++)
        if ((*v)[i].side == side && (*v)[i].a == a && (*v)[i].b == b && fabsf((*v)[i].s - s) < 1e-5f) return (int)i;
    if (!WS_GROW(*v, *n, *cap)) return -1;
    (*v)[*n] = (struct wx_v){ (uint8_t)side, a, b, s, -1 };
    return (int)(*n)++;
}
// CAPS (the player, 2026-12-09: "the half pieces should get a copy of the close of face, since its open side sometimes
// can be visible"): each half's cut closed by a face of its own - the cut's outline (where lod 0's triangles cross the
// middle, joined into closed loops) filled and facing out of the half, a copy of the model's own close-off face at the
// end it faces the same way as: each of the cap's triangles cut by each of that face's (in x, z), every piece with that
// triangle's texture coordinates where it lies and on its material. One texture mapping fitted over the whole face was
// wrong (the player, 2026-12-12: "the cap isnt using the walls own cap texture (uv wrong)"): a face is several - a laser
// wall's end the wall's own patch of the sheet above the ground and its skirt's another below. Where the cut reaches past
// the face (a merlon at the middle over a crenel at the end) the cap lies WX_CAP_BACK further in, under the pieces, with
// the nearest face's texture; no close-off face at all: the texture of the walls where they are cut. A loop that doesn't
// close (a flag, a single sheet) gets none
#define WX_CAP_PTS 512
#define WX_FACES 128        // a close-off face's triangles at most
#define WX_CAP_BACK 0.002f  // the cap behind its copied pieces (model units), where they don't cover it
struct wx_pt { float x, z, u, v; };
internal int wx_pt_add(struct wx_pt *pt, int *n, float x, float z, float u, float v) {
    for (int i = 0; i < *n; i++) if (fabsf(pt[i].x - x) < 1e-4f && fabsf(pt[i].z - z) < 1e-4f) return i;
    if (*n >= WX_CAP_PTS) return -1;
    pt[*n] = (struct wx_pt){ x, z, u, v };
    return (*n)++;
}
// twice a polygon's area in x, z (its sign its turn)
internal double wx_area(const struct wx_pt *q, int n) {
    double a = 0;
    for (int i = 0; i < n; i++) a += (double)q[i].x * q[(i + 1) % n].z - (double)q[(i + 1) % n].x * q[i].z;
    return a;
}
// the convex polygon in (n corners) cut to triangle f, into out (12 at most); its corners
internal int wx_clip(const struct wx_pt *in, int n, const struct wx_pt *f, struct wx_pt *out) {
    struct wx_pt a[12], b[12];
    double sg = wx_area(f, 3) >= 0 ? 1 : -1;
    int m = n < 12 ? n : 12;
    memcpy(a, in, (size_t)m * sizeof *a);
    for (int e = 0; e < 3 && m >= 3; e++) {
        const struct wx_pt *p0 = &f[e], *p1 = &f[(e + 1) % 3];
        int k = 0;
        for (int i = 0; i < m; i++) {
            const struct wx_pt *c = &a[i], *d = &a[(i + 1) % m];
            double sc = sg * (((double)p1->x - p0->x) * ((double)c->z - p0->z) - ((double)p1->z - p0->z) * ((double)c->x - p0->x));
            double sd = sg * (((double)p1->x - p0->x) * ((double)d->z - p0->z) - ((double)p1->z - p0->z) * ((double)d->x - p0->x));
            if (sc >= 0 && k < 12) b[k++] = *c;
            if (((sc >= 0) != (sd >= 0)) && k < 12) {
                double t = sc / (sc - sd);
                b[k++] = (struct wx_pt){ (float)(c->x + (d->x - c->x) * t), (float)(c->z + (d->z - c->z) * t), 0, 0 };
            }
        }
        memcpy(a, b, (size_t)k * sizeof *a);
        m = k;
    }
    memcpy(out, a, (size_t)m * sizeof *a);
    return m >= 3 ? m : 0;
}
// the texture coordinates triangle f has at x, z (clamp: at the nearest point of it; the distance to that point back)
internal double wx_bary(const struct wx_pt *f, float x, float z, int clamp, float *u, float *v) {
    double d = ((double)f[1].z - f[2].z) * ((double)f[0].x - f[2].x) + ((double)f[2].x - f[1].x) * ((double)f[0].z - f[2].z);
    if (fabs(d) < 1e-12) { *u = f[0].u; *v = f[0].v; return 1e9; }
    double l0 = (((double)f[1].z - f[2].z) * ((double)x - f[2].x) + ((double)f[2].x - f[1].x) * ((double)z - f[2].z)) / d;
    double l1 = (((double)f[2].z - f[0].z) * ((double)x - f[2].x) + ((double)f[0].x - f[2].x) * ((double)z - f[2].z)) / d;
    double l2 = 1 - l0 - l1;
    if (clamp) {
        l0 = fmax(l0, 0); l1 = fmax(l1, 0); l2 = fmax(l2, 0);
        double sum = l0 + l1 + l2;
        l0 /= sum; l1 /= sum; l2 /= sum;
    }
    *u = (float)(l0 * f[0].u + l1 * f[1].u + l2 * f[2].u);
    *v = (float)(l0 * f[0].v + l1 * f[1].v + l2 * f[2].v);
    double px = l0 * f[0].x + l1 * f[1].x + l2 * f[2].x - x, pz = l0 * f[0].z + l1 * f[1].z + l2 * f[2].z - z;
    return px * px + pz * pz;
}
// where a cap's pieces go: the new vertices and triangles of the model's materials (wx_make's)
struct wx_out { ee_material **ord; uint32_t nl; ee_polygons **pa; struct wx_v **nvx; uint32_t *nn, *ncap; struct wx_t **tri; uint32_t *tn, *tcap; float **cv; uint32_t *cvn, *cvcap; double conv; };
// a convex piece of a cap (its corners' x, z and texture coordinates) into material k at model y, facing ny along y,
// turned as the model's front faces turn, on every lod; 0 when there's no room
internal int wx_cap_poly(const struct wx_out *o, const struct wx_pt *q, int n, int k, int side, float y, float ny) {
    uint32_t first = o->nn[k], vc = material_get_vertex_count(o->ord[k]);
    for (int i = 0; i < n; i++) {
        if ((*o->cvn + 1) * 8 > *o->cvcap) {   // (8 floats a vertex)
            uint32_t c2 = *o->cvcap ? *o->cvcap * 2 : 512;
            float *g = realloc(*o->cv, c2 * sizeof *g);
            if (!g) return 0;
            *o->cv = g; *o->cvcap = c2;
        }
        if (!WS_GROW(o->nvx[k], o->nn[k], o->ncap[k])) return 0;
        float *d = *o->cv + (size_t)*o->cvn * 8;
        d[0] = q[i].x; d[1] = y; d[2] = q[i].z; d[3] = 0; d[4] = ny; d[5] = 0; d[6] = q[i].u; d[7] = q[i].v;
        o->nvx[k][o->nn[k]++] = (struct wx_v){ (uint8_t)side, 0, 0, 0, (int)*o->cvn };
        (*o->cvn)++;
    }
    for (int i = 1; i + 1 < n; i++) {
        int a = 0, b = i, c = i + 1;
        // the face's normal (0, ny, 0) against the corners' turn: as the model's front faces turn
        double cy = ((double)q[b].z - q[a].z) * ((double)q[c].x - q[a].x) - ((double)q[b].x - q[a].x) * ((double)q[c].z - q[a].z);
        if (cy * ny * (o->conv ? o->conv : 1) < 0) { int tmp = b; b = c; c = tmp; }
        for (uint32_t l = 0; l < o->nl; l++) {
            if (!o->pa[l]) continue;
            if (!WS_GROW(*o->tri, *o->tn, *o->tcap)) return 0;
            (*o->tri)[(*o->tn)++] = (struct wx_t){ (uint16_t)l, (uint16_t)k, { (uint16_t)(vc + first + (uint32_t)a), (uint16_t)(vc + first + (uint32_t)b), (uint16_t)(vc + first + (uint32_t)c) } };
        }
    }
    return 1;
}
// a loop's triangles by clipping ears in x, z (at most n - 2, as indices of the loop); their count, 0 when it can't
internal int wx_ears(const struct wx_pt *pt, const int *loop, int n, int (*out)[3]) {
    int idx[WX_CAP_PTS], m = n, made = 0;
    double area = 0;
    for (int i = 0; i < n; i++) { idx[i] = i; const struct wx_pt *a = &pt[loop[i]], *b = &pt[loop[(i + 1) % n]]; area += (double)a->x * b->z - (double)b->x * a->z; }
    double dir = area >= 0 ? 1 : -1;
    for (int guard = 0; m > 3 && guard < n * n; guard++) {
        int found = 0;
        for (int i = 0; i < m && !found; i++) {
            int i0 = idx[(i + m - 1) % m], i1 = idx[i], i2 = idx[(i + 1) % m];
            const struct wx_pt *a = &pt[loop[i0]], *b = &pt[loop[i1]], *c = &pt[loop[i2]];
            double cr = ((double)b->x - a->x) * ((double)c->z - a->z) - ((double)b->z - a->z) * ((double)c->x - a->x);
            if (cr * dir <= 1e-12) continue;   // a reflex corner (or none)
            int inside = 0;
            for (int j = 0; j < m && !inside; j++) {
                int q = idx[j];
                if (q == i0 || q == i1 || q == i2) continue;
                const struct wx_pt *p = &pt[loop[q]];
                double d1 = ((double)b->x - a->x) * ((double)p->z - a->z) - ((double)b->z - a->z) * ((double)p->x - a->x);
                double d2 = ((double)c->x - b->x) * ((double)p->z - b->z) - ((double)c->z - b->z) * ((double)p->x - b->x);
                double d3 = ((double)a->x - c->x) * ((double)p->z - c->z) - ((double)a->z - c->z) * ((double)p->x - c->x);
                inside = d1 * dir >= 0 && d2 * dir >= 0 && d3 * dir >= 0;
            }
            if (inside) continue;
            out[made][0] = i0; out[made][1] = i1; out[made][2] = i2; made++;
            memmove(idx + i, idx + i + 1, (size_t)(m - i - 1) * sizeof *idx);
            m--;
            found = 1;
        }
        if (!found) return 0;
    }
    if (m == 3) { out[made][0] = idx[0]; out[made][1] = idx[1]; out[made][2] = idx[2]; made++; }
    return made;
}
// the caps of m's halves into the new vertices and triangles (cv: their vertices, 8 floats each); 0 when it can't
internal int wx_caps(ee_vertex *v0, ee_material **ord, uint32_t nm, uint32_t nl, ee_polygons **pa, float ylo, float yhi, float mid,
                     struct wx_v **nvx, uint32_t *nn, uint32_t *ncap, struct wx_t **tri, uint32_t *tn, uint32_t *tcap,
                     float **cv, uint32_t *cvn, uint32_t *cvcap, unsigned *loops_out) {
    const uint16_t *ix = pa[0] ? polygons_get_indices(pa[0]) : NULL;
    if (!ix) return 1;
    // the triangles' winding: a front face's corners turn as its vertices' normal says (the sign of the first clear one)
    double conv = 0;
    // the close-off faces: [0] at the low end (facing -y), [1] at the high one - their triangles, their materials
    struct wx_face { int k; struct wx_pt p[3]; } *face[2] = { malloc(WX_FACES * sizeof **face), malloc(WX_FACES * sizeof **face) };
    int nface[2] = { 0, 0 };
    uint32_t matn[2][256] = { { 0 } }, segm[256] = { 0 };
    if (!face[0] || !face[1]) { free(face[0]); free(face[1]); return 0; }
    struct wx_pt *pt = malloc(WX_CAP_PTS * sizeof *pt);
    int (*seg)[2] = malloc(WX_CAP_PTS * 2 * sizeof *seg), npt = 0, nseg = 0;
    if (!pt || !seg) { free(pt); free(seg); free(face[0]); free(face[1]); return 0; }
    for (uint32_t k = 0; k < nm; k++) {
        uint32_t vf = material_get_vertex_first(ord[k]), vc = material_get_vertex_count(ord[k]);
        uint32_t pf = material_lod_first(ord[k], 0), pc = material_lod_count(ord[k], 0);
        for (uint32_t t = pf; t < pf + pc; t++) {
            const float *c[3];
            int bad = 0;
            for (int j = 0; j < 3; j++) { if (ix[t * 3 + j] >= vc) bad = 1; else c[j] = (const float *)vertex_at(v0, vf + ix[t * 3 + j]); }
            if (bad) continue;
            if (conv == 0) {
                double ax = c[1][0] - c[0][0], ay = c[1][1] - c[0][1], az = c[1][2] - c[0][2], bx = c[2][0] - c[0][0], by = c[2][1] - c[0][1], bz = c[2][2] - c[0][2];
                double cx = ay * bz - az * by, cy = az * bx - ax * bz, cz = ax * by - ay * bx;
                double dn = cx * (c[0][3] + c[1][3] + c[2][3]) + cy * (c[0][4] + c[1][4] + c[2][4]) + cz * (c[0][5] + c[1][5] + c[2][5]);
                if (fabs(dn) > 1e-6) conv = dn > 0 ? 1 : -1;
            }
            for (int e = 0; e < 2; e++) {   // a close-off face's triangle: all three at the end, facing out of it
                float ye = e ? yhi : ylo, ny = c[0][4] + c[1][4] + c[2][4];
                if (fabsf(c[0][1] - ye) > 0.01f || fabsf(c[1][1] - ye) > 0.01f || fabsf(c[2][1] - ye) > 0.01f || (e ? ny <= 0 : ny >= 0)) continue;
                matn[e][k]++;
                if (nface[e] >= WX_FACES) continue;
                struct wx_face *f = &face[e][nface[e]++];
                f->k = (int)k;
                for (int j = 0; j < 3; j++) f->p[j] = (struct wx_pt){ c[j][0], c[j][2], c[j][6], c[j][7] };
            }
            // where it crosses the middle: a segment of the cut's outline
            int got[3], ng = 0;
            for (int j = 0; j < 3; j++) {
                int q = (j + 1) % 3;
                float dj = c[j][1] - mid, dq = c[q][1] - mid;
                int i = -1;
                if (dj == 0) i = wx_pt_add(pt, &npt, c[j][0], c[j][2], c[j][6], c[j][7]);
                else if ((dj < 0 && dq > 0) || (dj > 0 && dq < 0)) {
                    float f = dj / (dj - dq);
                    i = wx_pt_add(pt, &npt, c[j][0] + (c[q][0] - c[j][0]) * f, c[j][2] + (c[q][2] - c[j][2]) * f, c[j][6] + (c[q][6] - c[j][6]) * f, c[j][7] + (c[q][7] - c[j][7]) * f);
                }
                int dup = 0;
                for (int g = 0; g < ng; g++) dup |= got[g] == i;
                if (i >= 0 && !dup) got[ng++] = i;
            }
            if (ng != 2 || nseg >= WX_CAP_PTS * 2) continue;
            int dup = 0;
            for (int i = 0; i < nseg && !dup; i++) dup = (seg[i][0] == got[0] && seg[i][1] == got[1]) || (seg[i][0] == got[1] && seg[i][1] == got[0]);
            if (dup) continue;
            seg[nseg][0] = got[0]; seg[nseg][1] = got[1]; nseg++;
            segm[k]++;
        }
    }
    int fallback = 0;
    for (uint32_t k = 1; k < nm; k++) if (segm[k] > segm[fallback]) fallback = (int)k;
    int kc[2];   // the uncovered parts' material: the close-off face's most, else the cut walls'
    for (int e = 0; e < 2; e++) {
        int best = -1;
        for (uint32_t k = 0; k < nm; k++) if (matn[e][k] && (best < 0 || matn[e][k] > matn[e][best])) best = (int)k;
        kc[e] = best >= 0 ? best : fallback;
    }
    const struct wx_out out = { ord, nl, pa, nvx, nn, ncap, tri, tn, tcap, cv, cvn, cvcap, conv };
    // the outline's closed loops
    char *used = calloc((size_t)nseg + 1, 1);
    int *loop = malloc(WX_CAP_PTS * sizeof *loop), (*ears)[3] = malloc(WX_CAP_PTS * sizeof *ears), ok = used && loop && ears;
    unsigned loops = 0;
    for (int s0 = 0; ok && s0 < nseg; s0++) {
        if (used[s0]) continue;
        used[s0] = 1;
        int n = 0, closed = 0, cur = seg[s0][1];
        loop[n++] = seg[s0][0];
        loop[n++] = cur;
        while (n < WX_CAP_PTS) {
            int next = -1;
            for (int i = 0; i < nseg && next < 0; i++)
                if (!used[i] && (seg[i][0] == cur || seg[i][1] == cur)) { next = i; used[i] = 1; }
            if (next < 0) break;
            cur = seg[next][0] == cur ? seg[next][1] : seg[next][0];
            if (cur == loop[0]) { closed = 1; break; }
            loop[n++] = cur;
        }
        // open: a wall has no bottom face, its outline runs down one side, over the top and down the other - walked on
        // back from the first point too, the chain closed across its two ends (at the skirt's foot, under the ground)
        for (cur = loop[0]; !closed && n < WX_CAP_PTS; ) {
            int next = -1;
            for (int i = 0; i < nseg && next < 0; i++)
                if (!used[i] && (seg[i][0] == cur || seg[i][1] == cur)) { next = i; used[i] = 1; }
            if (next < 0) break;
            cur = seg[next][0] == cur ? seg[next][1] : seg[next][0];
            memmove(loop + 1, loop, (size_t)n * sizeof *loop);
            loop[0] = cur;
            n++;
        }
        double area = 0;   // (a single sheet - a flag - closes to nothing)
        for (int i = 0; i < n; i++) area += (double)pt[loop[i]].x * pt[loop[(i + 1) % n]].z - (double)pt[loop[(i + 1) % n]].x * pt[loop[i]].z;
        if (n < 3 || fabs(area) < 2e-3) continue;
        int ne = wx_ears(pt, loop, n, ears);
        if (!ne) continue;
        loops++;
        for (int side = 1; ok && side <= 2; side++) {   // the high half's cut faces -y (as the low end's face), the low half's +y
            int e = side == 1 ? 0 : 1;
            float ny = side == 1 ? -1.0f : 1.0f;
            for (int t = 0; ok && t < ne; t++) {
                struct wx_pt tr[3] = { pt[loop[ears[t][0]]], pt[loop[ears[t][1]]], pt[loop[ears[t][2]]] };
                double at = fabs(wx_area(tr, 3)), copied = 0;
                for (int f = 0; ok && f < nface[e]; f++) {   // the pieces the close-off face covers, its copy
                    struct wx_pt q[12];
                    int nq = wx_clip(tr, 3, face[e][f].p, q);
                    double aq = nq ? fabs(wx_area(q, nq)) : 0;
                    if (aq < 1e-9) continue;
                    copied += aq;
                    for (int i = 0; i < nq; i++) wx_bary(face[e][f].p, q[i].x, q[i].z, 0, &q[i].u, &q[i].v);
                    ok = wx_cap_poly(&out, q, nq, face[e][f].k, side, mid, ny);
                }
                if (!ok || copied >= at * 0.98) continue;
                for (int i = 0; nface[e] && i < 3; i++) {   // the rest: a hair further in, the nearest face's texture
                    double best = 1e18;
                    for (int f = 0; f < nface[e]; f++) {
                        float u, v;
                        double dd = wx_bary(face[e][f].p, tr[i].x, tr[i].z, 1, &u, &v);
                        if (dd < best) { best = dd; tr[i].u = u; tr[i].v = v; }
                    }
                }
                ok = wx_cap_poly(&out, tr, 3, kc[e], side, mid - ny * WX_CAP_BACK, ny);
            }
        }
    }
    free(used); free(loop); free(ears); free(pt); free(seg); free(face[0]); free(face[1]);
    *loops_out = loops;
    return ok;
}
// m's halves appended (the graphics thread, as it loads): 1 made, 0 none (no length), -1 a model it can't take; *made
// their vertices
internal int wx_make(ee_rasterizer *ras, ee_model *m, uint32_t *made) {
    *made = 0;
    if (g_wx_n >= WX_MAX || !ws_model_ok(m)) return -1;
    uint32_t nf = model_get_frames(m), nl = model_get_lods(m), nm = model_get_material_count(m), nv = model_get_vertex_count(m);
    ee_vertices **va = model_get_vertices(m);
    ee_polygons **pa = model_get_polygons(m);
    ee_material **mat = model_get_materials(m);
    for (uint32_t f = 1; f < nf; f++) if (va[f] != va[0]) return -1;   // one shape (a wall's piece has no animation)
    ee_material *ord[256];
    for (uint32_t k = 0; k < nm; k++) { ord[k] = mat[k]; if (!ord[k]) return -1; }
    qsort(ord, nm, sizeof *ord, ws_cmp_first);
    uint32_t at = 0;
    for (uint32_t k = 0; k < nm; k++) {
        if (material_get_vertex_first(ord[k]) != at) return -1;
        at += material_get_vertex_count(ord[k]);
    }
    if (at != nv) return -1;
    for (uint32_t l = 0; l < nl; l++) {
        uint32_t pat = 0;
        for (uint32_t k = 0; k < nm; k++) {
            uint32_t pc = material_lod_count(ord[k], l);
            if (!pc) continue;
            if (!pa[l] || material_lod_first(ord[k], l) != pat) return -1;
            pat += pc;
        }
        if (pa[l] && pat > polygons_get_count(pa[l])) return -1;
    }
    ee_box *box = model_get_boxes(m);
    float ylo = box ? box_get_min(box).y : 0, yhi = box ? box_get_max(box).y : 0, mid = (ylo + yhi) * 0.5f;
    if (yhi - ylo < 0.1f) return 0;
    ee_vertex *v0 = vertices_get_data(va[0]);
    struct wx_v *nvx[256] = { 0 };
    uint32_t nn[256] = { 0 }, ncap[256] = { 0 }, tn = 0, tcap = 0;
    struct wx_t *tri = NULL;
    int ok = 1;
    for (uint32_t l = 0; ok && l < nl; l++)
        for (uint32_t k = 0; ok && k < nm; k++) {
            uint32_t vf = material_get_vertex_first(ord[k]), vc = material_get_vertex_count(ord[k]);
            uint32_t pf = material_lod_first(ord[k], l), pc = material_lod_count(ord[k], l);
            const uint16_t *ix = pc ? polygons_get_indices(pa[l]) : NULL;
            for (uint32_t t = pf; ok && t < pf + pc; t++) {
                uint16_t c[3] = { ix[t * 3], ix[t * 3 + 1], ix[t * 3 + 2] };
                float y[3];
                for (int j = 0; j < 3; j++) {
                    if (c[j] >= vc) { ok = 0; break; }
                    y[j] = vertex_point_at(vertex_at(v0, vf + c[j]))->y;
                }
                for (int side = 1; ok && side <= 2; side++) {   // 1 the high half, 2 the low half
                    int poly[4], np = 0;
                    for (int j = 0; ok && j < 3; j++) {
                        int q = (j + 1) % 3;
                        int pin = side == 1 ? y[j] >= mid : y[j] <= mid, qin = side == 1 ? y[q] >= mid : y[q] <= mid;
                        if (pin && np < 4) poly[np++] = wx_vertex(&nvx[k], &nn[k], &ncap[k], side, c[j], c[j], 0);
                        if (pin != qin && np < 4 && fabsf(y[q] - y[j]) > 1e-9f)
                            poly[np++] = wx_vertex(&nvx[k], &nn[k], &ncap[k], side, c[j], c[q], (mid - y[j]) / (y[q] - y[j]));
                        if (np && poly[np - 1] < 0) ok = 0;
                    }
                    for (int i = 1; ok && i + 1 < np; i++) {
                        if (!WS_GROW(tri, tn, tcap)) { ok = 0; break; }
                        tri[tn++] = (struct wx_t){ (uint16_t)l, (uint16_t)k, { (uint16_t)(vc + (uint32_t)poly[0]), (uint16_t)(vc + (uint32_t)poly[i]), (uint16_t)(vc + (uint32_t)poly[i + 1]) } };
                    }
                }
            }
        }
    float *cv = NULL;   // CAPS: their vertices
    uint32_t cvn = 0, cvcap = 0;
    unsigned loops = 0;
    if (ok) ok = wx_caps(v0, ord, nm, nl, pa, ylo, yhi, mid, nvx, nn, ncap, &tri, &tn, &tcap, &cv, &cvn, &cvcap, &loops);
    uint32_t total = 0;
    for (uint32_t k = 0; ok && k < nm; k++) {
        if (material_get_vertex_count(ord[k]) + nn[k] > display_vb_vertices() || material_get_vertex_count(ord[k]) + nn[k] > 0xFFFF) ok = 0;
        total += nn[k];
    }
    struct wx_model *w = ok && total ? &g_wx[g_wx_n] : NULL;
    if (w) {
        *w = (struct wx_model){ m, NULL, total, malloc(total * sizeof *w->idx), malloc(total * 3 * sizeof *w->pos), malloc(total), yhi - ylo };
        if (!w->idx || !w->pos || !w->end) ok = 0;
    }
    int r = !ok ? -1 : !w ? 0 : 1;
    ee_vertices *nva = NULL;
    ee_polygons *npa[16] = { 0 };
    uint32_t start[256];   // [k]: its run's first in the new arrays
    if (r > 0) {
        for (uint32_t k = 0, s0 = 0; k < nm; k++) { start[k] = s0; s0 += material_get_vertex_count(ord[k]) + nn[k]; }
        if (!(nva = rasterizer_create_vertex_array(ras, 0, nv + total))) r = -1;
    }
    if (r > 0) {
        ee_vertex *dst = vertices_get_data(nva);
        uint32_t wi = 0;
        for (uint32_t k = 0; k < nm; k++) {
            uint32_t vf = material_get_vertex_first(ord[k]), vc = material_get_vertex_count(ord[k]);
            memcpy(vertex_at(dst, start[k]), vertex_at(v0, vf), (size_t)vc * vertex_size());
            for (uint32_t i = 0; i < nn[k]; i++, wi++) {
                const struct wx_v *x = &nvx[k][i];
                const float *pa1 = (const float *)vertex_at(v0, vf + x->a), *pb1 = (const float *)vertex_at(v0, vf + x->b);
                float *d = (float *)vertex_at(dst, start[k] + vc + i);
                memcpy(d, pa1, vertex_size());
                if (x->ci >= 0) memcpy(d, cv + (size_t)x->ci * 8, 8 * sizeof(float));   // a cap's (CAPS)
                else for (int e = 0; e < 8; e++) d[e] = pa1[e] + (pb1[e] - pa1[e]) * x->s;
                w->idx[wi] = start[k] + vc + i;
                w->pos[wi * 3] = d[0]; w->pos[wi * 3 + 1] = d[1]; w->pos[wi * 3 + 2] = d[2];
                w->end[wi] = x->side;
                d[0] = 0; d[1] = mid; d[2] = 0;   // folded: drawn as nothing until a piece's draw unfolds it
            }
        }
    }
    for (uint32_t l = 0; r > 0 && l < nl; l++) {
        if (!pa[l]) continue;
        uint32_t add = 0;
        for (uint32_t i = 0; i < tn; i++) add += tri[i].l == l;
        if (!(npa[l] = rasterizer_create_polygon_array(ras, polygons_get_count(pa[l]) + add))) { r = -1; break; }
        const uint16_t *src = polygons_get_indices(pa[l]);
        uint16_t *dst = polygons_get_indices(npa[l]);
        uint32_t to = 0, own = 0;
        for (uint32_t k = 0; k < nm; k++) {
            uint32_t pf = material_lod_first(ord[k], l), pc = material_lod_count(ord[k], l);
            memcpy(dst + to * 3, src + pf * 3, (size_t)pc * 3 * sizeof *dst);
            to += pc; own += pc;
            for (uint32_t i = 0; i < tn; i++)
                if (tri[i].l == l && tri[i].k == k) { memcpy(dst + to * 3, tri[i].i, 3 * sizeof *dst); to++; }
        }
        memcpy(dst + to * 3, src + own * 3, (size_t)(polygons_get_count(pa[l]) - own) * 3 * sizeof *dst);
    }
    if (r > 0) {   // the model onto them
        for (uint32_t f = 0; f < nf; f++) va[f] = nva;
        for (uint32_t l = 0; l < nl; l++) if (npa[l]) pa[l] = npa[l];
        uint32_t pto[16] = { 0 };
        for (uint32_t k = 0; k < nm; k++) {
            for (uint32_t l = 0; l < nl; l++) {
                uint32_t add = 0, pc = material_lod_count(ord[k], l);
                for (uint32_t i = 0; i < tn; i++) add += tri[i].l == l && tri[i].k == k;
                if (!pc && !add) continue;
                material_set_lod_first(ord[k], l, pto[l]);
                material_set_lod_count(ord[k], l, pc + add);
                pto[l] += pc + add;
            }
            material_set_vertex_first(ord[k], start[k]);
            material_set_vertex_count(ord[k], material_get_vertex_count(ord[k]) + nn[k]);
        }
        model_set_vertex_count(m, nv + total);
        if (npa[0]) model_set_polygon_count(m, polygons_get_count(npa[0]));
        w->va = nva;
        *made = total;
        os_atomic_inc(&g_wx_n);   // after the entry: the draws read up to the count
    } else if (w) {
        free(w->idx); free(w->pos); free(w->end);
    }
    for (uint32_t k = 0; k < nm; k++) free(nvx[k]);
    free(tri); free(cv);
    if (r > 0) *made |= loops << 16;   // (the log's: the cut's loops closed)
    return r;
}

// BENT OBJECTS (building_lean): an ambient object's or a resource site's model bent onto the ground where it is drawn (bl_bend below)
internal volatile LONG g_bl_n;
#ifdef _WIN32   // the retail display DLLs' draw hooked: Linux and macOS have no such DLLs (OpenEE64 draws itself)
internal ee_vertices *bl_bend(ee_model *m, int *decal);
internal void bl_unbend(ee_vertices *a);
internal int __thiscall ws_hook_draw0(ee_rasterizer *ras, void *m, uint32_t screen, float p3, int8_t p4) {
    int decal = g_in_rec ? g_in_rec->decal : 0;   // (render_units.c's record: its bent copy kept, bent here no more)
    ee_vertices *b = g_bl_n && !g_in_rec ? bl_bend(m, &decal) : NULL;
    g_sh_decal = decal;
    int r = g_ws_draw[0](ras, m, screen, p3, p4);
    g_sh_decal = 0;
    if (b) bl_unbend(b);
    return r;
}
internal int __thiscall ws_hook_draw1(ee_rasterizer *ras, void *m, uint32_t screen, float p3, int8_t p4) {
    int decal = g_in_rec ? g_in_rec->decal : 0;   // (render_units.c's record: its bent copy kept, bent here no more)
    ee_vertices *b = g_bl_n && !g_in_rec ? bl_bend(m, &decal) : NULL;
    g_sh_decal = decal;
    g_mo_off = b != NULL;   // its frame's vertices bent for this draw: copied, not the GPU's (render_morph.c)
    int r = g_ws_draw[1](ras, m, screen, p3, p4);
    g_mo_off = 0;
    g_sh_decal = 0;
    if (b) bl_unbend(b);
    return r;
}
// DrawModelHierarchy in each display DLL's vtable (at its load: they load after the mod, patch.c on_module_load)
internal void ws_display_loaded(int i, uintptr_t base) {
    void *f = (void *)GetProcAddress((HMODULE)base, "?DrawModelHierarchy@DX7Rasterizer@@MAEJPAVGEModel@@KM_N@Z");
    if (!f || g_ws_draw[i]) return;
    g_ws_draw[i] = (rasterizer_draw_model_hierarchy_fn)f;
    int n = replace_rdata_ptr((HMODULE)base, f, i ? (void *)ws_hook_draw1 : (void *)ws_hook_draw0);
    log_locked("# walls: bent objects - %s's model draw %s\n", i ? "DX7HRTnLDisplay.dll" : "DX7HRDisplay.dll", n == 1 ? "hooked" : n ? "hooked (more than once)" : "NOT hooked");
}
internal void ws_display_loaded0(uintptr_t base) { ws_display_loaded(0, base); }
internal void ws_display_loaded1(uintptr_t base) { ws_display_loaded(1, base); }
#endif

#define WS_LAID_MAX 512
internal ee_unit *g_ws_laid[WS_LAID_MAX];   // the pieces of the layout under way, fitted again at its last step
internal int g_ws_laid_n;

// the same owner's object on tile x, y, as wall_joins sees it (wj_at below): its kind, and a piece's axis
#define WJ_NONE 0
#define WJ_PIECE 1
#define WJ_POST 2
#define WJ_HUB 3   // a tower or a gate: a wall ends into it
#define WJ_JOG 4   // a piece of a jog (wj_jog): along neither the tiles nor their diagonal, it points at no tile
struct wj_at { int kind, sx, sy; ee_unit *u; };
internal const int k_wj_dir[8][2] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };
struct wj_jog_fit { float ox, oy, fx, fy, ea, eb; int diag, la, lb; };   // off its tile's middle, its facing, how far its ends reach on, a diagonal piece beside it, its links at its ends
internal struct wj_at wj_at(const ee_map *map, int x, int y, const ee_player *pl);
internal void wj_axis(const ee_unit *u, int *sx, int *sy);
internal int wj_jog_place(const ee_map *map, int x, int y, const ee_player *pl, struct wj_jog_fit *j);
internal void wj_upright_m(const ee_map *map, float *m, int tx, int ty, float fx, float fy);
internal int g_wj_on;
// a wall's placement preview on the tiles (THE PREVIEW below), which wj_at reads before the map - only while the thread
// that makes the preview is at it: the walls' state is the simulation's, the same on every PC, and never sees this
#define WJ_PV_MAX 1024
#define WJ_PV_SLOTS 4096    // the tiles' hash (a power of two)
struct wj_pv { int x, y; struct wj_at at; ee_ghost_unit *g; };
internal struct wj_pv g_wj_pv[WJ_PV_MAX];
internal int16_t g_wj_pv_slot[WJ_PV_SLOTS];   // an entry's index + 1, 0 none
internal int g_wj_pv_n;
internal DWORD g_wj_pv_thread;
internal const ee_player *g_wj_pv_pl;
internal volatile LONG g_ws_ed_seen;   // GetTickCount of the scenario editor's last frame, 0 none (below)
internal int g_ws_ed_base;   // the editor's walls looked at since it was entered (below)

// a wall's round post on tile x, y, of pl's - or with wall_joins a tower or a gate of pl's: a piece's end reaches into
// it. The layout's own pieces from its list - they come onto the map (the unit grid, a tile's objects) only after the
// layout, at the next step; an older wall's by the tile's objects
internal int ws_post_at(const ee_map *map, int x, int y, const ee_player *pl) {
    for (int i = 0; i < g_ws_laid_n; i++) {
        ee_unit *u = g_ws_laid[i];
        if (u && unit_get_x(u) == x && unit_get_y(u) == y && unit_get_anim(u) == WS_POST) return 1;
    }
    int k = wj_at(map, x, y, pl).kind;
    return k == WJ_POST || (g_wj_on && k == WJ_HUB);
}

// how far a plain piece on x, y reaches on past its span (d, half of it) towards its neighbour sx, sy: into a post, a
// tower or a gate; across a tower the wall goes on beyond, to the tower's middle, where the piece from the other side
// meets it - a wall laid across a tower narrower than itself (the Copper Age's, on four poles) had a gap there, the
// ends showing (the player, 2026-11-12: "the wall should stay closed here ignoring the tower"). A gate's beyond is
// its own next piece
// whether a wall from x, y may run into the hub (a tower, a gate) at x + dx, y + dy: a tower from any side, a gate only
// along its own line, at its ends - from aside a wall ran into its doors, the part that opens (the player, 2026-11-30:
// "the wall auto tile should not connect to the openable part of a gate")
internal int wj_hub_takes(const ee_map *map, int x, int y, int dx, int dy, const ee_player *pl) {
    struct wj_at h = wj_at(map, x + dx, y + dy, pl);
    if (h.kind != WJ_HUB || !h.u || !ut_role(unit_type_id(h.u), UTR_GATE)) return h.kind == WJ_HUB;
    int gx, gy;
    wj_axis(h.u, &gx, &gy);
    return (gx == dx && gy == dy) || (gx == -dx && gy == -dy);
}
internal float ws_end(const ee_map *map, int x, int y, int sx, int sy, const ee_player *pl, float d) {
    if (!ws_post_at(map, x + sx, y + sy, pl)) return 0;
    if (g_wj_on && wj_at(map, x + sx, y + sy, pl).kind == WJ_HUB && !wj_hub_takes(map, x, y, sx, sy, pl)) return 0;
    if (g_wj_on && wj_at(map, x + sx, y + sy, pl).kind == WJ_HUB) {
        int k = wj_at(map, x + 2 * sx, y + 2 * sy, pl).kind;
        if (k == WJ_PIECE || k == WJ_POST || k == WJ_JOG) return d;
    }
    return WS_INTO_POST;
}

// END CUTS: a piece's matrix stretches and shears it, but its two ends stay parallel - a piece between two others at
// different angles (a jog between a straight and a diagonal piece, a straight one beside a jog) met one of them and stood
// out past or short of the other, every join a compromise (the overshoot of a jog's end, its ends along one neighbour's)
// that showed somewhere (the player, 2026-11-13: "you need to fit both end independently to math the wall on its ends
// right?"). So each end of a piece is cut on its own: on the mitre with the piece running on from it - the line through
// the point both their axes end at, halfway between their directions, where the faces of both meet edge to edge whatever
// the angle; square where it meets nothing, a post, a tower. The fit keeps the cuts by tile (a local shear of each end:
// its local y moves by its local x times ca at its low end, cb at its high one, in between along y), and the model is
// bent by them where it is drawn, as the objects on the ground are (BENT OBJECTS below: the game's draw, render_units.c's
// copy kept). The placement preview's in a table of its own, for the ghosts' draws a moment (the game's draw only).
// g_wc_gen counts the changes: the copies kept are made again.
#define WC_SLOTS 65536      // the pieces' (a power of two; at most half full - more are drawn uncut)
#define WC_PV_SLOTS 4096    // the preview's
#define WC_PV_MS 500        // the preview's cuts are looked at this long after the ghosts' last fit
struct wc_cut { int key; float px, py, ylo, yhi, ca, cb, s, off; int ext; };   // key: its tile (y * 65536 + x) + 1, 0 none; its place (the matrix's); s, off, ext: HALVES (its length over its span, its low end's place, the ends that reach in: 1 low, 2 high)
internal struct wc_cut g_wc[WC_SLOTS], g_wc_pv[WC_PV_SLOTS];
internal int g_wc_n;
internal volatile LONG g_wc_gen;
internal volatile DWORD g_wc_pv_at;
internal int wj_jog(const ee_map *map, int x, int y, const ee_player *pl, int *a, int *b);
internal void wj_chord(int *a, int *b, float *fx, float *fy);

internal struct wc_cut *wc_slot(struct wc_cut *t, unsigned slots, int key, int add) {
    for (unsigned h = ((unsigned)key * 2654435761u) & (slots - 1), i = 0; i < slots; i++, h = (h + 1) & (slots - 1)) {
        if (t[h].key == key) return &t[h];
        if (!t[h].key) return add ? &t[h] : NULL;
    }
    return NULL;
}
// a piece's cuts kept (ghost: the preview's); the copies kept are made again when they changed
internal void wc_put(int ghost, int tx, int ty, const struct wc_cut *c) {
    int key = (ty * 65536 + tx) + 1;
    if (ghost) {
        struct wc_cut *e = wc_slot(g_wc_pv, WC_PV_SLOTS, key, 1);
        if (e) { *e = *c; e->key = key; }
        return;
    }
    struct wc_cut *e = wc_slot(g_wc, WC_SLOTS, key, 0);
    if (!e) {
        if (g_wc_n >= WC_SLOTS / 2 || (!c->ca && !c->cb && !c->ext)) return;   // (nothing to cut or reach: no entry needed)
        e = wc_slot(g_wc, WC_SLOTS, key, 1);
        if (!e) return;
        g_wc_n++;
    } else if (e->px == c->px && e->py == c->py && e->ylo == c->ylo && e->yhi == c->yhi && e->ca == c->ca && e->cb == c->cb &&
               e->s == c->s && e->off == c->off && e->ext == c->ext) return;
    *e = *c;
    e->key = key;
    os_atomic_inc(&g_wc_gen);   // after the entry: a copy made with a half-written one is made again
}
// the cuts of the piece drawn at transformation t (its place within a hundredth of a tile); preview: the ghosts' first
internal int wc_find(const float *t, int preview, struct wc_cut *out) {
    int tx = (int)floorf(t[3]), ty = (int)floorf(t[7]), key = (ty * 65536 + tx) + 1;
    for (int pass = preview && os_ticks() - g_wc_pv_at < WC_PV_MS ? 0 : 1; pass < 2; pass++) {
        const struct wc_cut *e = pass ? wc_slot(g_wc, WC_SLOTS, key, 0) : wc_slot(g_wc_pv, WC_PV_SLOTS, key, 0);
        if (!e) continue;
        *out = *e;
        if (out->key == key && fabsf(out->px - t[3]) < 0.01f && fabsf(out->py - t[7]) < 0.01f) return out->ca != 0 || out->cb != 0 || out->ext;
    }
    return 0;
}
// the axis (a unit vector) of the piece a step dx, dy from x, y when it runs on from x, y's end there: a plain piece
// along that step, a jog linked back to x, y; 0 for anything else (a post, a tower, nothing, a wall's side: a square end)
internal int wc_next(const ee_map *map, int x, int y, int dx, int dy, const ee_player *pl, float *gx, float *gy) {
    int nx = x + dx, ny = y + dy, a, b;
    struct wj_at nb = wj_at(map, nx, ny, pl);
    if (nb.kind == WJ_PIECE && ((nb.sx == dx && nb.sy == dy) || (nb.sx == -dx && nb.sy == -dy))) {
        float l = 1.0f / sqrtf((float)(dx * dx + dy * dy));
        *gx = (float)dx * l; *gy = (float)dy * l;
        return 1;
    }
    if (nb.kind != WJ_JOG || !wj_jog(map, nx, ny, pl, &a, &b)) return 0;
    if (!((k_wj_dir[a][0] == -dx && k_wj_dir[a][1] == -dy) || (k_wj_dir[b][0] == -dx && k_wj_dir[b][1] == -dy))) return 0;
    wj_chord(&a, &b, gx, gy);
    return 1;
}
// the cut of an end on the mitre with the next piece's axis g: the local y per local x - f the piece's axis, (wx, wy)
// its local x axis's direction (square to f), w that axis's length, k its local y's
internal float wc_mitre(float fx, float fy, float gx, float gy, float wx, float wy, float w, float k) {
    if (fx * gx + fy * gy < 0) { gx = -gx; gy = -gy; }
    float mx = fx + gx, my = fy + gy, fm = fx * mx + fy * my;
    if (fm < 0.1f || k < 1e-3f) return 0;   // (a wall turning back on itself)
    return -(wx * mx + wy * my) / fm * w / k;
}

// what the fit needs of a piece: a unit's on the map, a placement ghost's (THE PREVIEW below)
struct ws_piece { int tx, ty, anim, type; float scale; ee_player *pl; ee_dmg_model *gfx; int ghost; };
internal int ws_plain_anim(int anim) { return anim == WS_SLOPE ? WS_STRAIGHT : anim == WS_SLOPE_DIAG ? WS_DIAG : anim; }

// one piece (anim a plain one's) onto the ground: its matrix m (3 x 4, by row); 0 when its ground is off the map
internal int ws_fit_piece(const struct ws_piece *p, float *m) {
    ee_map *map = game_map();
    if (!map) return 0;
    int anim = p->anim, tx = p->tx, ty = p->ty;
    // the middle of its tile, not the matrix's: a piece's matrix is moved below, a fit again gives the same
    float px = (float)tx + 0.5f, py = (float)ty + 0.5f;
    ee_model *mdl = ws_model(p->gfx, anim);
    if (anim == WS_POST) {
        float mid = ground_at(map, px, py);
        if (mid != mid) { g_ws_skipped++; return 0; }
        // a piece the game made a post (a wall laid onto its side) keeps what it stood with: a jog's place off its tile's
        // middle and its stretch, and this fit only sets the height - a post drawn long and slanted (the player, 2026-11-08:
        // "i have the stretched connector again")
        float ly = sqrtf(m[1] * m[1] + m[5] * m[5]);
        float lx = sqrtf(m[0] * m[0] + m[4] * m[4]);
        if (fabsf(m[3] - px) > 0.001f || fabsf(m[7] - py) > 0.001f || fabsf(lx - ly) > 0.001f) wj_upright_m(map, m, tx, ty, 0, 1);
        // its scale from its turn (x, y), so fitting it again gives the same; its skirt down to its lower corners
        float s = sqrtf(m[0] * m[0] + m[4] * m[4]);
        m[8] = 0;
        m[9] = 0;
        m[10] = s;
        m[11] = mid;
        g_ws_posts++;
        return 1;
    }
    // its length: the local y axis, its turn (x, y; the local x axis keeps its scale, 1 for walls); its ends half a
    // tile out along it - an edge's middle (straight) or a corner (diagonal), where the ground's corners are exact
    // Its scale the unit's own (1 normally), not the matrix's: that holds the last fit's WS_OVERLAP, and read back each
    // fit grew a Copper or barbed wire piece by it again - a wall laid on beside it fitted it once more, and it rose
    // into a tower of stone (the player, 2026-11-05: "wall grows infinitely when i continue to place a wall segment
    // into or beside it")
    float fx = m[1], fy = m[5], f = sqrtf(fx * fx + fy * fy);
    float len = p->scale;
    if (!(len > 0.01f && len < 100)) len = sqrtf(m[0] * m[0] + m[4] * m[4]);
    if (f < 0.01f || len < 0.01f) { g_ws_skipped++; return 0; }
    fx /= f; fy /= f;
    // a straight piece of a jog from the middle of one link to the middle of the next, off its tile's middle; one that
    // no longer is (its neighbours not on the map yet, wall_joins off) back along the tiles
    struct wj_jog_fit jf;
    int straight = anim == WS_STRAIGHT, jog = g_wj_on && straight && wj_jog_place(map, tx, ty, p->pl, &jf);
    if (jog) { px += jf.ox; py += jf.oy; fx = jf.fx; fy = jf.fy; }
    else if (straight && fabsf(fx) > 0.3f && fabsf(fy) > 0.3f) {
        if (fabsf(fx) > fabsf(fy)) { fx = fx > 0 ? 1.0f : -1.0f; fy = 0; }
        else { fy = fy > 0 ? 1.0f : -1.0f; fx = 0; }
    }
    float d = jog ? WS_JOG_HALF : 0.5f * (fabsf(fx) + fabsf(fy));
    float ax = px - d * fx, ay = py - d * fy, bx = px + d * fx, by = py + d * fy;
    float ha = ground_at(map, ax, ay), hb = ground_at(map, bx, by);
    if (ha != ha || hb != hb) { g_ws_skipped++; return 0; }
    // its mesh (the model's first frame, its y from ylo to yhi - each era's its own length, 1.00 .. 1.71, and off its
    // middle by up to 0.025) stretched onto its tile's span exactly: the meshes were made longer than the spacing, and
    // neighbours overlapped - the faces flickered and, leaning apart, stuck out at every bend. Into a post at an end
    // (it hides it; a diagonal piece's end at the corner would stop short of one)
    ee_box *box = mdl && model_get_frames(mdl) ? model_get_boxes(mdl) : NULL;
    float ylo = box ? box_get_min(box).y : -d, yhi = box ? box_get_max(box).y : d;
    if (yhi - ylo < 0.1f) { ylo = -d; yhi = d; g_ws_no_model++; }
    // drawn at their own length (only into a post longer): the Copper Age wall's stone is the span, its boards and flags
    // on top reach beyond it - shrunk to the span a seam opened at every join (the player, 2026-11-03: "the straight
    // copper age wall has a tiny gap"; its mesh 1.064, the others' 1.000 .. 1.044) - and barbed wire's coils are made
    // to overlap ("barbed wire is a bit of an edge case, it should not be shortened")
    // Their neighbours overlap then, the faces of the overlap in one plane - they flickered, as in the game (the
    // player, 2026-11-04: "z fighting betwen wall pieces (was also an issue in the base game)"): every other piece
    // along the run (by its tile across the run's direction) WS_OVERLAP thicker and taller, its faces off its
    // neighbours'
    float grow = 1, across = 0;
    int type = p->type;
    if (UT_IN(type, UT_B_WALL_COPPER, UT_B_BARBED_WIRE)) {
        float mid = (ylo + yhi) * 0.5f, own = jog ? 0.5f : d;   // a jog's the plain piece's, drawn longer: no seam
        ylo = mid - own; yhi = mid + own;
        if ((fabsf(fx) >= fabsf(fy) ? tx : ty) & 1) grow = 1 + WS_OVERLAP;
    }
    // barbed wire leans across the slope too (its local x, sheared: the stakes stay upright), its feet on the ground on
    // both sides - it has no skirt below it (the player, 2026-11-05: "the aa guns have a feature to be rotated towards
    // the ground, might be useful here?"; the game's turn of the whole model would lean the stakes off the vertical).
    // A wall's foot side to side is its skirt's
    if (type == UT(B_BARBED_WIRE)) {
        float hl = ground_at(map, px + WS_ACROSS * fy, py - WS_ACROSS * fx), hr = ground_at(map, px - WS_ACROSS * fy, py + WS_ACROSS * fx);
        if (hl == hl && hr == hr) across = (hl - hr) / (2 * WS_ACROSS);
    }
    int sx = fx > 0.3f ? 1 : fx < -0.3f ? -1 : 0, sy = fy > 0.3f ? 1 : fy < -0.3f ? -1 : 0;
    ee_player *pl = p->pl;
    float ea = jog ? jf.ea : ws_end(map, tx, ty, -sx, -sy, pl, d), eb = jog ? jf.eb : ws_end(map, tx, ty, sx, sy, pl, d);
    float k = (2 * d + ea + eb) / (yhi - ylo), c = -d - ea - k * ylo, slope = (hb - ha) / (2 * d);   // its y -> k y + c along f
    float wx = fy, wy = -fx;   // its local x axis: square to it (its ends are cut, END CUTS)
    // a jog is the straight model; beside a diagonal piece as wide and as high as that one's model, another size (concrete:
    // straight 0.44 wide and 1.05 high, diagonal 0.48 and 1.02), they stepped at the join (the player, 2026-11-08: "the 1:2
    // wall is a bit too narrow and too high"). Between straight pieces exactly their width, for their ends to meet: wider, a
    // crack stood at the join, down the middle of a laser wall's post (the player, 2026-11-09: "still a few places that
    // dont connect nicely")
    float wide = 1, tall = 1;
    if (jog && jf.diag && box) {
        ee_model *dm = ws_model(p->gfx, WS_DIAG);
        ee_box *db = dm && model_get_frames(dm) ? model_get_boxes(dm) : NULL;
        float sw = box_get_max(box).x - box_get_min(box).x, sz = box_get_max(box).z;
        if (db && sw > 0.01f && sz > 0.01f) { wide = (box_get_max(db).x - box_get_min(db).x) / sw; tall = box_get_max(db).z / sz; }
    }
    const float fit[12] = {
        wx * len * grow * wide,  fx * k,    0, px + fx * c,
        wy * len * grow * wide,  fy * k,    0, py + fy * c,
        across * len * grow, slope * k, len * grow * tall, (ha + hb) * 0.5f + slope * c,
    };
    memcpy(m, fit, sizeof fit);
    // its ends cut on the mitres with the pieces running on from them (END CUTS): a jog's at its links, a plain piece's
    // along its axis - none past a post or a tower it reaches into
    float w = len * grow * wide, gx, gy;
    // HALVES: an end that reaches on (into a post, a tower, a gate) draws the model's half there instead of the stretch -
    // the piece at its own length over its span (s of the matrix's), its low end at off
    struct wc_cut cut = { 0, fit[3], fit[7], ylo, yhi, 0, 0, 2 * d / (2 * d + ea + eb), ea / k, (ea > 0) | (eb > 0) << 1 };
    int la = jog ? jf.la : -1, lb = jog ? jf.lb : -1;
    if (!ea && wc_next(map, tx, ty, jog ? k_wj_dir[la][0] : -sx, jog ? k_wj_dir[la][1] : -sy, pl, &gx, &gy)) cut.ca = wc_mitre(fx, fy, gx, gy, wx, wy, w, k);
    if (!eb && wc_next(map, tx, ty, jog ? k_wj_dir[lb][0] : sx, jog ? k_wj_dir[lb][1] : sy, pl, &gx, &gy)) cut.cb = wc_mitre(fx, fy, gx, gy, wx, wy, w, k);
    if (g_wj_on) wc_put(p->ghost, tx, ty, &cut);
    g_ws_pieces++;
    return 1;
}

// one piece of the map onto the ground; 0 when it isn't a piece of the layout's or its ground is off the map
internal int ws_fit(ee_unit *u) {
    if (!game_map() || !u) return 0;
    int anim = unit_get_anim(u), plain = ws_plain_anim(anim);
    if (plain != anim) { unit_start_anim(u, plain, -1, 0); g_ws_unsloped++; }
    else if (anim != WS_STRAIGHT && anim != WS_DIAG && anim != WS_POST) return 0;
    ee_unit_stats *st = unit_get_stats(u);
    const struct ws_piece p = { unit_get_x(u), unit_get_y(u), plain, unit_type_id(u), unit_get_scale(u), unit_get_owner(u), st ? unit_stats_get_gfx(st) : NULL, 0 };
    float m[12];
    for (int i = 0; i < 12; i++) m[i] = unit_get_matrix(u, i);
    if (!ws_fit_piece(&p, m)) return 0;
    for (int i = 0; i < 12; i++) unit_set_matrix(u, i, m[i]);
    return 1;
}

// WALL JOINS (`wall_joins`, with improved_walls): which tile of a wall is a round post. The layout makes one at each end
// of the stretch it lays, where the stretch turns, and (its sloped pieces) where the ground steps 0.4 or more; its
// last step (wall_joints) one of every piece with more than two of the owner's walls or towers among its 8
// neighbours. So a wall drawn on from the end of another has two posts side by side, one drawn up to another's side
// or across it three or four in a cluster (the diagonal neighbours of the joint count), and a post stands between a
// wall and the tower or gate it runs into (the player, 2026-11-03: "the round connectors appearing in many places they
// aren't supposed to ... walls should properly connect to gates and towers"). Decided when walls are built, as the
// game decides its posts (the player: "a runtime check every few seconds seems overkill for something that should be
// set at build time" - and the gaps of a destroyed wall stay open): a layout (at wall_joints), a gate (build_gate's
// conversions) and a tower placed note the tiles they touched, and at the end of the next step - their new pieces are on the map then -
// each wall tile there is looked at by its neighbours: a piece points at the two tiles along its axis; a post becomes
// a piece where two pieces point at it from either side (a post in a straight run), or one does and the tile on the
// other side holds a wall, a tower or a gate (a wall's end against another's post or side, a tower, a gate: it
// reaches into it); a piece becomes a post where a piece points at it from aside (a wall ending on its side: the
// joint); a post no piece points at becomes a piece where posts stand on both sides of it along one line (a run the
// game cut into posts beside a tower), else, with no post beside it, where one joint, tower or gate is beside it with
// nothing on its other side: a stub into it. A tower beside a straight wall changes nothing: it points at no tile.
// From the tiles alone, so every PC comes to the same (the walls' state - anims and matrices - is saved);
// the pieces there fitted again, a piece's end into a tower or a gate as into a post. A loaded game's walls are
// looked at once, at its first step (wall_start_fit).
// JOGS: a wall drawn at any other angle than along the tiles or their diagonal steps aside now and then - the layout
// lays it as straight stretches with a post at each end, so where it stepped two round posts touched with a gap between
// them, and at 1:2, the steps every other tile, it was nothing but posts in two rows (the player, 2026-11-08: "is it
// possible to add a connector for round pieces that touch like this? and id also like to handle 1:2 wall if possible").
// A tile holds one object, so a connector is one of the two: both tiles of a step draw the plain straight piece, each
// from the middle of its link to the tile behind to the middle of its link to the tile ahead. Those two lines are one, at
// 1:2 to the tiles, and a whole 1:2 wall is a single straight line through its links' middles. Which tiles do is told by
// the tiles alone: a tile with two neighbours and a 45 degree bend between them, beside another such tile where the wall
// bends back (a sideways step, its two bends opposite) or, over a diagonal link, bends on the same way (a corner of two
// posts, drawn round), or beside a post that stays one over a diagonal link - a junction or a wall's end: the two posts
// would touch with a gap, so the bend draws the piece into it (the player, 2026-11-08: "it's the touching connector pieces
// again"). One bend alone is the wall's corner and keeps its post. A jog is sheared across its length: its
// ends lie along the end of the plain piece it runs on from and meet it corner to corner - square to itself, it stuck
// out past that piece on one side of the bend (the player, 2026-11-08: "can you smoothen that edge when it joins with
// the normal wall again?").
#define WJ_EV_MAX 64       // areas noted, waiting for the next step's end
#define WJ_MARGIN 2         // tiles around what a layout or a gate touched
#define WJ_ROUNDS 4         // looks: a post turned a piece makes the side it reaches a post at the next
#define WJ_MAX 16384        // wall pieces looked at together

struct wj_ev { int x0, y0, x1, y1; uint32_t t; };
internal struct wj_ev g_wj_ev[WJ_EV_MAX];
internal int g_wj_ev_n;
internal unsigned g_wj_to_piece, g_wj_to_post, g_wj_gates;
internal ee_unit *g_wj_units[WJ_MAX];
internal struct wj_at g_wj_want[WJ_MAX];


internal int wj_alive(ee_unit *o) {   // a site laid out has no hit points yet; a finished piece without is collapsing
    ee_unit *bs = unit_get_physics(o);
    return unit_alive(o) || (bs && !unit_is_built(o));
}
internal int wj_piece_anim(int anim) { return anim == WS_STRAIGHT || anim == WS_DIAG || anim == WS_SLOPE || anim == WS_SLOPE_DIAG; }

// a piece's axis, a step between tiles: its facing (the local y axis), straight along x or y, diagonal both
internal void wj_axis_of(float fx, float fy, int *sx, int *sy) {
    float f = sqrtf(fx * fx + fy * fy);
    if (f > 0.01f) { fx /= f; fy /= f; }
    *sx = fx > 0.3f ? 1 : fx < -0.3f ? -1 : 0;
    *sy = fy > 0.3f ? 1 : fy < -0.3f ? -1 : 0;
}
internal void wj_axis(const ee_unit *u, int *sx, int *sy) { wj_axis_of(unit_get_matrix(u, 1), unit_get_matrix(u, 5), sx, sy); }

// the preview's entry for tile x, y, NULL none
internal struct wj_pv *wj_pv_find(int x, int y) {
    for (unsigned h = ((unsigned)x * 73u + (unsigned)y * 179u) & (WJ_PV_SLOTS - 1); g_wj_pv_slot[h]; h = (h + 1) & (WJ_PV_SLOTS - 1)) {
        struct wj_pv *p = &g_wj_pv[g_wj_pv_slot[h] - 1];
        if (p->x == x && p->y == y) return p;
    }
    return NULL;
}

// the tile's objects (a building on every tile it covers), pl's: its wall's piece or post, else its tower or gate
internal struct wj_at wj_at(const ee_map *map, int x, int y, const ee_player *pl) {
    struct wj_at a = { WJ_NONE, 0, 0, NULL };
    if (g_wj_pv_n && pl == g_wj_pv_pl && os_thread_id() == g_wj_pv_thread) {
        const struct wj_pv *p = wj_pv_find(x, y);
        if (p) return p->at;
    }
    int n = map ? (int)map_get_size(map) : 0;
    ee_tile *tile = x >= 0 && y >= 0 && x < n && y < n ? map_tile_of(map, x, y) : NULL;
    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
        if (!td || unit_get_owner(o) != pl || !wj_alive(o)) continue;
        int t = unit_type_get_id(td), anim = unit_get_anim(o);
        if (ut_role(t, UTR_GATE) || ut_role(t, UTR_TOWER)) { a.kind = WJ_HUB; a.u = o; continue; }
        if (!is_wall(t)) continue;
        if (anim == WS_POST) { a.kind = WJ_POST; a.u = o; return a; }
        if (wj_piece_anim(anim)) {
            a.kind = WJ_PIECE; a.u = o; wj_axis(o, &a.sx, &a.sy);
            if (anim == WS_STRAIGHT && a.sx && a.sy) { a.kind = WJ_JOG; a.sx = a.sy = 0; }   // only a jog is slanted
            return a;
        }
    }
    return a;
}

// the neighbours (of any kind) among the 8 around x, y: how many, the first two's directions. A piece over a diagonal
// link that is beside a post, a tower or a gate beside x, y too is left out: another wall running into the same post,
// touching this one only across the post's corner (over a straight link it can be this wall's own corner). Counted, a wall bending into a corner post had three neighbours at the post and was no jog
// there - a straight piece pointing into the post, the jog before it running into its side and showing its end (the
// player, 2026-11-12: "the pices next to a connector still bug out")
internal int wj_links(const ee_map *map, int x, int y, const ee_player *pl, int *a, int *b) {
    struct wj_at nb[8];
    for (int k = 0; k < 8; k++) nb[k] = wj_at(map, x + k_wj_dir[k][0], y + k_wj_dir[k][1], pl);
    int n = 0;
    for (int k = 0; k < 8; k++) {
        if (nb[k].kind == WJ_NONE) continue;
        int other = 0;
        for (int j = 0; j < 8 && !other && (k & 1) && nb[k].kind != WJ_POST && nb[k].kind != WJ_HUB; j++)
            other = (nb[j].kind == WJ_POST || nb[j].kind == WJ_HUB) && abs(k_wj_dir[j][0] - k_wj_dir[k][0]) <= 1 &&
                    abs(k_wj_dir[j][1] - k_wj_dir[k][1]) <= 1;
        if (other) continue;
        if (n == 0) *a = k; else if (n == 1) *b = k;
        n++;
    }
    return n;
}

// whether x, y is a tile of a jog (JOGS above), its two links in a, b (the 8 directions' numbers)
internal int wj_jog(const ee_map *map, int x, int y, const ee_player *pl, int *a, int *b) {
    if (wj_links(map, x, y, pl, a, b) != 2) return 0;
    int gap = (*a - *b) & 7;
    if (gap != 3 && gap != 5) return 0;
    for (int side = 0; side < 2; side++) {
        int to = side ? *b : *a, from = side ? *a : *b, in = (from + 4) & 7;   // the wall comes along in, goes on along to
        int nx = x + k_wj_dir[to][0], ny = y + k_wj_dir[to][1], na = 0, nb = 0;
        if (wj_at(map, nx, ny, pl).kind == WJ_HUB) continue;
        int links = wj_links(map, nx, ny, pl, &na, &nb);
        if (links != 2) {   // a junction or a wall's end, a post for good, touching over a diagonal link: this tile runs into it
            if (to & 1) return 1;
            continue;
        }
        int out = na == ((to + 4) & 7) ? nb : na, turn = (to - in) & 7, next = (out - to) & 7;   // 1 or 7: 45 degrees
        if (next != 1 && next != 7) continue;
        if (next != turn || (to & 1)) return 1;
    }
    return 0;
}

// a jog's facing from its link b to its link a, one way for every piece of it (y growing): a, b swapped to match
internal void wj_chord(int *a, int *b, float *fx, float *fy) {
    int cx = k_wj_dir[*a][0] - k_wj_dir[*b][0], cy = k_wj_dir[*a][1] - k_wj_dir[*b][1];
    if (cy < 0) { int t = *a; *a = *b; *b = t; cx = -cx; cy = -cy; }
    float l = 1.0f / sqrtf((float)(cx * cx + cy * cy));
    *fx = (float)cx * l; *fy = (float)cy * l;
}

// whether the tile along link m from x, y holds a plain piece running along that link
internal int wj_along(const ee_map *map, int x, int y, int m, const ee_player *pl) {
    struct wj_at nb = wj_at(map, x + k_wj_dir[m][0], y + k_wj_dir[m][1], pl);
    return nb.kind == WJ_PIECE && ((nb.sx == k_wj_dir[m][0] && nb.sy == k_wj_dir[m][1]) || (nb.sx == -k_wj_dir[m][0] && nb.sy == -k_wj_dir[m][1]));
}

// how far a jog's end along link m goes on: into a post or a tower; else not at all - it meets its neighbour there, the
// end cut on the mitre with it (END CUTS below)
internal float wj_jog_end(const ee_map *map, int x, int y, int m, const ee_player *pl) {
    return ws_post_at(map, x + k_wj_dir[m][0], y + k_wj_dir[m][1], pl) ? WS_INTO_POST : 0;
}

// where the piece of a jog on x, y stands (ws_fit); 0 when x, y is none
internal int wj_jog_place(const ee_map *map, int x, int y, const ee_player *pl, struct wj_jog_fit *j) {
    int a, b;
    if (!wj_jog(map, x, y, pl, &a, &b)) return 0;
    wj_chord(&a, &b, &j->fx, &j->fy);
    j->ox = (float)(k_wj_dir[a][0] + k_wj_dir[b][0]) * 0.25f;
    j->oy = (float)(k_wj_dir[a][1] + k_wj_dir[b][1]) * 0.25f;
    j->diag = wj_along(map, x, y, a & 1 ? a : b, pl);   // a plain diagonal piece runs on from it
    j->la = b; j->lb = a;
    j->ea = wj_jog_end(map, x, y, b, pl);
    j->eb = wj_jog_end(map, x, y, a, pl);
    return 1;
}

// whether a piece of pl's among the 8 around x, y points at it
internal int wj_pointed(const ee_map *map, int x, int y, const ee_player *pl) {
    for (int k = 0; k < 8; k++) {
        int dx = k_wj_dir[k][0], dy = k_wj_dir[k][1];
        struct wj_at nb = wj_at(map, x + dx, y + dy, pl);
        if (nb.kind == WJ_PIECE && ((nb.sx == dx && nb.sy == dy) || (nb.sx == -dx && nb.sy == -dy))) return 1;
    }
    return 0;
}

// what wall tile x, y (now self) should be by its 8 neighbours
internal struct wj_at wj_want(const ee_map *map, int x, int y, struct wj_at self, const ee_player *pl) {
    const int (*dir)[2] = k_wj_dir;
    int pt[8], np = 0;   // the neighbours whose axis points at x, y
    for (int k = 0; k < 8; k++) {
        struct wj_at nb = wj_at(map, x + dir[k][0], y + dir[k][1], pl);
        if (nb.kind == WJ_PIECE && ((nb.sx == dir[k][0] && nb.sy == dir[k][1]) || (nb.sx == -dir[k][0] && nb.sy == -dir[k][1])))
            pt[np++] = k;
    }
    struct wj_at w = self;
    int ja, jb;
    if (wj_jog(map, x, y, pl, &ja, &jb)) { w.kind = WJ_JOG; w.sx = w.sy = 0; return w; }
    if (self.kind == WJ_JOG) { w.kind = WJ_POST; return w; }   // its neighbours changed: a bend, or a wall's end
    if (self.kind == WJ_PIECE) {   // pointed at from aside: the joint
        for (int i = 0; i < np; i++) {
            int dx = dir[pt[i]][0], dy = dir[pt[i]][1];
            if (!((dx == self.sx && dy == self.sy) || (dx == -self.sx && dy == -self.sy))) { w.kind = WJ_POST; return w; }
        }
        return w;
    }
    // a post: the new piece along the pointing one's axis, turned as it is
    int k = pt[0];
    if (np == 2 ? pt[1] - pt[0] == 4 : np == 1 && wj_at(map, x - dir[k][0], y - dir[k][1], pl).kind != WJ_NONE) {
        struct wj_at nb = wj_at(map, x + dir[k][0], y + dir[k][1], pl);
        w.kind = WJ_PIECE; w.sx = nb.sx; w.sy = nb.sy;
    }
    if (np) return w;
    // none points at it, posts on both sides along one line: a run the game cut into posts - its wall_joints counts
    // a tower among a piece's neighbours, so a wall laid past a tower (a wall manager lays its whole wall again to
    // mend it) got posts all along beside it. One side may be a tower or a gate's end the line runs into: a short
    // stretch laid on from a gate (two tiles: the game's post at each end) kept its tile beside the gate a post (the
    // player, 2026-12-05: "why isnt the wall piece betwen end piece and gate a normal wall?")
    struct wj_at nb[8];
    for (int j = 0; j < 8; j++) nb[j] = wj_at(map, x + dir[j][0], y + dir[j][1], pl);
    int line = -1, nl = 0, posts = 0;
    for (int j = 0; j < 8; j++) {
        posts += nb[j].kind == WJ_POST;
        if (j >= 4) continue;
        int pa = nb[j].kind == WJ_POST || nb[j].kind == WJ_JOG, pb = nb[j + 4].kind == WJ_POST || nb[j + 4].kind == WJ_JOG;
        int ha = !pa && wj_hub_takes(map, x, y, dir[j][0], dir[j][1], pl), hb = !pb && wj_hub_takes(map, x, y, dir[j + 4][0], dir[j + 4][1], pl);
        if ((pa && pb) || (pa && hb) || (ha && pb)) { line = j; nl++; }
    }
    if (nl == 1) { w.kind = WJ_PIECE; w.sx = dir[line][0]; w.sy = dir[line][1]; return w; }
    // no post beside it but one joint (a post pieces point at), or a tower or a gate, with nothing on its other side: a
    // stub into it - a wall's first tile beside a gate, a post the game made at a gap beside a joint. Never with
    // posts about it: which way the wall runs there is the line's
    int cand = -1, nc = 0;
    for (int j = 0; j < 8; j++)
        if (((nb[j].kind == WJ_HUB && wj_hub_takes(map, x, y, dir[j][0], dir[j][1], pl)) || (nb[j].kind == WJ_POST && wj_pointed(map, x + dir[j][0], y + dir[j][1], pl))) &&
            nb[(j + 4) % 8].kind == WJ_NONE) { cand = j; nc++; }
    if (nc == 1 && posts <= (nb[cand].kind == WJ_POST)) { w.kind = WJ_PIECE; w.sx = dir[cand][0]; w.sy = dir[cand][1]; }
    return w;
}

// a matrix upright on tile tx, ty as the layout leaves a piece: facing fx, fy (a unit vector), on its tile's corner x, y
internal void wj_upright_m(const ee_map *map, float *m, int tx, int ty, float fx, float fy) {
    float z = ground_corner(map, tx, ty);
    const float up[12] = { fy, fx, 0, (float)tx + 0.5f,  -fx, fy, 0, (float)ty + 0.5f,  0, 0, 1, z == z ? z : m[11] };
    memcpy(m, up, sizeof up);
}
internal void wj_upright(const ee_map *map, ee_unit *u, float fx, float fy) {
    float m[12];
    for (int i = 0; i < 12; i++) m[i] = unit_get_matrix(u, i);
    wj_upright_m(map, m, unit_get_x(u), unit_get_y(u), fx, fy);
    for (int i = 0; i < 12; i++) unit_set_matrix(u, i, m[i]);
}

// the piece on tile x, y turned into w: a piece along sx, sy, a post or a jog - matrix m upright (the fit after puts it
// onto the ground), its animation returned
internal int wj_turned(const ee_map *map, int x, int y, const ee_player *pl, struct wj_at w, float *m) {
    float l = w.sx && w.sy ? sqrtf(0.5f) : 1.0f;
    int a, b;
    float jx = 0, jy = 1;
    if (w.kind == WJ_JOG && wj_jog(map, x, y, pl, &a, &b)) wj_chord(&a, &b, &jx, &jy);
    if (w.kind == WJ_PIECE) wj_upright_m(map, m, x, y, (float)w.sx * l, (float)w.sy * l);
    else wj_upright_m(map, m, x, y, jx, jy);
    return w.kind == WJ_POST ? WS_POST : w.sx && w.sy ? WS_DIAG : WS_STRAIGHT;
}
internal void wj_turn(const ee_map *map, ee_unit *u, struct wj_at w) {
    float m[12];
    for (int i = 0; i < 12; i++) m[i] = unit_get_matrix(u, i);
    unit_start_anim(u, wj_turned(map, unit_get_x(u), unit_get_y(u), unit_get_owner(u), w, m), -1, 0);
    for (int i = 0; i < 12; i++) unit_set_matrix(u, i, m[i]);
    if (w.kind == WJ_POST) g_wj_to_post++; else g_wj_to_piece++;
}

// a fitted matrix (stretched, sheared, taller) put back upright - a piece about to become a gate's, a gate's unit of a
// game saved before gates were (the gate's middle three kept the fitted piece's: a diagonal one drawn at 0.63 of its
// length, sheared)
internal int wj_unfit(const ee_map *map, ee_unit *u) {
    float fx = unit_get_matrix(u, 1), fy = unit_get_matrix(u, 5), f = sqrtf(fx * fx + fy * fy);
    if (f < 0.01f || (fabsf(f - 1) < 0.001f && unit_get_matrix(u, 8) == 0 && unit_get_matrix(u, 9) == 0 && fabsf(unit_get_matrix(u, 10) - 1) < 0.001f)) return 0;
    wj_upright(map, u, fx / f, fy / f);
    return 1;
}

// the wall tiles in x0, y0 .. x1, y1 (all < 0: every wall) looked at, then fitted; what: for the log
internal void wj_area(int x0, int y0, int x1, int y1, const char *what) {
    ee_map *map = game_map();
    if (!map) return;
    int n = 0, all = x0 < 0 && y0 < 0 && x1 < 0 && y1 < 0;
    unsigned piece0 = g_wj_to_piece, post0 = g_wj_to_post, gates0 = g_wj_gates;
    struct grid_it it = all ? grid_it_all(1) : grid_it_box((x0 + x1) / 2, (y0 + y1) / 2, (x1 - x0 > y1 - y0 ? x1 - x0 : y1 - y0) / 2 + 1, 1);
    while (grid_it_next(&it)) {
        int t = unit_type_get_id(it.td), x = unit_get_x(it.u), y = unit_get_y(it.u);
        if (!is_wall(t) || !wj_alive(it.u) || (!all && (x < x0 || x > x1 || y < y0 || y > y1))) continue;
        if (ut_role(t, UTR_GATE)) { if (all) g_wj_gates += (unsigned)wj_unfit(map, it.u); }
        else if (n < WJ_MAX) g_wj_units[n++] = it.u;
    }
    // each look from the tiles as they are, then the turns
    for (int r = 0; g_wj_on && r < WJ_ROUNDS; r++) {
        int turned = 0;
        for (int i = 0; i < n; i++) {
            ee_unit *u = g_wj_units[i];
            ee_player *pl = unit_get_owner(u);
            struct wj_at self = wj_at(map, unit_get_x(u), unit_get_y(u), pl);
            struct wj_at w = self.u == u ? wj_want(map, unit_get_x(u), unit_get_y(u), self, pl) : self;
            w.u = self.u == u && (w.kind != self.kind || w.sx != self.sx || w.sy != self.sy) ? u : NULL;
            g_wj_want[i] = w;
        }
        for (int i = 0; i < n; i++)
            if (g_wj_want[i].u) { wj_turn(map, g_wj_units[i], g_wj_want[i]); turned++; }
        if (!turned) break;
    }
    unsigned fitted = 0;
    for (int i = 0; i < n; i++) fitted += (unsigned)ws_fit(g_wj_units[i]);
    if (g_log && ((all && !g_ws_ed_seen) || g_wj_to_piece != piece0 || g_wj_to_post != post0 || g_wj_gates != gates0))
        fprintf(g_log, "# walls: %s at %.2f min: %u posts made pieces, %u pieces posts, %u gate units upright, %u pieces fitted\n",
                what, (double)game_time() / 60000.0, g_wj_to_piece - piece0, g_wj_to_post - post0,
                g_wj_gates - gates0, fitted);
}

// the tiles around x0, y0 .. x1, y1 looked at at the next step's end (wj_add: also without the joins - the editor's)
internal void wj_add(int x0, int y0, int x1, int y1) {
    struct wj_ev e = { x0 - WJ_MARGIN, y0 - WJ_MARGIN, x1 + WJ_MARGIN, y1 + WJ_MARGIN, game_time() };
    struct wj_ev *last = g_wj_ev_n ? &g_wj_ev[g_wj_ev_n - 1] : NULL;
    if (last && (g_wj_ev_n == WJ_EV_MAX || (last->t == e.t && e.x0 <= last->x1 + 1 && last->x0 <= e.x1 + 1 && e.y0 <= last->y1 + 1 && last->y0 <= e.y1 + 1))) {
        if (e.x0 < last->x0) last->x0 = e.x0;
        if (e.y0 < last->y0) last->y0 = e.y0;
        if (e.x1 > last->x1) last->x1 = e.x1;
        if (e.y1 > last->y1) last->y1 = e.y1;
        last->t = e.t;
        return;
    }
    g_wj_ev[g_wj_ev_n++] = e;
}
internal void wj_note(int x0, int y0, int x1, int y1) { if (g_wj_on) wj_add(x0, y0, x1, y1); }

internal void __cdecl hook_wall_piece(ee_unit *u, int code, int raised) {
    wall_piece(u, code, raised);
    if (!g_ws_on) return;
    ws_fit(u);
    if (u && g_ws_laid_n < WS_LAID_MAX) g_ws_laid[g_ws_laid_n++] = u;
}

// where walls meet or cross, the layout's last step (unit_functions.wall_joints 0x62E73B) makes a piece with more than
// two neighbours a post, its matrix anew and flat: the wall's pieces fitted again (a fit twice gives the same), and
// the walls' pieces around them - a piece of an older wall beside a new post reaches into it now; the joins noted
internal void __cdecl hook_wall_joints(ee_unit_vec *pieces, void *tiles, ee_player *pl, ee_map *map) {
    wall_joints(pieces, tiles, pl, map);
    if (!g_ws_on) { g_ws_laid_n = 0; return; }
    // the pieces laid out, all of them there now (when each was laid its neighbours weren't yet), and the joints' own
    // (an older wall's, made a post); then the older walls' pieces around both (by the unit grid: the new pieces come
    // onto it only at the next step - ws_post_at finds them in the list)
    ee_unit **pb = pieces ? unit_vec_get_begin(pieces) : NULL, **pe = pieces ? unit_vec_get_end(pieces) : NULL;
    int nv = pb && pe > pb ? (int)(pe - pb) : 0, x0 = 1 << 30, y0 = 1 << 30, x1 = -1, y1 = -1;
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < g_ws_laid_n + nv; i++) {
            ee_unit *u = i < g_ws_laid_n ? g_ws_laid[i] : pb[i - g_ws_laid_n];
            if (!u || !unit_alive(u)) continue;
            int x = unit_get_x(u), y = unit_get_y(u);
            if (!pass) {
                ws_fit(u);
                if (x < x0) x0 = x;
                if (y < y0) y0 = y;
                if (x > x1) x1 = x;
                if (y > y1) y1 = y;
                continue;
            }
            for (struct grid_it it = grid_it_box(x, y, 1, 1); grid_it_next(&it); ) {
                int t = unit_type_get_id(it.td);
                if (it.u != u && abs(unit_get_x(it.u) - x) <= 1 && abs(unit_get_y(it.u) - y) <= 1 && is_wall(t) &&
                    !ut_role(t, UTR_GATE) && unit_alive(it.u))
                    ws_fit(it.u);
            }
        }
    g_ws_laid_n = 0;
    if (x1 >= 0) wj_note(x0, y0, x1, y1);
}

// THE PREVIEW: while a wall is dragged out the game makes a placement ghost per tile (wall_ghosts), each the piece the
// layout gives its tile, flat at the ground under its tile's middle and at its model's own length - posts at every step of
// a slanted wall, none of the joins or the fit a built wall gets (the player, 2026-11-08: "can you make the building
// preview display our actual wall"). So the ghosts go through the same two: their tiles laid over the map for wj_at, wj_want
// looks at them as it does at a new wall's pieces, ws_fit_piece puts each on the ground. Only the picture: a ghost is no
// map object, and an older wall beside it stays as it is until the wall is built. The game's calls hold the ghosts' lock
// around this, so the drawing never sees a ghost half done. A tile under a tower or a gate gets no piece, as in the layout
// - its ghost left as the game made it; a tile that can't be built on (a red ghost) counts, the line drawn whole.
// Its tiles were the game's own mistake: the mouse's line is sampled a tile a step (GE2DPoint::InterpolateTo), the wall
// is laid by another line (wall_line) with its ends carried on into the same type of wall they meet (wall_extend) - a
// slanted wall was built on other tiles than it was previewed on (the player, 2026-11-08: "the line that gets previewed
// and the one that's built aren't the same"). So the ghosts are made of the built wall's tiles, from the sampled line's
// ends (the sampling ends on the mouse's own tile); those functions only read the map. The scenario editor's wall
// (EESEAPlaceWall) is laid by the same placing: its preview goes the same way. The tiles are wall_build_preview's (only the
// picture: the game's own layout of them, which is what a wall without improved_walls is built as - vanilla_compatible keeps
// it), the fit and the joins improved_walls'
internal void wj_ghosts_fit(ee_map *map, ee_player *pl) {
    void *v = ghost_units();
    int n = 0;
    memset(g_wj_pv_slot, 0, sizeof g_wj_pv_slot);
    memset(g_wc_pv, 0, sizeof g_wc_pv);
    for (uint32_t i = 0; i < vector_size(v) && n < WJ_PV_MAX; i++) {
        ee_ghost_unit *g = *(ee_ghost_unit **)type_stats_game(v, (int)i);
        int x = ghost_unit_get_tile_x(g), y = ghost_unit_get_tile_y(g), anim = ws_plain_anim(ghost_unit_get_anim(g));
        unsigned h = ((unsigned)x * 73u + (unsigned)y * 179u) & (WJ_PV_SLOTS - 1);
        if ((anim != WS_STRAIGHT && anim != WS_DIAG && anim != WS_POST) || wj_pv_find(x, y) || wj_at(map, x, y, pl).kind == WJ_HUB) continue;
        if (anim != ghost_unit_get_anim(g)) ghost_unit_start_anim(g, anim);
        struct wj_pv *p = &g_wj_pv[n];
        *p = (struct wj_pv){ x, y, { anim == WS_POST ? WJ_POST : WJ_PIECE, 0, 0, NULL }, g };
        if (anim != WS_POST) wj_axis_of(ghost_unit_get_transform(g, 1), ghost_unit_get_transform(g, 5), &p->at.sx, &p->at.sy);
        while (g_wj_pv_slot[h]) h = (h + 1) & (WJ_PV_SLOTS - 1);
        g_wj_pv_slot[h] = (int16_t)++n;
    }
    g_wj_pv_pl = pl;
    g_wj_pv_thread = os_thread_id();
    g_wj_pv_n = n;
    for (int r = 0; g_wj_on && r < WJ_ROUNDS; r++) {
        static struct wj_at want[WJ_PV_MAX];
        int turned = 0;
        for (int i = 0; i < n; i++) want[i] = wj_want(map, g_wj_pv[i].x, g_wj_pv[i].y, g_wj_pv[i].at, pl);
        for (int i = 0; i < n; i++) {
            struct wj_pv *p = &g_wj_pv[i];
            if (want[i].kind == p->at.kind && want[i].sx == p->at.sx && want[i].sy == p->at.sy) continue;
            p->at = want[i];
            ghost_unit_start_anim(p->g, wj_turned(map, p->x, p->y, pl, want[i], ghost_unit_transform_at(p->g)));
            turned++;
        }
        if (!turned) break;
    }
    for (int i = 0; i < n; i++) {
        ee_ghost_unit *g = g_wj_pv[i].g;
        const struct ws_piece p = { g_wj_pv[i].x, g_wj_pv[i].y, ghost_unit_get_anim(g), unit_type_get_id(ghost_unit_get_type_data(g)), ghost_unit_scale(g), pl, ghost_unit_model(g), 1 };
        ws_fit_piece(&p, ghost_unit_transform_at(g));
    }
    g_wc_pv_at = os_ticks();
    g_wj_pv_n = 0;
}
// a ghost on a tile of pl's own wall (the line carried on into the wall it meets, wall_extend, or dragged across it): drawn
// as placeable. The piece there stays and is joined to the new wall; the game's check found the tile taken and drew it
// red, as a place it refuses (the player, 2026-12-07: "the autotile changing neigboring walls gets a red preview, maybe
// that should be green or yellow instead?"). Only the picture: the wall is laid by its own tiles, and the one placing
// that asks its ghosts' marks (EESEAPlaceGate, the editor's gate: all of them green) makes ghosts of its own
internal void wall_ghosts_own(ee_map *map, ee_player *pl) {
    void *v = ghost_units();
    for (uint32_t i = 0; i < vector_size(v); i++) {
        ee_ghost_unit *g = *(ee_ghost_unit **)type_stats_game(v, (int)i);
        int k = wj_at(map, ghost_unit_get_tile_x(g), ghost_unit_get_tile_y(g), pl).kind;
        if (k == WJ_PIECE || k == WJ_POST || k == WJ_JOG) ghost_unit_set_can_place(g, 1);
    }
}
internal void __cdecl hook_wall_ghosts(ee_tile_vec *tiles, void *codes, uint32_t tech, ee_player *pl, float rotation) {
    ee_map *map = game_map();
    const int *tb = tile_vec_get_begin(tiles), *te = tile_vec_get_end(tiles);
    ee_tech *t = pl ? tech_tree_lookup(player_get_tech_tree(pl), (int)tech) : NULL;
    ee_unit_type *td = t ? type_data(tech_data_get_unit_type(tech_get_data(t))) : NULL;
    if (!g_set.wall_build_preview || !map || !td || !tb || te <= tb) wall_ghosts(tiles, codes, tech, pl, rotation);
    else {
        float from[2] = { (float)tb[0] + 0.5f, (float)tb[1] + 0.5f }, to[2] = { (float)te[-2] + 0.5f, (float)te[-1] + 0.5f };
        void *line[4] = { NULL }, *built[4] = { NULL }, *laid[4] = { NULL };   // the runtime library's vectors, empty
        wall_line(from, to, (ee_tile_vec *)line);
        wall_extend((ee_tile_vec *)line, pl, td, (ee_tile_vec *)built);
        wall_layout((ee_tile_vec *)built, laid, map);
        wall_ghosts((ee_tile_vec *)built, laid, tech, pl, rotation);
        wall_ghosts_own(map, pl);
        vector_free(line);
        vector_free(built);
        vector_free(laid);
    }
    if (g_ws_on && map) wj_ghosts_fit(map, pl);
}

// a gate laid into a wall (build_gate 0x6022E3: the gate button's, the AI's) makes each of its five pieces anew as the
// gate's (unit_convert): its two ends get a matrix of their own, its middle three keep the piece's - a fitted piece is
// put back upright first, the gate as the game makes it (improved_walls alone too); its tiles noted for the joins
internal int __cdecl hook_gate_convert(ee_unit *u, int pi, ee_unit_type *td) {
    ee_map *map = game_map();
    if (g_ws_on && u && map) wj_unfit(map, u);
    int x = u ? unit_get_x(u) : -1, y = u ? unit_get_y(u) : -1;
    int r = unit_convert(u, pi, td);
    if (g_ws_on && x >= 0) wj_note(x, y, x, y);
    return r;
}

// a wall's line upgrade (the game's, the AI's for what it left behind: defence.c) makes each piece anew as the next era's,
// which keeps the fit of the old one - the era's mesh is another length, and its skirt was only asked for by a fit (the
// player, 2026-11-08: "after epoch wall upgrades the pieces misfit and the skirt don't appear"): looked at and fitted at
// the next step's end, as a gate's pieces are
internal void walls_converted(int type, int x, int y) { if (g_ws_on && is_wall(type)) wj_add(x, y, x, y); }
internal int __cdecl hook_upgrade_convert(ee_unit *u, int pi, ee_unit_type *td) {
    int x = u ? unit_get_x(u) : -1, y = u ? unit_get_y(u) : -1;
    int r = unit_convert(u, pi, td);
    if (x >= 0 && td) walls_converted(unit_type_get_id(td), x, y);
    return r;
}

// a tower placed (place_foundation's calls place_building: the player's, the AI's build manager's): its tiles noted - a
// wall's end post in line before it becomes a piece into it. A tower beside a straight wall leaves its pieces be: a
// piece turns a post only where another piece points at it from aside, and a tower points at nothing (the game's
// wall_joints counts towers among a piece's neighbours - a wall laid past a tower got a post beside it, a piece again
// at its joins: pointed at from either side)
// With building_lean what stands on the ground follows it: a type that leans with the ground (its type's pitches, banks:
// the AA guns) stood onto it as the map's place stands a spawned one - laid out in a game it stood level, its legs in the
// hill on one side; farms, the resources but trees (mines, forage bushes) and the ambient objects (debris, rocks, bones,
// wrecks, plants) sheared onto the ground's slope under them (the player, 2026-11-05: "could you apply the lean to debris
// too? the resources/mines could also profit from that") - their upright parts stay upright (a farm's crop rows, a
// lamp), their foot on the ground on every side; one not standing on the ground (lily pads on the water) left alone
internal int g_bl_on;

#define BL_ON_GROUND 0.1f   // a sheared object stands on the ground: its height this near the ground's at its middle

internal int bl_sheared(const ee_unit_type *td) {
    enum unit_class c = unit_type_get_class_id(td);
    if (c == CLS_AMBIENT) return 1;
    if (c == CLS_RESOURCE) return unit_type_get_resource_type(td) > 0 && unit_type_get_resource_type(td) != 3;   // 3 wood: trees; 0 scaffolding, foundations, markers
    return is_field_type(unit_type_get_id(td));
}

// m (3 x 4, by row: a unit's matrix, a draw record's) sheared onto the ground's slope over a footprint of size tiles
// (half a tile out at least): z rises by gx, gy per tile of x, y - its local x and y by their world x, y (their own
// scale and turn kept). on_ground: only when its height is the ground's at its middle (not a lily pad on the water; a
// building is left to its own height). 0: left as it was
internal int bl_shear(const ee_map *map, float *m, int size, int on_ground) {
    float g = ground_drawn(map, m[3], m[7]);
    if (g != g || (on_ground && fabsf(m[11] - g) > BL_ON_GROUND)) return 0;
    float r = size > 1 ? 0.5f * (float)size : 0.5f;
    float gx = (ground_at(map, m[3] + r, m[7]) - ground_at(map, m[3] - r, m[7])) / (2 * r);
    float gy = (ground_at(map, m[3], m[7] + r) - ground_at(map, m[3], m[7] - r)) / (2 * r);
    if (gx != gx || gy != gy) return 0;
    m[8] = gx * m[0] + gy * m[4];
    m[9] = gx * m[1] + gy * m[5];
    return 1;
}

// u onto the ground by the game's stand (a leaning type's, else nothing); 1 when its matrix changed. Only a unit with its
// physics part has a matrix (+0x130): an ambient object or a resource site is the plain EEUnit (0x48 bytes). The
// sheared kinds are sheared where they are drawn (hook_draw_record_fill below): the game's state stays as it was
internal int bl_leans(const ee_unit *u, const ee_unit_type *td) {
    return unit_get_physics(u) && unit_on_map(u) && !(unit_type_get_kind_flags(td) & 5)   // off the map; an aircraft's, a ship's type
        && (unit_type_get_pitches(td) || unit_type_get_banks(td));
}
internal int bl_ground(ee_unit *u, const ee_unit_type *td) {
    if (!bl_leans(u, td)) return 0;
    float m[12];
    for (int i = 0; i < 12; i++) m[i] = unit_get_matrix(u, i);
    float p[3] = { m[3], m[7], m[11] };
    unit_stand(u, p);
    for (int i = 0; i < 12; i++) if (fabsf(unit_get_matrix(u, i) - m[i]) > 1e-4f) return 1;
    return 0;
}

// The game's stand is no fixed point: it reads the unit's facing back from its matrix as it stands, pitched, and pitches
// it again by the ground along that facing - each call turns a unit on a slope a little more, most of them settled after
// two, some (deer on a hillside) by 2e-4 every time for good: the editor stood the same two every 100 ms and logged it
// (the player, 2026-11-27: "fix the 2 units ground spam"). So the editor stands a unit again only when its matrix or the
// ground under it has changed since its last stand there: a table of the units stood, by unit, its matrix and its tile's
// corners as the stand left them (a new map, or the table three quarters full, starts it anew)
#define BL_ED_KEPT 8192   // a power of two
internal struct { const ee_unit *u; uint32_t h; } g_bl_ed[BL_ED_KEPT];
internal int g_bl_ed_n;
internal const ee_map *g_bl_ed_map;

internal uint32_t bl_ed_hash(const ee_map *map, const ee_unit *u) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < 12; i++) {
        float f = unit_get_matrix(u, i);
        uint32_t b;
        memcpy(&b, &f, 4);
        h = (h ^ b) * 16777619u;
    }
    int x = unit_get_x(u), y = unit_get_y(u);
    for (int c = 0; c < 4; c++) {
        float z = ground_corner(map, x + (c & 1), y + (c >> 1));
        uint32_t b;
        memcpy(&b, &z, 4);
        h = (h ^ b) * 16777619u;
    }
    return h;
}

// the unit's slot in the table: its own, else the empty one it would take
internal int bl_ed_slot(const ee_unit *u) {
    unsigned i = (unsigned)((uintptr_t)u >> 3) & (BL_ED_KEPT - 1);
    while (g_bl_ed[i].u && g_bl_ed[i].u != u) i = (i + 1) & (BL_ED_KEPT - 1);
    return (int)i;
}

// every unit on the map onto the ground: the scenario editor's placing and moving pitch a leaning one only, never roll
// it (an AA gun on a hill falling sideways sank in on one side and floated on the other - the player, 2026-11-05: "only
// changing the terrain forces it to place correctly"), its turning stands it level; a game's start mends what a
// scenario saved so. What: for the log, which names how many changed; editor: only those changed since (above)
internal void bl_ground_all(const char *what, int editor) {
    ee_map *map = game_map();
    if (!map) return;
    if (editor && (map != g_bl_ed_map || g_bl_ed_n > BL_ED_KEPT * 3 / 4)) {
        memset(g_bl_ed, 0, sizeof g_bl_ed);
        g_bl_ed_n = 0;
        g_bl_ed_map = map;
    }
    int n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        if (!editor) { n += bl_ground(it.u, it.td); continue; }
        if (!bl_leans(it.u, it.td)) continue;
        int s = bl_ed_slot(it.u);
        if (g_bl_ed[s].u && g_bl_ed[s].h == bl_ed_hash(map, it.u)) continue;
        n += bl_ground(it.u, it.td);
        if (!g_bl_ed[s].u) g_bl_ed[s].u = it.u, g_bl_ed_n++;
        g_bl_ed[s].h = bl_ed_hash(map, it.u);
    }
    if (n && g_log) fprintf(g_log, "# walls: building_lean: %d units put onto the ground (%s)\n", n, what);
}

// BENT OBJECTS: a shear fits a plane - on a curved slope a big object (debris over 4 tiles between hills) still floated
// at its ends and sank in its middle (the player, 2026-11-05: "this is still a bit silly, could it follow the same
// transform the farms use to fit the ground" - a farm's ground is a mesh of its own, each corner at the ground's height,
// 0x4E4F4A), and a sheared matrix lights the model by its skew (a 2x2 debris on a steep spot drawn dark, squashed: "the
// 2x2 debris is still messy"). So an ambient object or a resource site keeps the level matrix the collection gives it,
// and its model is bent instead: shared by every object of its kind, but the renderer copies the frame's vertices into
// its vertex buffer at every draw (CopyStdVertices) at the model's transformation, which the exe sets to the object's
// before - so there each vertex goes up or down by the ground's height under it over the ground's at its middle (its
// model z by that over the transformation's z scale), and back after the draw. Over a bulge a vertex goes up by as much
// as the ground under it stands above the ground around it (BL_SPAN): the debris' base is a few big triangles (75
// vertices, drawn at twice their size for the 2x2), whose middles went under a bulge between their corners - the
// highest ground around tried first lifted everything on a slope ("the mines now seem to float a bit"). A debris draw
// is a decal to the shadows (g_sh_decal): bent, its vertices no longer lie flat. Its models: every animation's of its type's graphics
// (BL_ANIMS), noted when its record is filled (a hash of the graphics objects seen: a lookup a frame)
// OWN TILES: a mine by a cliff has rocks hanging out over the edge, and each pulled down to the ground under it hung them
// down the cliff's face, stretched (the player, 2026-11-30: "mines near cliffs can look very bugged"; "limit the the
// fitting to the tile the mine sits on, and exterpolate from that where in hang over its tile"). A vertex follows the
// ground only over the object's own tiles (its type's size, around its middle); past them it takes the ground at the
// nearest point of those tiles carried on by their slope toward it (bl_fit) - and the ground under it, as before, as
// far as it lies within BL_CLIFF of that: a mine is one tile, its rocks lie over two or three, and the slope alone sank
// the outer ones into a valley's rising sides
#define BL_MODELS 512       // models bent (the plain sheared kinds': ambient objects, resources)
#define BL_GFX 1024         // graphics objects seen (a power of two)
#define BL_ANIMS 71         // EEGraphicObject's models, one per animation (+0x234 .. +0x350)
#define BL_BEND_MAX 8192    // vertices of a frame bent at most
#define BL_SPAN 0.25f       // a bent vertex's bulge: the ground this far around it (a tile, by the model's scale)
#define BL_CLIFF 0.15f      // past its own tiles a vertex follows the ground only this far (tiles) off their slope carried on (OWN TILES)
#define BL_BULGE 0.08f      // a bent vertex lifted over a bulge by this much at most (tiles): a cliff's corner is no bulge
struct bl_model { ee_model *m; int decal, wall; float half; };   // decal: debris - casts no shadow; wall: a wall's piece, its ends cut (END CUTS); half: its tiles' half width (OWN TILES)
internal struct bl_model g_bl_models[BL_MODELS];
internal void *g_bl_gfx[BL_GFX];
internal float g_bl_z[BL_BEND_MAX];   // the bent vertices' own z (a wall's: y), put back after the draw (the graphics thread's)
internal int g_bl_axis;               // which: 2 z, 1 y

// A MAP'S MODELS: the tables are the map's and the game's - the scenario editor's Create Map frees the old map's models and
// loads its objects' again, mostly at other addresses (render_ground.c g_render_maps). Kept for the session they filled
// with the models gone: after a game and a few maps made in the editor every new model was left out, and every mine stood
// level on its slope, moved or with the ground changed under it, until the game was started again (the player,
// 2026-12-05: "the fitting of mines to the ground seems broken right now", "i restarted the game and the bug is gone").
// A freed model's address taken by another kind's model also took its entry's flags (a mine bent as a wall's piece).
// Emptied when either changes; a table full all the same is told (a notice)
internal LONG g_bl_maps = -1, g_bl_starts = -1;
internal volatile LONG g_bl_left;   // models left out, the table full (the pipe's picture draw)
internal void bl_mark(ee_unit_stats *st, int decal, int wall, int size) {
    ee_dmg_model *gfx = st ? unit_stats_get_gfx(st) : NULL;
    if (!gfx) return;
    if (g_bl_maps != g_render_maps || g_bl_starts != g_game_starts) {
        g_bl_maps = g_render_maps;
        g_bl_starts = g_game_starts;
        memset(g_bl_gfx, 0, sizeof g_bl_gfx);
        os_atomic_xchg(&g_bl_n, 0);
    }
    unsigned h = (unsigned)((uintptr_t)gfx >> 4) & (BL_GFX - 1);
    int k = 0;
    for (; k < BL_GFX && g_bl_gfx[h]; k++, h = (h + 1) & (BL_GFX - 1))
        if (g_bl_gfx[h] == gfx) return;
    for (int a = 0; a < BL_ANIMS; a++) {
        ee_model *m = ((ee_model **)dmg_model_anim_model_at(gfx))[a];
        int n = g_bl_n, dup = 0;
        for (int i = 0; i < n && !dup; i++) dup = g_bl_models[i].m == m;
        if (!m || dup) continue;
        if (n >= BL_MODELS) {
            if (os_atomic_inc(&g_bl_left) == 1)
                notice("the bent objects' models table full", "%d models noted - a resource's or an ambient object's model past them is drawn level, not bent onto the ground (engine/walls.c BL_MODELS)", n);
            continue;
        }
        g_bl_models[n] = (struct bl_model){ m, decal, wall, 0.5f * (float)(size > 0 ? size : 1) };
        os_atomic_inc(&g_bl_n);   // after the entry: the graphics thread reads up to the count
    }
    // the graphics noted after its models: the draw that finds it noted (render_units.c) looks its models up at once, and
    // a model not found yet kept its copy unbent for good
    if (k < BL_GFX) g_bl_gfx[h] = gfx;
}
// the noted models and graphics, and those left out (the pipe's picture draw)
internal void bl_counts(int *models, int *gfx, long *left) {
    int g = 0;
    for (int i = 0; i < BL_GFX; i++) g += g_bl_gfx[i] != NULL;
    *models = g_bl_n; *gfx = g; *left = g_bl_left;
}

// the graphics' models are bent (bl_mark noted it): render_units.c leaves its records to the game's draw, as the bend
// reads the model's frame and place as that draw sets them
internal int bl_noted(const void *gfx) {
    unsigned h = (unsigned)((uintptr_t)gfx >> 4) & (BL_GFX - 1);
    for (int k = 0; k < BL_GFX && g_bl_gfx[h]; k++, h = (h + 1) & (BL_GFX - 1))
        if (g_bl_gfx[h] == gfx) return 1;
    return 0;
}

// the model's place among the noted, -1 for none
internal int bl_index(const ee_model *m) {
    int n = g_bl_n, i = 0;
    while (i < n && g_bl_models[i].m != m) i++;
    return i < n ? i : -1;
}
// a noted model's decal flag (1: casts no shadow), -1 for a model not noted
internal int bl_noted_decal(const ee_model *m) {
    int i = bl_index(m);
    return i < 0 ? -1 : g_bl_models[i].decal != 0;
}
// a noted wall's model (its ends cut, END CUTS) - render_units.c makes its kept copies again when the cuts changed
internal int bl_noted_wall(const ee_model *m) {
    int i = bl_index(m);
    return i >= 0 && g_bl_models[i].wall;
}
internal LONG ws_cut_gen(void) { return g_wc_gen; }

// frame f of a wall's piece with its ends cut (END CUTS) and its halves unfolded where its ends reach on (HALVES) at
// its transformation t, as bl_bend_at; 0 when it has neither. A model without halves keeps the matrix's stretch
internal const struct wx_model *g_wx_bent;   // the halves unfolded by the last bend in place (bl_unbend folds them again)
internal int wc_bend_at(ee_model *m, uint32_t f, const float *t, float *out) {
    ee_vertices **va = model_get_vertices(m);
    if (!va || f >= model_get_frames(m) || !va[f]) return 0;
    ee_vertices *a = va[f];
    uint32_t cnt = vertices_get_count(a);
    ee_vertex *data = vertices_get_data(a);
    struct wc_cut c;
    if (!data || cnt > BL_BEND_MAX || !wc_find(t, out == NULL, &c) || !(c.yhi - c.ylo > 1e-3f)) return 0;
    const struct wx_model *x = c.ext ? wx_of(m) : NULL;
    float l = c.yhi - c.ylo, s = x ? c.s : 1, off = x ? c.off : 0;
    // a vertex at model y (v: where it stands in the wall running on - a half's moved by the model's length) and x
    #define WC_Y(v, px) (s * ((v) - c.ylo) + off + c.ylo + (px) * (c.ca + (c.cb - c.ca) * fminf(fmaxf(((v) - c.ylo) / l, 0), 1)))
    for (uint32_t k = 0; k < cnt; k++) {
        float *v = (float *)vertex_at(data, k), y = WC_Y(v[1], v[0]);
        if (out) {
            memcpy(out + k * 8, v, 8 * sizeof(float));
            out[k * 8 + 1] = y;
            continue;
        }
        g_bl_z[k] = v[1];
        v[1] = y;
    }
    for (uint32_t i = 0; x && i < x->n; i++) {   // the halves at the ends that reach on unfolded
        if (!(c.ext & x->end[i]) || x->idx[i] >= cnt) continue;
        const float *p = x->pos + i * 3;
        float y = WC_Y(p[1] + (x->end[i] == 1 ? -x->lb : x->lb), p[0]);
        float *d = out ? out + x->idx[i] * 8 : (float *)vertex_at(data, x->idx[i]);
        d[0] = p[0]; d[1] = y; d[2] = p[2];
    }
    #undef WC_Y
    if (!out) { g_bl_axis = 1; g_wx_bent = x; }
    return 1;
}
// OWN TILES: the ground a bent vertex at x, y follows - on the object's tiles (half width h around t's middle) the
// ground's, past them the ground's within BL_CLIFF of the slope carried on from the nearest point q on them: the slope
// toward the vertex over the last half tile (h at most) inside them. Tried first: the plane of the tiles' four
// corners - one corner down in the cliff tilted it up on the far side, and the rocks past a corner rose with it (the
// player, 2026-11-30: "it good now to the sides, but the corners still produce the arc")
internal float bl_fit(ee_map *map, const float *t, float h, float x, float y) {
    float qx = fminf(fmaxf(x, t[3] - h), t[3] + h), qy = fminf(fmaxf(y, t[7] - h), t[7] + h), g = ground_drawn(map, qx, qy);
    float dx = x - qx, dy = y - qy, l = sqrtf(dx * dx + dy * dy);
    if (!(l > 1e-6f)) return g;
    float e = fminf(h, 0.5f), back = ground_drawn(map, qx - dx / l * e, qy - dy / l * e);
    float plane = back == back ? g + (g - back) / e * l : g, real = ground_drawn(map, x, y);
    return real == real ? fminf(fmaxf(real, plane - BL_CLIFF), plane + BL_CLIFF) : plane;
}
// frame f of a model bent onto the ground under its transformation t: its vertices in place (their heights kept in
// g_bl_z, to be put back), or into out (a copy, D3DVERTEX each: render_units.c keeps a standing object's); 0 when it
// isn't bent (no such frame, too many vertices, not standing on the ground)
internal int bl_bend_at(ee_model *m, uint32_t f, const float *t, float *out) {
    int w = bl_index(m);
    if (w >= 0 && g_bl_models[w].wall) return wc_bend_at(m, f, t, out);
    ee_vertices **va = model_get_vertices(m);
    ee_map *map = game_map();
    if (!va || !map || f >= model_get_frames(m) || !va[f]) return 0;
    ee_vertices *a = va[f];
    uint32_t cnt = vertices_get_count(a);
    ee_vertex *data = vertices_get_data(a);
    if (!data || cnt > BL_BEND_MAX || fabsf(t[10]) < 1e-3f) return 0;
    // level at the ground's height at its middle, as the collection made it (one not standing there - a lily pad on the
    // water - left as it is). The ground as it is drawn, like the collection's: the four corners' mix (ground_at) stood up
    // to a few tenths off it on a tile twisted by a building's levelling beside it - the rocks sank in or floated by that, or
    // the mine counted as not on the ground and wasn't bent (the player, 2026-12-16: "it only seem to happen sometimes")
    float g0 = ground_drawn(map, t[3], t[7]);
    if (g0 != g0 || fabsf(t[11] - g0) > BL_ON_GROUND) return 0;
    float span = BL_SPAN * sqrtf(t[0] * t[0] + t[4] * t[4]);
    float h = w >= 0 ? g_bl_models[w].half : 0.5f;   // OWN TILES: the ground followed on the object's own tiles only
    for (uint32_t k = 0; k < cnt; k++) {
        float *v = (float *)vertex_at(data, k);
        float px = t[0] * v[0] + t[1] * v[1] + t[2] * v[2] + t[3], py = t[4] * v[0] + t[5] * v[1] + t[6] * v[2] + t[7];
        // and over a bulge by as much as it stands above the ground around it (BL_SPAN of the model's scale): a big
        // triangle between bent corners stays over the ground under its middle - nothing on an even slope. The ground
        // around as OWN TILES has it too: at a cliff's edge the drop beside it was a bulge, the rocks over the edge rose
        // in an arc before they went down (the player, 2026-11-30: "it jumps in a small arc instead of just going down"); now
        // by half the band at most. (Their plane alone around: a vertex on a valley's rising side, its band over the plane,
        // went up by as much again.) And BL_BULGE at most: on its own tiles a cliff's corner - the ground falling away on
        // three sides - lifted the rocks there by a good part of the drop (the player, 2026-11-30: "on the vertex point it
        // arc up"); a rounded hill's bulge under a big triangle is a few hundredths
        float g = bl_fit(map, t, h, px, py), around = 0;
        for (int q = 0; q < 4; q++) around += 0.25f * bl_fit(map, t, h, px + (q & 1 ? span : -span), py + (q & 2 ? span : -span));
        float d = g + fminf(fmaxf(0, g - around), BL_BULGE) - g0;
        if (out) {
            memcpy(out + k * 8, v, 8 * sizeof(float));
            if (d == d) out[k * 8 + 2] += d / t[10];
            continue;
        }
        g_bl_z[k] = v[2];
        if (d == d) v[2] += d / t[10];
    }
    if (!out) g_bl_axis = 2;
    return 1;
}
#ifdef _WIN32   // for the display DLLs' draw hooks only (ws_hook_draw0/1): Linux and macOS have no such DLLs
// m's frame bent onto the ground at its transformation, when it is a noted model: its vertex array (to put back), else
// NULL
internal ee_vertices *bl_bend(ee_model *m, int *decal) {
    int i = bl_index(m);
    if (i < 0) return NULL;
    *decal = g_bl_models[i].decal;
    uint32_t f = model_get_frame(m);
    if (!bl_bend_at(m, f, model_transform_at(m), NULL)) return NULL;
    return model_get_vertices(m)[f];
}
internal void bl_unbend(ee_vertices *a) {
    uint32_t cnt = vertices_get_count(a);
    ee_vertex *data = vertices_get_data(a);
    for (uint32_t k = 0; k < cnt && k < BL_BEND_MAX; k++) ((float *)vertex_at(data, k))[g_bl_axis] = g_bl_z[k];
    const struct wx_model *x = g_bl_axis == 1 ? g_wx_bent : NULL;   // HALVES folded again (their y put back above)
    for (uint32_t i = 0; x && i < x->n; i++)
        if (x->idx[i] < cnt) { float *d = (float *)vertex_at(data, x->idx[i]); d[0] = 0; d[2] = 0; }
    g_wx_bent = NULL;
}
#endif

// a sheared kind's drawing onto the ground - every frame, the drawing only (the game's state untouched, the same on every
// PC whatever this one draws): a farm's record (its unit's matrix, level as laid out) sheared; an ambient object or a
// resource site (no matrix of its own: the collection turns it by its heading at the ground's height, level) its model
// noted, to be bent where it is drawn
// (after the fill: collect.c's walk of the world's copy calls it with the copy's type, complex unit and stats)
// A wall's models noted too: their ends cut where they are drawn (END CUTS)
internal void walls_after_fill(ee_unit_type *td, int has_physics, ee_unit_stats *st, float *rec) {
    ee_map *map = game_map();
    int t = td ? unit_type_get_id(td) : -1;
    if (g_wj_on && st && is_wall(t) && !ut_role(t, UTR_GATE)) bl_mark(st, 0, 1, 0);
    if (!g_bl_on || !td || !map || !rec || !bl_sheared(td)) return;
    if (has_physics) bl_shear(map, rec, unit_type_get_size(td), unit_type_get_class_id(td) != CLS_BUILDING);
    else if (st) bl_mark(st, UT_IN(t, UT_AMB_DEBRIS_1X, UT_AMB_DEBRIS_2X, UT_AMB_DEBRIS_3X, UT_AMB_DEBRIS_4X), 0, unit_type_get_size(td));
}
internal void __thiscall hook_draw_record_fill(void *c, ee_unit *u, float *rec, void *p3, void *p4) {
    collect_fill(c, u, rec, p3, p4);   // the game's fill, or collect.c's port of it
    if (u) walls_after_fill(unit_get_type_data(u), unit_get_physics(u) != NULL, unit_get_stats(u), rec);
}
// a building laid out: by the game's placings (the hook below) and the mod's own (game/world.c lay_foundation)
internal void walls_laid(ee_unit *b, int type) {
    ee_map *map = game_map();
    if (b && g_bl_on && map && bl_ground(b, unit_get_type_data(b)) && g_log)
        fprintf(g_log, "# walls: building_lean: type %d at %d,%d put onto the ground (its facing's rise %.2f, its side's %.2f)\n",
                type, unit_get_x(b), unit_get_y(b), unit_get_matrix(b, 9), unit_get_matrix(b, 8));
    ee_unit_type *td = b && g_wj_on && ut_role(type, UTR_TOWER) ? type_data(type) : NULL;
    if (td) {
        int s = unit_type_get_size(td) > 0 ? unit_type_get_size(td) : 1;
        wj_note(unit_get_x(b) - s, unit_get_y(b) - s, unit_get_x(b) + s, unit_get_y(b) + s);
    }
}
internal ee_unit *__cdecl hook_place_building(ee_player *pl, int type, int x, int y) {
    ee_unit *b = place_foundation(pl, type, x, y);
    walls_laid(b, type);
    return b;
}

// what else runs at a step's end: the wiring's (eeaimod.c ai_step_end: the AI's quick steps between its updates)
internal void (*g_step_end_also)(void);
// at a step's end (the same step on every PC): the walls a game starts with (a loaded game, a scenario's) at its
// first; the areas noted at an earlier step (their new pieces on the map now)
internal void __thiscall hook_step_end(ee_physics *ph) {
    physics_step_end(ph);
    if (!game_map()) return;
    if (g_step_end_also && game_time()) g_step_end_also();
    if (game_time()) { g_ws_ed_seen = 0; g_ws_ed_base = 0; }   // a game runs (a test play): not the editor - its time stays 0
    if (!g_ws_fitted_game) {
        g_ws_fitted_game = 1;
        if (g_bl_on) bl_ground_all("the game's start", 0);
        if (g_ws_on && g_ws_start) wj_area(-1, -1, -1, -1, "the game's start");
    }
    if (!g_ws_on || !g_wj_ev_n) return;
    uint32_t now = game_time();
    int k = 0;
    for (int i = 0; i < g_wj_ev_n; i++) {
        if (g_wj_ev[i].t == now) { g_wj_ev[k++] = g_wj_ev[i]; continue; }
        wj_area(g_wj_ev[i].x0, g_wj_ev[i].y0, g_wj_ev[i].x1, g_wj_ev[i].y1, "joins");
    }
    g_wj_ev_n = k;
}

// THE SCENARIO EDITOR's time stays 0 (its steps run, its clock doesn't): what its actions note would wait for good,
// and the walls of a scenario opened there were never fitted. Its actions (placing walls, gates, units, deleting,
// moving, painting the ground, opening a map) bring their objects onto the map only after they return, and some by
// no action the mod sees (a scenario opened by the file dialog) - passes for 0.6 s after a place action missed now
// and then, and nothing else was looked at (the player, 2026-11-03: "the update in editor is still a bit hit or miss,
// needing often some adding/removing to force a wall update"). So it is watched: while its form is drawn
// (EEUIFScenarioEditor::draw_background, every frame it is on screen; WS_ED_GONE without: left) the safe point between
// the loop's passes (test/control.c hook_sim_receive) looks every WS_ED_EVERY at the walls, towers and gates on the
// map - each one's place, kind, owner, whether it is on its tile's list, the ground at its tile's corners - and where
// that changed (one appeared, went, moved, the ground under it was painted) judges and fits them: every wall
// (wall_start_fit, also at the first look), else the tiles around each change (a new map - nothing in common with
// the look before - is only looked at). A pass changes none of that (anims and matrices), so it doesn't call itself
// again; the editor has no other PC to keep in step.
#define WS_ED_EVERY 100     // ms between looks
#define WS_ED_GONE 1000     // ms without the editor's frame: it was left
#define WS_ED_MAX 16384     // walls, towers and gates looked at
struct ws_ed { ee_unit *u; uint32_t h; int x, y; };
internal struct ws_ed g_ws_ed[2][WS_ED_MAX];
internal int g_ws_ed_n[2], g_ws_ed_cur;   // the last look's (by unit)

internal int __thiscall hook_editor_frame(ee_editor_form *f, void *rect) {
    g_ws_ed_seen = (LONG)(os_ticks() | 1);
    // The minimap's top rows hang over the 3D view, which is drawn every frame, and a control is drawn only when it is
    // dirty: they were there for the frame after a change of its picture and gone again (the player, 2026-11-09: "the
    // tope of the minimap that hangs over the 3d view in the editor flickers"). Dirty every frame, they stay.
    eeui_mini_map *mm = editor_form_get_minimap(f);
    if (mm) ui_control_set_dirty((ee_ui_control *)mm, 1);
    return editor_form_draw_background(f, rect);
}

internal int ws_ed_cmp(const void *a, const void *b) {
    uintptr_t x = (uintptr_t)((const struct ws_ed *)a)->u, y = (uintptr_t)((const struct ws_ed *)b)->u;
    return x < y ? -1 : x > y;
}

// the walls, towers and gates on the map into e (by unit), their number
internal int ws_ed_look(const ee_map *map, struct ws_ed *e) {
    int n = 0, size = (int)map_get_size(map);
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it) && n < WS_ED_MAX; ) {
        int t = unit_type_get_id(it.td), x = unit_get_x(it.u), y = unit_get_y(it.u);
        if (!is_wall(t) && !ut_role(t, UTR_TOWER)) continue;
        // its animation too: a wall laid over an older one makes no new units, the game's layout turns pieces of the older
        // into posts - unseen, they stayed posts (the player, 2026-11-13: "placing a single wall piece over an existing one
        // triggers a brocken autotile")
        uint32_t h = (uint32_t)t * 2654435761u ^ (uint32_t)(uintptr_t)unit_get_owner(it.u) ^ (uint32_t)wj_alive(it.u) << 31 ^ (uint32_t)unit_get_anim(it.u) * 40503u;
        ee_tile *tile = x >= 0 && y >= 0 && x < size && y < size ? map_tile_of(map, x, y) : NULL;
        for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node))
            if (tilenode_get_object(node) == it.u) { h ^= 1u << 30; break; }
        for (int c = 0; c < 4; c++) {
            float z = ground_corner(map, x + (c & 1), y + (c >> 1));
            uint32_t zb;
            memcpy(&zb, &z, 4);
            h = h * 31 + zb;
        }
        e[n++] = (struct ws_ed){ it.u, h, x, y };
    }
    qsort(e, (size_t)n, sizeof *e, ws_ed_cmp);
    return n;
}

internal void walls_safe_point(void) {
    static DWORD last;
    LONG seen = g_ws_ed_seen;
    ee_map *map = game_map();
    if (!seen || !map) return;
    DWORD now = os_ticks();
    if ((LONG)(now - (DWORD)seen) > WS_ED_GONE) { g_ws_ed_seen = 0; g_ws_ed_base = 0; return; }   // seen (| 1) may be 1 ahead
    if (now - last < WS_ED_EVERY) return;
    last = now;
    g_ws_fitted_game = 1;
    if (g_bl_on) bl_ground_all("the editor's", 1);
    if (!g_ws_on) return;
    g_wj_ev_n = 0;   // the layouts' notes (time 0): the look below finds their pieces
    const struct ws_ed *o = g_ws_ed[g_ws_ed_cur];
    int on = g_ws_ed_n[g_ws_ed_cur], cur = g_ws_ed_cur ^ 1;
    struct ws_ed *e = g_ws_ed[cur];
    int n = ws_ed_look(map, e), base = !g_ws_ed_base;
    g_ws_ed_cur = cur; g_ws_ed_n[cur] = n; g_ws_ed_base = 1;
    if (base) {
        if (g_log) fprintf(g_log, "# walls: the editor watched (%d walls, towers and gates)\n", n);
        if (g_ws_start) wj_area(-1, -1, -1, -1, "the editor's");
        return;
    }
    int i = 0, j = 0, common = 0;
    while (i < on || j < n) {
        uintptr_t a = i < on ? (uintptr_t)o[i].u : UINTPTR_MAX, b = j < n ? (uintptr_t)e[j].u : UINTPTR_MAX;
        if (a < b) { wj_add(o[i].x, o[i].y, o[i].x, o[i].y); i++; continue; }        // gone
        if (b < a) { wj_add(e[j].x, e[j].y, e[j].x, e[j].y); j++; continue; }        // new
        common++;
        if (o[i].h != e[j].h || o[i].x != e[j].x || o[i].y != e[j].y) {
            wj_add(o[i].x, o[i].y, o[i].x, o[i].y);
            wj_add(e[j].x, e[j].y, e[j].x, e[j].y);
        }
        i++; j++;
    }
    if (!g_wj_ev_n) return;
    if (g_ws_start) wj_area(-1, -1, -1, -1, "the editor's");
    else if (common || !on)
        for (int k = 0; k < g_wj_ev_n; k++) wj_area(g_wj_ev[k].x0, g_wj_ev[k].y0, g_wj_ev[k].x1, g_wj_ev[k].y1, "the editor's joins");
    g_wj_ev_n = 0;
}

internal void walls_new_game(void) {
    os_lock_enter(&g_ws_gfx_cs);
    g_ws_gfx_n = 0;
    os_lock_leave(&g_ws_gfx_cs);
    g_ws_fitted_game = 0; g_ws_laid_n = 0; g_wj_ev_n = 0;
    g_ws_pieces = g_ws_posts = g_ws_unsloped = g_ws_skipped = g_ws_no_model = 0;
    g_wj_to_piece = g_wj_to_post = g_wj_gates = 0;
    memset(g_wc, 0, sizeof g_wc); memset(g_wc_pv, 0, sizeof g_wc_pv); g_wc_n = 0; os_atomic_inc(&g_wc_gen);   // (a new map's tiles)
}

internal void walls_install(void) {
    os_lock_init(&g_ws_gfx_cs);
    g_ws_on = g_set.improved_walls;
    g_ws_start = g_set.wall_start_fit;
    g_wj_on = g_ws_on && g_set.wall_joins;
    int of = 0, n = g_ws_on ? patch_wall_piece(hook_wall_piece, &of) + patch_wall_joints(hook_wall_joints, &of) : 0;
    g_bl_on = g_set.building_lean;
    int any = g_ws_on || g_bl_on;
    int more = (any || g_step_end_also ? patch_step_end(hook_step_end) : 0) + (g_ws_on ? patch_gate_convert(hook_gate_convert) : 0);
    int upg = g_ws_on ? patch_upgrade_convert(hook_upgrade_convert) : 0;
    if (g_ws_on) g_unit_converted = walls_converted;
    if (g_wj_on || g_bl_on) g_foundation_laid = walls_laid;
    if (g_ws_on && !upg && g_log) fprintf(g_log, "# walls: the upgrade's conversion NOT hooked\n");
    if ((g_ws_on || g_set.wall_build_preview) && !patch_wall_ghosts(hook_wall_ghosts) && g_log) fprintf(g_log, "# walls: the placement preview NOT hooked\n");
    int pof = 0, pn = g_wj_on || g_bl_on ? patch_place_building(hook_place_building, &pof) : 0;
    int ed = patch_editor_frame(hook_editor_frame);   // whatever the walls say: the hills' shadows read it too (render_shadows.c)
    int df = g_bl_on || g_wj_on ? patch_draw_record_fill(hook_draw_record_fill) : 0;
#ifdef _WIN32
    if ((g_ws_on || g_bl_on) && (!on_module_load("DX7HRDisplay.dll", ws_display_loaded0) || !on_module_load("DX7HRTnLDisplay.dll", ws_display_loaded1)) && g_log)
        fprintf(g_log, "# walls: bent objects - the display DLLs' loads not watchable\n");
    HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");   // PART OF THE MESH: the skirts' arrays
    g_ws_active_ras = lle ? (ws_active_ras_fn)(void *)GetProcAddress(lle, "?GetActiveRasterizer@GERasterizer@@SAPAV1@XZ") : NULL;
#else
    g_ws_active_ras = NULL;   // Linux and macOS have no display DLLs, no Low-Level Engine.dll: no bent draws, no skirts
#endif
    if (g_log) fprintf(g_log, "# walls: wall_skirts=%d wall_build_preview=%d (only the picture)\n", g_set.wall_skirts, g_set.wall_build_preview);
    if (g_set.wall_skirts && !g_ws_active_ras && g_log) fprintf(g_log, "# walls: skirts - the engine's active rasterizer NOT found: no skirts\n");
    if (g_log) fprintf(g_log, "# walls: improved_walls=%d wall_joins=%d wall_start_fit=%d building_lean=%d (%s%s%s%s%s)\n", g_ws_on, g_wj_on, g_ws_start, g_bl_on,
                       !g_ws_on ? "-" : n == of ? "the layout's calls hooked" : n ? "SOME of the layout's calls hooked" : "FAILED",
                       !any ? "" : more == 1 + g_ws_on ? ", the step's end, the gate's" : ", the step's end or the gate's FAILED",
                       !g_wj_on && !g_bl_on ? "" : pn == pof ? ", the buildings' placing" : ", the buildings' placing FAILED",
                       !any ? "" : ed ? ", the editor's" : ", the editor's FAILED",
                       !g_bl_on && !g_wj_on ? "" : df ? ", the objects' drawing" : ", the objects' drawing FAILED");
}
