// THE FRAME, RECORDED (docs/renderer.md "The frame"): the batches are not drawn as the game sends them - each one goes
// into the frame's list with the states it is drawn with (targets, viewport, blend, depth, raster, texture, sampler, its
// vertex and pixel constants as a snapshot shared by the batches in a row that have the same) and its place in the
// upload buffers, and the list is drawn at once (rd3_submit): at the scene's end, or where something else needs the
// context as the game left it - a texture uploaded that a recorded batch draws with, a surface freed, the target read
// back or written by a lock, the 2D path, a Clear, the overlay, the present. What the game draws in its order the list
// keeps in it; the mod's own passes go in at places of their own with the whole frame known: the dynamic shadows' maps
// from this frame's casters before anything is drawn, the terrain receiving them in its own pixel shader
// (render_shadows.c) - not guessed from the order the game's draws come in (the darkening at the units' first draw,
// a depth of its own, the panels' clears copied: what came before, 2026-11-04).
// The upload buffers are a ring written without overwrite: a recorded batch's vertices stay where they are until the
// list is drawn - the ring starts over (discard) only with the list empty: at a scene's end once less than a quarter is
// left (a frame of the busiest base is below a tenth), within one only when it is full (the list drawn first).
// Windows only, as render.c (the #else at the end: what other files use of it).

#ifdef _WIN32
typedef struct {
    ID3D11RenderTargetView *rtv;
    ID3D11DepthStencilView *dsv;
    void *blend, *depth, *raster, *samp;
    ID3D11ShaderResourceView *srv;
    D3D11_VIEWPORT vport;
    int clip;        // cut to sc (left, top, right, bottom in the game's pixels; its raster state's scissor - render_3d.c g_rd3.clip)
    float sc[4];
    D3D11_PRIMITIVE_TOPOLOGY topo;
    int vc, pc;      // the constants' snapshots (g_rf.vcs, pcs)
    void *soft;      // its soft edges are drawn apart, with this depth state (rf_edges); NULL: drawn whole
    int oit;         // its see-through part is the transparency's (render_oit.c): soft is set then
    int sil;         // its part in the silhouettes (render_silhouette.c SIL_), also of a batch that writes no depth
    int wat;         // its place around the water's surface in this list (RF_W_, rf_replay)
    int role, ro;    // the shadows' role (render_shadows.c SH_), the render object drawing it
    UINT at, n;      // the indices in the upload buffer
    INT base;        // the vertices' (in vertices)
    UINT inst, inst_at;  // instances of one list (render_instance.c): how many, where their entries start; 0: a plain draw
    ID3D11ShaderResourceView *wsrv;   // ... their entries' buffer: a chunk's of kept trees (render_tree_chunks.c); NULL the ring's
    ID3D11Buffer *gvb;   // the ground's own vertices (render_ground.c): drawn from them, no indices
    ID3D11ShaderResourceView *gwn;   // the water's: its animation's next frame (render_ground.c rg_water_blend); NULL none
} rf_cmd;
internal struct {
    rf_cmd *cmd;
    rd3_vcb *vcs;
    rd3_pcb *pcs;
    int n, cap, nvc, cap_vc, npc, cap_pc;
    int vc_new, pc_new;     // g_rd3.vc / pc changed since the last snapshot
    LONG replays, forced;   // lists drawn; of them inside a scene (not at its end) - the minute's line
    LONG wraps;             // the ring full within a scene
    LONGLONG qpc_ticks;           // time in drawing the lists (rf_replay: the shadows' maps with them) - the minute's line
    int in_submit;
} g_rf;

internal int rf_grow(void **p, int *cap, int need, size_t size) {
    if (need <= *cap) return 1;
    int c = *cap ? *cap * 2 : 1024;
    while (c < need) c *= 2;
    void *q = realloc(*p, (size_t)c * size);
    if (!q) return 0;
    *p = q;
    *cap = c;
    return 1;
}
#define RF_EDGES_REF 200   // alpha tested at this or more: a tree, its edge a narrow band - not worth drawing a forest twice
// the batch just uploaded into the list, with the states it was collected under (rd3_flush)
internal int oit_batch(void);   // render_oit.c: the batch now has a see-through part for the transparency
internal void rf_record(UINT at, UINT n, INT base) {
    if (g_rf.vc_new || !g_rf.nvc) {
        if (!rf_grow((void **)&g_rf.vcs, &g_rf.cap_vc, g_rf.nvc + 1, sizeof *g_rf.vcs)) return;
        g_rf.vcs[g_rf.nvc++] = g_rd3.vc;
        g_rf.vc_new = 0;
    }
    if (g_rf.pc_new || !g_rf.npc) {
        if (!rf_grow((void **)&g_rf.pcs, &g_rf.cap_pc, g_rf.npc + 1, sizeof *g_rf.pcs)) return;
        g_rf.pcs[g_rf.npc++] = g_rd3.pc;
        g_rf.pc_new = 0;
    }
    if (!rf_grow((void **)&g_rf.cmd, &g_rf.cap, g_rf.n + 1, sizeof *g_rf.cmd)) return;
    rf_cmd *c = &g_rf.cmd[g_rf.n++];
    c->rtv = g_rd3.rtv; c->dsv = g_rd3.dsv;
    c->blend = g_rd3.blend; c->depth = g_rd3.depth; c->raster = g_rd3.raster; c->samp = g_rd3.samp;
    c->srv = g_rd3.srv;
    c->vport = g_rd3.vport;
    c->clip = g_rd3.clip_on;
    memcpy(c->sc, g_rd3.clip, sizeof c->sc);
    c->topo = g_rb.topo;
    c->vc = g_rf.nvc - 1; c->pc = g_rf.npc - 1;
    c->role = (int)g_rd3.vc.shp[0];
    c->ro = g_ro_cur;
    c->soft = g_ro_cur == RO_UNITS && g_rd3.blended && g_rd3.pc.aop[3] && g_rd3.pc.misc[0] < RF_EDGES_REF ? g_rd3.depth_soft : NULL;
    c->oit = oit_batch();
    if (c->oit) c->soft = g_rd3.depth_soft;
    c->sil = g_ro_cur == RO_UNITS ? g_rd3.sil : 0;
    c->at = at; c->n = n; c->base = base;
    c->gvb = NULL;
    c->gwn = NULL;
    c->wsrv = NULL;
    c->inst = c->inst_at = 0;
}
// a list's draws of one triangles' list (render_instance.c): at, n its place in the pool, inst_at where its entries start
// (in w: a chunk's buffer of kept trees' entries; NULL the ring's)
internal void rf_record_inst_w(UINT at, UINT n, UINT inst, UINT inst_at, ID3D11ShaderResourceView *w) {
    int k = g_rf.n;
    rf_record(at, n, 0);
    if (g_rf.n > k) { g_rf.cmd[k].inst = inst; g_rf.cmd[k].inst_at = inst_at; g_rf.cmd[k].wsrv = w; }
}
internal void rf_record_inst(UINT at, UINT n, UINT inst, UINT inst_at) { rf_record_inst_w(at, n, inst, inst_at, NULL); }
// the entries' buffer bound to the vertex shader (t1) by whoever bound it last (rf_bind, the shadows' maps): the batch's own
// set where it differs
internal ID3D11ShaderResourceView *g_rf_wbound;
// the trees' sway by their place in the clock's circle (render_tree_chunks.c, the shader's b6); NULL none made
internal ID3D11Buffer *g_tc_swb;
// the batch's draw call (its index buffer the ring's, or the instances' pool)
internal void rf_call(ID3D11DeviceContext *x, const rf_cmd *c) {
    ID3D11ShaderResourceView *w = c->wsrv ? c->wsrv : g_rd3.wsrv;
    if (w != g_rf_wbound) { ID3D11DeviceContext_VSSetShaderResources(x, 1, 1, &w); g_rf_wbound = w; }
    if (c->inst) {
        if (!g_in_pool) { ID3D11DeviceContext_IASetIndexBuffer(x, g_in_ib, DXGI_FORMAT_R32_UINT, 0); g_in_pool = 1; }
        ID3D11DeviceContext_DrawIndexedInstanced(x, c->n, c->inst, c->at, 0, c->inst_at);
        return;
    }
    if (g_in_pool) { ID3D11DeviceContext_IASetIndexBuffer(x, g_rd3.ib, DXGI_FORMAT_R32_UINT, 0); g_in_pool = 0; }
    ID3D11DeviceContext_DrawIndexed(x, c->n, c->at, c->base);
}
// the instance stream, slot 1
internal void rf_bind_ids(ID3D11DeviceContext *x) {
    UINT stride = 4, off = 0;
    ID3D11DeviceContext_IASetVertexBuffers(x, 1, 1, &g_in_ids, &stride, &off);
}

// THE GROUND KEPT (render_3d.c "the frame during a step"): a frame drawn while the simulation runs a step skips the
// render objects' update, and the ground's draw draws nothing without it (the ground's patches are made in the update,
// with the units' visible region - that update can't run alone). So each frame's ground batches are kept on the CPU as
// they are flushed - vertices, indices, world matrices, states, constants - and a frame during a step draws the last
// frame's again in the ground's place. The camera moved since (scrolling goes on, on this thread: camera.c) is the
// list's to show (rf_shift, below) - the vertices stay as they were placed, the shadows' maps with them.
// the interface's (g_ku) hold their surface too: drawn again, its pixels are uploaded if they changed since - a text
// the game wrote anew after the last update (the population's count) was drawn empty in the frames without one
typedef struct { rf_cmd c; rd3_vcb vc; rd3_pcb pc; int v0, nv, i0, ni, w0, nw, morph; rd_surface *src; int keyed; } rf_kept;
typedef struct {
    rb_vertex *v;
    uint32_t *i;
    rb_world *w;
    rf_kept *b;
    int nv, ni, nw, nb, cap_v, cap_i, cap_w, cap_b;
} rf_ground;
internal int rf_camera_view(float *v, const float *m);
internal rf_ground g_kg;   // the last frame drawn with an update (a frame during a step records none)
internal rf_ground g_kw;   // its water (the same: rf_water_again)
internal int g_kw_surface = -1;   // of those the surface's (the ones before the fifth queue's effects: render_ground.c rg_hook); -1 not known
internal rf_ground g_ks;   // the game's shadows' decals, the farms' fields: the same (their draw, as the ground's, draws
                           // nothing during a step - every frame drawn during one showed the farms without their fields,
                           // the player 2026-11-06: "farms flicker in visibility", the pipe's record: fields 0 in those)
// the farms' stalks among g_ks's vertices, swayed again in the frames during a step (collect.c fsw_tags_*)
internal void fsw_tags_clear(void);
internal void fsw_tags_keep(int v0);
internal void fsw_tags_apply(int v0, int nv);
internal void fsw_pend_clear(void);
internal void fsw_rb_tag(uint32_t base, uint32_t nv);
// The interface's draws too, for the frames without the game's update at all (render_3d.c g_rwl_bare: the interface's
// lock held by a thread waiting to write): each form's DrawPolygons draws the list its CopyData (the interface's update)
// made for the frame and empties it - the command buttons, the cancel button while placing a building, parts of the
// minimap were missing from every such frame (the player at stepload 1000: they flickered after a click; the pipe's
// record bare: 26000 pixels a frame, the buttons). Recorded in every frame whose interface was updated, steps' too.
internal rf_ground g_ku;
// And the text: the game draws it after the render objects, from what the interface's draw left for it (the chat, the
// messages, the line at the top: 2 to 44 batches a frame outside any render object, onto the interface's target) - a
// frame without the update replays the interface's batches instead of its draw, and the text was left out: every such
// frame showed the text dim, what the interface's own batches hold of it (the player, 2026-11-11: "text flickers too
// (messages and ui)"; record bare: 45000 - 56000 pixels of the messages a frame). From the end of the interface's draw in
// a frame with its update to the present (the mouse cursor is the present's), what is drawn outside the render objects
// is kept with it.
internal int g_ku_text;
internal int g_rwl_bare_now;   // this frame goes without the game's update (render_3d.c rd_hook_graphics_update)
internal int g_kg_skip;   // this frame is drawn during a step: nothing recorded
internal LONG g_kg_drawn; // ground batches drawn again (the pipe's picture)
internal float g_kg_eye[3];   // the camera's eye at the last update (the pipe's picture camtrace)
internal float g_kg_view[16];    // the camera's view at the last update: the ground's camera space is made from it
internal int g_kg_view_ok;
internal float g_kg_view_ground[16];   // the camera's view the ground and the water were put into its space with
internal int g_kg_view_ground_ok;
internal void rf_ground_clear(rf_ground *g) {
    for (int k = 0; k < g->nb; k++) {
        D3D_RELEASE(g->b[k].c.srv);
        if (g->b[k].src) rd_sf_release(g->b[k].src);
    }
    g->nv = g->ni = g->nw = g->nb = 0;
    if (g == &g_ks) fsw_tags_clear();
}
// A target or depth buffer freed (render.c rd_surface_free): what is kept to be drawn again holds its views without a
// reference - the kept batches here, the ground's states (render_ground.c) - and a frame during a step bound them freed.
// The game makes its targets anew at another resolution: the editor's Test, into a game of another size, died at the
// first such frame (the player, 2026-11-11: "game died", in d3d11 under rd3_bars with the kept ground's target). A
// store that drew on it is dropped (the next frame with an update records it anew); the current target forgotten too.
internal int rg_target_gone(ID3D11RenderTargetView *rtv, ID3D11DepthStencilView *dsv);   // render_ground.c
internal void rf_target_gone(ID3D11RenderTargetView *rtv, ID3D11DepthStencilView *dsv) {
    if (!rtv && !dsv) return;
    rf_ground *const kept[4] = { &g_kg, &g_kw, &g_ks, &g_ku };
    int dropped = 0;
    for (int j = 0; j < 4; j++)
        for (int k = 0; k < kept[j]->nb; k++)
            if ((rtv && kept[j]->b[k].c.rtv == rtv) || (dsv && kept[j]->b[k].c.dsv == dsv)) { rf_ground_clear(kept[j]); dropped++; break; }
    int states = rg_target_gone(rtv, dsv);
    if (dropped || states)
        log_locked("# render: a %s freed that frames during a step would draw on again: %d kept stores dropped, the ground's states of %d forgotten\n",
                   rtv ? "target" : "depth buffer", dropped, states);
    if (rtv && g_rd3.rtv == rtv) g_rd3.rtv = NULL;
    if (dsv && g_rd3.dsv == dsv) g_rd3.dsv = NULL;
}
// a view that is the identity: a draw in pixels (the 2D mode's)
internal int rf_pixels(const float *view) {
    static const float ident[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
    int same = 1;
    for (int i = 0; i < 16; i++) same &= view[i] == ident[i];
    return same;
}
// the batch being flushed (rd3_flush, before its matrices' place is added), when it is the ground's - not what the ground's
// pass draws in pixels: an airport's lines to its targets (rf_ground_lines), which kept stood where the last update's camera
// had put them
internal void rf_keep_ground(void) {
    if (g_ro_cur == RO_TERRAIN && rf_pixels(g_rd3.vc.view)) return;
    int text = g_ro_cur < 0 && g_ku_text && !g_rwl_bare_now;   // the interface's text (g_ku_text)
    if (!text && (g_ro_cur == RO_UI ? g_rwl_bare_now : g_kg_skip || (g_ro_cur != RO_TERRAIN && g_ro_cur != RO_WATER && g_ro_cur != RO_SHADOWS)))
        return;
    rf_ground *g = text || g_ro_cur == RO_UI ? &g_ku : g_ro_cur == RO_WATER ? &g_kw : g_ro_cur == RO_SHADOWS ? &g_ks : &g_kg;
    if (!rf_grow((void **)&g->b, &g->cap_b, g->nb + 1, sizeof *g->b) || !rf_grow((void **)&g->v, &g->cap_v, g->nv + g_rb.nv, sizeof *g->v)
        || !rf_grow((void **)&g->i, &g->cap_i, g->ni + g_rb.ni, sizeof *g->i) || !rf_grow((void **)&g->w, &g->cap_w, g->nw + g_rb.nw, sizeof *g->w))
        return;
    rf_kept *b = &g->b[g->nb++];
    memset(&b->c, 0, sizeof b->c);
    b->c.rtv = g_rd3.rtv; b->c.dsv = g_rd3.dsv;
    b->c.blend = g_rd3.blend; b->c.depth = g_rd3.depth; b->c.raster = g_rd3.raster; b->c.samp = g_rd3.samp;
    b->c.srv = g_rd3.srv;
    if (b->c.srv) ID3D11ShaderResourceView_AddRef(b->c.srv);
    b->c.vport = g_rd3.vport;
    b->c.clip = g_rd3.clip_on;
    memcpy(b->c.sc, g_rd3.clip, sizeof b->c.sc);
    b->c.topo = g_rb.topo;
    b->morph = g_rb.morph;
    b->src = g == &g_ku && g_rd3.srv && g_rd3.srv_of && g_rd3.srv_of->kind != RK_TARGET ? g_rd3.srv_of : NULL;
    b->keyed = g_rd3.srv_keyed;
    if (b->src && !rd_sf_addref_live(b->src)) b->src = NULL;   // a texture being freed: drawn again from its view (c.srv)
    b->vc = g_rd3.vc; b->pc = g_rd3.pc;
    b->v0 = g->nv; b->nv = g_rb.nv; b->i0 = g->ni; b->ni = g_rb.ni; b->w0 = g->nw; b->nw = g_rb.nw;
    if (g == &g_ks) fsw_tags_keep(b->v0);
    memcpy(g->v + g->nv, g_rb.v, (size_t)g_rb.nv * sizeof *g->v);
    memcpy(g->i + g->ni, g_rb.i, (size_t)g_rb.ni * sizeof *g->i);
    memcpy(g->w + g->nw, g_rb.w, (size_t)g_rb.nw * sizeof *g->w);
    g->nv += g_rb.nv; g->ni += g_rb.ni; g->nw += g_rb.nw;
}
// the render objects' update: a frame drawn as before (skip 0) - its ground recorded anew - or during a step (skip 1:
// the last one's drawn again - the units' view is that frame's update's; one frame older was one frame's camera move
// off - the ground and the debris on it jumped against each other while scrolling, the player 2026-11-05)
internal void rf_camera_frame(void);
internal void rf_view_now(void);
internal void rf_depth_frame(void);
// The ground's margin ([display] ground_margin; the pipe: picture margin): the kept ground is the last update's visible
// region, the screen's - a frame during a long step that had scrolled or zoomed out past it showed the sky (the
// player's 8000-unit save: half the screen before the next update). The region is made by the ground's update through
// the viewport's rectangle (UpdateVisibleTerrain: the tiles under the frustum's eight corners, the far plane's with
// them - 58 x 57 tiles on that save at the screen's own): the rectangle widened about its centre by 1 + the margin for
// that call, the region grows with it - the ground drawn beyond the screen, the units' collection walking its rows
// (their models still tested against the true view). The mesh's arrays hold 101 x 101 tiles and nothing checks it:
// the region's size is worked out first as GetFrustrumWorldPoints and GetTileRowsInVolume would make it (the corners
// by the engine's own DenormalizePerspectivePoint, their box on the map) and the factor taken back until it is at most
// GM_TILES - estimated from the last region instead, a zoom out between two updates went to 95 tiles.
// Toward the camera (the player: "the ground should extend 1 or two tiles more under the camera ... zooming out or
// moving down still exposes void"). GetTileRowsInVolume takes the hull of the eight corners, and toward the camera it
// narrows to the near ones - at the viewport's near depth, which the game sets about at the region's nearest ground
// (19.3 at zoom 1 on that save, 0.1 at zoom 0.5): the region ended at the screen's bottom edge, a point under the
// camera. The far corners (depth 58) reach far forward and to the sides by themselves. So the near depth for the
// call is the viewport's / (1 + the margin) less GM_BEHIND times the margin - below 0 the corners lie behind the eye,
// mirrored (GetFrustrumWorldPoints: the rectangle's point times the depth through the camera's inverse): -8.6 at zoom
// 1, -12 at zoom 0.5, the hull's near end wide behind the camera's foot; the bottom of the rectangle 1 + twice the
// margin; and at the cap the top gives way first (g_gm_kt), then the sides (g_gm_k), then the near end, the bottom
// last.
#define GM_TILES 88
#define GM_CLIP 4.0f    // the clip codes' planes (rf_to_camera, below)
#define GM_BEHIND 12.0f // the region's near depth: the viewport's / (1 + the margin) less this times the margin
internal float g_gm_margin = 1.0f;
internal float g_gm_k;          // the factor of the last region: its sides
internal float g_gm_kt;         // its top
internal float g_gm_kb;         // its bottom
internal float g_gm_near;       // its near depth (0: the viewport's)
internal float g_gm_depths[2];  // the viewport's near and far depths then
internal long g_gm_size[2];     // its size, tiles less one (the mesh's)
internal long g_gm_pred;        // and as worked out before (the larger side)
typedef void (__thiscall *gm_denorm_fn)(const void *viewport, const float *p, float depth, float *out);
internal gm_denorm_fn g_gm_denorm;
// The region's polygons: UpdateVisibleTerrain takes them from two pools in the mesh and checks neither - the ground's
// 12000 (a tile's two, two more for each of up to four neighbours' textures blended over it, four for a map edge's
// skirt) and the water's 5000 (a water tile's two), each followed by its vertex grid. Twice the screen's region over
// the sea ran the water's into its grid, the grid's vertices then written over the polygons (the player's 8000-unit
// save, 2026-11-05: TransformToCamera reading a water polygon's vertex at 4). The pools moved to the mod's, room for
// the whole 101 x 101 grid at the most each tile can have (address space: the pages taken as they are written); no
// margin without them. The polygons the last update made, the most since the minute's line: ground, water.
#define GM_GRID 101
#define GM_GROUND_POLYS (GM_GRID * GM_GRID * 10 + 4 * GM_GRID * 4 + 1024)
#define GM_WATER_POLYS (GM_GRID * GM_GRID * 2)
internal int g_gm_pools;        // the two moved (2), else the mesh's own
internal unsigned long g_gm_polys[2], g_gm_polys_max[2];
internal int rf_ground_pools_install(void) {
    size_t g = (size_t)GM_GROUND_POLYS * terrain_polygon_size(), w = (size_t)GM_WATER_POLYS * terrain_polygon_size();
    uint8_t *p = VirtualAlloc(NULL, g + w, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!p) return 0;
    g_gm_pools = terrain_pools_move(p, p + g);
    return g_gm_pools;
}
// the eight corners of the frustum through rectangle r on the map, as GetFrustrumWorldPoints makes them; 0: not known
internal int rf_corners(const void *viewport, const float *r, float (*w)[3]) {
    float s = viewport_scale(viewport);
    if (!g_gm_denorm || !(s != 0)) return 0;
    const float *c = viewport_centre(viewport);
    float x0 = r[1], x1 = r[2], y0 = r[3], y1 = r[0];
    if (x1 - x0 <= 2) x1 = x0 + 2;   // as GetFrustrumWorldPoints
    if (y1 - y0 <= 2) y1 = y0 + 2;
    for (int i = 0; i < 8; i++) {
        float p[3] = { ((i & 1 ? x1 : x0) - c[0]) / s, -((i & 2 ? y1 : y0) - c[1]) / s, (float)(i >> 2) };
        g_gm_denorm(viewport, p, i & 4 ? viewport_far(viewport) : viewport_near(viewport), w[i]);
        for (int a = 0; a < 2; a++) if (!(w[i][a] > -1e6f && w[i][a] < 1e6f)) return 0;
    }
    return 1;
}
// the larger side of the region the frustum through rectangle r would give, tiles less one (-1: not known)
internal long rf_region_size(const void *viewport, const float *r) {
    ee_map *map = game_map();
    float w[8][3];
    if (!map || !rf_corners(viewport, r, w)) return -1;
    float lo[2] = { 1e30f, 1e30f }, hi[2] = { -1e30f, -1e30f };
    for (int i = 0; i < 8; i++)
        for (int a = 0; a < 2; a++) {
            if (w[i][a] < lo[a]) lo[a] = w[i][a];
            if (w[i][a] > hi[a]) hi[a] = w[i][a];
        }
    float top = (float)map_get_size(map) - 1;
    long big = 0;
    for (int a = 0; a < 2; a++) {
        float l = lo[a] < 0 ? 0 : lo[a] > top ? top : lo[a], h = hi[a] < 0 ? 0 : hi[a] > top ? top : hi[a];
        long n = (long)floorf(h) - (long)floorf(l);
        if (n > big) big = n;
    }
    return big;
}
// the rectangle r (bottom, left, right, top) widened about was' centre: its sides by k, its bottom by kb, its top by kt
internal void rf_scale_rect(float *r, const float *was, float k, float kb, float kt) {
    float cx = (was[1] + was[2]) * 0.5f, cy = (was[0] + was[3]) * 0.5f;
    r[1] = cx + (was[1] - cx) * k; r[2] = cx + (was[2] - cx) * k;
    r[0] = cy + (was[0] - cy) * kb; r[3] = cy + (was[3] - cy) * kt;
}
// A zoom out under way (the player: "do you consider that the flat zoom out moves many tiles backward first before
// gaining real height?"): the camera's ride from zoom 0.2 to 1 takes the eye about 24 tiles back over the ground
// before it climbs, and the frames drawn during a step until the next update show the ground made for the eye of
// that update - the screen's bottom third the sky in nearly every frame of the ride (the 8000-unit save under 300 ms
// steps, a zoom out from 0.2). A region reaching further behind did nothing: TransformToCamera marks each vertex
// against the view's planes, all through the eye, and leaves out a triangle wholly behind one of them - the ground
// behind the eye is always below its bottom plane. So for the ground's update the viewport's camera is pulled back
// over the ground to where the ride ends (the end made as the camera's step makes it, at blend 1), its turn and
// height kept and its far plane longer by as much - the region, the marks and the ground's camera space all of that
// camera - and set back after (GEViewport::SetCamera both times: its inverse and projections made again). The
// ground's view to correct from is the camera TransformToCamera ran with (g_kg_view_ground, rf_to_camera).
typedef void (__thiscall *gm_set_camera_fn)(void *viewport, const float *t);
internal gm_set_camera_fn g_gm_set_camera;
internal void *g_gm_viewport;           // the map's viewport, as the region's call gets it
internal float g_gm_ride;               // how far the last update's camera was pulled back (the pipe's picture)
internal float g_gm_pull[16], g_gm_was[16], g_gm_far_was;
internal float g_gm_rest_zoom;          // the camera's zoom when its last ride ended
#define GM_RIDE_MAX 30.0f               // tiles; the longest zoom out rides about 24 (above)
internal int g_gm_pulled;
internal void rf_pull_begin(void) {
    g_gm_pulled = 0;
    g_gm_ride = 0;
    if (!g_gm_viewport || g_gm_pools < 2 || !(g_gm_margin > 0)) return;
    if (!g_gm_set_camera) {
        HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
        if (lle) g_gm_set_camera = (gm_set_camera_fn)(void *)GetProcAddress(lle, "?SetCamera@GEViewport@@QAEXABVGETransformation@@@Z");
        if (!g_gm_set_camera) return;
    }
    ee_camera *cam = game_camera();
    if (!cam || camera_fixed_view()) return;
    // only a zoom out: its zoom above where the last ride ended. A pan's ride has the same zoom, and on a map made new
    // in the editor its end lay 42 tiles from the eye - the ground made for that camera, the sky blue for as long as
    // an arrow key was held (the player, 2026-11-08)
    float zoom = camera_get_zoom(cam);
    if (!(camera_get_blend(cam) < 1)) { g_gm_rest_zoom = zoom; return; }
    if (!(zoom > g_gm_rest_zoom)) return;   // (a snap too: the wheel's notch jumps, camera.c camera_zoom_at_mouse)
    const float *m = viewport_camera(g_gm_viewport), *at = camera_look_at(cam);
    float end[16];
    camera_make_transformation(cam, end, 1.0f);
    float ex = end[3] - at[0], ey = end[7] - at[1], nx = m[3] - at[0], ny = m[7] - at[1];
    if (ex * ex + ey * ey <= nx * nx + ny * ny) return;   // a zoom in: the eye comes nearer
    float dx = end[3] - m[3], dy = end[7] - m[7];
    if (dx * dx + dy * dy > GM_RIDE_MAX * GM_RIDE_MAX) return;
    g_gm_ride = sqrtf(dx * dx + dy * dy);
    memcpy(g_gm_was, m, sizeof g_gm_was);
    memcpy(g_gm_pull, m, sizeof g_gm_pull);
    g_gm_pull[3] = end[3];
    g_gm_pull[7] = end[7];
    g_gm_set_camera(g_gm_viewport, g_gm_pull);
    float *depth = viewport_far_at(g_gm_viewport);
    g_gm_far_was = *depth;
    *depth += g_gm_ride;
    g_gm_pulled = 1;
}
internal void rf_pull_end(void) {
    if (!g_gm_pulled) return;
    *viewport_far_at(g_gm_viewport) = g_gm_far_was;
    g_gm_set_camera(g_gm_viewport, g_gm_was);
    g_gm_pulled = 0;
}
// PAST THE MESH'S ARRAYS (a camera further back than the 88 tiles' region can follow - the ground and the water are the map's
// by then, render_ground.c): the rows the units and trees are collected from are made here, as GetTileRowsInVolume makes
// them - for each row of the map the hull of the frustum's eight corners on the map, within the map's own row - and the
// game's UpdateVisibleTerrain gets a nearer far depth and if need be a smaller rectangle, so that its region fits: what is
// left of its use (the highlights on the ground) is the part near the camera's foot. Two lists: the simulation's copy reads them.
#define VR_MAX 4096
typedef struct { int n; long y[VR_MAX], x0[VR_MAX], x1[VR_MAX]; } vr_list;
internal vr_list g_vr[2];
internal volatile LONG g_vr_cur = -1;   // the list in use, -1: the game's rows
internal unsigned long vr_rows(const void *mesh) { LONG c = g_vr_cur; return c < 0 ? terrain_rows(mesh) : (unsigned long)g_vr[c].n; }
internal void vr_row(const void *mesh, unsigned long i, long *y, long *x0, long *x1) {
    LONG c = g_vr_cur;
    if (c < 0) { terrain_row(mesh, i, y, x0, x1); return; }
    *y = g_vr[c].y[i]; *x0 = g_vr[c].x0[i]; *x1 = g_vr[c].x1[i];
}
// the span of a segment within the band of row y (y .. y + 1)
internal void vr_band(const float *a, const float *b, float y, float *lo, float *hi) {
    float ya = a[1], yb = b[1];
    if (fmaxf(ya, yb) < y || fminf(ya, yb) > y + 1) return;
    float t0 = 0, t1 = 1;
    if (ya != yb) {
        float p = (y - ya) / (yb - ya), q = (y + 1 - ya) / (yb - ya);
        t0 = fmaxf(0, fminf(p, q)); t1 = fminf(1, fmaxf(p, q));
    }
    float x0 = a[0] + (b[0] - a[0]) * t0, x1 = a[0] + (b[0] - a[0]) * t1;
    *lo = fminf(*lo, fminf(x0, x1)); *hi = fmaxf(*hi, fmaxf(x0, x1));
}
internal void vr_make(const void *viewport, const float *was) {
    ee_map *map = game_map();
    float w[8][3], r[4];
    rf_scale_rect(r, was, 1.1f, 1.2f, 1.1f);   // a little beyond the screen: a step's frames move the camera without the rows
    if (!map || !rf_corners(viewport, r, w)) { g_vr_cur = -1; return; }
    vr_list *o = &g_vr[g_vr_cur == 0 ? 1 : 0];
    int size = (int)map_get_size(map), n = 0;
    float ylo = 1e30f, yhi = -1e30f;
    for (int i = 0; i < 8; i++) { ylo = fminf(ylo, w[i][1]); yhi = fmaxf(yhi, w[i][1]); }
    int y0 = (int)floorf(ylo), y1 = (int)floorf(yhi);
    if (y0 < 0) y0 = 0;
    for (int y = y0; y <= y1 && y < size && n < VR_MAX; y++) {
        float lo = 1e30f, hi = -1e30f;
        for (int i = 0; i < 8; i++) for (int j = i + 1; j < 8; j++) vr_band(w[i], w[j], (float)y, &lo, &hi);
        if (lo > hi) continue;
        const int *row = map_view_row(map, (unsigned)y);
        int first = row[0], last = row[0] + row[1] - 1, x0 = (int)floorf(lo), x1 = (int)floorf(hi);
        if (x0 < first) x0 = first;
        if (x1 > last) x1 = last;
        if (x0 > x1) continue;
        o->y[n] = y; o->x0[n] = x0; o->x1[n] = x1; n++;
    }
    o->n = n;
    g_vr_cur = o == &g_vr[0] ? 0 : 1;
}
// What lies on the ground - a farm's fields, the roads, the craters - the effects' update finds by the mesh's visible rows too,
// reading the vector itself, no call to hook: with the region cut down past the arrays only those round the camera's foot came
// (the player, 2026-11-10: "on heiger zoom, the farms only render when being somewhat centered"). Through that update the
// vector holds the rows made above.
internal long g_vr_flat[VR_MAX][3];
internal void vr_effects_update(ee_ro_effects *o) {
    ee_map *map = game_map();
    LONG c = g_vr_cur;
    if (c < 0 || !map) { ro_effects_update(o); return; }
    const vr_list *l = &g_vr[c];
    for (int i = 0; i < l->n; i++) { g_vr_flat[i][0] = l->y[i]; g_vr_flat[i][1] = l->x0[i]; g_vr_flat[i][2] = l->x1[i]; }
    long **rows = map_visible_rows_at(map), *first = rows[0], *end = rows[1];
    rows[0] = g_vr_flat[0];
    rows[1] = g_vr_flat[0] + l->n * 3;
    ro_effects_update(o);
    rows[0] = first;
    rows[1] = end;
}
// the region the game's update may make: far depth, then the rectangle, drawn in until it fits the arrays; 0: it can't be told
internal int rf_region_fit(void *viewport, float *r, const float *was) {
    float *fd = viewport_far_at(viewport), lowest = viewport_near(viewport) + 2, k = 1;
    for (int tries = 0; tries < 48; tries++) {
        long n = rf_region_size(viewport, r);
        if (n < 0) return 0;
        if (n <= GM_TILES) return 1;
        if (*fd * 0.9f > lowest) *fd *= 0.9f;
        else { k *= 0.9f; rf_scale_rect(r, was, k, k, k); }
    }
    return 0;
}
internal void __thiscall rf_hook_terrain_visible(void *mesh, const void *camera, void *viewport, unsigned long a, unsigned long b,
                                                 unsigned long c, uint8_t fixed) {
    g_gm_viewport = viewport;
    if (!g_gm_denorm) {
        HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
        if (lle) g_gm_denorm = (gm_denorm_fn)(void *)GetProcAddress(lle, "?DenormalizePerspectivePoint@GEViewport@@QBEXABVGE3DPoint@@MAAV2@@Z");
    }
    // the camera pulled back (rf_pull_begin) for the region too - unless its region at the screen's own rectangle is
    // beyond the mesh's arrays already: then as it was
    if (g_gm_pulled) {
        long n0 = rf_region_size(viewport, viewport_rect(viewport));
        if (n0 >= 0 && n0 <= GM_TILES) camera = g_gm_pull;
        else rf_pull_end();
    }
    float *r = viewport_rect(viewport), was[4], far0 = viewport_far(viewport);
    memcpy(was, r, sizeof was);
    long full = fixed ? -1 : rf_region_size(viewport, r);
    int over = full > GM_TILES, fits = 1;
    if (over) vr_make(viewport, was);
    else g_vr_cur = -1;
    // the fixed camera's frustum is the orthographic one: as it was; without the pools the mesh's own would overflow
    int on = !fixed && g_gm_pools >= 2 && !over;
    float k = on ? 1.0f + g_gm_margin : 1.0f, kt = k, kb = on ? 1.0f + 2.0f * g_gm_margin : 1.0f;
    // the near depth (above): the corners there behind the eye with a margin, mirrored - GetFrustrumWorldPoints takes
    // the rectangle's points times the depth through the camera's inverse
    float *nd = viewport_near_at(viewport), near0 = *nd, behind = on ? GM_BEHIND * g_gm_margin : 0;
    long n = -1;
    for (int tries = 0; kb > 1.0f; tries++) {
        *nd = near0 / k - behind;
        rf_scale_rect(r, was, k, kb, kt);
        n = rf_region_size(viewport, r);
        if (n >= 0 && n <= GM_TILES) break;
        if (n < 0 || tries == 24) k = kt = kb = 1.0f;   // the top first, the sides, behind, the bottom last (above)
        else if (kt > 1.02f) kt = 1.0f + (kt - 1.0f) * 0.7f;
        else if (k > 1.02f) { kt = 1.0f; k = 1.0f + (k - 1.0f) * 0.7f; }
        else if (behind > 0.3f) { kt = k = 1.0f; behind *= 0.7f; }
        else { kt = k = 1.0f; behind = 0; kb = 1.0f + (kb - 1.0f) * 0.7f; }
    }
    if (kb <= 1.0f) { k = kt = kb = 1.0f; behind = 0; *nd = near0; memcpy(r, was, sizeof was); n = rf_region_size(viewport, r); }
    if (over) fits = rf_region_fit(viewport, r, was);
    if (fits) terrain_visible(mesh, camera, viewport, a, b, c, fixed);
    *viewport_far_at(viewport) = far0;
    memcpy(r, was, sizeof was);
    g_gm_near = kb > 1.0f ? *nd : 0;
    *nd = near0;
    const long *sz = terrain_mesh_visible_size(mesh);
    g_gm_size[0] = sz[0]; g_gm_size[1] = sz[1];
    g_gm_k = k;
    g_gm_kt = kt;
    g_gm_kb = kb;
    g_gm_depths[0] = near0; g_gm_depths[1] = viewport_far(viewport);
    g_gm_pred = n;
    for (int w = 0; w < 2; w++) {
        g_gm_polys[w] = terrain_polygons(mesh, w);
        if (g_gm_polys[w] > g_gm_polys_max[w]) g_gm_polys_max[w] = g_gm_polys[w];
    }
}
// The region's polygons are drawn only where they reach into the view: the display DLL's TransformToCamera (the
// ground's update, every one - the rasterizer's +0x10c) gives each vertex of the region its clip codes - against the
// viewport's left and right planes (stored), its top and bottom (made in the call from the field of view; the
// orthographic camera's: the rectangle) and its near and far depths - and a polygon wholly outside one is left out.
// With the region alone widened the draws stayed the screen's (the pipe's rprobe: 30 ground draws, 3900 vertices at
// either margin; the kept ground's depth 17 - 37 at any margin, the far plane at 50). So for that call the view is
// widened - the stored side normals' depth part times GM_CLIP (their slope's tangent), normalized; the field of view to
// 2 atan(GM_CLIP tan(fov / 2)) for the top and bottom; the rectangle as the region's; in the T&L DLL the near depth the
// region's, at least 0.05 - in both display DLLs (their vtables, at their load: render.c render_display_loaded). The
// region decides what ground there is: by the region's factors the planes still cut into it - through the eye, each a
// line on the ground from the camera's foot (triangles of sky in the bottom corners after a zoom out from 0.5 to 1
// during a step), the bottom's and the near depth level across the screen.
// the viewport's four stored side planes widened by k (each normal's depth part times it, normalized) - the stored
// ones into was; and put back
internal void rf_view_widen(void *viewport, float k, float was[4][3]) {
    for (int p = 0; p < 4; p++) {
        float *n = viewport_side_normal(viewport, p), x = n[0], y = n[1] * k, z = n[2], len = sqrtf(x * x + y * y + z * z);
        memcpy(was[p], n, sizeof was[p]);
        if (len > 0) { n[0] = x / len; n[1] = y / len; n[2] = z / len; }
    }
}
internal void rf_view_restore(void *viewport, float was[4][3]) {
    for (int p = 0; p < 4; p++) memcpy(viewport_side_normal(viewport, p), was[p], sizeof was[p]);
}
typedef void (__thiscall *gm_to_camera_fn)(void *ras, void *mesh, void *viewport, float dt, uint8_t a, uint8_t b);
internal gm_to_camera_fn g_gm_to_camera[2];   // DX7HRDisplay.dll's, DX7HRTnLDisplay.dll's
internal void rf_to_camera(int i, void *ras, void *mesh, void *viewport, float dt, uint8_t a, uint8_t b) {
    float *r = viewport_rect(viewport), was[4], planes[4][3], *fov = viewport_fov_at(viewport), fov0 = *fov;
    float k = g_gm_k, kb = g_gm_kb, kv = k > 1.0f || kb > 1.0f ? fmaxf(GM_CLIP, kb) : 1.0f;   // the planes' (above)
    float *nd = viewport_near_at(viewport), near0 = *nd;
    memcpy(was, r, sizeof was);
    if (kv > 1.0f) {
        rf_scale_rect(r, was, k, kb, g_gm_kt);
        if (fov0 > 0 && fov0 < 3.0f) *fov = 2.0f * atanf(kv * tanf(fov0 * 0.5f));
        rf_view_widen(viewport, kv, planes);
        // the near depth in the T&L DLL only: the other projects the vertices itself
        if (i == 1 && g_gm_near != 0 && g_gm_near < near0) *nd = fmaxf(g_gm_near, 0.05f);
    }
    LONGLONG t0 = qpc_ticks();
    g_gm_to_camera[i](ras, mesh, viewport, dt, a, b);
    g_ct_part[4] += qpc_ticks() - t0;
    g_kg_view_ground_ok = rf_camera_view(g_kg_view_ground, viewport_camera(viewport));   // its space (rf_pull_begin)
    if (kv > 1.0f) {
        memcpy(r, was, sizeof was);
        *fov = fov0;
        *nd = near0;
        rf_view_restore(viewport, planes);
    }
}
// The objects' margin ([display] object_margin; the pipe: picture objects): the units, trees and buildings are cut to
// the screen twice - the units' collection tests each object's model against the view (GEPhysicalModel::Intersects),
// the display DLL each model it draws (GERasterizer::IsPerspectiveModelVisible), both by the viewport's stored side
// planes - so a frame during a step that had scrolled showed the ground beyond the screen bare, the objects there
// came with the next update (the player: "one extra tile before trees and units vanish would be good"). One that fails
// is tested again with the planes widened by 1 + the margin (render_shadows.c's hooks of both tests, which pass the
// casters toward the sun the same way).
internal float g_om_margin = 0.1f;
internal LONG g_om_passed;   // objects passed by the margin
internal uint8_t rf_object_again(const void *model, const void *viewport, uint8_t flag) {
    if (!(g_om_margin > 0)) return 0;
    float was[4][3];
    rf_view_widen((void *)viewport, 1.0f + g_om_margin, was);
    uint8_t r = model_intersects(model, viewport, flag);
    rf_view_restore((void *)viewport, was);
    if (r) g_om_passed++;
    return r;
}
internal void __thiscall rf_hook_to_camera0(void *ras, void *mesh, void *viewport, float dt, uint8_t a, uint8_t b) { rf_to_camera(0, ras, mesh, viewport, dt, a, b); }
internal void __thiscall rf_hook_to_camera1(void *ras, void *mesh, void *viewport, float dt, uint8_t a, uint8_t b) { rf_to_camera(1, ras, mesh, viewport, dt, a, b); }
// a display DLL loaded: its TransformToCamera hooked (1 done)
internal int rf_ground_display_loaded(HMODULE m, const char *name) {
    int i = strstr(name, "TnL") != NULL;
    void *f = (void *)GetProcAddress(m, "?TransformToCamera@DX7Rasterizer@@UAEXAAVGETerrainMesh@@AAVGEViewport@@M_N2@Z");
    if (!f || g_gm_to_camera[i]) return 0;
    g_gm_to_camera[i] = (gm_to_camera_fn)f;
    return replace_rdata_ptr(m, f, i ? (void *)rf_hook_to_camera1 : (void *)rf_hook_to_camera0) > 0;
}
internal void rd3_shadow_new_frame(void);   // render_shadows.c: the water's fading for the new frame
internal void shadow_light_read(void);     // render_shadows.c: the game's light for this frame
internal void rf_ground_frame(int skip) {
    g_ku_text = 0;
    g_kg_skip = skip;
    shadow_light_read();
    rf_camera_frame();
    rf_depth_frame();
    rf_view_now();
    if (!g_rwl_bare_now) rf_ground_clear(&g_ku);
    if (skip) return;
    rd3_shadow_new_frame();
    ee_camera *cam = game_camera();
    if (!cam) return;
    const float *m = (const float *)camera_transformation_at(cam);
    g_kg_eye[0] = m[3]; g_kg_eye[1] = m[7]; g_kg_eye[2] = m[11];
    g_kg_view_ok = rf_camera_view(g_kg_view, m);
    rf_ground_clear(&g_kg);
    rf_ground_clear(&g_kw);
    g_kw_surface = -1;
    rf_ground_clear(&g_ks);
}
// a frame during a step: the last frame's ground into the list
// The ground's pass also draws the effects of the third queue, the lines from an airport to its targets (EEE3DMarchingLine)
// among them: in pixels, at points the draw takes to the screen with the camera now (rf_view_now). Kept with the ground,
// a frame during a step showed them where the last update's camera had put them while the ground under them moved on (the
// player, 2026-11-09: "they propably dont get their transforms form the render thread yet", "look like the jittering terrain
// problem we had"). So such a frame draws them itself, from the queues it took over.
// Their points are the 3D view's pixels (0x50DD81: from the view's corner, under the top bar), drawn by the viewport the
// device has: a real frame's is the 3D view's, which the game's ground draw sets - a frame during a step doesn't run it,
// and the device still had the interface's of the frame before, the whole screen: the lines stood the top bar's height
// higher (42 pixels at 2560 x 1440) - an airport's from its roof instead of its door, every frame during a step, a
// paused game's too (the player, 2026-11-12: "every few frames it jumps, this also happen on a paused came with no
// moving camera"; rprobe: viewport 0 42 2560x1260 against 0 0 2560x1440, the same points). So the last real frame's
// viewport of the ground's draw is put on the device for them, and the pixels' projection the game makes for its own idea
// of the screen (2 / width, -2 / height: the whole screen's then) made the 3D view's - what the game sets meanwhile is
// noted (rd_dev_set_viewport, rd_dev_set_transform) and is the device's again after them.
internal D3DVIEWPORT7 g_kg_vport, g_kgl_vport;   // the real frame's ground's; the game's own while the lines draw
internal D3DMATRIX g_kgl_proj;
internal int g_kg_vport_ok, g_kg_lines;
internal void rf_ground_vport(rd_device *d) {   // a real frame's ground drawn: its viewport
    if (d && d->viewport.dwWidth && d->viewport.dwHeight) g_kg_vport = d->viewport, g_kg_vport_ok = 1;
}
// the game's projection for pixels (an orthographic one: the view is the identity) as the 3D view's
internal void rf_lines_proj(D3DMATRIX *m, const D3DMATRIX *game) {
    *m = *game;
    if (game->_12 == 0 && game->_21 == 0 && game->_34 == 0 && game->_44 == 1)
        m->_11 = 2.0f / (float)g_kg_vport.dwWidth, m->_22 = -2.0f / (float)g_kg_vport.dwHeight;
}
internal int rf_ground_line(void *ctx, int q, uint32_t key, void *e) {
    (void)ctx, (void)key;
    if (q == 2 && effect_is_marching_line(e)) effect_draw(e);
    return 1;
}
internal void rf_ground_lines(void) {
    rd_device *d = g_rd3.prep_dev;
    int put = d && g_kg_vport_ok;
    if (put) {
        g_kgl_vport = d->viewport, g_kgl_proj = d->proj;
        d->viewport = g_kg_vport, rf_lines_proj(&d->proj, &g_kgl_proj);
        d->changed |= RD_CH_VC;
        g_kg_lines = 1;
    }
    effect_queues_each(effect_queues_at(), rf_ground_line, NULL);
    if (put) {
        g_kg_lines = 0;
        d->viewport = g_kgl_vport, d->proj = g_kgl_proj;
        d->changed |= RD_CH_VC;
    }
}
// the kept batches k0 .. k1 - 1 drawn again - under the renderer's lock, as every other draw that records: a surface
// freed on another thread meanwhile (the game frees textures from its loader and the simulation, an epoch change many)
// draws the list first (rd_surface_free), and this one's batches grew the constants' snapshots under it - realloc moved
// them away and the replay read the freed block (the player's game, 2026-11-15, at 60.7 min: rf_draw's copy of
// g_rf.vcs[86] from unmapped memory, and once before at 21:06 the same read)
internal void rf_ground_again_part(rf_ground *g, int k0, int k1) {
    if (!g_kg_skip || !g->nb) return;
    if (k1 > g->nb) k1 = g->nb;
    RD_LOCK();
    rd3_flush();
    for (int k = k0; k < k1; k++) {
        const rf_kept *b = &g->b[k];
        g_rd3.rtv = b->c.rtv; g_rd3.dsv = b->c.dsv;
        g_rd3.blend = b->c.blend; g_rd3.depth = b->c.depth; g_rd3.raster = b->c.raster; g_rd3.samp = b->c.samp;
        g_rd3.srv = b->c.srv;
        if (b->src) {
            ID3D11ShaderResourceView *now = rd_gpu_texture(b->src, b->keyed);
            if (now) g_rd3.srv = now;
            b->src->rf_used = g_rd_epoch;
        }
        g_rd3.vport = b->c.vport;
        g_rd3.clip_on = b->c.clip;
        memcpy(g_rd3.clip, b->c.sc, sizeof g_rd3.clip);
        g_rb.topo = b->c.topo;
        g_rb.morph = b->morph;
        g_rd3.vc = b->vc; g_rd3.pc = b->pc;
        g_rf.vc_new = g_rf.pc_new = 1;
        memcpy(g_rb.v, g->v + b->v0, (size_t)b->nv * sizeof *g_rb.v);
        if (g == &g_ks) fsw_tags_apply(b->v0, b->nv);
        memcpy(g_rb.i, g->i + b->i0, (size_t)b->ni * sizeof *g_rb.i);
        memcpy(g_rb.w, g->w + b->w0, (size_t)b->nw * sizeof *g_rb.w);
        g_rb.nv = b->nv; g_rb.ni = b->ni; g_rb.nw = b->nw;
        rd3_flush();
        g_kg_drawn++;
    }
    g_rd3.bound = 0;   // the game's next draw binds all its states again
    RD_UNLOCK();
}
internal void rf_ground_again(rf_ground *g) { rf_ground_again_part(g, 0, g->nb); }

internal void rd3_rigid_inverse(float *r, const float *m);
internal void rd3_shadow_frame(void);
internal void rd3_shadow_vc(rd3_vcb *vc);
internal void rd3_shadow_pc(rd3_pcb *pc);
internal void rd3_shadow_bind(ID3D11DeviceContext *x);
internal void rd3_water_reflect(void);   // render_water.c
internal void rg_replay(ID3D11DeviceContext *x, const rf_cmd *c);   // render_ground.c
internal int rd3_water_pass(ID3D11DeviceContext *x, const rf_cmd *c);
internal int rd3_water_first(void);
internal void rd3_water_steps(ID3D11DeviceContext *x, int lastw, rf_cmd *b, int *first);
internal ID3D11GeometryShader *rd3_water_grow(const rf_cmd *c);
internal void rw_edges_layer(ID3D11DeviceContext *x, int laste, int oit, const rf_cmd *f, rf_cmd *b, int *first);
internal void rw_edges_over(ID3D11DeviceContext *x, int laste, int oit, const rf_cmd *f, rf_cmd *b, int *first);
internal void rw_gpu_time(ID3D11DeviceContext *x, int k, int begin);   // render_water.c THE WATER'S COST
internal int rd3_water_last(void);
internal int rd3_water_late(const rf_cmd *c);
internal int rd3_water_high(const rf_cmd *c);
internal int rd3_shadow_only(int role);
internal void rd3_silhouettes(ID3D11DeviceContext *x, rf_cmd *b, int *first);   // render_silhouette.c
internal int rao_on(void);   // render_ao.c
internal void rd3_ao_ground(ID3D11DeviceContext *x, ID3D11DepthStencilView *dsv);
internal void rd3_ao(ID3D11DeviceContext *x, ID3D11RenderTargetView *rtv, const D3D11_VIEWPORT *vp, ID3D11DepthStencilView *dsv, const float *vpm);
internal void rf_draw(ID3D11DeviceContext *x, const rf_cmd *c, rf_cmd *b, int *first);
internal void rf_edges_part(ID3D11DeviceContext *x, int part);
internal int oit_on(void);   // render_oit.c
internal void oit_pass(ID3D11DeviceContext *x, int last, const rf_cmd *f, rf_cmd *b, int *first);
internal void rd3_fxaa(ID3D11RenderTargetView *rtv, const D3D11_VIEWPORT *vp, ID3D11DepthStencilView *dsv, const float *vpm);
internal void rd3_bars(ID3D11DeviceContext *x, ID3D11RenderTargetView *rtv, const D3D11_VIEWPORT *vp, int back);
// The camera as it is now on every 3D draw (rf_shift, as the list is drawn): the camera's move and its zoom turn and
// move it (its transformation as rf_camera_frame makes it each frame), but the view the game's draws are made with
// follows only at the camera's step in the simulation thread - a frame drawn during a step showed
// the camera's place, the frames between steps the view's, up to a step's scrolling behind (the player's game, the
// pipe's picture camtrace: the eye 0.25-0.7 tiles back at a time) and the picture jumped between the two. So each
// draw's view is replaced by the camera's: its transformation M (a GETransformation, by rows with the eye in the
// fourth column) to the view by the game's axes A = M^T V, taken from a frame whose view and transformation have the
// same eye (rf_camera_axes) - the view now (M^T)^-1 A. Moving the eye alone left the zoom's turn out: it jittered
// (the player). A draw with the camera's place in its view (the units') gets V_now V^-1 before its view and
// projection; the ground's and the water's (drawn in the camera's space by a view of their own that swaps y and z -
// 1 0 0 / 0 0 1 / 0 1 0) go back through that view to the camera of its frame's update and forward through the one
// now. Without a move or a zoom nothing changes.
internal float g_cam_axes[16];   // A: the camera's transformation to its view, the game's axes
internal int g_cam_axes_ok;
// the camera's view by its transformation m (0: no axes yet)
internal int rf_camera_view(float *v, const float *m) {
    if (!g_cam_axes_ok) return 0;
    float mt[16], inv[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) mt[i * 4 + j] = m[j * 4 + i];
    rd3_rigid_inverse(inv, mt);
    rd3_mul(v, inv, g_cam_axes);
    return 1;
}
// The ray through a point of the screen (the game's mouse coordinates) for the camera's transformation m, its eye and direction
// in the world (camera.c camera_zoom_at_mouse): the view from m as a frame makes it, the lens and the 3D view's rectangle the
// last drawn frame's - it isn't the window, it lies between the top bar and the bottom panel (1261 of 1440 rows high: taken
// as the window it aimed some 14 to 50 pixels above the cursor, a few tiles far out; the player 2026-11-10).
internal int rf_screen_ray(const float *m, float mx, float my, float *eye, float *d) {
    float v[16], inv[16], p[16];
    const D3D11_VIEWPORT *port = &g_rd3.scene_port;
    if (g_rd3.scene_view[15] != 1.0f || !(port->Width > 0) || !(port->Height > 0) || !rf_camera_view(v, m)) return 0;
    float x = (mx - port->TopLeftX) / port->Width, y = (my - port->TopLeftY) / port->Height;
    rd3_rigid_inverse(inv, g_rd3.scene_view);
    rd3_mul(p, inv, g_rd3.scene_vp);
    if (p[0] == 0 || p[5] == 0) return 0;
    float xv = (2.0f * x - 1.0f) / p[0], yv = (1.0f - 2.0f * y) / p[5], zv = p[11] < 0 ? -1.0f : 1.0f;
    for (int a = 0; a < 3; a++) {
        d[a] = xv * v[a * 4] + yv * v[a * 4 + 1] + zv * v[a * 4 + 2];
        eye[a] = m[a * 4 + 3];
    }
    return 1;
}
// how far the point at lies off the line of sight through the middle of the picture of the camera at m: 0 while the eye
// is on its way round the look-at, more once the game lifted it over the ground's or the water's height (0x51CC45:
// the eye 0.4 over the ground under it, and over 0.4) - editor_camera.c's free turn; -1 none known
internal float rf_look_at_off(const float *m, const float *at) {
    const D3D11_VIEWPORT *port = &g_rd3.scene_port;
    float eye[3], d[3];
    if (!rf_screen_ray(m, port->TopLeftX + port->Width / 2, port->TopLeftY + port->Height / 2, eye, d)) return -1;
    float v[3] = { at[0] - eye[0], at[1] - eye[1], at[2] - eye[2] }, dl = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    float c[3] = { v[1] * d[2] - v[2] * d[1], v[2] * d[0] - v[0] * d[2], v[0] * d[1] - v[1] * d[0] };
    return dl > 0 ? sqrtf(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]) / dl : -1;
}
// The camera's transformation itself is made only in the camera's step (0x51EE75), which runs in the simulation
// thread's loop between its steps: the move (scrolling, on this thread: camera.c) sets where it goes, the step makes
// the transformation and the device's view from it. In a light game the step comes every few ms; in the player's
// 8000-unit save the transformation stood for up to six frames of 120 while the look-at moved every frame, then
// jumped (picture camtrace, 2026-11-05) - scrolling, the edge, the middle mouse and the zoom all felt slow. So every
// frame makes it here as the step would (make_transformation: only the camera's fields and the map's heights read):
// at blend 1 after a move (snap), during the zoom's ride its blend moved on by the time since the step last changed
// it - never back within one ride (a step's dt shorter than the time here), a new ride (blend set back) starts over.
internal float g_cam_now[16];   // the camera's transformation this frame (rf_camera_frame)
internal void quake_shake_frame(float *m);   // quake_shake.c: an earthquake's shake on it
internal float g_cam_view_now[16];
internal int g_cam_now_ok;
internal void rw_under_test(float *m);   // render_water.c THE CAMERA UNDER THE WATER
internal void rw_under(ID3D11DeviceContext *x, const rf_cmd *s);
internal float g_cam_blend_seen, g_cam_t;
internal LONGLONG g_cam_blend_at;
// THE CAMERA ON A UNIT, ON THE FRAME'S TIME (the player 2026-11-30: "units in focus view jitter, the follow probably happen
// on the sim thread, not the render one yet?"). It did: the camera's step (0x51EE75, at the start of the simulation's
// step, before the units move) puts the look-at on the followed unit's place and rides there anew at every step
// (0x51DDD7, a ride of 1 s from where the step's camera stood) - while the frame draws the unit between its poses a step
// and a half behind (collect.c STEP 4) and the ride by its own clock: the unit shook on the screen by up to a step's way
// (a U-boat at 8x, headless: 0.02 tiles a frame on average, 0.1 at most). So while the camera is on a unit
// (follow_unit; the lock on the same unit too, the view turned with it) its step goes there at once (snap), the frame
// draws the camera at the ride's end, and that camera is moved from its look-at onto the same point of the unit in the
// pose this frame draws it in (collect.c uc_follow_pose: the time and poses the walk takes) - with the lock also turned
// about the upright to the unit's heading there. The unit stands still in the picture. The point - the look-at in the
// unit's own space - and the camera's heading less the unit's are taken right after the camera's step from the pose
// the step read (rf_hook_camera_step): learnt in the frame from the copy's poses or the world's, the camera a step
// behind its unit and the copy one or several steps off both (one a frame at most), the point drifted with the unit's
// speed and the picture jumped. Going on a unit the camera's jump there is eased out over RF_FOLLOW_EASE_S. Not in a
// cinematic, view 3 (a camera object's), without units_smooth (the unit drawn as the step has it). The pipe: camera
// followtrace (the unit's drift and shake in the picture frame to frame, by the walk's own pose of it), camera
// followsmooth 0 | 1.
#define RF_FOLLOW_EASE_S 0.25f
internal ee_unit *g_cf_unit;      // the unit the camera is on this frame (collect.c uc_smooth notes the walk's pose of it)
internal float g_cf_walked[12];
internal int g_cf_walked_ok;
internal struct {
    int off;                      // the pipe: camera followsmooth 0 (the game's follow)
    ee_unit *was;                 // the last frame's unit
    float ease[3];                // the jump onto the unit still left
    LONGLONG at;
    float cam[16];                // the last frame's camera (the trace)
    int cam_ok;
    float last[3], vel[3];        // the unit in the last traced frame's camera, its move from the one before
    int have;
    long frames, shakes, applied, unrecorded;
    double sum, max, shake, shake_max, way;   // the drift frame to frame (summed, the largest), its change, the unit's way
    float at_to[3], pt[3];        // this frame's: the point the camera was put on, the unit's own point (rf_follow_walked)
    int at_ok;
    long walked_moved;            // frames whose walk drew the unit elsewhere than the camera was put
    float wlast[3], wlast2[3];    // the unit in the world in the last two traced frames
    double wshake, wshake_max;    // the change of its way frame to frame
} g_rff;
// the camera's step's record (the simulation's thread writes it, the frame reads it: seq odd while it is written)
internal struct { volatile LONG seq; ee_unit *u; float pt[3], turn; int ok; } g_rfs;
internal int uc_follow_pose(ee_unit *u, float *drawn);   // collect.c
internal void rf_view_now(void);
// collect.c uc_smooth: the walk's pose t of the unit the camera is on. The walk may read another copy than the camera
// did (a newer one made meanwhile, or the frame's own when the newest isn't for its view: the unit then up to a step's
// way elsewhere - headless at 5 frames a second 0.6 tiles); the frame's camera, drawn only at the list's end, goes with
// it, and the units' draw's projection (rf_view_now)
internal void rf_follow_walked(const float *t) {
    if (!g_rff.at_ok || !g_cam_now_ok) return;
    g_rff.at_ok = 0;
    float sh[3];
    for (int r = 0; r < 3; r++)
        sh[r] = t[r * 4] * g_rff.pt[0] + t[r * 4 + 1] * g_rff.pt[1] + t[r * 4 + 2] * g_rff.pt[2] + t[r * 4 + 3] - g_rff.at_to[r];
    if (!(sh[0] * sh[0] + sh[1] * sh[1] + sh[2] * sh[2] > 1e-8f) || !(sh[0] * sh[0] + sh[1] * sh[1] < 16.0f)) return;
    for (int r = 0; r < 3; r++) g_cam_now[r * 4 + 3] += sh[r], g_rff.cam[r * 4 + 3] += sh[r];
    g_cam_now_ok = rf_camera_view(g_cam_view_now, g_cam_now);
    rf_view_now();
    g_rff.walked_moved++;
}
// the unit's place in the camera's space of transformation m (rows, the eye in the fourth column)
internal void rf_follow_local(const float *m, const float *p, float *o) {
    float d[3] = { p[0] - m[3], p[1] - m[7], p[2] - m[11] };
    for (int c = 0; c < 3; c++) o[c] = m[c] * d[0] + m[4 + c] * d[1] + m[8 + c] * d[2];
}
// the trace: the walk's pose of the unit in the last frame against that frame's camera
internal void rf_follow_trace(void) {
    if (g_rff.cam_ok && g_cf_walked_ok) {
        float p[3] = { g_cf_walked[3], g_cf_walked[7], g_cf_walked[11] }, o[3], v[3];
        rf_follow_local(g_rff.cam, p, o);
        for (int k = 0; k < 3; k++) v[k] = o[k] - g_rff.last[k];
        if (g_rff.have) {
            float d = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            g_rff.frames++;
            g_rff.sum += d;
            if (d > g_rff.max) g_rff.max = d;
            if (g_rff.have > 1) {
                float a[3] = { v[0] - g_rff.vel[0], v[1] - g_rff.vel[1], v[2] - g_rff.vel[2] };
                float e = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
                g_rff.shakes++;
                g_rff.shake += e;
                if (e > g_rff.shake_max) g_rff.shake_max = e;
            }
            memcpy(g_rff.vel, v, sizeof v);
        }
        if (g_rff.have > 1) {   // the unit's own way in the world: its change frame to frame
            float a[3] = { p[0] - 2 * g_rff.wlast[0] + g_rff.wlast2[0], p[1] - 2 * g_rff.wlast[1] + g_rff.wlast2[1], p[2] - 2 * g_rff.wlast[2] + g_rff.wlast2[2] };
            float e = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
            g_rff.wshake += e;
            if (e > g_rff.wshake_max) g_rff.wshake_max = e;
        }
        memcpy(g_rff.wlast2, g_rff.wlast, sizeof p), memcpy(g_rff.wlast, p, sizeof p);
        memcpy(g_rff.last, o, sizeof o);
        g_rff.have = g_rff.have ? 2 : 1;
    } else g_rff.have = 0;
    g_cf_walked_ok = 0;
}
internal ee_unit *rf_follow_unit(ee_camera *cam, int *lock) {
    ee_unit *u = camera_get_follow_unit(cam), *l = camera_get_lock_unit(cam);
    if (!u || (l && l != u) || *game_cinematic_at() || camera_get_view(cam) == 3) return NULL;
    *lock = l == u;
    return u;
}
// p in the space of pose t (rows, its place in the fourth column; scaled perhaps): 0 when it can't be undone
internal int rf_follow_unpose(const float *t, const float *p, float *o) {
    float a = t[0], b = t[1], c = t[2], d = t[4], e = t[5], f = t[6], g = t[8], h = t[9], i = t[10];
    float det = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
    if (!(fabsf(det) > 1e-9f)) return 0;
    float x = p[0] - t[3], y = p[1] - t[7], z = p[2] - t[11], k = 1.0f / det;
    o[0] = ((e * i - f * h) * x - (b * i - c * h) * y + (b * f - c * e) * z) * k;
    o[1] = (-(d * i - f * g) * x + (a * i - c * g) * y - (a * f - c * d) * z) * k;
    o[2] = ((d * h - e * g) * x - (a * h - b * g) * y + (a * e - b * d) * z) * k;
    return 1;
}
internal float rf_wrap(float a) {
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a;
}
// the camera's step (the simulation's thread, under the world's lock): the point it looked at, in the unit's pose it read
// THE CAMERA ON A UNIT'S WRECK ([camera] camera_focus_stays; the player 2026-11-30: "could you make it even follow the
// wreck on death?"): the camera's step drops a followed unit at its death (hit points under 1) and the camera stood
// where it died while the wreck sank, fell or burnt beside it. Its last record (the point on it, rf_hook_camera_step) is
// taken over before that step: each frame the camera's look-at - its place, the eye goes with it (+0x6C is its turn) -
// is put on that point of the wreck as the walk drew it last (collect.c: the dead unit's record after its sinking, a
// ship's or an aircraft's floats; a kept corpse's after the game let it go), and the frame's picture moved on to the
// walk's own pose of it (rf_follow_walked); not turned with it (a rolling wreck would roll the view). The eye stays over
// the water (the game's 0.4 over its level, for no unit is followed now) and is turned to the wreck (rf_wreck_aim):
// down with it the eye saw a wreck on the seabed 7 tiles off as the water's haze, nothing else. It ends when
// anything else moves the look-at (a scroll, the minimap, a jump elsewhere: the camera's move), a unit is followed
// again, or the wreck isn't drawn for RF_WRECK_LOST_MS (gone, or out of the walk's view).
#define RF_WRECK_LOST_MS 1500
internal struct {
    ee_unit *u;          // the dead unit (never read through: the identity the walk's objects and corpses have)
    int32_t serial;
    float pt[3];         // the point the camera was on, in its own space
    float pose[12];      // the wreck as the walk drew it last
    int have;
    float set[3];        // the look-at as this put it (another than it there: the camera was moved)
    int set_ok;
    LONGLONG seen;       // when the walk drew it last
    long frames, poses, starts;   // the pipe's (followtrace)
} g_rwk;
internal volatile LONG g_rwk_start;   // the camera's step took over the dead unit (the frame begins)
// the walk (collect.c): the wreck of the unit the camera is on drawn at pose t
internal void rf_wreck_walked(ee_unit *u, int32_t serial, const float *t) {
    if (!g_rwk.u || u != g_rwk.u || serial != g_rwk.serial) return;
    memcpy(g_rwk.pose, t, sizeof g_rwk.pose);
    g_rwk.have = 1;
    g_rwk.poses++;
    g_rwk.seen = qpc_ticks();
    rf_follow_walked(t);
}
// The camera made (its eye kept 0.4 over the water's level by the game, 0x51CC45 - the eye under the water saw a wreck
// on the seabed 7 tiles off as the water's haze), turned about its eye so the wreck's point is in the picture's middle
internal void rf_wreck_aim(float *m, const float *to) {
    const D3D11_VIEWPORT *port = &g_rd3.scene_port;
    float eye[3], d[3];
    if (!rf_screen_ray(m, port->TopLeftX + port->Width / 2, port->TopLeftY + port->Height / 2, eye, d)) return;
    float v[3] = { to[0] - eye[0], to[1] - eye[1], to[2] - eye[2] };
    float dl = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), vl = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (!(dl > 0) || !(vl > 0.01f)) return;
    for (int k = 0; k < 3; k++) d[k] /= dl, v[k] /= vl;
    float ax[3] = { d[1] * v[2] - d[2] * v[1], d[2] * v[0] - d[0] * v[2], d[0] * v[1] - d[1] * v[0] };
    float s = sqrtf(ax[0] * ax[0] + ax[1] * ax[1] + ax[2] * ax[2]), c = d[0] * v[0] + d[1] * v[1] + d[2] * v[2];
    if (!(s > 1e-6f) || c < 0) return;   // (already on it, or behind the eye)
    for (int k = 0; k < 3; k++) ax[k] /= s;
    float t = 1 - c, q[9] = {   // the turn from d to v about ax (Rodrigues)
        c + ax[0] * ax[0] * t, ax[0] * ax[1] * t - ax[2] * s, ax[0] * ax[2] * t + ax[1] * s,
        ax[1] * ax[0] * t + ax[2] * s, c + ax[1] * ax[1] * t, ax[1] * ax[2] * t - ax[0] * s,
        ax[2] * ax[0] * t - ax[1] * s, ax[2] * ax[1] * t + ax[0] * s, c + ax[2] * ax[2] * t };
    for (int col = 0; col < 3; col++) {   // its axes (the rotation's columns) turned, its eye where it is
        float x = m[col], y = m[4 + col], z = m[8 + col];
        m[col] = q[0] * x + q[1] * y + q[2] * z;
        m[4 + col] = q[3] * x + q[4] * y + q[5] * z;
        m[8 + col] = q[6] * x + q[7] * y + q[8] * z;
    }
}
// the frame: the look-at onto the wreck as last drawn (before the frame's camera is made); 0 when it isn't on one
internal int rf_wreck_frame(ee_camera *cam) {
    if (g_rwk_start) {
        g_rwk_start = 0;
        g_rwk.have = g_rwk.set_ok = 0;
        g_rwk.seen = qpc_ticks();
    }
    if (!g_rwk.u) return 0;
    float *at = camera_look_at(cam);
    int moved = g_rwk.set_ok && (fabsf(at[0] - g_rwk.set[0]) > 1e-3f || fabsf(at[1] - g_rwk.set[1]) > 1e-3f);
    if (moved || camera_get_follow_unit(cam) || camera_get_lock_unit(cam) || *game_cinematic_at() || !game_map()
        || qpc_ticks() - g_rwk.seen > rd_qpc_ms(RF_WRECK_LOST_MS)) {
        g_rwk.u = NULL, g_cam_on_wreck = 0;
        return 0;
    }
    g_cam_on_wreck = 1;
    if (g_rwk.have) {
        const float *p = g_rwk.pose, *q = g_rwk.pt;
        float to[3];
        for (int r = 0; r < 3; r++) to[r] = p[r * 4] * q[0] + p[r * 4 + 1] * q[1] + p[r * 4 + 2] * q[2] + p[r * 4 + 3];
        float n = (float)map_get_size(game_map()), dx = to[0] - at[0], dy = to[1] - at[1];
        if (to[0] >= 0 && to[1] >= 0 && to[0] <= n && to[1] <= n && dx * dx + dy * dy < 400.0f) {
            camera_set_last_x(cam, camera_get_last_x(cam) + dx);
            camera_set_last_y(cam, camera_get_last_y(cam) + dy);
            at[0] = to[0], at[1] = to[1], at[2] = to[2];
            // the step makes its transformation and the viewport's camera (what the models are tested against) only
            // for a move (blend under 1, or snap): without, the culling stood at the death's camera while the picture
            // went down with the wreck - its guns, then the whole of it left out until a turn (^) moved the camera
            // (the player 2026-11-30: "when i change the view with ^ the culling updated and the mesh becam visible
            // again"). A follow's step snaps the same (rf_camera_frame)
            camera_set_snap(cam, 1);
            memcpy(g_rff.at_to, to, sizeof to), memcpy(g_rff.pt, q, sizeof g_rff.pt), g_rff.at_ok = 1;
        }
    }
    memcpy(g_rwk.set, at, sizeof g_rwk.set);
    g_rwk.set_ok = 1;
    g_rwk.frames++;
    return 1;
}
internal int g_rfs_hooked;   // the camera's step hooked (rf_follow_install)
// the followed unit dead (the simulation's thread): the camera goes on with its wreck
internal void rf_wreck_take(ee_camera *cam) {
    ee_unit *dead = camera_get_follow_unit(cam);
    if (!g_set.camera_focus_stays || !g_rfs_hooked || !dead || unit_get_hp(dead) >= 1 || !g_rfs.ok || g_rfs.u != dead || *game_cinematic_at()) return;
    g_rwk.u = dead, g_rwk.serial = unit_get_serial(dead);
    memcpy(g_rwk.pt, g_rfs.pt, sizeof g_rwk.pt);
    InterlockedExchange(&g_rwk_start, 1);
    g_rwk.starts++;
}
internal void __thiscall rf_hook_death_unfollow(ee_camera *cam) {   // the unit's death drops the follow (spec ui.death_unfollow)
    rf_wreck_take(cam);
    camera_unfollow(cam);
}
// The step's viewports turned to the wreck as the frame's camera is (rf_wreck_aim), after the step set them: the models are
// tested against a viewport's camera (GEViewport +0xB0 - its inverse, its look along: SetCamera's), the step's with its eye
// lifted over the water and still looking where the eye stood under it - zoomed in 63 degrees off the picture's (logged),
// the wreck under the step's view and left out, its guns first (the player 2026-11-30: "zoomed in closly, just staying in
// the view, when i change the view with ^ the culling updated and the mesh becam visible again"). Both the map's viewport
// (the display DLLs' test) and the one the walk tests by (opacity_viewport)
internal void rf_wreck_aim_viewport(void *vp, const float *to) {
    float m[16], *c = viewport_camera_at(vp), *inv = viewport_inverse_at(vp), *look = viewport_look_at(vp);
    memcpy(m, c, sizeof m);
    int axis = 1;   // the camera's axis the look lies along (its depth's: y)
    float best = 0, sign = 1;
    for (int k = 0; k < 3; k++) {
        float d = m[k] * look[0] + m[4 + k] * look[1] + m[8 + k] * look[2];
        if (fabsf(d) > best) best = fabsf(d), axis = k, sign = d < 0 ? -1.0f : 1.0f;
    }
    rf_wreck_aim(m, to);
    memcpy(c, m, 12 * sizeof(float));
    for (int r = 0; r < 3; r++) {   // the inverse: rotated back, the eye through it
        for (int k = 0; k < 3; k++) inv[r * 4 + k] = m[k * 4 + r];
        inv[r * 4 + 3] = -(m[r] * m[3] + m[4 + r] * m[7] + m[8 + r] * m[11]);
    }
    look[0] = sign * m[axis], look[1] = sign * m[4 + axis], look[2] = sign * m[8 + axis];
}
internal void __thiscall rf_hook_camera_step(ee_camera *cam, float dt) {
    rf_wreck_take(cam);   // (one dead the death didn't drop: the step drops it)
    camera_step(cam, dt);
    if (g_cam_on_wreck && g_rwk.set_ok && !camera_fixed_view()) {
        float to[3];
        memcpy(to, camera_look_at(cam), sizeof to);
        void *a = map_viewport(), *b = opacity_viewport();
        rf_wreck_aim_viewport(a, to);
        if (b != a) rf_wreck_aim_viewport(b, to);
    }
    int lock = 0;
    ee_unit *u = rf_follow_unit(cam, &lock), *cu = u ? unit_get_physics(u) : NULL;
    float pt[3];
    int ok = cu && rf_follow_unpose(unit_matrix_at(cu), camera_look_at(cam), pt);
    InterlockedIncrement(&g_rfs.seq);
    g_rfs.u = u, g_rfs.ok = ok;
    if (ok) {
        const float *n = unit_matrix_at(cu), *m = (const float *)camera_transformation_at(cam);
        memcpy(g_rfs.pt, pt, sizeof pt);
        g_rfs.turn = rf_wrap(atan2f(m[4], m[0]) - atan2f(n[4], n[0]));
    }
    InterlockedIncrement(&g_rfs.seq);
}
internal int rf_follow_record(ee_unit *u, float *pt, float *turn) {
    for (int k = 0; k < 8; k++) {
        LONG s = g_rfs.seq;
        if (s & 1) { YieldProcessor(); continue; }
        int ok = g_rfs.ok && g_rfs.u == u;
        memcpy(pt, g_rfs.pt, 3 * sizeof *pt);
        *turn = g_rfs.turn;
        MemoryBarrier();
        if (g_rfs.seq == s) return ok;
    }
    return 0;
}
internal void rf_follow_install(void) {
    g_rfs_hooked = g_set.units_smooth && patch_camera_step(rf_hook_camera_step);
    int wreck = g_rfs_hooked && g_set.camera_focus_stays ? patch_death_unfollow(rf_hook_death_unfollow) : -1;
    if (g_log) fprintf(g_log, "# render: the camera on a dead unit's wreck %s\n", wreck < 0 ? "off" : wreck ? "on" : "NOT on (patch failed)");
    if (g_log) fprintf(g_log, "# render: the camera on a unit %s\n", g_rfs_hooked ? "on the frame's time" : g_set.units_smooth ? "the game's (its step NOT hooked)" : "the game's (no units_smooth)");
}
// m: the camera at its ride's end (the step's look-at on the unit), moved onto the unit as it is drawn
internal void rf_follow(ee_camera *cam, ee_unit *u, int lock, float *m, const float *before, int before_ok) {
    float d[12], pt[3], turn;
    const float *at = camera_look_at(cam);
    LONGLONG now = qpc_ticks();
    if (!rf_follow_record(u, pt, &turn)) g_rff.unrecorded++;
    else if (uc_follow_pose(u, d)) {
        float to[3];   // the point in the pose drawn
        for (int r = 0; r < 3; r++) to[r] = d[r * 4] * pt[0] + d[r * 4 + 1] * pt[1] + d[r * 4 + 2] * pt[2] + d[r * 4 + 3];
        if (lock) {   // the camera's heading the unit's drawn one's and the step's turn from it, round the look-at
            float a = rf_wrap(atan2f(d[4], d[0]) + turn - atan2f(m[4], m[0])), c = cosf(a), s = sinf(a);
            if (a != 0)
                for (int k = 0; k < 4; k++) {
                    float ox = k == 3 ? at[0] : 0, oy = k == 3 ? at[1] : 0, x = m[k] - ox, y = m[4 + k] - oy;
                    m[k] = c * x - s * y + ox;
                    m[4 + k] = s * x + c * y + oy;
                }
        }
        for (int r = 0; r < 3; r++) m[r * 4 + 3] += to[r] - at[r];
        memcpy(g_rff.at_to, to, sizeof to), memcpy(g_rff.pt, pt, sizeof pt), g_rff.at_ok = 1;
        g_rff.applied++;
        g_rff.way += sqrtf((to[0] - at[0]) * (to[0] - at[0]) + (to[1] - at[1]) * (to[1] - at[1]));
    }
    if (u != g_rff.was) {   // onto the unit: from where the last frame's camera stood
        for (int k = 0; k < 3; k++) g_rff.ease[k] = before_ok ? before[k * 4 + 3] - m[k * 4 + 3] : 0;
        if (!(g_rff.ease[0] * g_rff.ease[0] + g_rff.ease[1] * g_rff.ease[1] + g_rff.ease[2] * g_rff.ease[2] < 400.0f))
            g_rff.ease[0] = g_rff.ease[1] = g_rff.ease[2] = 0;   // from far off (or none): there at once
    } else {
        float k = expf(-(float)((double)(now - g_rff.at) / (double)rd_qpc_ms(1000)) / RF_FOLLOW_EASE_S);
        for (int i = 0; i < 3; i++) g_rff.ease[i] *= k;
    }
    g_rff.at = now;
    for (int k = 0; k < 3; k++) m[k * 4 + 3] += g_rff.ease[k];
}
// the pipe's camera followsmooth 0 | 1, camera followtrace (since the last call); 0: not one of them
internal int rf_follow_cmd(char *out, const char *args) {
    int x;
    if (sscanf(args, "followsmooth %d", &x) == 1) {   // 0 the game's follow, 1 the frame's (rf_follow)
        g_rff.off = !x;
        REPLY("ok: the camera on a unit %s\n", x ? "on the frame's time" : "the game's (its step's)");
        return 1;
    }
    if (!strcmp(args, "followtrace")) {   // rf_follow_trace
        REPLY("followtrace: %ld frames, the unit's drift in the picture %.4f a frame on average, %.4f the largest; its shake (the drift's"
              " change) %.4f, %.4f the largest; the unit's way in the world changed by %.4f, %.4f the largest; %ld frames moved by %.4f"
              " tiles on average, %ld without the camera's step's record, %ld moved with the walk's pose (%s)\n",
              g_rff.frames, g_rff.frames ? g_rff.sum / (double)g_rff.frames : 0.0, g_rff.max, g_rff.shakes ? g_rff.shake / (double)g_rff.shakes : 0.0,
              g_rff.shake_max, g_rff.shakes ? g_rff.wshake / (double)g_rff.shakes : 0.0, g_rff.wshake_max, g_rff.applied,
              g_rff.applied ? g_rff.way / (double)g_rff.applied : 0.0, g_rff.unrecorded, g_rff.walked_moved, g_rff.off ? "the game's follow" : "the frame's");
        REPLY("followtrace: on a wreck %s, %ld frames, %ld of its poses drawn%s; the wrecks taken over %ld\n", g_rwk.u ? "yes" : "no",
              g_rwk.frames, g_rwk.poses, g_rwk.have ? ", the last at " : "", g_rwk.starts);
        if (g_rwk.have) REPLY("  %.2f %.2f %.2f\n", (double)g_rwk.pose[3], (double)g_rwk.pose[7], (double)g_rwk.pose[11]);
        g_rwk.frames = g_rwk.poses = 0;
        g_rff.frames = g_rff.shakes = g_rff.applied = g_rff.unrecorded = g_rff.walked_moved = 0;
        g_rff.sum = g_rff.max = g_rff.shake = g_rff.shake_max = g_rff.way = g_rff.wshake = g_rff.wshake_max = 0;
        return 1;
    }
    return 0;
}
internal void rf_camera_frame(void) {
    camera_input_frame();   // camera.c: the input's scrolling up to now, for this frame's camera
    ee_camera *cam = game_camera();
    rf_follow_trace();
    g_rff.at_ok = 0;
    int before_ok = g_cam_now_ok;
    g_cam_now_ok = 0;
    g_cf_unit = NULL;
    if (!cam || !game_map()) { g_rff.was = NULL, g_rff.cam_ok = 0; return; }
    const float *m = (const float *)camera_transformation_at(cam);
    int lock = 0;
    ee_unit *fu = camera_fixed_view() ? NULL : rf_follow_unit(cam, &lock);
    g_cf_unit = fu;
    if (g_rff.off || !g_rfs_hooked) fu = NULL;
    if (fu || !g_rfs_hooked || camera_fixed_view()) g_rwk.u = NULL, g_cam_on_wreck = 0;
    else rf_wreck_frame(cam);   // on a dead unit's wreck: its look-at put there
    if (camera_fixed_view()) memcpy(g_cam_now, m, sizeof g_cam_now);
    else {
        LONGLONG now = pic_ticks();
        float b = camera_get_blend(cam), t;
        if (b != g_cam_blend_seen) {   // the step ran (or a new ride began)
            if (b < g_cam_blend_seen) g_cam_t = b;
            g_cam_blend_seen = b;
            g_cam_blend_at = now;
        }
        if (fu) camera_set_snap(cam, 1), t = 1;   // on a unit: its step there at once (rf_follow)
        else if (camera_get_snap(cam)) t = 1;
        else {
            t = b + camera_get_blend_rate(cam) * (float)((double)(now - g_cam_blend_at) / (double)rd_qpc_ms(1000));
            if (!(t <= 1)) t = 1;   // NaN too
            if (t < g_cam_t) t = g_cam_t;
            if (t < 0) t = 0;
        }
        g_cam_t = t;
        float before[16];
        memcpy(before, g_cam_now, sizeof before);
        camera_make_transformation(cam, g_cam_now, t);
        camera_anchor_frame(cam, g_cam_now, t);
        if (fu) rf_follow(cam, fu, lock, g_cam_now, before, before_ok);
        else if (g_cam_on_wreck && g_rff.at_ok) rf_wreck_aim(g_cam_now, g_rff.at_to);
        quake_shake_frame(g_cam_now);   // an earthquake's shake: the view's offset, not the camera's (quake_shake.c)
    }
    g_rff.was = fu;
    memcpy(g_rff.cam, g_cam_now, sizeof g_rff.cam);
    g_rff.cam_ok = g_cf_unit != NULL;
    rw_under_test(g_cam_now);   // the pipe's water under <depth>: the eye that deep (render_water.c)
    g_cam_now_ok = rf_camera_view(g_cam_view_now, g_cam_now);
    if (g_ct_left) {   // camera.c camtrace: when this frame's camera was made, its eye
        LARGE_INTEGER q;
        QueryPerformanceCounter(&q);
        g_ct_sample = q.QuadPart;
        g_ct_eye[0] = g_cam_now[3]; g_ct_eye[1] = g_cam_now[7];
    }
}
// The units' draw takes world points to the screen's pixels itself (0x50DD81: the selected units' health bars, the
// building's footprint lines, the goal markers, the waypoints' lines) and the depth range of a few objects from their
// depth in the camera - through the map's viewport's world into the camera, made at the camera's step. Drawn in pixels,
// no view to correct (rf_shift), the bars stood while the units moved under them with the camera, up to a step's
// scrolling behind (the player: "the healthbars of selected units dont draw based on camera position"). Those reads
// take it from here (spec engine_display.viewport_view_ops): each frame the inverse of the camera's transformation now,
// the viewport's own while there is none.
internal float g_view_now[16];
internal void rf_view_now(void) {
    if (!g_cam_now_ok) { memcpy(g_view_now, viewport_view(), sizeof g_view_now); return; }
    const float *m = g_cam_now;   // by rows, the eye in the fourth column: rotated back, the eye through it
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) g_view_now[r * 4 + c] = m[c * 4 + r];
        g_view_now[r * 4 + 3] = -(m[r] * m[3] + m[4 + r] * m[7] + m[8 + r] * m[11]);
    }
    g_view_now[12] = g_view_now[13] = g_view_now[14] = 0;
    g_view_now[15] = 1;
}
internal void rf_view_install(void) {
    memcpy(g_view_now, viewport_view(), sizeof g_view_now);
    int n = patch_viewport_view(g_view_now);
    if (g_log) fprintf(g_log, "# render: the units' draw projects with the camera now (%d places)\n", n);
}
// THE FRAME'S DEPTHS (the player, 2026-11-11: "when zooming in the near plane clips, and when zooming out the fog and draw
// distance kick in. are the projection matrices updates on the simulation thread??"). They are: the camera's step (0x51EE75,
// in the simulation thread's loop between its steps) sets the map viewport's near depth - the nearest ground under three
// points of the screen less about 14 tiles, 0.1 .. 85 (0x51CE31, GEViewport::SetFrontClippingDistance) - and its far depth
// (SetRearClippingDistance: camera.c's far value); the projection and the fog's range come from them. The camera itself is
// made anew every frame (rf_camera_frame), the step comes every third frame or so - with or without a step load - and far out
// the eye moves 12 tiles a frame in a zoom: zooming in from 200 tiles back the ground at the bottom of the screen came 57
// tiles away with the near depth at 62, the bottom third of the picture cut off in one frame of three; zooming out the far
// depth stayed at 99 for two frames with the top of the screen 180 tiles away. So a frame whose camera isn't the step's gets
// depths of its own: the near depth the step's less how much nearer the ground under the screen's bottom edge is than from
// the step's camera (when that is more than RF_NEAR_SLACK: the game's 14 tiles take a pan), the far depth the one the next
// step sets (camera.c camera_far_pending), the fog's range moved with it. Every draw with the map's perspective gets them,
// the kept ones too (rf_shift), and so do what reads the depth back (the water, the ambient occlusion, the smoothing, the
// silhouettes), the ground's chunks' test against the view (render_ground.c) and the display DLL's test of a model
// (render_shadows.c shr_hook_visible). Where the step's camera is the frame's nothing changes.
#define RF_NEAR_LEAST 0.1f   // the game's least near depth (0x82C6F4)
#define RF_NEAR_SLACK 1.0f   // tiles the ground may come nearer before the near depth follows
internal struct {
    int on;                // this frame's depths aren't the step's
    int off;               // the pipe: picture depths off
    float n0, f0, n, f;    // the step's near and far, this frame's
    float fog;             // the fog's end this frame: by the eye's distance now, no further than f (camera.c camera_fog_far)
    float moved;           // the eye's way from the step's
    float was[16], was_z;  // the step's camera, the depth of the ground under the screen's bottom edge from it
    long frames, nearer, further;   // frames with depths of their own, with a nearer near depth, a further far depth (the pipe)
} g_dz;
// the depth along the view of the nearest ground under the screen's bottom edge (its corners and middle) for the camera's
// transformation m; -1: none
internal float rf_bottom_depth(const float *m, float low) {
    const D3D11_VIEWPORT *port = &g_rd3.scene_port;
    float eye[3], f[3], d[3], at[3], best = -1;
    if (!rf_screen_ray(m, port->TopLeftX + port->Width * 0.5f, port->TopLeftY + port->Height * 0.5f, eye, f)) return -1;
    float fl = sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    if (!(fl > 0)) return -1;
    for (int i = 0; i < 3; i++) {
        if (!rf_screen_ray(m, port->TopLeftX + port->Width * 0.5f * (float)i, port->TopLeftY + port->Height - 1, eye, d)) continue;
        if (!camera_ground_point(eye, d, low, at)) continue;
        float z = ((at[0] - eye[0]) * f[0] + (at[1] - eye[1]) * f[1] + (at[2] - eye[2]) * f[2]) / fl;
        if (best < 0 || z < best) best = z;
    }
    return best;
}
internal void rf_depth_frame(void) {
    g_dz.on = 0;
    void *vp = opacity_viewport();
    ee_camera *cam = game_camera();
    if (g_dz.off || !vp || !cam || !g_cam_now_ok || camera_fixed_view() || !(g_rd3.scene_port.Height > 0)) return;
    float was[16];
    memcpy(was, viewport_camera(vp), sizeof was);   // (the step writes it on its thread: a copy, read once)
    float n0 = viewport_near(vp), f0 = viewport_far(vp), n = n0, f = camera_far_pending(f0);
    if (!(n0 > 0) || !(f0 > n0)) return;
    float dx = g_cam_now[3] - was[3], dy = g_cam_now[7] - was[7], dz = g_cam_now[11] - was[11];
    float moved = sqrtf(dx * dx + dy * dy + dz * dz);
    if (moved > 0.01f) {
        float low = camera_look_at(cam)[2];
        if (memcmp(g_dz.was, was, sizeof was)) { memcpy(g_dz.was, was, sizeof was); g_dz.was_z = rf_bottom_depth(was, low); }
        float now = rf_bottom_depth(g_cam_now, low);
        if (g_dz.was_z > 0 && now >= 0 && g_dz.was_z - now > RF_NEAR_SLACK) n = fmaxf(fminf(n0, RF_NEAR_LEAST), n0 - (g_dz.was_z - now));
    }
    // on even where they are the step's: a frame during a step draws the ground with the projection of the last frame
    // that updated it, and the step may have moved the viewport's since (at a step load of 30 ms the kept ground cut at
    // a near depth of 85 while the step's was 62)
    g_dz.n0 = n0; g_dz.f0 = f0; g_dz.n = n; g_dz.f = f; g_dz.moved = moved; g_dz.fog = camera_fog_far(g_cam_now, f);
    g_dz.on = 1;
    if (n == n0 && f == f0) return;
    g_dz.frames++;
    if (n < n0) g_dz.nearer++;
    if (f > f0) g_dz.further++;
}
// the near and far depths of a view x projection m (its depth a + b / w, w along the view's axis); 0: no perspective along
// w's axis, or none of the map's: the sky (a box 10000 tiles out, drawn with the terrain) has the map's near depth and a
// far depth of 20002 - given the frame's it was cut off, and above the horizon stood what the frames before left there
// (the game clears only the depth; the player, 2026-11-11: "sky is gone, just uncleared buffer"). A far depth beyond the
// furthest the camera gives (camera.c camera_far_most; with a margin for the matrices' rounding) isn't the map's.
#define RF_FAR_SLACK 1.25f
internal int rf_depth_of(const float *m, float *n, float *f) {
    int k = 0;
    for (int j = 1; j < 3; j++) if (fabsf(m[j * 4 + 3]) > fabsf(m[k * 4 + 3])) k = j;
    if (!(fabsf(m[k * 4 + 3]) > 1e-6f)) return 0;
    float a = m[k * 4 + 2] / m[k * 4 + 3], b = m[14] - a * m[15];
    for (int j = 0; j < 3; j++) if (fabsf(m[j * 4 + 2] - a * m[j * 4 + 3]) > 1e-4f * fabsf(m[k * 4 + 2])) return 0;
    if (!(a > 1.0f) || !(b < 0)) return 0;
    *n = -b / a;
    *f = b / (1.0f - a);
    return *f <= camera_far_most() * RF_FAR_SLACK;
}
// whether depths n, f are this frame's (to the matrix's rounding: one that has them is left as it is, to the bit)
internal int rf_depth_same(float n, float f) { return fabsf(n - g_dz.n) <= 1e-3f * g_dz.n && fabsf(f - g_dz.f) <= 1e-3f * g_dz.f; }
// a view x projection of the map's perspective with this frame's depths
internal void rf_depth_vpm(float *m) {
    float n, f;
    if (!g_dz.on || !rf_depth_of(m, &n, &f) || rf_depth_same(n, f)) return;
    float a = g_dz.f / (g_dz.f - g_dz.n), b = -g_dz.n * a;
    for (int j = 0; j < 3; j++) m[j * 4 + 2] = a * m[j * 4 + 3];
    m[14] = a * m[15] + b;
}
// a draw's constants: its view x projection, and the fog's range (far - 8 .. far, the game's) ending at the frame's far
// depth, its width as it was - the fog and the depth of one far value. The game's draws don't always have that: the
// fog's range is set at each draw from the viewport as it is then, the projection at the frame's start, and the
// simulation's step changes the viewport meanwhile; the kept draws of a frame during a step have the update's; the
// ground (render_ground.c) got the frame's depths before it came here and the fog of the states the game set for it.
// Moved by the two far depths' difference (471d71e7) the fog of a draw whose projection was older than its fog ended
// below 0 - zooming in, every unit in the fog's colour for a frame (the player, 2026-11-11: "when zooming in from far
// all units a drawn in fog color for a frame sometimes"; a test game, wheel zooms at a 30 - 100 ms step load: 100 and
// more such draws a run, fog 435 .. 443 in a projection with a far depth of 1018, the frame's 443); and a draw whose
// depths were the frame's already kept the fog of an older, nearer far depth - zooming out the top of the screen in
// the fog ("when zooming out quickly the top sometimes is drawn in fog for a frame": a far depth of 296 with the fog
// ending at 139). camera.c's far value isn't the fog's end either: at rest after a zoom in it was 115 and the step's
// far depth, the fog's with it, 296 (the step copies it when the camera moves).
// THE FOG'S START ([camera] fog_start; the player, 2026-11-12: "add a fog start distance, with long render distances
// propper fogging becomes desiarble"): the game's band is 8 tiles before its end whatever the view distance - with the
// mod's long views the far land stayed clear and then faded within those tiles. A share of the end (which grows as the
// camera goes out), so the haze keeps its shape at every zoom; never later than the game's own start. Linear fog only
// (the game's); the water's fog under the level is the same fog (render_3d.c fog_at) and follows.
internal float g_rf_fog_start = -1;   // the pipe's picture fog, -1 the setting's
internal void rf_fog_start(rd3_vcb *vc) {
    float s = g_rf_fog_start >= 0 ? g_rf_fog_start : g_set.fog_start;
    if (vc->fog[0] != 3 || s <= 0) return;
    float a = vc->fog[2] * s;
    if (a < vc->fog[1]) vc->fog[1] = a;
}
internal void rf_depth_vc(rd3_vcb *vc) {
    float n, f;
    if (g_dz.on && rf_depth_of(vc->vpm, &n, &f)) {
        if (!rf_depth_same(n, f)) rf_depth_vpm(vc->vpm);
        if (vc->fog[0] == 3 && fabsf(vc->fog[2] - g_dz.fog) > 1e-3f * g_dz.fog) { vc->fog[1] += g_dz.fog - vc->fog[2]; vc->fog[2] = g_dz.fog; }
    }
    rf_fog_start(vc);
}
// a frame drawn with an update: the axes from its view where its eye is the transformation's - to 0.01 tile: the
// view's eye made back from its rotation and place is a float's rounding off, more far out on the map (eyes 130 tiles
// out in the player's 8000-unit save). Taken before the overlay's frame end (rd_dev_end),
// which clears scene_seen: after it, at the scene's end, the axes were never taken at all - nothing was corrected
// from 91c9476 on, the frames lagged as before (the player: "it feels like before again")
internal void rf_camera_axes(void) {
    ee_camera *cam = game_camera();
    const float *m = cam ? (const float *)camera_transformation_at(cam) : NULL, *v = g_rd3.scene_view;
    if (!m || !g_rd3.scene_seen) return;
    for (int a = 0; a < 3; a++)
        if (fabsf(m[4 * a + 3] + (v[12] * v[4 * a] + v[13] * v[4 * a + 1] + v[14] * v[4 * a + 2])) > 1e-2f) return;
    float mt[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) mt[i * 4 + j] = m[j * 4 + i];
    rd3_mul(g_cam_axes, mt, v);
    g_cam_axes_ok = 1;
}
#define RF_FIELD_BIAS 5e-6f   // of the depth buffer's 0..1: about 0.001 tiles at the usual zoom, the matrices' rounding about 0.0002
internal void rf_shift(rd3_vcb *vc, int ro) {
    float now[16], inv[16], k[16], t[16];
    if (ro < RO_TERRAIN || ro > RO_WATER || !g_cam_now_ok) return;
    // a draw in pixels (the 2D mode's view, the identity: the selected units' health bars, the building's footprint
    // lines, placed with the camera now by rf_view_now) has no camera to correct - taken for the ground's (no place in
    // its view) it was turned by the two cameras' rounding even with the camera still, its depth 0 then below the near
    // plane on one side of a line: the bars there cut off (the player's game: 71 bars from x 628 to 1061, those left
    // of 900 not drawn - "it changes with camera movement, when the camera is still the healthbars are stable")
    if (rf_pixels(vc->view)) return;
    rf_depth_vc(vc);   // this frame's depths (above)
    memcpy(now, g_cam_view_now, sizeof now);
    if (vc->view[12] != 0 || vc->view[13] != 0 || vc->view[14] != 0) {
        rd3_rigid_inverse(inv, vc->view);
        rd3_mul(k, now, inv);   // V_now V^-1
    } else {
        int ground = (ro == RO_TERRAIN || ro == RO_WATER) && g_kg_view_ground_ok;
        if (!ground && !g_kg_view_ok) return;
        float sinv[16], a[16];
        rd3_rigid_inverse(inv, ground ? g_kg_view_ground : g_kg_view);
        rd3_rigid_inverse(sinv, vc->view);
        rd3_mul(a, vc->view, inv);
        rd3_mul(t, a, now);
        rd3_mul(k, t, sinv);    // S V_update^-1 V_now S^-1
    }
    float dev = 0;
    for (int i = 0; i < 16; i++) dev += fabsf(k[i] - (i % 5 == 0 ? 1.0f : 0.0f));
    if (dev < 1e-5f) return;
    rd3_mul(t, k, vc->vpm);
    memcpy(vc->vpm, t, sizeof t);
    rd3_mul(t, k, vc->view);
    memcpy(vc->view, t, sizeof t);
    // a farm's field lies in the ground's plane, its depth the ground's to the last bit while both come from the same
    // camera; moved here they come by different matrices, their rounding parts them - the field and the ground fought
    // while the camera moved, not while it stood (the player, 2026-11-08). So a field moved here is a hair nearer
    if (ro == RO_SHADOWS)
        for (int i = 0; i < 4; i++) vc->vpm[i * 4 + 2] -= RF_FIELD_BIAS * vc->vpm[i * 4 + 3];
}
// the list's shaders, buffers and maps bound (the batches' own states come with them)
internal void rf_bind(ID3D11DeviceContext *x) {
    ID3D11DeviceContext_IASetInputLayout(x, g_rd3.inputs);
    ID3D11DeviceContext_VSSetShader(x, g_rd3.vs, NULL, 0);
    ID3D11DeviceContext_PSSetShader(x, g_rd3.ps, NULL, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(x, 0, 1, &g_rd3.vcb);
    ID3D11DeviceContext_VSSetShaderResources(x, 1, 1, &g_rd3.wsrv);
    g_rf_wbound = g_rd3.wsrv;
    ID3D11DeviceContext_VSSetShaderResources(x, 5, 1, &g_mo_srv);   // the animation's pool (render_morph.c)
    if (g_tc_swb) ID3D11DeviceContext_VSSetConstantBuffers(x, 6, 1, &g_tc_swb);
    ID3D11DeviceContext_PSSetConstantBuffers(x, 1, 1, &g_rd3.pcb);
    ID3D11DeviceContext_VSSetConstantBuffers(x, 1, 1, &g_rd3.pcb);   // the water's waves for what is bent under it (render_3d.c vs)
    UINT stride = sizeof(rb_vertex), off = 0;
    ID3D11DeviceContext_IASetVertexBuffers(x, 0, 1, &g_rd3.vb, &stride, &off);
    ID3D11DeviceContext_IASetIndexBuffer(x, g_rd3.ib, DXGI_FORMAT_R32_UINT, 0);
    g_in_pool = 0;
    rf_bind_ids(x);
    rd3_shadow_bind(x);
}
// a viewport of the game's coordinates on the target as drawn (a larger target: render.c g_uis); NULL rtv: the larger one
internal D3D11_VIEWPORT rs_port(const D3D11_VIEWPORT *v, ID3D11RenderTargetView *rtv) {
    D3D11_VIEWPORT r = *v;
    if (g_uis.rtv && (!rtv || rtv == g_uis.rtv)) {
        r.TopLeftX *= g_uis.sx, r.Width *= g_uis.sx;
        r.TopLeftY *= g_uis.sy, r.Height *= g_uis.sy;
    }
    return r;
}
// THE SOFT EDGES: the units' and buildings' textures are drawn blended, depth written and alpha tested at 127 - what is half
// see-through at a texture's edge writes the depth like the solid rest. Whatever lies behind and comes later in the list
// fails against it, and the edge shows what was there before: the ground through the silo behind a ladder's rails (the
// player, 2026-11-09). So such a batch is drawn in two parts by its texture's alpha (not the material's: a unit fading out
// stays as it was): the solid part in the list's order, the rest without writing the depth after the last of them, over
// everything solid. The order among the edges themselves is left as it is: their overlaps are a few pixels.
// Parts 3 and 4 split by the material's alpha too: the transparency's batches (render_oit.c), whose see-through
// part is drawn in no order - a unit fading out goes there whole.
#define RF_EDGES_SOLID (250.0f / 255)
enum { RF_PART_ALL, RF_PART_SOLID, RF_PART_EDGES, RF_PART_M_SOLID, RF_PART_M_SEE, RF_PARTS };
internal struct {
    ID3D11Buffer *cb[RF_PARTS];   // the shader's edp, by RF_PART_
    int force, fail, part;
} g_fe = { .force = -1 };
// made once, the shader's constant bound; whether this list's batches are drawn in two parts
internal int rf_edges(ID3D11DeviceContext *x) {
    if (!g_fe.cb[0] && !g_fe.fail) {
        static const float v[RF_PARTS][2] = { { 0, 0 }, { RF_EDGES_SOLID, 0 }, { -RF_EDGES_SOLID, 0 }, { RF_EDGES_SOLID, 1 }, { -RF_EDGES_SOLID, 1 } };
        for (int i = 0; i < RF_PARTS && !g_fe.fail; i++) {
            float k[4] = { v[i][0], v[i][1], 0, 0 };
            D3D11_BUFFER_DESC bd = { sizeof k, D3D11_USAGE_IMMUTABLE, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
            D3D11_SUBRESOURCE_DATA sd = { k, 0, 0 };
            HRESULT hr = ID3D11Device_CreateBuffer(g_d3d.dev, &bd, &sd, &g_fe.cb[i]);
            if (FAILED(hr)) { g_fe.fail = 1; rd_fail("the soft edges' constants", hr); }
        }
    }
    if (g_fe.fail) return 0;
    g_fe.part = 0;
    ID3D11DeviceContext_PSSetConstantBuffers(x, 2, 1, &g_fe.cb[0]);
    return g_fe.force < 0 ? g_set.unit_soft_edges : g_fe.force;
}
internal void rf_edges_part(ID3D11DeviceContext *x, int part) {
    if (part == g_fe.part) return;
    g_fe.part = part;
    ID3D11DeviceContext_PSSetConstantBuffers(x, 2, 1, &g_fe.cb[part]);
}
// the shader's wsp, which pixels of a draw are wanted: 0 all, 1 under the water's level, 2 not under it, 3 over the land, 4 over
// the water and under its level, 5 over the water and not under it; 6 and 7 as 1 and 2 with the split RF_HIGH_SPLIT higher
// (rf_water_split); 8 as 1, for the transparency's layers (w 1: the vertex shader doesn't bend them - their lists are
// read bent, render_3d.c poitc). A slot of its own: the shadows' maps leave their constants in the edges' (rd3_shadow_frame).
// The vertex shader has them too: what is drawn under the level after the water's step is bent there (render_water.c THE
// WATER'S STEP AND WHAT COMES AFTER IT)
#define RF_HIGH_SPLIT 0.1f
internal struct { ID3D11Buffer *cb[9]; int part, fail; } g_wsp;
internal int g_rf_late[4];   // the last list's see-through batches under the water's level after its step, by their blend's kind (render_water.c's readout)
internal void rf_water_part(ID3D11DeviceContext *x, int part) {
    if (!g_wsp.cb[0] && !g_wsp.fail) {
        static const float v[9][4] = { { 0, 0, 0, 0 }, { 1, 0, 0, 0 }, { -1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 1, 2, 0, 0 }, { -1, 2, 0, 0 }, { 1, 0, RF_HIGH_SPLIT, 0 }, { -1, 0, RF_HIGH_SPLIT, 0 }, { 1, 0, 0, 1 } };
        for (int i = 0; i < 9 && !g_wsp.fail; i++) {
            float k[4] = { v[i][0], v[i][1], v[i][2], v[i][3] };
            D3D11_BUFFER_DESC bd = { sizeof k, D3D11_USAGE_IMMUTABLE, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
            D3D11_SUBRESOURCE_DATA sd = { k, 0, 0 };
            HRESULT hr = ID3D11Device_CreateBuffer(g_d3d.dev, &bd, &sd, &g_wsp.cb[i]);
            if (FAILED(hr)) { g_wsp.fail = 1; rd_fail("the water's sides' constants", hr); }
        }
        g_wsp.part = -1;
    }
    if (g_wsp.fail || part == g_wsp.part) return;
    g_wsp.part = part;
    ID3D11DeviceContext_PSSetConstantBuffers(x, 5, 1, &g_wsp.cb[part]);
    ID3D11DeviceContext_VSSetConstantBuffers(x, 5, 1, &g_wsp.cb[part]);
    ID3D11DeviceContext_GSSetConstantBuffers(x, 5, 1, &g_wsp.cb[part]);
}
// a batch of the list drawn, its states set where they differ from the batch before (b); first: all of them. A batch
// into the soft edges' layer (render_water.c: rtv its first target) draws into both its targets (g_oit_n), one into the
// transparency's steps or lists (render_oit.c: rtv the same, g_oit_uav set) into those; placed as on the scene's target they
// stand for. The lists start empty at the pass's first bind (g_oit_fresh), later ones go on where they are
internal ID3D11RenderTargetView *g_oit_rtv[4], *g_oit_scene;
internal UINT g_oit_n = 2;   // how many of g_oit_rtv
internal ID3D11UnorderedAccessView *g_oit_uav[2];
internal int g_oit_fresh;
// THE FOG TOWARD THE SKY (the pipe: picture skyfog on | off; the player 2026-12-05: "can you make the fog follow the actual
// sky gradiant to make mountains fade better into it before vanishing?"): the game fogs toward one colour, and a camera
// low enough to see the horizon sees the sky - a box 10000 tiles out (DrawSky, drawn with the ground) - lighter or darker
// behind the far land than that colour: the mountains faded into a flat band and stood out against the sky. So the
// sky's batches are drawn a second time, before the scene, into a picture of their own the scene's size (cleared to the
// fog's colour where no face of the sky lies); its rows' mean colour, in bands of 16 rows (skrow), is what a draw on the
// scene fogs toward at its height on the screen (render_3d.c fog_sky) - the sky's gradient from the horizon up. First
// it fogged toward the picture itself, the clouds with it: a hill half gone showed them through it as if it were
// see-through, and the clouds behind it moved as the camera did, the hill's colour with them (the player, 2026-12-05:
// "your sky color also includes clouds, wich just reads as transparent fadeout instead of fog", "the effect is also camera
// pos dependendt"). A list without the sky (a frame drawn in parts: the sky in the first) takes the last for SKF_KEEP_MS.
// Off the scene's target - the water's mirrored picture - and without a sky: the fog's colour as before (the
// transparency's lists and the water's step are placed on the scene: its sky, rf_draw). So is a draw whose fog is not the world's (render_3d.c THE FRAME'S WORLD FOG): the game tints a building's outline where it
// can't be placed by fogging it wholly in red - toward the sky it came out in the sky's colour (the player, 2026-12-05:
// "the refused building preview is fog colored instead of red").
#define SKF_KEEP_MS 250
#define SKF_BAND 16   // rows of the picture a texel of the column (render_3d.c fog_sky, skrow: 16)
internal struct {
    ID3D11Texture2D *t, *gt;
    ID3D11RenderTargetView *rtv, *grtv;
    ID3D11ShaderResourceView *srv, *gsrv, *bound;
    ID3D11PixelShader *ps;
    UINT w, h;
    DXGI_FORMAT f;
    ID3D11RenderTargetView *scene;   // the target it is the sky of this list (NULL: none)
    DWORD at;                        // when it was drawn (GetTickCount)
    int force, fail;
    LONG drawn, kept, took, other;   // the pipe's: pictures drawn, lists that took one drawn before, draws fogged toward it, fogged draws on the scene of another colour
} g_skf = { .force = -1 };
// the sky's batch: drawn with the ground, a place in its view (the ground's from the map have none) and a far depth beyond the map's
internal int rf_is_sky(const rf_cmd *c) {
    if (c->ro != RO_TERRAIN || c->gvb) return 0;
    const rd3_vcb *v = &g_rf.vcs[c->vc];
    float n, f;
    return !rf_pixels(v->view) && (v->view[12] != 0 || v->view[13] != 0 || v->view[14] != 0) && !rf_depth_of(v->vpm, &n, &f);
}
internal void rf_draw(ID3D11DeviceContext *x, const rf_cmd *c, rf_cmd *b, int *first);
internal int rf_sky_made(ID3D11DeviceContext *x, const D3D11_TEXTURE2D_DESC *sd) {
    HRESULT hr = S_OK;
    if (!g_skf.ps) {
        ID3DBlob *code = d3d_compile(k_rd3_shader, sizeof k_rd3_shader - 1, "skrow", "ps_4_0");
        hr = code ? ID3D11Device_CreatePixelShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_skf.ps) : E_FAIL;
        D3D_RELEASE(code);
    }
    if (SUCCEEDED(hr) && (!g_skf.t || g_skf.w != sd->Width || g_skf.h != sd->Height || g_skf.f != sd->Format)) {
        D3D_RELEASE(g_skf.srv); D3D_RELEASE(g_skf.rtv); D3D_RELEASE(g_skf.t);
        D3D_RELEASE(g_skf.gsrv); D3D_RELEASE(g_skf.grtv); D3D_RELEASE(g_skf.gt);
        D3D11_TEXTURE2D_DESC td = { sd->Width, sd->Height, 0, 1, sd->Format, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, D3D11_RESOURCE_MISC_GENERATE_MIPS };
        hr = ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &g_skf.t);
        D3D11_RENDER_TARGET_VIEW_DESC rd = { sd->Format, D3D11_RTV_DIMENSION_TEXTURE2D, { { 0 } } };
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateRenderTargetView(g_d3d.dev, (ID3D11Resource *)g_skf.t, &rd, &g_skf.rtv);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)g_skf.t, NULL, &g_skf.srv);
        D3D11_TEXTURE2D_DESC gd = { 1, (sd->Height + SKF_BAND - 1) / SKF_BAND, 1, 1, sd->Format, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateTexture2D(g_d3d.dev, &gd, NULL, &g_skf.gt);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateRenderTargetView(g_d3d.dev, (ID3D11Resource *)g_skf.gt, NULL, &g_skf.grtv);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)g_skf.gt, NULL, &g_skf.gsrv);
        g_skf.w = sd->Width; g_skf.h = sd->Height; g_skf.f = sd->Format;
    }
    if (FAILED(hr)) { g_skf.fail = 1; rd_fail("the fog toward the sky", hr); return 0; }
    (void)x;
    return 1;
}
internal void rf_sky_fog(ID3D11DeviceContext *x, const rf_cmd *scene, rf_cmd *b, int *first) {
    ID3D11RenderTargetView *was = g_skf.scene;
    g_skf.scene = NULL;
    if (!scene || !scene->rtv || g_skf.fail || !g_skf.force) return;
    int any = 0, fog = 0;
    float fc[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < g_rf.n && !(any && fog); i++) {
        const rf_cmd *c = &g_rf.cmd[i];
        if (c->rtv != scene->rtv) continue;
        if (rf_is_sky(c)) any = 1;
        else if (!fog && c->ro == RO_TERRAIN && c->gvb && g_rf.pcs[c->pc].misc[1] > 0.5f) { memcpy(fc, g_rf.pcs[c->pc].fogc, sizeof fc); fog = 1; }
    }
    if (!any || !fog) {
        if (was == scene->rtv && GetTickCount() - g_skf.at < SKF_KEEP_MS) { g_skf.scene = was; g_skf.kept++; }
        return;
    }
    ID3D11Resource *r = NULL;
    ID3D11Texture2D *st = NULL;
    D3D11_TEXTURE2D_DESC sd = { 0 };
    ID3D11View_GetResource((ID3D11View *)scene->rtv, &r);
    if (r && SUCCEEDED(ID3D11Resource_QueryInterface(r, &IID_ID3D11Texture2D, (void **)&st))) ID3D11Texture2D_GetDesc(st, &sd);
    D3D_RELEASE(st); D3D_RELEASE(r);
    if (!sd.Width || sd.SampleDesc.Count != 1) return;
    ID3D11ShaderResourceView *none[2] = { NULL, NULL };
    ID3D11DeviceContext_PSSetShaderResources(x, 27, 2, none);
    g_skf.bound = NULL;
    if (!rf_sky_made(x, &sd)) return;
    fc[3] = 1;
    ID3D11DeviceContext_ClearRenderTargetView(x, g_skf.rtv, fc);
    // drawn as on the scene's target (rf_draw's sums: its viewport and pixel), without the depth
    g_oit_rtv[0] = g_skf.rtv, g_oit_n = 1, g_oit_scene = scene->rtv;
    *first = 1;
    for (int i = 0; i < g_rf.n; i++) {
        if (g_rf.cmd[i].rtv != scene->rtv || !rf_is_sky(&g_rf.cmd[i])) continue;
        rf_cmd e = g_rf.cmd[i];
        e.rtv = g_skf.rtv; e.dsv = NULL;
        rf_draw(x, &e, b, first);
    }
    g_oit_rtv[0] = g_oit_scene = NULL, g_oit_n = 2;
    // the rows' means into the column
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &g_skf.grtv, NULL);
    ID3D11DeviceContext_GenerateMips(x, g_skf.srv);
    D3D11_VIEWPORT port = { 0, 0, 1, (FLOAT)((sd.Height + SKF_BAND - 1) / SKF_BAND), 0, 1 };
    ID3D11DeviceContext_RSSetViewports(x, 1, &port);
    ID3D11DeviceContext_PSSetShaderResources(x, 28, 1, &g_skf.srv);
    ID3D11DeviceContext_OMSetBlendState(x, NULL, NULL, 0xFFFFFFFF);
    ID3D11DeviceContext_OMSetDepthStencilState(x, NULL, 0);
    ID3D11DeviceContext_RSSetState(x, NULL);
    ID3D11DeviceContext_IASetInputLayout(x, NULL);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(x, g_d3d.vs, NULL, 0);
    ID3D11DeviceContext_PSSetShader(x, g_skf.ps, NULL, 0);
    ID3D11DeviceContext_Draw(x, 3, 0);
    ID3D11DeviceContext_PSSetShaderResources(x, 28, 1, none);
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, (ID3D11RenderTargetView **)&scene->rtv, scene->dsv);
    rf_bind(x);
    *first = 1;
    b->topo = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    g_skf.scene = scene->rtv;
    g_skf.at = GetTickCount();
    g_skf.drawn++;
}
internal void rf_draw(ID3D11DeviceContext *x, const rf_cmd *c, rf_cmd *b, int *first) {
    if (rd3_shadow_only(c->role)) return;   // a caster off the screen: in the map only
    int sums = c->rtv && c->rtv == g_oit_rtv[0];
    ID3D11RenderTargetView *as = sums ? g_oit_scene : c->rtv;
    // the sky's colours to fog toward: on the scene's target - its own, or the transparency's lists and the water's step
    // placed on it (as: their pixels are the scene's; until 2026-12-06 they took the game's one colour, an object's soft
    // edges and a building drawn see-through apart from its solid texels, flickering as a part went from the one pass to
    // the other - the player: "do objects just get a single fog color? i seen some flicker their fog color") -, not
    // into the sky's picture (no scene while it is drawn), a draw that follows the world's fog (render_3d.c THE FRAME'S
    // WORLD FOG: misc[1] 2), not the sky itself (it keeps the game's fog)
    ID3D11ShaderResourceView *sk = g_skf.scene && as == g_skf.scene && g_rf.pcs[c->pc].misc[1] > 1.5f && !rf_is_sky(c) ? g_skf.gsrv : NULL;
    if (sk) g_skf.took++;
    else if (g_skf.scene && as == g_skf.scene && g_rf.pcs[c->pc].misc[1] > 0.5f && !rf_is_sky(c)) g_skf.other++;
    if (*first || sk != g_skf.bound) { ID3D11DeviceContext_PSSetShaderResources(x, 27, 1, &sk); g_skf.bound = sk; }
    if (sums && g_oit_uav[0]) {
        if (*first || c->rtv != b->rtv || c->dsv != b->dsv) {
            UINT from[2] = { (UINT)-1, g_oit_fresh ? 0 : (UINT)-1 };
            ID3D11DeviceContext_OMSetRenderTargetsAndUnorderedAccessViews(x, 0, NULL, c->dsv, 0, 2, g_oit_uav, from);
            g_oit_fresh = 0;
        }
    } else if (*first || c->rtv != b->rtv || c->dsv != b->dsv) ID3D11DeviceContext_OMSetRenderTargets(x, sums ? g_oit_n : 1, sums ? g_oit_rtv : &c->rtv, c->dsv);
    if (*first || memcmp(&c->vport, &b->vport, sizeof b->vport) || c->rtv != b->rtv) {
        D3D11_VIEWPORT port = rs_port(&c->vport, as);
        ID3D11DeviceContext_RSSetViewports(x, 1, &port);
    }
    if (*first || c->blend != b->blend) ID3D11DeviceContext_OMSetBlendState(x, c->blend, NULL, 0xFFFFFFFF);
    if (*first || c->depth != b->depth) ID3D11DeviceContext_OMSetDepthStencilState(x, c->depth, 0);
    if (*first || c->raster != b->raster) ID3D11DeviceContext_RSSetState(x, c->raster);
    if (c->clip && (*first || !b->clip || memcmp(c->sc, b->sc, sizeof c->sc) || c->rtv != b->rtv)) {
        // its rectangle on the target as the viewport (rs_port: the picture's size); a pixel is in when its centre is -
        // Direct3D 7's on whole coordinates, as the game's vertices
        D3D11_VIEWPORT r = { c->sc[0], c->sc[1], c->sc[2] - c->sc[0], c->sc[3] - c->sc[1], 0, 1 };
        r = rs_port(&r, as);
        D3D11_RECT sc = { (LONG)ceilf(r.TopLeftX), (LONG)ceilf(r.TopLeftY), (LONG)ceilf(r.TopLeftX + r.Width), (LONG)ceilf(r.TopLeftY + r.Height) };
        if (sc.right < sc.left) sc.right = sc.left;
        if (sc.bottom < sc.top) sc.bottom = sc.top;
        ID3D11DeviceContext_RSSetScissorRects(x, 1, &sc);
    }
    if (*first || c->srv != b->srv) ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &c->srv);
    if (*first || c->samp != b->samp) ID3D11DeviceContext_PSSetSamplers(x, 0, 1, (ID3D11SamplerState **)&c->samp);
    if (c->topo != b->topo) ID3D11DeviceContext_IASetPrimitiveTopology(x, c->topo);
    if (c->vc != b->vc || c->ro != b->ro || (c->rtv != b->rtv && g_uis.rtv)) {
        rd3_vcb vc = g_rf.vcs[c->vc];
        rd3_shadow_vc(&vc);   // this frame's map
        rf_shift(&vc, c->ro);
        if (g_uis.rtv && as == g_uis.rtv) vc.vp[0] /= g_uis.sx, vc.vp[1] /= g_uis.sy;   // half a pixel of the picture's
        ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)g_rd3.vcb, 0, NULL, &vc, 0, 0);
    }
    if (c->pc != b->pc) {
        rd3_pcb pc = g_rf.pcs[c->pc];
        rd3_shadow_pc(&pc);
        ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)g_rd3.pcb, 0, NULL, &pc, 0, 0);
    }
    *b = *c;
    *first = 0;
    if (rd3_water_pass(x, c)) return;
    if (c->gvb) rg_replay(x, c);
    else rf_call(x, c);
    g_rb.batches++;
}
// The 3D scene of the list drawn (s: its first batch with the map's camera; more: the interface follows in this list): what
// it wrote outside its viewport put back and, before the interface, the scene smoothed (render_fxaa.c), everything bound
// again. By its last batch and not where the next one is no longer 3D: the silhouettes leave the states unbound, and with
// no water on the screen they come right before the interface - no frame of a land view was smoothed.
internal void rf_scene_done(ID3D11DeviceContext *x, const rf_cmd *s, rf_cmd *b, int *first, int more) {
    D3D11_VIEWPORT port = rs_port(&s->vport, s->rtv);
    rd3_bars(x, s->rtv, &port, 1);
    float vpm[16];
    memcpy(vpm, g_rf.vcs[s->vc].vpm, sizeof vpm);
    rf_depth_vpm(vpm);   // the depth as the frame's draws wrote it
    rw_under(x, s);   // the camera under the water: the picture fogged as through it (render_water.c)
    if (more) rd3_fxaa(s->rtv, &port, s->dsv, vpm);
    rf_bind(x);
    *first = 1;
    b->topo = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
}
// A batch's place around the water's surface. RF_W_SPLIT: see-through and no depth written, in two parts by its height
// (render_water.c rd3_water_late). RF_W_TOP: what the 3D passes draw in pixels (the selected units' health bars, the lines
// of orders) knows no height and stands over the picture: after the surface and the water's own effects (the player,
// 2026-11-10: "the confirmation cicles are drawn behind the water surface, as do the healthbasr of selected units, and on
// smoke etc"). RF_W_RING: the circles on the ground, a move's and the selected units', drawn at depth 0 (the viewport's depth
// range) and left to what comes after to cover them: over the land they stay where the game draws them, or a circle would
// lie over the building in front of it; over the water, as the first kind.
enum { RF_W_PLACE, RF_W_SPLIT, RF_W_TOP, RF_W_RING };
// a see-through batch's part under the level (under 1) or over it (0): split RF_HIGH_SPLIT higher where render_water.c says
internal int rf_water_split(const rf_cmd *c, int under) { return rd3_water_high(c) ? (under ? 6 : 7) : (under ? 1 : 2); }
internal int rf_water_place(const rf_cmd *c, int lastw, int i) {
    if (lastw < 0 || g_wsp.fail) return RF_W_PLACE;
    if (i < lastw && (c->ro == RO_TERRAIN || c->ro == RO_UNITS) && rf_pixels(g_rf.vcs[c->vc].view)) return RF_W_TOP;
    if (!rd3_water_late(c)) return RF_W_PLACE;
    return c->vport.MaxDepth <= 0 && i < lastw ? RF_W_RING : RF_W_SPLIT;
}
// the list drawn, in its order (the shadows' maps first), and emptied - all its states bound, whoever used the context
// before (the 2D path, the present, the overlay set their own). At the first of the interface's draws after the 3D
// scene the scene is smoothed (rf_scene_done).
// THE FRAME'S COST (the pipe: picture cost; the player, 2026-11-27: "in my current view, what takes the most fps?"):
// timestamps on the graphics card where the frame's stages begin - the shadows' maps, the reflection, the ground, the
// units, the soft edges, the ambient occlusion, the transparency, the silhouettes, the water's step and what
// comes after it, the surface, what is see-through after it, the smoothing, the interface's 3D pieces, and the rest
// (between the lists: the 2D interface, the text, the present's copy) - each stretch to the next mark counted to the
// stage it began, summed over FP_FRAMES frames; beside it the time from one present to the next on the processor. Asked
// for, then measured: the queries cost nothing while nobody asks. Read back a few frames late (FP_RING), as the card
// answers; a stretch where the card waits for the processor counts to its stage too - the card's busy time is the sum.
enum { FP_REST, FP_SHADOWS, FP_REFLECT, FP_GROUND, FP_UNITS, FP_EDGES, FP_AO, FP_OIT, FP_SIL, FP_WATER, FP_SURFACE, FP_LATE, FP_SMOOTH, FP_UI, FP_N };
internal const char *const k_fp_names[FP_N] = { "the rest (2D interface, text, present)", "shadows' maps", "reflection", "ground",
    "units, buildings, trees", "soft edges", "ambient occlusion", "transparency", "silhouettes", "water's step and under it",
    "water's surface", "see-through over the surface", "smoothing and bars", "interface's 3D pieces" };
#define FP_RING 4
#define FP_MARKS 128
#define FP_FRAMES 120
internal struct {
    volatile LONG ask;       // the pipe asked: start at the next present
    int left;                // frames still to begin measuring
    int cur, last;           // the slot being written (-1 none); the label of its last mark
    struct { ID3D11Query *dj, *ts[FP_MARKS]; unsigned char lab[FP_MARKS]; int n, state; } s[FP_RING];   // state 1 written, 2 waiting for the card
    double sum[FP_N], busy; int frames;
    LONGLONG q0, qsum; int qn;
    volatile LONG done;      // the result below ready
    double r_sum[FP_N], r_busy, r_frame; int r_frames;
} g_fp = { .cur = -1 };
internal void fp_mark(ID3D11DeviceContext *x, int lab) {
    if (g_fp.cur < 0 || lab == g_fp.last) return;
    __typeof__(g_fp.s[0]) *s = &g_fp.s[g_fp.cur];
    if (s->state != 1 || s->n >= FP_MARKS - 1) return;
    ID3D11DeviceContext_End(x, (ID3D11Asynchronous *)s->ts[s->n]);
    s->lab[s->n++] = (unsigned char)lab;
    g_fp.last = lab;
}
// at each present (present_d3d.c), before it: the frame's last mark, the answers of those before read, the next begun
internal void fp_present(void) {
    ID3D11DeviceContext *x = g_d3d.ctx;
    if (g_fp.ask) {
        g_fp.ask = 0;
        memset(g_fp.sum, 0, sizeof g_fp.sum);
        g_fp.busy = 0; g_fp.frames = 0; g_fp.qsum = 0; g_fp.qn = 0; g_fp.q0 = 0;
        g_fp.left = FP_FRAMES;
        g_fp.done = 0;
    }
    if (g_fp.cur >= 0) {
        __typeof__(g_fp.s[0]) *s = &g_fp.s[g_fp.cur];
        g_fp.last = -1;
        fp_mark(x, FP_N);   // the frame's end
        ID3D11DeviceContext_End(x, (ID3D11Asynchronous *)s->dj);
        s->state = 2;
        g_fp.cur = -1;
    }
    int waiting = 0;
    for (int k = 0; k < FP_RING; k++) {
        __typeof__(g_fp.s[0]) *s = &g_fp.s[k];
        if (s->state != 2) continue;
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj;
        UINT64 t[FP_MARKS];
        int ok = ID3D11DeviceContext_GetData(x, (ID3D11Asynchronous *)s->dj, &dj, sizeof dj, D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK;
        for (int i = 0; ok && i < s->n; i++)
            ok = ID3D11DeviceContext_GetData(x, (ID3D11Asynchronous *)s->ts[i], &t[i], sizeof t[i], D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK;
        if (!ok) { waiting++; continue; }
        s->state = 0;
        if (dj.Disjoint || !dj.Frequency || s->n < 2) continue;
        double f = 1000.0 / (double)dj.Frequency;
        for (int i = 0; i + 1 < s->n; i++) if (s->lab[i] < FP_N) g_fp.sum[s->lab[i]] += (double)(t[i + 1] - t[i]) * f;
        g_fp.busy += (double)(t[s->n - 1] - t[0]) * f;
        g_fp.frames++;
    }
    LONGLONG now = qpc_ticks();
    if (g_fp.left > 0 || waiting) {
        if (g_fp.q0) { g_fp.qsum += now - g_fp.q0; g_fp.qn++; }
        g_fp.q0 = now;
    }
    if (g_fp.left <= 0 && !waiting && g_fp.frames && !g_fp.done) {
        for (int k = 0; k < FP_N; k++) g_fp.r_sum[k] = g_fp.sum[k] / g_fp.frames;
        g_fp.r_busy = g_fp.busy / g_fp.frames;
        g_fp.r_frame = g_fp.qn ? (double)g_fp.qsum / (double)g_fp.qn * 1000.0 / (double)rd_qpc_ms(1000) : 0;
        g_fp.r_frames = g_fp.frames;
        g_fp.frames = 0;
        g_fp.done = 1;
    }
    if (g_fp.left <= 0) return;
    for (int k = 0; k < FP_RING; k++) {
        __typeof__(g_fp.s[0]) *s = &g_fp.s[k];
        if (s->state) continue;
        if (!s->dj) {
            D3D11_QUERY_DESC d = { D3D11_QUERY_TIMESTAMP_DISJOINT, 0 };
            if (FAILED(ID3D11Device_CreateQuery(g_d3d.dev, &d, &s->dj))) { g_fp.left = 0; return; }
            d.Query = D3D11_QUERY_TIMESTAMP;
            for (int i = 0; i < FP_MARKS; i++) if (FAILED(ID3D11Device_CreateQuery(g_d3d.dev, &d, &s->ts[i]))) { g_fp.left = 0; return; }
        }
        ID3D11DeviceContext_Begin(x, (ID3D11Asynchronous *)s->dj);
        s->n = 0;
        s->state = 1;
        g_fp.cur = k;
        g_fp.last = -1;
        g_fp.left--;
        fp_mark(x, FP_REST);
        return;
    }
}
// the pipe's picture cost: the last measurement, and the next one asked for
internal void fp_pipe(char *out) {
    if (!g_fp.done) {
        if (!g_fp.left) g_fp.ask = 1;
        REPLY("picture cost: measuring %d frames - ask again in a few seconds\n", FP_FRAMES);
        return;
    }
    double r[FP_N];
    int o[FP_N];
    memcpy(r, g_fp.r_sum, sizeof r);
    for (int k = 0; k < FP_N; k++) o[k] = k;
    for (int a = 0; a < FP_N; a++)
        for (int b = a + 1; b < FP_N; b++) if (r[o[b]] > r[o[a]]) { int t = o[a]; o[a] = o[b]; o[b] = t; }
    REPLY("picture cost over %d frames: a frame every %.2f ms (%.0f fps), the graphics card %.2f ms of it from the first draw to the present:",
          g_fp.r_frames, g_fp.r_frame, g_fp.r_frame > 0 ? 1000.0 / g_fp.r_frame : 0.0, g_fp.r_busy);
    for (int k = 0; k < FP_N; k++) if (r[o[k]] >= 0.005) REPLY(" %s %.2f ms%s", k_fp_names[o[k]], r[o[k]], k + 1 < FP_N && r[o[k + 1]] >= 0.005 ? ";" : "");
    REPLY("\n");
    g_fp.done = 0;
    g_fp.ask = 1;   // the next measurement
}
// a batch's stage by what it draws (rf_replay)
internal int fp_stage(int ro) { return ro == RO_UNITS ? FP_UNITS : ro == RO_WATER ? FP_SURFACE : ro == RO_UI ? FP_UI : FP_GROUND; }
internal void ro_ground_map(ID3D11DeviceContext *x);   // render_overlay.c
internal void rf_replay(void) {
    if (!g_rf.n || g_rf.in_submit) return;
    g_rf.in_submit = 1;
    LONGLONG t0 = qpc_ticks();
    ID3D11DeviceContext *x = g_d3d.ctx;
    fp_mark(x, FP_SHADOWS);
    for (int i = 0; i < g_rf.n; i++) if (g_rf.cmd[i].gvb) { ro_ground_map(x); break; }   // the overlay's picture before the ground reads it
    int edges = rf_edges(x), oit = oit_on(), laste = -1, lastu = -1, lasto = -1;
    if (edges) for (int i = g_rf.n - 1; i >= 0 && laste < 0; i--) if (g_rf.cmd[i].soft && !(oit && g_rf.cmd[i].oit)) laste = i;
    if (oit) for (int i = g_rf.n - 1; i >= 0 && lasto < 0; i--) if (g_rf.cmd[i].oit) lasto = i;
    rd3_shadow_frame();   // the maps from the list's casters and ground (nothing while the shadows are the game's)
    // the maps leave their constants in the edges' slot (b2): bound again at the next part asked for - until then the
    // mirrored picture and the list's batches before the first soft one read the light's matrix as their edp
    g_fe.part = -1;
    if (g_fe.fail) { ID3D11Buffer *none = NULL; ID3D11DeviceContext_PSSetConstantBuffers(x, 2, 1, &none); }
    fp_mark(x, FP_REFLECT);
    rd3_water_reflect();  // the mirrored picture for the water's surface
    rf_bind(x);
    // what is bound, set again where a batch's differs
    rf_cmd b;
    memset(&b, 0, sizeof b);
    b.vc = b.pc = -1;
    b.topo = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    rf_water_part(x, 0);
    int first = 1, lastw = rd3_water_last(), firstw = lastw >= 0 ? rd3_water_first() : -1, lastp = -1, first3 = -1, last3 = -1;
    for (int i = 0; i < g_rf.n; i++) {
        g_rf.cmd[i].wat = rf_water_place(&g_rf.cmd[i], lastw, i);
        if (g_rf.cmd[i].ro == RO_WATER) lastp = i;
    }
    const rf_cmd *scene = NULL;
    int unit3 = -1, lastg = -1;   // a batch of the units' with the camera's own projection (the ground's view is another: render_ao.c); the ground's last batch
    for (int i = 0; i < g_rf.n; i++) {
        const rf_cmd *c = &g_rf.cmd[i];
        if (c->ro < RO_TERRAIN || c->ro > RO_WATER) continue;
        if (first3 < 0) first3 = i;
        last3 = i;
        if (!scene && !rf_pixels(g_rf.vcs[c->vc].view)) scene = c;
        if (unit3 < 0 && c->ro == RO_UNITS && !rf_pixels(g_rf.vcs[c->vc].view)) unit3 = i;
        if (c->ro == RO_TERRAIN && c->gvb) lastg = i;
    }
    // the silhouettes after the units' last batch drawn in its place: one held back for after the water is passed over below
    for (int i = g_rf.n - 1; i >= 0 && lastu < 0; i--) if (g_rf.cmd[i].ro == RO_UNITS && !(i < lastw && (g_rf.cmd[i].wat == RF_W_SPLIT || g_rf.cmd[i].wat == RF_W_TOP))) lastu = i;
    // the transparency's lists over the scene once all that writes the depth is drawn - the units', the trees'
    // and the ambient occlusion: laid over at the soft edges' place the trees drawn after them covered the crystals
    // in front of them, and the occlusion darkened them by the ground behind (the player, 2026-11-23: "it draw behind
    // trees, also its noticably darker than it should be"); with the water's surface after that, in two parts around
    // the surface (render_oit.c)
    int oat = lastu > lasto ? lastu : lasto, owat = lasto >= 0 && lastw >= 0 && firstw > oat;
    // The soft edges (THE SOFT EDGES) write no depth: drawn before the water, the surface covered those of whatever stands
    // over the level in front of it - a coral or a reed sticking out of the sea, a ship's hull, a tree on the shore before
    // the water behind it, each with a seam of the water round it (the player, 2026-11-27: "objects borders are always
    // drawn behind teh water, wich can cause these ugly borders"). So with the water after them, in two parts by the
    // level as the see-through batches: the part over it after the surface - nothing over the level lies behind the
    // water -, the part under it after the water's step, fogged and tinted by its own place and laid over bent as the
    // step bent the picture (render_water.c THE SOFT EDGES UNDER THE LEVEL). In the step's copy it took the fog of what
    // lay behind it, the depth there its own isn't: an oar's edges under the surface as far in the water as the seabed far
    // behind them, gone in its colour (the player, 2026-11-27: "the transparent edges vanish under the water fog of the
    // far away ground")
    int wedge = laste >= 0 && lastw >= 0 && firstw > laste && !g_wsp.fail;
    for (int i = 0; i < g_rf.n; i++) {
        const rf_cmd *c = &g_rf.cmd[i];
        if (i == first3) rf_sky_fog(x, scene, &b, &first);
        if (i == first3 && scene) { D3D11_VIEWPORT port = rs_port(&scene->vport, scene->rtv); rd3_bars(x, scene->rtv, &port, 0); }
        if (i == firstw) {
            rw_gpu_time(x, 0, 1);
            fp_mark(x, FP_WATER);
            if (wedge) rw_edges_layer(x, laste, oit, scene, &b, &first);   // the soft edges' part under the level (above)
            rd3_water_steps(x, lastw, &b, &first);
            memset(g_rf_late, 0, sizeof g_rf_late);
            if (wedge) rw_edges_over(x, laste, oit, scene, &b, &first);
            // their faces grown for the room the refraction's bend takes (render_water.c rd3_water_grow)
            ID3D11GeometryShader *gs = NULL;
            ID3D11DeviceContext_GSSetConstantBuffers(x, 1, 1, &g_rd3.pcb);
            for (int j = 0; j < g_rf.n; j++) if (g_rf.cmd[j].wat == RF_W_SPLIT) {
                ID3D11GeometryShader *g = rd3_water_grow(&g_rf.cmd[j]);
                if (g != gs) { ID3D11DeviceContext_GSSetShader(x, g, NULL, 0); gs = g; }
                rf_water_part(x, rf_water_split(&g_rf.cmd[j], 1));
                rf_draw(x, &g_rf.cmd[j], &b, &first);
                g_rf_late[(int)g_rf.pcs[g_rf.cmd[j].pc].misc[3] & 3]++;
            }
            if (gs) ID3D11DeviceContext_GSSetShader(x, NULL, NULL, 0);
            if (owat) { rf_water_part(x, 8); oit_pass(x, lasto, scene, &b, &first); }
            rf_water_part(x, 4);
            for (int j = 0; j < g_rf.n; j++) if (g_rf.cmd[j].wat == RF_W_RING) rf_draw(x, &g_rf.cmd[j], &b, &first);
            rw_gpu_time(x, 0, 0);
        }
        if (i < lastw && (c->wat == RF_W_SPLIT || c->wat == RF_W_TOP)) continue;
        rf_water_part(x, c->wat == RF_W_SPLIT ? rf_water_split(c, 0) : c->wat == RF_W_RING ? 3 : 0);
        if (!g_fe.fail) rf_edges_part(x, oit && c->oit ? RF_PART_M_SOLID : edges && c->soft ? RF_PART_SOLID : RF_PART_ALL);
        fp_mark(x, fp_stage(c->ro));
        rf_draw(x, c, &b, &first);
        if (i == lastg) { fp_mark(x, FP_AO); rd3_ao_ground(x, c->dsv); }
        if (i == laste && !wedge) {
            fp_mark(x, FP_EDGES);
            rf_edges_part(x, RF_PART_EDGES);
            for (int j = 0; j <= laste; j++)
                if (g_rf.cmd[j].soft && !(oit && g_rf.cmd[j].oit)) { rf_cmd e = g_rf.cmd[j]; e.depth = e.soft; rf_draw(x, &e, &b, &first); }
            rf_edges_part(x, 0);
        }
        if (i == lastu && scene && rao_on()) {   // all that writes the depth drawn (render_ao.c), the water and the silhouettes yet to come
            D3D11_VIEWPORT port = rs_port(&scene->vport, scene->rtv);
            float vpm[16];
            memcpy(vpm, g_rf.vcs[unit3 >= 0 ? g_rf.cmd[unit3].vc : scene->vc].vpm, sizeof vpm);
            rf_depth_vpm(vpm);   // the depth as the frame's draws wrote it
            fp_mark(x, FP_AO);
            rd3_ao(x, scene->rtv, &port, scene->dsv, vpm);
            rf_bind(x);
            first = 1;
            b.topo = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
        }
        if (lasto >= 0 && !owat && i == oat) { fp_mark(x, FP_OIT); oit_pass(x, lasto, scene, &b, &first); }   // (its batches as edges where it can't)
        if (i == lastu) { fp_mark(x, FP_SIL); rd3_silhouettes(x, &b, &first); }
        if (i == lastw) {
            fp_mark(x, FP_LATE);
            if (wedge) {   // the soft edges' part over the level (above)
                rf_edges_part(x, RF_PART_EDGES);
                rf_water_part(x, 2);
                for (int j = 0; j <= laste; j++)
                    if (g_rf.cmd[j].soft && !(oit && g_rf.cmd[j].oit)) { rf_cmd e = g_rf.cmd[j]; e.depth = e.soft; rf_draw(x, &e, &b, &first); }
                rf_edges_part(x, 0);
            }
            for (int j = 0; j < lastw; j++) if (g_rf.cmd[j].wat == RF_W_SPLIT) { rf_water_part(x, rf_water_split(&g_rf.cmd[j], 0)); rf_draw(x, &g_rf.cmd[j], &b, &first); }
            if (owat) { rf_water_part(x, 2); oit_pass(x, lasto, scene, &b, &first); }
            rf_water_part(x, 5);
            for (int j = 0; j < lastw; j++) if (g_rf.cmd[j].wat == RF_W_RING) rf_draw(x, &g_rf.cmd[j], &b, &first);
        }
        if (i == lastp && lastw >= 0) {
            rf_water_part(x, 0);
            for (int j = 0; j < lastw; j++) if (g_rf.cmd[j].wat == RF_W_TOP) rf_draw(x, &g_rf.cmd[j], &b, &first);
        }
        if (i == last3 && scene) { fp_mark(x, FP_SMOOTH); rf_scene_done(x, scene, &b, &first, i + 1 < g_rf.n); }
    }
    rf_water_part(x, 0);
    fp_mark(x, FP_REST);
    g_rf.n = g_rf.nvc = g_rf.npc = 0;
    g_rf.vc_new = g_rf.pc_new = 1;   // the next batch's constants a snapshot of their own
    g_rf.replays++;
    g_rf.qpc_ticks += qpc_ticks() - t0;
    g_rd_epoch++;   // no surface is in the list now (rd_gpu_texture)
    g_rf.in_submit = 0;
}
internal LONGLONG rf_replay_qpc(void) { return g_rf.qpc_ticks; }
// everything recorded drawn now: the batch so far into the list, the list
internal void rd3_submit(void) {
    rd3_flush();
    if (g_rf.n) g_rf.forced++;   // (the scene's end: rf_scene_end)
    rf_replay();
}
// the scene's end: the list drawn; each upload ring started over while it is empty if less is left than the frame
// used (rd3_upload: else the next frame's list cut where it wraps)
internal LONG g_kg_trace;   // the pipe's picture camtrace: frames left to log
internal float g_kg_trace_dx, g_kg_trace_dy;   // and the camera moved this far a frame meanwhile (as scrolling does)
internal void rf_scene_end(void) {
    rd3_flush();
    rf_replay();
    ee_camera *cam = game_camera();
    if (g_kg_trace > 0 && cam) {   // the camera's look-at against the eye of the view the units were drawn with
        g_kg_trace--;
        const float *v = g_rd3.scene_view, *at = camera_look_at(cam);
        float e[3];
        for (int j = 0; j < 3; j++) e[j] = -(v[12] * v[4 * j] + v[13] * v[4 * j + 1] + v[14] * v[4 * j + 2]);
        const float *tr = g_cam_now_ok ? g_cam_now : (const float *)camera_transformation_at(cam);
        vec3 ec = { tr[3], tr[7], tr[11] };
        log_locked("# camtrace2: %lu %s at %.3f %.3f %.3f eye %.3f %.3f %.3f, the eye at the update %.3f %.3f %.3f, the camera's eye %.3f %.3f %.3f (t %.3f, its blend %.3f, snap %d, made %d)\n",
                   (unsigned long)GetTickCount(), g_kg_skip ? "step" : "real", (double)at[0], (double)at[1], (double)at[2],
                   (double)e[0], (double)e[1], (double)e[2], (double)g_kg_eye[0], (double)g_kg_eye[1], (double)g_kg_eye[2],
                   (double)ec.x, (double)ec.y, (double)ec.z, (double)g_cam_t, (double)camera_get_blend(cam), camera_get_snap(cam), g_cam_now_ok);
        // a ground vertex back in the world by either eye: the ground's grid lies on whole tiles with the one it was made by
        for (int k = 0; k < 3 && g_kg.nv; k++) {
            float c[3], w[2][3];
            float p[3];
            memcpy(p, g_kg.v[k * (g_kg.nv - 1) / 2].fvf, sizeof p);
            const float *gv = g_kg.nb ? g_kg.b[0].vc.view : NULL;   // through the ground's own view first
            for (int j = 0; j < 3; j++) c[j] = gv ? p[0] * gv[j] + p[1] * gv[4 + j] + p[2] * gv[8 + j] : p[j];
            for (int j = 0; j < 3; j++) {
                float r = c[0] * v[4 * j] + c[1] * v[4 * j + 1] + c[2] * v[4 * j + 2];
                w[0][j] = r + e[j];
                w[1][j] = r + g_kg_eye[j];
            }
            log_locked("# camtrace2:   ground vertex %d: by the view's eye %.3f %.3f %.3f, by the update's %.3f %.3f %.3f\n", k,
                       (double)w[0][0], (double)w[0][1], (double)w[0][2], (double)w[1][0], (double)w[1][1], (double)w[1][2]);
        }
        if (g_kg.nb) {
            const float *gv = g_kg.b[0].vc.view, *gw = g_kg.w[g_kg.b[0].w0].m;
            log_locked("# camtrace2:   the ground's view %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f; its first world"
                       " %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f (%d batches)\n",
                       (double)gv[0], (double)gv[1], (double)gv[2], (double)gv[4], (double)gv[5], (double)gv[6], (double)gv[8], (double)gv[9], (double)gv[10],
                       (double)gv[12], (double)gv[13], (double)gv[14], (double)gw[0], (double)gw[1], (double)gw[2], (double)gw[4], (double)gw[5],
                       (double)gw[6], (double)gw[8], (double)gw[9], (double)gw[10], (double)gw[12], (double)gw[13], (double)gw[14], g_kg.nb);
        }
        if (g_kg_trace_dx != 0 || g_kg_trace_dy != 0) camera_pan(g_kg_trace_dx, g_kg_trace_dy);
    }
    static UINT was[3];   // where the frame began in each (after a wrap inside it: 0, the use a little short)
    UINT *pos[3] = { &g_rd3.vb_pos, &g_rd3.ib_pos, &g_rd3.wb_pos }, cap[3] = { g_rd3.vb_cap, g_rd3.ib_cap, g_rd3.wb_cap };
    for (int k = 0; k < 3; k++) {
        if (*pos[k] == RD3_RESTART) { was[k] = 0; continue; }   // (not used this frame: still to start over)
        UINT used = *pos[k] >= was[k] && *pos[k] <= cap[k] ? *pos[k] - was[k] : *pos[k] <= cap[k] ? *pos[k] : 0;
        if (*pos[k] >= cap[k] || cap[k] - *pos[k] < used + used / 8) *pos[k] = RD3_RESTART;   // with an eighth to spare
        was[k] = *pos[k] == RD3_RESTART ? 0 : *pos[k];
    }
}
#else
// Linux, macOS: no own renderer, so no frame of its own - the camera as the game makes it, the units' rows the game's
// (vr_: no list of the renderer's), no ray or look-at from a drawn frame, no follow or wreck to move it onto.
// inline: no warning where a caller is left out too.
internal ee_unit *g_cf_unit;
internal float g_cf_walked[12];
internal int g_cf_walked_ok;
internal int g_kg_skip;
internal inline unsigned long vr_rows(const void *mesh) { return terrain_rows(mesh); }
internal inline void vr_row(const void *mesh, unsigned long i, long *y, long *x0, long *x1) {
    terrain_row(mesh, i, y, x0, x1);
}
internal inline int rf_screen_ray(const float *m, float mx, float my, float *eye, float *d) {
    (void)m; (void)mx; (void)my; (void)eye; (void)d;
    return 0;
}
internal inline float rf_look_at_off(const float *m, const float *at) { (void)m; (void)at; return -1; }
internal inline void rf_follow_walked(const float *t) { (void)t; }
internal inline void rf_wreck_walked(ee_unit *u, int32_t serial, const float *t) { (void)u; (void)serial; (void)t; }
internal inline int rf_follow_cmd(char *out, const char *args) { (void)out; (void)args; return 0; }
internal inline LONGLONG rf_replay_qpc(void) { return 0; }
internal inline void fp_present(void) {}
#endif
