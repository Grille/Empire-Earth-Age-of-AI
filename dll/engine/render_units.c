// THE UNITS' RECORD DRAW, THE MOD'S OWN (the pipe: picture draw game | own | check; on with [display] unit_instancing).
// Fully zoomed out the units' draw was the game's CPU work per record (the player, 2026-11-11: "lets make the drawing code
// ours too, its the bigest gain even ifits work"; docs/renderer.md "The units' draw, the mod's own"): its record draw
// (EEROUnits.draw_record, EE 0x50B4AC, AoC 0x515CC7) sets everything a record looks like on its graphics' model, which
// all records of that graphics share - the opacity, the texture and each material's frame of it, the frames and the
// fraction, size and place, every part down the hierarchy through the engine's functions, the texture's references
// counted at each set - then the model's transformations (PrepareTransforms) and the draw. Here the record's values go
// to the walk (render_instance.c in_node: an in_rec) and the model's are left as they are: the transformations made by
// the walk (in_local), the textures picked there (in_tex). What it still writes into the model the game's draw writes
// too and the walk reads from there: the player's colour into its materials (the game's own function), a part's turn
// into its own transformation (the engine's SetOrientationYPR), a gate's leaf, one type's tint. The states the game's
// draw sets are set the same (the alpha test's reference, the depth's use), and the model goes through the display DLL's
// Draw as before (its lock, its 3D mode). Left to the game's draw: what the instancing can't take (render_instance.c
// in_can), a record with what its gfx_built adds on (a few), a model the walk can't draw.
// picture draw check compares, record by record, the parts this draw would hand over (noted, not drawn) with those the
// game's draw then hands over and draws: the same model, material, texture, pose, indices, the place within float
// rounding (the turns' order of operations differs).
#ifdef _WIN32   // through render_instance.c's Direct3D 11 and Direct3D 7's states: Windows only (stand-ins below)
#define UD_NOTES 256
enum { UD_PARTS, UD_MODEL, UD_TEX, UD_POSE, UD_PLACE, UD_INDICES, UD_STATES, UD_KINDS };
internal const char *const k_ud_kind[UD_KINDS] = { "parts", "model or material", "texture", "pose", "place", "indices", "states" };
enum { UD_BUILT, UD_BENT, UD_CANT, UD_MODEL_NOT, UD_REASONS };
internal const char *const k_ud_reason[UD_REASONS] = { "something on it (gfx_built)", "bent onto the ground", "the instancing can't now", "the model can't be" };
typedef struct { ee_model *m; ee_material *mat; void *tex; in_pose p; D3DMATRIX w; const WORD *idx; DWORD ni; uint32_t st; } ud_part;
internal struct {
    int force;               // the pipe's: 0 the game's draw, 1 the mod's, 2 compared; -1: the mod's
    LONG own, game, reason[UD_REASONS], trees_own, trees_game;
    // the comparison: the parts each side noted
    int side, n[2], over;
    ud_part e[2][UD_NOTES];
    LONG recs, differ, kind[UD_KINDS], logged, walks, fell;   // (walks, fell: the game's side's, by in_hook)
    int bent;                // the record is a bent object's (its parts not compared: the game's side goes to the DLL)
    LONG bents;
    float worst;
} g_ud = { .force = -1 };
internal int ud_mode(void) { return g_ud.force >= 0 ? g_ud.force : 1; }
// the device's states a part is drawn under (all but the world matrix and the material, which the walk sets from the
// part, and the texture bound with the mipmaps' bias the DLL's SetTexture sets by it, which the walk binds - the part's
// own is compared; the noted side binds none, its second part had the bias of the record before: 2 360 of 1.9 million
// differed over the player's save) and its material's colour, as a hash (compared as the parts are)
internal uint32_t ud_states(const rd_device *d, const ee_material *mat) {
    vec3 col = material_get_colour(mat);
    DWORD tss[2][RD_TSS];
    memcpy(tss, d->tss, sizeof tss);
    tss[0][D3DTSS_MIPMAPLODBIAS] = tss[1][D3DTSS_MIPMAPLODBIAS] = 0;
    const void *parts[] = { &d->view, &d->proj, &d->viewport, d->light, d->light_on, d->rs, tss, &col };
    const size_t sizes[] = { sizeof d->view, sizeof d->proj, sizeof d->viewport, sizeof d->light, sizeof d->light_on, sizeof d->rs, sizeof tss, sizeof col };
    uint32_t h = 2166136261u;
    for (int k = 0; k < 8; k++) for (size_t i = 0; i < sizes[k]; i++) h = (h ^ ((const uint8_t *)parts[k])[i]) * 16777619u;
    return h;
}
internal void ud_note(ee_model *m, ee_material *mat, void *tex, const in_pose *p, const D3DMATRIX *world, const WORD *idx, DWORD ni, const rd_device *d) {
    int s = g_ud.side;
    if (g_ud.n[s] >= UD_NOTES) { g_ud.over = 1; return; }
    ud_part *e = &g_ud.e[s][g_ud.n[s]++];
    e->m = m; e->mat = mat; e->tex = tex; e->p = *p; e->w = *world; e->idx = idx; e->ni = ni; e->st = ud_states(d, mat);
}
internal int bl_noted(const void *gfx), bl_noted_decal(const ee_model *m), bl_bend_at(ee_model *m, uint32_t f, const float *t, float *out);   // walls.c
internal int bl_noted_wall(const ee_model *m);   // walls.c
internal void bl_counts(int *models, int *gfx, long *left);   // walls.c
internal LONG ws_cut_gen(void);                  // walls.c
internal int ud_fell(int why) { InterlockedIncrement(&g_ud.reason[why]); return 0; }
// GETransformation::SetOrientationYPR's turn (its 3 x 3; engine 0x472D3) about z by y or about x by p (the other angles
// 0): its formula with its cosines - the game's (UMCos, a table), those of 0 kept - without the four calls of them that
// give the same each time (the engine's call was 4.6 % of the render thread zoomed out)
internal void ud_turn(float *t, float y, float p) {
    static float c0, s0;
    if (!s0 && !c0) c0 = game_cos(0.0f), s0 = game_cos(1.5707964f);
    float c1 = y != 0.0f ? game_cos(y) : c0, s1 = y != 0.0f ? game_cos(1.5707964f - y) : s0;
    float c2 = p != 0.0f ? game_cos(p) : c0, s2 = p != 0.0f ? game_cos(1.5707964f - p) : s0, c3 = c0, s3 = s0;
    float a = -s2 * -s1, b = -s2 * c1;
    t[0] = c3 * c1 + a * s3; t[1] = c2 * -s1; t[2] = -s3 * c1 + a * c3;
    t[4] = c3 * s1 + b * s3; t[5] = c2 * c1; t[6] = -s3 * s1 + b * c3;
    t[8] = s3 * c2; t[9] = s2; t[10] = c3 * c2;
}
// the record's three lists of parts turned (the complex unit's part_values with part_models, its list_a's and list_b's
// values with their models): each model's own transformation the turn alone - about its z by the first two, its x by
// the third - with no place (the game's draw makes it in a transformation it constructed: the identity)
internal void ud_turns(void *rec) {
    uint8_t *lists[3][2] = { { draw_record_part_values_at(rec), draw_record_part_models_at(rec) },
                             { draw_record_list_a_c_at(rec), draw_record_list_a_4_at(rec) },
                             { draw_record_list_b_c_at(rec), draw_record_list_b_4_at(rec) } };
    for (int l = 0; l < 3; l++) {
        const float *a = vector_first(lists[l][0]), *end = vector_end(lists[l][0]);
        ee_model *const *mm = vector_first(lists[l][1]);
        if (!a) continue;
        for (uint32_t i = 0, n = (uint32_t)(end - a); i < n; i++) {
            float t[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
            if (l < 2) ud_turn(t, a[i], 0.0f);
            else ud_turn(t, 0.0f, a[i]);
            memcpy(model_own_at(mm[i]), t, sizeof t);
        }
    }
}
// A BURNT WRECK (collect_remains.c us_burnt: a crashed aircraft from its hit on, tagged SIL_WRECK): drawn with the game's
// generic death texture instead of its animation's, and the models of its list a - its rotors - shrunk to nothing
// (their own transformations, which ud_turns sets for each record anew); a still machine's corpse burnt (collect_remains.c
// A MACHINE THAT DIES STILL, SIL_BURNT) the same texture, its parts kept
internal ee_texture *g_ud_death_tex;   // collect.c's, while it has it
internal void ud_rotors_off(void *rec) {
    const float *a = vector_first(draw_record_list_a_c_at(rec)), *end = vector_end(draw_record_list_a_c_at(rec));
    ee_model *const *mm = vector_first(draw_record_list_a_4_at(rec));
    if (!a || !mm) return;
    for (uint32_t i = 0, n = (uint32_t)(end - a); i < n; i++) {
        const float t[16] = { 1e-4f, 0, 0, 0, 0, 1e-4f, 0, 0, 0, 0, 1e-4f, 0, 0, 0, 0, 1 };
        memcpy(model_own_at(mm[i]), t, sizeof t);
    }
}
// a gate's leaf: the model's first part placed at its first frame's place times the opening (the game's draw keeps the
// part's turn over its frame, outer, as it is)
internal void ud_gate(ee_model *m, float open) {
    if (!model_get_child_count(m)) return;
    ee_model *leaf = model_get_children(m)[0];
    const float *f0 = model_get_frame_transforms(leaf), k = *(const float *)engine_display_bar_full_at();
    float *o = model_outer_at(leaf);
    o[3] = f0[3] * open * k; o[7] = f0[7] * open * k; o[11] = f0[11] * open * k;
}
// BENT OBJECTS KEPT: walls.c bends a resource's or an ambient object's model onto the ground under it at every draw
// (bl_bend: five heights of the ground a vertex, into the shared frame and back), and that frame went to the display
// DLL one draw at a time - 37 % of the records zoomed out in the test. They stand still: here an object's bent frame is
// made once by the same code (bl_bend_at into a copy) and kept by model, frame and place, and drawn instanced like the
// rest. Kept while the map and the game are the same (a load frees them, and the GPU's pool of runs forgets their memory),
// bent again in place where the ground changed (ground_change.c: a building's flattening, the scenario editor's tools - in
// the editor too since then; before, the game's draw there at every frame: 8 fps over the player's 1000-tile map); only
// a frame's own (not one blended toward the next: bl_bend bends the frame alone). A wall's piece is bent by its end cuts (walls.c END CUTS),
// which change with its neighbours under the same transformation: its copy is made again when walls.c's count of the
// cuts' changes moved on.
// The table grows with the map (twice the room when three quarters full, up to UB_MAX): at a fixed 8192 a 1000-tile map's
// icebergs, ice floes and rocks filled it, and every object past it went to the display DLL at every draw - 1650 a frame
// zoomed out (the player, 2026-11-27, 8 fps in the editor over gigatestmap: "why arent the trees grouped"; the table full
// 632 790 times in a test minute). The copies stay where they are when it grows (the kept parts point at them).
// CARDS TURNED TO THE CAMERA (2026-12-18, the player: "^game is hanging in editor"): a plant drawn as a flat card is
// turned to the camera where its record is filled, so each step of the camera's turn was a place not seen before - a new
// copy of every one in sight, none ever let go: 578 427 copies on a Titanic map, the 4 GB of the process full, and
// Direct3D's Present out of memory. A copy of such an object is found by where it stands (ub_card: its place, no turn) and
// bent again in place when it is drawn turned another way; its kept record likewise (kr_find). What the copies may hold
// in all is bounded too (UB_BYTES): past it an object is drawn as with the table full, by the game's draw
#define UB_FIRST 8192
#define UB_MAX (1u << 21)
#define UB_BYTES (384u << 20)
typedef struct { ee_model *m; uint32_t f; float t[12]; float *v; int decal; LONG gen; uint32_t nv; int ground; float turn[3]; } ub_entry;   // v NULL: drawn as it is; gen: a wall's cuts' count; nv: v's vertices; ground: to be bent again; turn: a card's as bent
internal struct { ub_entry *e; uint32_t cap; int n; void *map; LONG made, full, stale, starts, maps, remade, rebent, marks, turned; size_t bytes; gc_seen gc; } g_ub;   // turned: cards bent again for the camera's turn; bytes: the copies' memory
internal void mo_forget(void);   // render_morph.c
// A copy's memory: its vertices, and before them its materials cut along the ground's edges and laid on it (render_drape.c
// - a debris' few large triangles, whose corners alone at the ground's height left most of it under a slope). The kept
// parts know the vertices' address only, so what is drawn instead is found by it (ub_draped)
typedef struct { const ee_material *mat; float *v; uint32_t n; } ub_piece;
typedef struct { ub_piece *p; uint32_t n, size, pad; } ub_head;   // size: the copy's bytes, this head's too
internal ub_head *ub_head_of(const float *v) { return (ub_head *)((uintptr_t)v - sizeof(ub_head)); }
internal float *ub_alloc(uint32_t nv) {
    size_t size = sizeof(ub_head) + (size_t)nv * 8 * sizeof(float);
    ub_head *h = nv && g_ub.bytes + size <= UB_BYTES ? calloc(1, size) : NULL;
    if (!h) return NULL;
    h->size = (uint32_t)size;
    g_ub.bytes += size;
    return (float *)(h + 1);
}
internal void mo_stale(const float *src, uint32_t n);   // render_morph.c
internal void mo_stale_run(const float *src, uint32_t n);
internal void ub_undrape(ub_head *h, int stale) {
    for (uint32_t i = 0; i < h->n; i++) {
        if (stale) mo_stale(h->p[i].v, h->p[i].n);   // (its address may hold other vertices next)
        free(h->p[i].v);
    }
    free(h->p);
    h->p = NULL; h->n = 0;
}
internal void ub_free(float *v, int stale) {
    if (!v) return;
    ub_undrape(ub_head_of(v), stale);
    g_ub.bytes -= ub_head_of(v)->size;
    free(ub_head_of(v));
}
// a debris' copy: its materials draped anew (after each bend); a material that can't be is drawn from the bent copy
internal void ub_drape(float *v, ee_model *m, uint32_t f, const float *t) {
    ub_head *h = ub_head_of(v);
    ub_undrape(h, 1);
    uint32_t nm = model_get_material_count(m);
    h->p = calloc(nm ? nm : 1, sizeof *h->p);
    for (uint32_t i = 0; h->p && i < nm; i++) {
        ee_material *mat = model_get_materials(m)[i];
        float *d = dr_material(m, mat, f, t);
        if (d) h->p[h->n++] = (ub_piece){ mat, d, g_dr.n };
    }
}
internal const float *ub_draped(const float *va, const ee_material *mat, uint32_t *n) {
    const ub_head *h = ub_head_of(va);
    for (uint32_t i = 0; i < h->n; i++) if (h->p[i].mat == mat) { *n = h->p[i].n; return h->p[i].v; }
    return NULL;
}
internal void ub_clear(void *map) {
    for (uint32_t i = 0; i < g_ub.cap; i++) ub_free(g_ub.e[i].v, 0);
    if (g_ub.n) mo_forget();
    if (g_ub.e) memset(g_ub.e, 0, (size_t)g_ub.cap * sizeof *g_ub.e);
    g_ub.n = 0;
    g_ub.map = map;
    gc_take(&g_ub.gc);
}
// where the ground changed since the last look (ground_change.c): the copies of the objects standing there marked, to be
// bent again in place when one is next drawn (ub_get - the kept parts point at them). Not bent here: an entry holds its
// model without a user, and a graphics' last user going frees its models - an AoC game's re-bend of every entry read a
// model already destroyed (the player's crash 2026-12-06, its vertices' array gone: read 9); drawn, its record holds a
// user. First the table emptied for another map: the draw asks here before any lookup (ud_draw_whole), and a new map's
// first frame walked the copies of the old one's models
internal void ub_ground(void) {
    void *map = game_map();
    if (map != g_ub.map || g_ub.starts != g_game_starts || g_ub.maps != g_render_maps)
        ub_clear(map), g_ub.starts = g_game_starts, g_ub.maps = g_render_maps;
    static uint8_t changed[GC_ACROSS * GC_ACROSS];
    if (!gc_look(&g_ub.gc, changed) || !g_ub.e) return;
    int marked = 0;
    for (uint32_t i = 0; i < g_ub.cap; i++) {
        ub_entry *e = &g_ub.e[i];
        if (!e->m || !e->v) continue;
        int c = gc_cell(e->t[3], e->t[7]);
        if (c >= 0 && changed[c]) e->ground = marked = 1;
    }
    if (marked) g_ub.marks++;   // (the kept records look their copies up again: ud_draw_whole)
}
internal uint32_t ub_hash(ee_model *m, uint32_t f, const float *t) {
    uint32_t key[4];
    memcpy(key, t + 3, 4); memcpy(key + 1, t + 7, 4); memcpy(key + 2, t + 11, 4); memcpy(key + 3, t, 4);
    return ((uint32_t)(uintptr_t)m >> 4) * 2654435761u ^ f * 40503u ^ key[0] * 2246822519u ^ key[1] * 3266489917u ^ key[2] * 668265263u ^ key[3];
}
// room for one more: the table made, or twice as large (its entries placed again); 0 at its most
internal int ub_room(void) {
    if (g_ub.e && g_ub.n < (int)(g_ub.cap / 4 * 3)) return 1;
    uint32_t cap = g_ub.e ? g_ub.cap * 2 : UB_FIRST;
    if (cap > UB_MAX) return 0;
    ub_entry *e = calloc(cap, sizeof *e);
    if (!e) return 0;
    for (uint32_t i = 0; i < g_ub.cap; i++) {
        const ub_entry *o = &g_ub.e[i];
        if (!o->m) continue;
        uint32_t h = ub_hash(o->m, o->f, o->t) & (cap - 1);
        while (e[h].m) h = (h + 1) & (cap - 1);
        e[h] = *o;
    }
    free(g_ub.e);
    g_ub.e = e;
    g_ub.cap = cap;
    return 1;
}
// what the turn of a transformation is told by (its place and size the same: the yaw and the pitch)
internal void ub_turn(const float *t, float *turn) { turn[0] = t[0]; turn[1] = t[4]; turn[2] = t[10]; }
// the place a card turned to the camera is kept by (CARDS TURNED TO THE CAMERA): its record's, without the turn
internal const float *ub_card(const float *outer, float *place) {
    memset(place, 0, 12 * sizeof *place);
    place[3] = outer[3]; place[7] = outer[7]; place[11] = outer[11];
    return place;
}
// a card's copy bent for the turn it is drawn at now, in place; where nothing of it changed (level ground) left as it is,
// else its runs go to the graphics card again
internal void ub_turn_card(ub_entry *e, const float *t) {
    static float *now;   // the bend tried, room for `room` vertices
    static uint32_t room;
    float turn[3];
    ub_turn(t, turn);
    if (!memcmp(turn, e->turn, sizeof turn)) return;
    memcpy(e->turn, turn, sizeof turn);
    if (!e->v || e->decal) return;
    if (e->nv > room) {
        float *q = realloc(now, (size_t)e->nv * 8 * sizeof(float));
        if (!q) return;
        now = q; room = e->nv;
    }
    if (!bl_bend_at(e->m, e->f, t, now) || !memcmp(now, e->v, (size_t)e->nv * 8 * sizeof(float))) return;
    memcpy(e->v, now, (size_t)e->nv * 8 * sizeof(float));
    for (uint32_t i = 0, nm = model_get_material_count(e->m); i < nm; i++) {
        const ee_material *mat = model_get_materials(e->m)[i];
        mo_stale_run(e->v + material_get_vertex_first(mat) * 8, material_get_vertex_count(mat));
    }
    g_ub.turned++;
}
// an object's bent frame f under the root's transformation t (its 3 x 4): kept by it - a card by its place (ub_card; NULL:
// none) -, made now if new; NULL when the table is full
internal const ub_entry *ub_get(ee_model *m, uint32_t f, const float *t, const float *card) {
    const float *by = card ? card : t;
    ub_ground();
    if (!g_ub.e && !ub_room()) { InterlockedIncrement(&g_ub.full); return NULL; }
    uint32_t h = ub_hash(m, f, by) & (g_ub.cap - 1);
    for (;; h = (h + 1) & (g_ub.cap - 1)) {
        ub_entry *e = &g_ub.e[h];
        if (!e->m) break;
        if (e->m != m || e->f != f || memcmp(e->t, by, sizeof e->t)) continue;
        uint32_t now = vertices_get_count(model_get_vertices(m)[f]);
        if (e->v && e->nv != now) {   // another model at this one's address (a game gone): its copy made anew, or none
            ub_free(e->v, 1);
            float *v = ub_alloc(now);
            e->v = v; e->nv = v ? now : 0;
            if (v && !bl_bend_at(m, f, t, v)) { ub_free(v, 0); e->v = NULL; e->nv = 0; }
            if (e->v && e->decal) ub_drape(e->v, m, f, t);
            e->ground = 0;
            InterlockedIncrement(&g_ub.remade);
            return e;
        }
        if (e->ground) {   // the ground under it changed (ub_ground)
            e->ground = 0;
            if (e->v && bl_bend_at(m, f, t, e->v)) {
                mo_stale(e->v, e->nv);
                if (e->decal) ub_drape(e->v, m, f, t);
                g_ub.rebent++;
            }
        }
        if (card) ub_turn_card(e, t);
        LONG gen = ws_cut_gen();
        if (e->gen != gen && bl_noted_wall(m)) {   // (its copy in place: kept parts point at it)
            uint32_t nv = vertices_get_count(model_get_vertices(m)[f]);
            if (!e->v && nv) e->v = ub_alloc(nv), e->nv = e->v ? nv : 0;
            if (e->v && !bl_bend_at(m, f, t, e->v)) {
                ee_vertex *data = vertices_get_data(model_get_vertices(m)[f]);
                for (uint32_t k = 0; k < nv; k++) memcpy(e->v + k * 8, vertex_at(data, k), 8 * sizeof(float));
            }
            e->gen = gen;
        }
        return e;
    }
    if (g_ub.n >= (int)(g_ub.cap / 4 * 3)) {   // grown: its place found again
        if (!ub_room()) { InterlockedIncrement(&g_ub.full); return NULL; }
        for (h = ub_hash(m, f, by) & (g_ub.cap - 1); g_ub.e[h].m; h = (h + 1) & (g_ub.cap - 1)) {}
    }
    ub_entry *e = &g_ub.e[h];
    int decal = bl_noted_decal(m);
    uint32_t nv = vertices_get_count(model_get_vertices(m)[f]);
    float *v = decal >= 0 ? ub_alloc(nv) : NULL;
    if (!v && decal >= 0 && nv) { InterlockedIncrement(&g_ub.full); return NULL; }   // (UB_BYTES, or no memory)
    if (v && !bl_bend_at(m, f, t, v)) { ub_free(v, 0); v = NULL; }   // (not standing on the ground: drawn as it is)
    if (v && decal > 0) ub_drape(v, m, f, t);
    LONG gen = ws_cut_gen();
    e->m = m; e->f = f; memcpy(e->t, by, sizeof e->t); ub_turn(t, e->turn); e->v = v; e->nv = v ? nv : 0; e->decal = decal > 0; e->gen = gen;
    g_ub.n++;
    InterlockedIncrement(&g_ub.made);
    return e;
}
// a record of the units' lists drawn by the mod: 1 drawn (or nothing to draw, as the game's draw would), 0 the game's
// draw is to draw it (below the trees kept: it keeps records the same way)
internal int ud_draw(void *rec);
// the comparison of a record's two sides (0 the mod's, 1 the game's); tree: a tree's record
internal void ud_compare(void *rec, int tree) {
    InterlockedIncrement(&g_ud.recs);
    int bad[UD_KINDS] = { 0 }, n = g_ud.n[0] < g_ud.n[1] ? g_ud.n[0] : g_ud.n[1], first = -1;
    float worst = 0.0f;
    bad[UD_PARTS] = g_ud.n[0] != g_ud.n[1];
    for (int i = 0; i < n; i++) {
        const ud_part *a = &g_ud.e[0][i], *b = &g_ud.e[1][i];
        int k0 = bad[UD_MODEL] + bad[UD_TEX] + bad[UD_POSE] + bad[UD_PLACE] + bad[UD_INDICES] + bad[UD_STATES];
        bad[UD_MODEL] |= a->m != b->m || a->mat != b->mat;
        bad[UD_TEX] |= a->tex != b->tex;
        bad[UD_POSE] |= a->p.frame != b->p.frame || a->p.next != b->p.next || floats_off(&a->p.frac, &b->p.frac, 2) > 1e-6f;
        bad[UD_INDICES] |= a->idx != b->idx || a->ni != b->ni;
        bad[UD_STATES] |= a->st != b->st;
        float w = floats_off(&a->w._11, &b->w._11, 16);
        worst = fmaxf(worst, w);
        bad[UD_PLACE] |= w > 1e-4f;
        if (first < 0 && bad[UD_MODEL] + bad[UD_TEX] + bad[UD_POSE] + bad[UD_PLACE] + bad[UD_INDICES] + bad[UD_STATES] > k0) first = i;
    }
    if (worst > g_ud.worst) g_ud.worst = worst;
    int any = 0;
    for (int k = 0; k < UD_KINDS; k++) if (bad[k]) { any = 1; InterlockedIncrement(&g_ud.kind[k]); }
    if (!any) return;
    InterlockedIncrement(&g_ud.differ);
    if (g_ud.logged++ >= 12 || !g_log) return;
    if (tree) log_locked("# units' draw: tree %p (anim %d) differs: parts %d / %d (mod / game)", rec, draw_small_record_get_anim(rec), g_ud.n[0], g_ud.n[1]);
    else log_locked("# units' draw: record %p (type %d, class %d, anim %d) differs: parts %d / %d (mod / game)", rec, draw_record_get_type_id(rec),
               draw_record_get_class_id(rec), draw_record_get_anim(rec), g_ud.n[0], g_ud.n[1]);
    log_locked(" (the game's walks %ld, to the DLL %ld)", (long)g_ud.walks, (long)g_ud.fell);
    for (int k = 1; k < UD_KINDS; k++) if (bad[k]) log_locked(", %s", k_ud_kind[k]);
    if (first >= 0) {
        const ud_part *a = &g_ud.e[0][first], *b = &g_ud.e[1][first];
        log_locked(" - part %d: tex %p / %p, frame %u %u %.4f a %.3f / %u %u %.4f a %.3f, at %.3f %.3f %.3f / %.3f %.3f %.3f, x axis %.4f %.4f %.4f / %.4f %.4f %.4f",
                   first, a->tex, b->tex, a->p.frame, a->p.next, (double)a->p.frac, (double)a->p.alpha, b->p.frame, b->p.next,
                   (double)b->p.frac, (double)b->p.alpha, (double)a->w._41, (double)a->w._42, (double)a->w._43, (double)b->w._41,
                   (double)b->w._42, (double)b->w._43, (double)a->w._11, (double)a->w._12, (double)a->w._13, (double)b->w._11,
                   (double)b->w._12, (double)b->w._13);
    }
    log_locked("\n");
}
// render_silhouette.c's hook of the game's record draw: 1 when it is drawn here
internal int ud_record(ee_ro_units *ro, void *rec) {
    int mode = ud_mode();
    if (!mode) return 0;
    if (mode == 1) {
        if (!ud_draw(rec)) { InterlockedIncrement(&g_ud.game); return 0; }
        InterlockedIncrement(&g_ud.own);
        return 1;
    }
    // compared: this draw's parts noted, the game's noted and drawn
    g_ud.side = 0; g_ud.n[0] = g_ud.n[1] = 0; g_ud.over = 0; g_ud.bent = 0;
    g_in_capture = 1;
    int mine = ud_draw(rec);
    g_ud.side = 1;
    g_in_capture = 2;
    LONG fell = g_in_fell;
    LONG walks = g_in_walks;
    ro_units_draw_record(ro, rec);
    g_ud.fell = g_in_fell - fell, g_ud.walks = g_in_walks - walks;
    g_in_capture = 0;
    if (mine && g_ud.bent) InterlockedIncrement(&g_ud.bents);
    else if (mine && !g_ud.over) ud_compare(rec, 0);
    return 1;
}
// A TREE'S RECORD DRAW, THE MOD'S OWN (with the records': picture draw game | own | check). The game's (draw_tree, EE
// 0x50AE59, AoC 0x515674) sets on its graphics' model the opacity, the texture of its animation (GEModel::SetTexture),
// its frame and next frame (1 and 0 for a model that sways, else 0 and 0), its sway as the fraction between them and its
// size, writes its place into the turn its caller made once for all the trees (at) and makes that the model's outer
// transformation, then PrepareTransforms and Draw with the graphics' detail bias - 2600 trees a frame in the test. Here
// they go to the walk as a record's do; the alpha test's reference and the depth's use are set as it sets them, its place
// written into the turn as the game writes it.
internal int ut_draw(float *at, void *rec) {
    ee_dmg_model *g = draw_small_record_get_gfx(rec);
    if (!g) return 0;
    float scale = draw_small_record_get_scale(rec);
    if (!(scale > *(const float *)engine_display_float_zero_at())) return 1;
    if (bl_noted(g)) return ud_fell(UD_BENT);   // (walls.c bends it in the game's draw)
    int anim = draw_small_record_get_anim(rec);
    ee_model *m = graphics_anim_model(g, anim);
    float op = draw_small_record_get_opacity(rec);
    vec3 pos = draw_small_record_get_pos(rec);
    in_rec r = { at, scale, { (uint32_t)draw_small_record_get_frame(rec), (uint32_t)draw_small_record_get_next_frame(rec),
                              draw_small_record_get_sway(rec), op, NULL },
                 graphics_anim_texture(g, anim), m ? model_get_material_count(m) : 0, 0, 0 };
    if (!in_can(*game_camera_fixed_at()) || !in_init()) return ud_fell(UD_CANT);
    if (!m || !in_model_ok(m, &r.pose, 1)) return ud_fell(UD_MODEL_NOT);
    ee_rasterizer *ras = rasterizer();
    uint32_t screen = (uint32_t)screen_index();
    float ref = dmg_model_get_alpha_ref(g);
    rasterizer_set_alpha_ref(ras, ref > op ? *(const float *)engine_display_alpha_ref_low_at() : ref, screen);
    rasterizer_set_z_buffer(ras, op > *(const float *)engine_display_depth_write_opacity_at() ? 3 : 2, screen);
    if (!in_device(ras, screen)) return ud_fell(UD_CANT);
    at[3] = pos.x, at[7] = pos.y, at[11] = pos.z;
    return in_draw_rec(m, &r, dmg_model_get_detail_bias(g)) ? 1 : ud_fell(UD_BENT);
}
// THE TREES KEPT (the pipe: picture kept on | off | (nothing: its counts); on with the mod's tree draw). A tree stands
// still: its place, its size and the camera's turn its caller made for all the trees are the same from one frame to the
// next, and only its sway (the fraction between its two frames) moves - yet every frame took the whole walk for it, the
// display DLL's Draw, the hierarchy, its transformations made (10 800 trees a frame zoomed out over the player's
// 7-player save, 5 ms). Here a tree's parts are taken once from that walk (kt_capture: what in_part would draw - model,
// material, texture, place - of every material, drawn in this detail or not) and kept by everything they come of: its
// graphics, animation, model, frames, size and the turn with its place written in. Later frames choose the detail as the
// walk does (in_lod: its size on the screen, which the camera changes) and hand the kept parts to in_part with that
// detail's indices and the record's sway and opacity. Kept only what the walk gives alike at every sway (taken twice, at
// fractions 0 and 1: the frames' own transformations may differ, and the walk blends them), and drawn so only while
// every model is let through the view's test (render_shadows.c shr_pass: the casters off the screen collected) - else
// the walk as before. The trees come in the same order every frame (their sort map's): kept in the order first drawn,
// each knows the one drawn after it, and that guess is tried before the hash (a table of 27 MB looked up by hash cost
// more than the walk saved: a cache miss a tree).
// THE RECORDS KEPT the same way (2026-11-12, the player of the static objects: "continue with the buildings"; kr_find):
// a building's, a remembered one's, a bent object's (a mine, a bush: walls.c bends it onto the ground) - what stands still
// - kept by its graphics, animation, model, pose (frames and fraction), size and transformation, taken once by the walk
// (a single pass: its fraction is in what keeps it) with its bent copy's vertices (render_units.c ub_get: looked up
// at every draw before) and drawn so later; the states its draw sets are set as ud_draw sets them (the alpha test, the
// depth's use, its player's colour into the materials). Not kept: a record with turned parts, a gate, a tint on its
// model (its draw writes them into the shared models the walk reads), a building site (a wall's skirt is part of its
// model from its load: walls.c PART OF THE MESH).
// The table's room (g_kt.room): what the lists can hold - the objects', the small objects' and the trees' own (draw_limit's:
// 114 688 at its default), 32768 at the least. Full, it starts over, and every chunk with it (render_tree_chunks.c): a
// Titanic map zoomed out drew 63 600 trees and 5600 records, and a fixed 32768 started over every frame, the chunks made
// again 20 a frame (2026-11-25). Its parts one and a half a tree (there a tree had one, 39 256 parts for 39 248 kept),
// its hash at most half full. Allocated at once, the pages only used as it fills (a table of 72 MB at the default).
#define KT_MIN 32768
#define KT_PARTS 32          // a tree's or record's parts at most
enum { KT_NEW, KT_OK, KT_NOT };
enum { KT_SWAY, KT_MANY, KT_NONE, KT_REASONS };
internal const char *const k_kt_reason[KT_REASONS] = { "moved by its sway", "of too many parts", "none drawn" };
typedef struct {
    ee_model *m; ee_material *mat; void *tex; D3DMATRIX w; int root; const float *va;
    uint32_t sig[4];   // what its model and material were when taken (kt_sig): held against them at each draw
    in_corners cn[2];  // its box's corners in the world, by one frame's box and two frames' (render_instance.c in_draw)
} kt_part;
typedef struct {
    ee_dmg_model *g; ee_model *m; int anim; uint32_t frame, next; float scale, at[12];
    float frac; int rec;   // a record's: its fraction (a tree's sway isn't kept by), 1
    int decal, bent;       // a record's bent copy: a decal to the shadows (walls.c), its vertices in a part
    LONG gen;              // a wall's: walls.c's count of its end cuts' changes when it was made
    LONG ub_marks;         // a bent record's: g_ub.marks when its copy was last looked up (ud_draw_whole)
    float turn[3];         // a card's (turned to the camera): its turn when its parts were taken (ub_turn)
    void *tex;             // the record's texture it was taken with (kt_retex)
    int state;
    uint32_t part, np;   // its parts in g_kt.part
    uint32_t had;        // ... how many it has room for there (taken again: put there again)
    uint32_t follow;     // the tree drawn after it last (its number + 1; 0 none)
    float t[16];         // the root's transformation (its size on the screen is asked by it)
    uint32_t lod, lod_view;   // its detail, and the viewport's state it was chosen in (kt_lod; 0 none)
    float lod_bias;
} kt_tree;
internal struct {
    int force;   // the pipe's: 0 off, 1 on; -1: on
    uint32_t *hash;
    kt_tree *t;
    kt_part *part;
    uint32_t room, parts_room, slots;   // the trees', their parts', the hash's (a power of two)
    uint32_t n, nparts, last;   // last: the tree drawn last (its number + 1)
    void *map;
    int starts;
    LONG maps;   // g_render_maps then (render_ground.c render_new_map)
    int pass, seen, bad;        // the tree being taken (g_kt_cap): its pass, the second pass's parts so far, why it can't be kept
    LONG drawn, walked, made, starts_over, guessed, reason[KT_REASONS];
    LONG rec_drawn, rec_made, rec_not;   // the records'
    LONG reloads;                        // entries taken again for their graphics' new load (kt_gfx_loads)
    LONG changed;                        // ... for a part's model or material no longer the one taken (kt_hold)
    LONG reshaped;                       // ... of them walls whose mesh walls.c remade in place (no notice)
} g_kt = { .force = -1 };
internal int kt_on(void) { return g_kt.force < 0 ? 1 : g_kt.force; }
internal kt_tree *g_tc_kt;    // render_tree_chunks.c: the kept tree being taken into a chunk, and its detail
internal uint32_t g_tc_lod;
// A part's model and material as they are: their vtables, the material's vertices. The parts hold them without a
// reference; freed, the memory goes to other objects (the player's game, 2026-11-22: "my game is hanging" - a kept
// building's part's material was a citizen's gather order, EEUGGather, its "vertex count" a pointer, and
// render_morph.c mo_run_of started its pool over for good on it). Read while the game may have freed them: the heap
// stays mapped, and what is there then is not what was taken.
internal void kt_sig(const ee_model *m, const ee_material *mat, uint32_t *s) {
    s[0] = *(const uint32_t *)m; s[1] = *(const uint32_t *)mat;
    s[2] = material_get_vertex_count(mat); s[3] = material_get_vertex_first(mat);
}
// an entry's parts still the ones taken; else it is to be taken again (a notice: base/notices.c - what frees them in
// the player's games is not known yet)
internal int kt_hold(kt_tree *k, const ee_unit_type *ty) {
    for (uint32_t i = 0; i < k->np; i++) {
        const kt_part *e = &g_kt.part[k->part + i];
        uint32_t s[4];
        kt_sig(e->m, e->mat, s);
        if (!memcmp(s, e->sig, sizeof s)) continue;
        k->state = KT_NEW;
        InterlockedIncrement(&g_kt.changed);
        // a wall's model and material still what they were, their vertices more: walls.c's joins remade its mesh in
        // place - expected, taken again quietly (247 notices of Bronze walls in the player's game, 2026-11-24); a
        // freed one is another object by then, its vtable another (the hang's: a gather order)
        if (s[0] == e->sig[0] && s[1] == e->sig[1] && bl_noted_wall(k->m)) { InterlockedIncrement(&g_kt.reshaped); return 0; }
        notice("a kept building or tree's model was freed under the drawing",
               "%s %s's part %u of %u (model %p vtable %08x, was %08x; material %p vtable %08x vertices %u, was %08x %u) - taken again (render_units.c kt_hold)",
               k->rec ? "a record" : "a tree", ty && unit_type_get_name(ty) ? unit_type_get_name(ty) : "?", i, k->np, (void *)e->m, s[0],
               e->sig[0], (void *)e->mat, s[1], s[2], e->sig[1], e->sig[2]);
        return 0;
    }
    return 1;
}
// the walk's part into the tree being taken (render_instance.c in_part, while g_kt_cap): the first pass's kept, the
// second's held against them
internal void kt_capture(ee_model *m, ee_material *mat, void *tex, const in_pose *p, const D3DMATRIX *world, const WORD *idx, DWORD ni) {
    (void)idx; (void)ni;   // (the detail's: chosen at each draw)
    kt_tree *k = g_kt_cap;
    if (p->va && !k->rec) { g_kt.bad |= 1 << KT_MANY; return; }
    if (!g_kt.pass) {
        if (k->np >= KT_PARTS || g_kt.nparts >= g_kt.parts_room) { g_kt.bad |= 1 << KT_MANY; return; }
        kt_part *e = &g_kt.part[g_kt.nparts++];
        k->np++;
        e->m = m; e->mat = mat; e->tex = tex; e->w = *world; e->root = m == k->m; e->va = p->va;
        e->cn[0].ok = e->cn[1].ok = 0;
        kt_sig(m, mat, e->sig);
        if (p->va) k->bent = 1;
        return;
    }
    uint32_t i = (uint32_t)g_kt.seen++;
    const kt_part *e = &g_kt.part[k->part + i];
    if (i >= k->np || e->m != m || e->mat != mat || e->tex != tex || memcmp(&e->w, world, sizeof *world)) g_kt.bad |= 1 << KT_SWAY;
}
internal inline int kt_same(const kt_tree *k, const ee_dmg_model *g, const ee_model *m, int anim, uint32_t frame, uint32_t next, float scale, const float *at, float frac, int rec) {
    return k->g == g && k->m == m && k->anim == anim && k->frame == frame && k->next == next && k->scale == scale && !memcmp(k->at, at, sizeof k->at) &&
           k->rec == rec && !memcmp(&k->frac, &frac, sizeof frac);
}
// the tree (rec 0, frac 0) or record kept for these (made, KT_NEW, if new); NULL: no room
internal kt_tree *kt_find(ee_dmg_model *g, ee_model *m, int anim, uint32_t frame, uint32_t next, float scale, const float *at, float frac, int rec) {
    void *map = game_map();
    if (!g_kt.hash) {
        uint32_t room = draw_room() + 2 * draw_small_room();
        if (room < KT_MIN) room = KT_MIN;
        for (; room >= KT_MIN && !g_kt.hash; room /= 2) {   // (no memory: smaller)
            uint32_t parts = room + room / 2, slots = 1;
            while (slots < 2 * room) slots *= 2;
            g_kt.hash = calloc(slots, sizeof *g_kt.hash);
            g_kt.t = malloc(room * sizeof *g_kt.t);
            g_kt.part = malloc(parts * sizeof *g_kt.part);
            if (!g_kt.hash || !g_kt.t || !g_kt.part) { free(g_kt.hash); free(g_kt.t); free(g_kt.part); g_kt.hash = NULL; g_kt.t = NULL; g_kt.part = NULL; }
            else g_kt.parts_room = parts, g_kt.slots = slots, g_kt.room = room;   // (room last: kt_gfx_loads reads it)
        }
        if (!g_kt.hash) return NULL;
    }
    if (map != g_kt.map || g_kt.starts != g_game_starts || g_kt.maps != g_render_maps || g_kt.n >= g_kt.room || g_kt.nparts > g_kt.parts_room - KT_PARTS) {
        if (map == g_kt.map && g_kt.starts == g_game_starts && g_kt.maps == g_render_maps) InterlockedIncrement(&g_kt.starts_over);
        memset(g_kt.hash, 0, g_kt.slots * sizeof *g_kt.hash);
        g_kt.n = g_kt.nparts = g_kt.last = 0;
        g_kt.map = map; g_kt.starts = g_game_starts; g_kt.maps = g_render_maps;
    }
    kt_tree *k = NULL;
    if (g_kt.last && g_kt.t[g_kt.last - 1].follow) {
        kt_tree *f = &g_kt.t[g_kt.t[g_kt.last - 1].follow - 1];
        if (kt_same(f, g, m, anim, frame, next, scale, at, frac, rec)) k = f, g_kt.guessed++;
    }
    if (!k) {
        uint32_t h = ((uint32_t)(uintptr_t)g >> 4) * 2654435761u ^ (uint32_t)anim * 40503u ^ frame * 2246822519u, w;
        memcpy(&w, &scale, 4); h = (h ^ w) * 16777619u;
        memcpy(&w, &frac, 4); h = (h ^ w ^ (uint32_t)rec) * 16777619u;
        for (int i = 0; i < 12; i++) { memcpy(&w, at + i, 4); h = (h ^ w) * 16777619u; }
        for (h &= g_kt.slots - 1;; h = (h + 1) & (g_kt.slots - 1)) {
            if (!g_kt.hash[h]) {
                k = &g_kt.t[g_kt.n++];
                memset(k, 0, sizeof *k);
                k->g = g; k->m = m; k->anim = anim; k->frame = frame; k->next = next; k->scale = scale;
                memcpy(k->at, at, sizeof k->at);
                k->frac = frac; k->rec = rec;
                k->state = KT_NEW;
                g_kt.hash[h] = g_kt.n;
                break;
            }
            kt_tree *e = &g_kt.t[g_kt.hash[h] - 1];
            if (kt_same(e, g, m, anim, frame, next, scale, at, frac, rec)) { k = e; break; }
        }
    }
    uint32_t no = (uint32_t)(k - g_kt.t) + 1;
    if (g_kt.last) g_kt.t[g_kt.last - 1].follow = no;
    g_kt.last = no;
    return k;
}
// A kept entry's parts hold the textures they were taken with - the record's (in_rec tex: its graphics' animation
// texture, a wreck's death texture) and its frames - without a reference. A graphics' textures go with its last user
// (graphics_release) while its graphics, model and the place stay: a building rebuilt where one stood, a remembered one
// drawn there, had its kept parts drawn with destroyed textures (the player's crash 2026-11-19, DX7Rasterizer.SetTexture
// reading a texture whose destructor had run). So an entry is taken again when the record's texture isn't the one it
// was taken with.
internal void kt_retex(kt_tree *k, void *tex) {
    if (k && k->tex != tex) k->tex = tex, k->state = KT_NEW;
}
// The same for the models: a graphics' last user going frees them all (dmg_model.release), the next user's acquire loads
// them anew - the root model, the one an entry is found by, often at the address it had, its parts and materials not.
// A building's graphics lets go and loads again in the first minutes of a game (the player's, 2026-11-22: "my game is
// hanging", the drawing thread in render_morph.c mo_run_of for good - a kept part's material was a game object by then, its
// vertex count a pointer, more than the pool holds: the pool started over and over). So drawlist.c's acquire hook, at a
// graphics' first user, has its entries taken again (before the load - none drawn from the freed models while it runs -
// and after it). Drawn on the drawing thread meanwhile only through anim_model, which the release emptied.
internal void kt_gfx_loads(ee_dmg_model *g) {
    if (!g_kt.t) return;
    for (uint32_t i = 0, n = g_kt.n; i < n && i < g_kt.room; i++)
        if (g_kt.t[i].g == g && g_kt.t[i].state != KT_NEW) { g_kt.t[i].state = KT_NEW; InterlockedIncrement(&g_kt.reloads); }
}
// a new tree's parts taken from the walk at fractions 0 and 1 (the states of its draw set by the caller)
internal void kt_make(kt_tree *k, const in_rec *r0, float bias) {
    uint32_t old = k->part, end = g_kt.nparts;
    k->state = KT_NOT;
    k->part = g_kt.nparts; k->np = 0;
    k->lod_view = 0;   // (taken again: a model loaded anew may have another size)
    g_kt.seen = g_kt.bad = 0;
    in_rec r = *r0;
    if (k->rec) {   // a record's: once, at its own fraction (its bent copy's vertices in r0)
        in_local(k->m, r.outer, r.scale, &r.pose, k->t);
        k->decal = r.decal; k->bent = 0;
        g_kt_cap = k;
        g_kt.pass = 0;
        if (!in_draw_rec(k->m, &r, bias)) g_kt.bad |= 1 << KT_NONE;
        g_kt_cap = NULL;
    } else {
        float t1[16];
        r.pose.frac = 0.0f; in_local(k->m, r.outer, r.scale, &r.pose, k->t);
        r.pose.frac = 1.0f; in_local(k->m, r.outer, r.scale, &r.pose, t1);
        if (memcmp(k->t, t1, sizeof t1)) g_kt.bad |= 1 << KT_SWAY;
        g_kt_cap = k;
        g_kt.pass = 0; r.pose.frac = 0.0f;
        if (!g_kt.bad && !in_draw_rec(k->m, &r, bias)) g_kt.bad |= 1 << KT_NONE;
        g_kt.pass = 1; r.pose.frac = 1.0f;
        if (!g_kt.bad && !in_draw_rec(k->m, &r, bias)) g_kt.bad |= 1 << KT_NONE;
        g_kt_cap = NULL;
        if ((uint32_t)g_kt.seen != k->np) g_kt.bad |= 1 << KT_SWAY;   // (the second pass saw another count of parts)
    }
    if (!k->np) g_kt.bad |= 1 << KT_NONE;
    for (int i = 0; i < KT_REASONS; i++)
        if (g_kt.bad & 1 << i) { InterlockedIncrement(&g_kt.reason[i]); g_kt.nparts = k->part; k->np = 0; k->part = old; return; }
    if (k->np <= k->had) {   // taken again: where its parts were, or a plant's, taken at each step of a turn, filled the table
        memcpy(&g_kt.part[old], &g_kt.part[end], k->np * sizeof *g_kt.part);
        k->part = old; g_kt.nparts = end;
    } else k->had = k->np;
    k->state = KT_OK;
    InterlockedIncrement(k->rec ? &g_kt.rec_made : &g_kt.made);
}
// A kept tree's detail (in_lod: its size on the screen, GERasterizer::GetPixelSize) is made of its root model, its
// transformation and size - the entry's, fixed - and the viewport: its camera (+0xF0), its projection, its width (+0x26c).
// So it is kept with the entry while the viewport's bytes are the ones it was chosen in: held against them once a frame
// (and when another viewport comes), each change a new state. Zoomed out over a 1024 map's forests the engine's answer for
// 15 500 trees a frame was 4 % of the render thread (the player's planets, 2026-11-23).
#define KT_VIEW_BYTES 0x270
internal struct { const void *view; LONG frame; uint32_t state; uint8_t b[KT_VIEW_BYTES]; } g_ktv;
internal uint32_t kt_view_state(const void *view) {
    if (view == g_ktv.view && g_ktv.frame == g_rd_frames && g_ktv.state) return g_ktv.state;
    if (view != g_ktv.view || !g_ktv.state || memcmp(view, g_ktv.b, KT_VIEW_BYTES)) {
        memcpy(g_ktv.b, view, KT_VIEW_BYTES);
        g_ktv.view = view;
        if (!++g_ktv.state) g_ktv.state = 1;
    }
    g_ktv.frame = g_rd_frames;
    return g_ktv.state;
}
internal uint32_t kt_lod(const in_ctx *c, kt_tree *k, ee_model *m, float scale) {
    uint32_t v = kt_view_state(c->view);
    if (k->lod_view == v && k->lod_bias == c->bias) return k->lod;
    k->lod = in_lod(c, m, k->t, scale), k->lod_view = v, k->lod_bias = c->bias;
    return k->lod;
}
// a tree's record drawn from its kept parts (as ut_draw, which it falls back to): 1 drawn, 0 the game's draw is to draw it
internal int kt_draw(float *at, void *rec) {
    if (!kt_on()) return ut_draw(at, rec);
    ee_dmg_model *g = draw_small_record_get_gfx(rec);
    if (!g) return 0;
    float scale = draw_small_record_get_scale(rec);
    if (!(scale > *(const float *)engine_display_float_zero_at())) return 1;
    if (bl_noted(g) || !shr_pass() || !in_can(*game_camera_fixed_at()) || !in_init() || !g_in.mode3d || !g_in.cs_enter || !g_in.cs_leave)
        return ut_draw(at, rec);
    int anim = draw_small_record_get_anim(rec);
    ee_model *m = graphics_anim_model(g, anim);
    if (!m) return ut_draw(at, rec);
    float op = draw_small_record_get_opacity(rec);
    vec3 pos = draw_small_record_get_pos(rec);
    uint32_t frame = (uint32_t)draw_small_record_get_frame(rec), next = (uint32_t)draw_small_record_get_next_frame(rec);
    at[3] = pos.x, at[7] = pos.y, at[11] = pos.z;   // (as ut_draw writes it)
    kt_tree *k = kt_find(g, m, anim, frame, next, scale, at, 0.0f, 0);
    ee_texture *tex = graphics_anim_texture(g, anim);
    kt_retex(k, tex);
    if (k && k->state == KT_OK) kt_hold(k, NULL);
    if (!k || k->state == KT_NOT) { InterlockedIncrement(&g_kt.walked); return ut_draw(at, rec); }
    ee_rasterizer *ras = rasterizer();
    uint32_t screen = (uint32_t)screen_index();
    float ref = dmg_model_get_alpha_ref(g), bias = dmg_model_get_detail_bias(g);
    rasterizer_set_alpha_ref(ras, ref > op ? *(const float *)engine_display_alpha_ref_low_at() : ref, screen);
    rasterizer_set_z_buffer(ras, op > *(const float *)engine_display_depth_write_opacity_at() ? 3 : 2, screen);
    rd_device *d = in_device(ras, screen);
    if (!d) return ud_fell(UD_CANT);
    in_rec r = { at, scale, { frame, next, draw_small_record_get_sway(rec), op, NULL }, tex, model_get_material_count(m), 0, 0 };
    if (k->state == KT_NEW) {
        if (!in_model_ok(m, &r.pose, 1)) k->state = KT_NOT;
        else kt_make(k, &r, bias);
        if (k->state != KT_OK) { InterlockedIncrement(&g_kt.walked); return ut_draw(at, rec); }
    }
    // as the DLL's Draw: its lock, its 3D mode (the camera's view and projection, stale after its 2D drawing or a move of
    // the camera - kept trees drawn without it took the frame before's, or the 2D one, and flickered: the player,
    // 2026-11-12, "tress flicker in and out in frames"), then the parts
    void *cs = rasterizer_get_lock(ras);
    if (cs) g_in.cs_enter(cs);
    g_in.mode3d(ras, screen);
    in_ctx c = { ras, rasterizer_get_screen_state(ras, screen), d, screen, bias };
    uint32_t lod = kt_lod(&c, k, m, scale);
    if (g_tc_taking) g_tc_cap = 1, g_tc_took = 1, g_tc_kt = k, g_tc_lod = lod;   // its parts into the chunk being made (render_tree_chunks.c)
    for (uint32_t i = 0; i < k->np; i++) {
        kt_part *e = &g_kt.part[k->part + i];
        uint32_t l = e->root ? lod : 0, tris = material_lod_count(e->mat, l);
        g_in_corners = e->cn, g_in_corners_w = &e->w;
        if (tris) {
            const WORD *ix = polygons_get_indices(model_get_polygons(e->m)[l]) + material_lod_first(e->mat, l) * 3;
            in_part(&c, e->m, e->mat, e->tex, &r.pose, &e->w, ix, tris * 3);
        }
    }
    g_in_corners = NULL;
    g_tc_cap = 0;
    if (cs) g_in.cs_leave(cs);
    InterlockedIncrement(&g_kt.drawn);
    return 1;
}
// a bent object turned to the camera where its record is filled (collect.c): CARDS TURNED TO THE CAMERA
internal int ub_is_card(void *rec, const ee_dmg_model *g) {
    ee_unit_type *ty = draw_record_get_type(rec);
    return ty && unit_type_get_faces_camera(ty) && bl_noted(g);
}
// a record's entry kept (the THE RECORDS KEPT above): NULL when it isn't one to keep, or no room
internal kt_tree *kr_find(void *rec, ee_dmg_model *g, ee_model *m, int anim, const in_rec *r) {
    if (!kt_on() || !shr_pass() || !g_in.mode3d || !g_in.cs_enter || !g_in.cs_leave) return NULL;
    ee_unit_type *ty = draw_record_get_type(rec);
    if (!(ty && unit_type_is_land_building(ty)) && !bl_noted(g)) return NULL;   // (what stands still)
    // (blended between two frames: an animation moving on, another entry each frame - the table would fill and start over)
    if (r->pose.frac != 0 || draw_record_get_gated(rec) || draw_record_tints_model(rec)) return NULL;
    uint8_t *lists[3] = { draw_record_part_values_at(rec), draw_record_list_a_c_at(rec), draw_record_list_b_c_at(rec) };
    for (int l = 0; l < 3; l++) if (vector_first(lists[l]) != vector_end(lists[l])) return NULL;
    float place[12], turn[3];
    int card = ub_is_card(rec, g);
    kt_tree *k = kt_find(g, m, anim, r->pose.frame, r->pose.next, r->scale, card ? ub_card(r->outer, place) : r->outer, r->pose.frac, 1);
    kt_retex(k, r->tex);
    if (k && card) {   // the camera turned since: taken again, in its place
        ub_turn(r->outer, turn);
        if (memcmp(k->turn, turn, sizeof turn)) { memcpy(k->turn, turn, sizeof turn); if (k->state == KT_OK) k->state = KT_NEW; }
    }
    if (k && k->state == KT_OK) kt_hold(k, ty);
    if (k && k->state == KT_NOT) { InterlockedIncrement(&g_kt.rec_not); return NULL; }
    if (k && bl_noted_wall(m) && k->gen != ws_cut_gen()) { k->state = KT_NEW; k->gen = ws_cut_gen(); }   // (its cuts changed: made again)
    return k;
}
// a kept record's parts drawn (its states set by the caller, as for the walk): the display DLL's lock and 3D mode as
// kt_draw takes them, the detail by its size on the screen, its bent copy a decal to the shadows as walls.c's draw says
internal int kr_parts(kt_tree *k, const in_rec *r, float bias) {
    ee_rasterizer *ras = rasterizer();
    uint32_t screen = (uint32_t)screen_index();
    rd_device *d = in_device(ras, screen);
    if (!d) return ud_fell(UD_CANT);
    void *cs = rasterizer_get_lock(ras);
    if (cs) g_in.cs_enter(cs);
    g_in.mode3d(ras, screen);
    in_ctx c = { ras, rasterizer_get_screen_state(ras, screen), d, screen, bias };
    uint32_t lod = in_lod(&c, k->m, k->t, k->scale);
    in_pose p = r->pose;
    g_sh_decal = k->decal;
    for (uint32_t i = 0; i < k->np; i++) {
        const kt_part *e = &g_kt.part[k->part + i];
        uint32_t l = e->root ? lod : 0, tris = material_lod_count(e->mat, l);
        p.va = e->va;
        if (tris) {
            const WORD *ix = polygons_get_indices(model_get_polygons(e->m)[l]) + material_lod_first(e->mat, l) * 3;
            in_part(&c, e->m, e->mat, e->tex, &p, &e->w, ix, tris * 3);
        }
    }
    g_sh_decal = 0;
    if (cs) g_in.cs_leave(cs);
    if (k->bent) g_ud.bent = 1;   // (the check compares no bent object's parts: the game's side goes to the DLL)
    InterlockedIncrement(&g_kt.rec_drawn);
    return 1;
}
// the states a record's draw sets before its model's (the game's draw sets them the same): the alpha test's reference by
// its opacity, the depth's use, its player's colour into the materials, its parts' turns, a gate's leaf, a tint; the
// detail's bias. 0: no device
internal int ud_set(void *rec, ee_dmg_model *g, ee_model *m, int anim, float op, float *bias) {
    ee_rasterizer *ras = rasterizer();
    uint32_t screen = (uint32_t)screen_index();
    float ref = dmg_model_get_alpha_ref(g);
    rasterizer_set_alpha_ref(ras, ref > op ? *(const float *)engine_display_alpha_ref_low_at() : ref, screen);
    rasterizer_set_z_buffer(ras, op > *(const float *)engine_display_depth_write_opacity_at() ? 3 : 2, screen);
    if (!in_device(ras, screen)) return 0;
    dmg_model_set_player_colour(g, draw_record_color_at(rec), anim);   // a burnt one's too, as the game's own wrecks
    // keep theirs (the player, 2026-11-15: "the player color is intended and can also be found on the games own wrecks")
    ud_turns(rec);
    if (g_ud_death_tex && sil_of(rec) == SIL_WRECK) ud_rotors_off(rec);
    if (draw_record_get_gated(rec)) ud_gate(m, draw_record_get_gate_open(rec));
    if (draw_record_tints_model(rec) && model_get_material_count(m)) material_set_colour(model_get_materials(m)[0], draw_record_get_tint(rec));
    int mode = *(const int32_t *)engine_display_detail_mode_at();
    *bias = dmg_model_get_detail_bias(g);
    if (mode == 1) *bias *= *(const float *)engine_display_float_half_at();
    else if (mode) *bias = 1.0f;
    return 1;
}
// A BROKEN SHIP'S HALF (collect_remains_physics.c A SHIP BREAKING IN TWO). Each half is a model of its own, made once from
// the ship's when it is first drawn broken: cut in the shader before, its hole showed the model's back faces, which most
// hulls haven't on the inside and the sails have only one side of (the player, 2026-11-13: "the enabled backfaces often
// dont trigger, they mess with the sails badly, maybe generating the two halfes and filling the holes with the death
// texture is the better choice"). The physics tags the half's record by the walk's number (the silhouettes'), with the
// break's plane in the world; its first draw walks the model taking its parts (uh_part: each material's vertices of
// the frame and its full detail's triangles, the bottom filled - render_instance.c in_capped - and its place), and
// uh_make cuts them in the root model's own space, where both halves agree whenever they are made: a piece of a part (its
// triangles joined by their places) that reaches under the hull's top along much of the ship or across half its beam,
// or runs along most of it wherever it lies, is cut - the hull (a ring of it too), its deck, a stripe along it -, any other kept whole by the half its middle lies in (a mast, a sail, a turret: never cut). A triangle across
// the plane keeps its side, the new corners on its edges blended from theirs (the place, the normal, the texture's), each
// edge's corner one for both triangles beside it and moved along the edge by a noise of its place (UH_JAG): the break's
// teeth, the same in both halves. The cut's edges are chained into outlines (an open one - a hull without a deck -
// closed by its chord, two open ones that meet joined) and filled flat in the plane, with the game's death texture
// (collect_remains.c us_death_texture), facing out of the half. From then on its parts are drawn from its own lists,
// frozen at the frame of the break (instanced: the record draw's walk gives each its place, uh_part swaps the lists), a
// part not in it left out; never drawn whole. A half's model is kept while it is drawn (UH_HALVES at a time, the one
// unseen longest given up for a new one; made again from the same plane when it comes back) and let go when it hasn't
// been for UH_UNSEEN walks. There were 48 slots: a naval battle's wrecks in one channel (45 ships broken, 90 halves on the
// screen) left every half past the 48th of the walk out - ships gone at their break, others coming and going as the
// view moved the order (the player, 2026-11-17: "ships disaper on death instead of sinking, some remains appear/disaper
// based on view angle").
#define UD_CLIPS 1024
typedef struct { const void *rec; uint32_t gen, serial, cuts; int half; float pl[4], lo, hi; float deck; } ud_clip;
internal ud_clip g_ud_clip[UD_CLIPS];
internal uint32_t ud_clip_hash(const void *rec) { return ((uint32_t)(uintptr_t)rec >> 3) * 2654435761u & (UD_CLIPS - 1); }
internal void ud_clip_tag(const void *rec, uint32_t gen, uint32_t serial, uint32_t cuts, int half, const float *pl, float lo, float hi, float deck) {
    uint32_t h = ud_clip_hash(rec);
    for (int n = 0; n < 16; n++, h = (h + 1) & (UD_CLIPS - 1))
        if (g_ud_clip[h].rec == rec || g_ud_clip[h].gen != gen) {
            g_ud_clip[h].rec = rec, g_ud_clip[h].gen = gen, g_ud_clip[h].serial = serial, g_ud_clip[h].cuts = cuts, g_ud_clip[h].half = half, g_ud_clip[h].deck = deck;
            g_ud_clip[h].lo = lo, g_ud_clip[h].hi = hi;
            memcpy(g_ud_clip[h].pl, pl, sizeof g_ud_clip[h].pl);
            return;
        }
}
internal const ud_clip *ud_clip_of(const void *rec) {
    uint32_t h = ud_clip_hash(rec);
    for (int n = 0; n < 16; n++, h = (h + 1) & (UD_CLIPS - 1)) {
        if (g_ud_clip[h].gen != g_sil_gen) return NULL;
        if (g_ud_clip[h].rec == rec) return &g_ud_clip[h];
    }
    return NULL;
}
// whether a half can be drawn at all: the records drawn by the mod, instanced, their frames on the GPU (else the game's
// draw has them, and drew each half whole) - collect_remains_physics.c breaks no ship otherwise
internal int ud_cuts(void) { return g_sil_hooked && ud_mode() == 1 && in_on() && g_mo.on && !g_mo_off; }
#define UH_HALVES 1024
#define UH_UNSEEN 3600     // walks (half a minute at 120 frames a second)
#define UH_PARTS 48        // a half's parts at most (more: left out)
#define UH_SEGS 8192       // the cut's edges
#define UH_LOOP 1024       // an outline's corners at most
#define UH_JAG 0.03f       // the break's teeth: a corner moved along the ship by up to this share of its length, either way
#define UH_KEY 2e-4f       // places closer than this (the model's units) are one
#define UH_JOIN 0.04f      // two open outlines whose ends are closer than this share of the length are one
#define UH_LONG 0.4f       // a piece cut runs along this share of the ship's length at least (an oar, a mast, a sail: shorter)
#define UH_LONG_ANY 0.6f   // ... or this share wherever it lies: over the hull's top too (the player, 2026-11-13, of an Atomic
                           // transport's stripe of its player's colour along its deck, whole on one half: "the colored strip
                           // along the cargo ship isnt broken up")
#define UH_WIDE 0.5f       // ... or under the hull's top across this share of its beam: a hull of rings, the Nautilus's (cut in
                           // one 0.04 of its length long, its halves parted at a seam, unfilled)
#define UH_THIN 0.005f     // an outline of less area than this times its length round squared has no width (a square: 0.06)
#define UH_CAP_SHADE 0.8f  // the filling's colour over the death texture
#define UH_CAP_UV 2.0f     // ... and its texture's repeats over the ship's length
enum { UH_NEW, UH_OK, UH_NOT };
// a piece: its part's vertices kept (n0 of them, the part's own) and the cut's corners after them, each a blend of two
// before it (rlo, rhi at ru: a middle piece's second cut blends corners of the first) - so any frame of the part's
// animation gives the piece's vertices (fr, made at a frame's first draw); v the frame it was cut at
typedef struct {
    ee_model *m; ee_material *mat; float *v; WORD *idx; uint32_t nv, ni, cap_at;
    uint32_t n0; WORD *rlo, *rhi; float *ru;
    float **fr; uint32_t nfr;
    WORD *gi; uint32_t gn[SM_MASTS + 1], gcap; const sm_ship *gof;   // its triangles by the mast they are of (A FALLEN MAST)
} uh_piece;
typedef struct { ee_model *m; ee_material *mat; D3DMATRIX w; const float *v; const WORD *idx; uint32_t n, ni; } uh_taken;
typedef struct {
    uint32_t serial; int half;    // half 0: a free slot; serial: the ship it was made of (the log's)
    uint32_t cuts;                // its cuts' places along the hull (ud_clip.cuts): with root and half, what it is
    ee_model *root; ee_material *root_mat;
    uint32_t seen; LONG starts;   // the walk it was drawn in last; the game's
    int state, cap_drawn;
    uh_piece piece[UH_PARTS]; int np;
    float *cv; WORD *ci; uint32_t cnv, cni;   // the filling, in the root model's space
} uh_half;
internal struct {
    uh_half h[UH_HALVES];
    uh_half *cur; int take;                 // the half drawn; its parts being taken
    uh_taken t[UH_PARTS]; int nt;
    float seg[UH_SEGS][6]; int nseg;        // the cut's edges (root space), the way the triangles kept run along them
    uint8_t segb[UH_SEGS];                  // ... at which of the two cuts (0 the stern-ward, 1 the bow-ward), + 2 of a piece standing out of the hull
    LONG made, failed, caps, parts_cut, too_big, full;
} g_uh;
internal void uh_piece_free(uh_piece *pc) {
    for (uint32_t f = 0; pc->fr && f < pc->nfr; f++) free(pc->fr[f]);
    free(pc->fr), free(pc->v), free(pc->idx), free(pc->rlo), free(pc->rhi), free(pc->ru), free(pc->gi);
    memset(pc, 0, sizeof *pc);
}
// a piece's vertices at frame f of its part (its own once made; the cut's frame's when f is past the part's frames or
// no memory)
internal const float *uh_piece_frame(uh_piece *pc, uint32_t f) {
    if (!pc->fr || f >= pc->nfr) return pc->v;
    if (pc->fr[f]) return pc->fr[f];
    float *v = malloc((size_t)pc->nv * 8 * sizeof *v);
    if (!v) return pc->v;
    memcpy(v, (const float *)vertices_get_data(model_get_vertices(pc->m)[f]) + material_get_vertex_first(pc->mat) * 8, (size_t)pc->n0 * 8 * sizeof *v);
    for (uint32_t i = pc->n0; i < pc->nv; i++) {   // (as uh_cut made them: blended, the normal made whole again)
        const float *pl = v + pc->rlo[i - pc->n0] * 8, *ph = v + pc->rhi[i - pc->n0] * 8;
        float u = pc->ru[i - pc->n0], *x = v + i * 8;
        for (int j = 0; j < 8; j++) x[j] = pl[j] + u * (ph[j] - pl[j]);
        float nl = sqrtf(x[3] * x[3] + x[4] * x[4] + x[5] * x[5]);
        if (nl > 1e-6f) x[3] /= nl, x[4] /= nl, x[5] /= nl;
    }
    return pc->fr[f] = v;
}
internal void uh_free(uh_half *h) {
    for (int i = 0; i < h->np; i++) uh_piece_free(&h->piece[i]);
    free(h->cv), free(h->ci);
    memset(h, 0, sizeof *h);
}
// the half's model (made when new: UH_NEW); NULL when every slot is drawn this walk. One of a model's halves cut at the
// same places is the same for every ship of it (the cuts on a few places: collect_remains_physics.c US_CUTS) - made of
// the first ship drawn so, it stands for all of them
internal uh_half *uh_find(uint32_t serial, uint32_t cuts, int half, ee_model *root) {
    uh_half *spare = NULL, *old = NULL;
    for (int i = 0; i < UH_HALVES; i++) {
        uh_half *h = &g_uh.h[i];
        if (h->half && (h->starts != g_game_starts || g_sil_gen - h->seen > UH_UNSEEN)) uh_free(h);
        if (h->half && h->cuts == cuts && h->half == half && h->root == root) { h->seen = g_sil_gen; return h; }
        if (!h->half) { if (!spare) spare = h; }
        else if (h->seen != g_sil_gen && (!old || g_sil_gen - h->seen > g_sil_gen - old->seen)) old = h;
    }
    uh_half *h = spare ? spare : old;
    if (!h) {   // (every slot drawn in this walk: this half is left out)
        if (InterlockedIncrement(&g_uh.full) == 1 && g_log) log_locked("# wrecks: more than %d ships' halves in one picture - the rest left out\n", UH_HALVES);
        return NULL;
    }
    uh_free(h);
    h->serial = serial, h->cuts = cuts, h->half = half, h->root = root, h->seen = g_sil_gen, h->starts = g_game_starts, h->state = UH_NEW;
    return h;
}
// A FALLEN MAST (collect_remains_masts.c ITS MASTS FALL; ship_masts.c finds them): a wreck whose record is tagged with its
// broken masts' places (sm_tag) draws its root model's parts in as many draws as it has masts and one: the triangles of
// each group - the ship's own, its bottom filled, and each mast's with what hangs on it - from the same vertices, a
// mast's under its own turn. So its sails go on as their frames have them, and their light is right. A broken ship's half
// the same from its own pieces' lists (the corners of a cut have no mast: a triangle goes by its old ones).
internal const sm_tag *g_smd;   // the record drawn's
// the world of group g (0 the ship's, else mast g - 1's): the mast's place, then the model's
internal D3DMATRIX smd_world(int g, const D3DMATRIX *world) {
    if (!g) return *world;
    const float *m = g_smd->m[g - 1], *w = &world->_11;
    D3DMATRIX out;
    float *o = &out._11;
    for (int r = 0; r < 4; r++)   // (a vertex is a row: the mast's matrix turned over)
        for (int c = 0; c < 4; c++) o[r * 4 + c] = m[r] * w[c] + m[4 + r] * w[4 + c] + m[8 + r] * w[8 + c] + (r == 3 ? w[12 + c] : 0.0f);
    return out;
}
// the list idx's triangles by group (gr: the vertices' groups, n of them; those from cap_at on, a filled bottom's, the
// ship's) into out, one group after the other, the ship's first; their counts into gn, the ship's up to its bottom's into cap
internal void smd_split(const WORD *idx, uint32_t ni, uint32_t cap_at, const uint8_t *gr, uint32_t n, WORD *out, uint32_t *gn, uint32_t *cap) {
    uint32_t at = 0;
    for (int g = 0; g <= SM_MASTS; g++) {
        uint32_t from = at;
        for (uint32_t t = 0; t + 2 < ni; t += 3) {
            int of = 0;
            for (int k = 0; k < 3 && t < cap_at; k++) if (idx[t + k] < n && gr[idx[t + k]] > of) of = gr[idx[t + k]];
            if (of != g) continue;
            if (!g && t < cap_at) *cap = at + 3;
            memcpy(out + at, idx + t, 3 * sizeof *out), at += 3;
        }
        gn[g] = at - from;
    }
}
// a whole wreck's part drawn so (in_part); 0: not its root's, or no memory - drawn as any
internal int smd_part(const in_ctx *c, ee_model *m, ee_material *mat, void *tex, const in_pose *p, const D3DMATRIX *world) {
    sm_ship *e = g_smd ? (sm_ship *)g_smd->ship : NULL;
    int at = -1;
    for (int i = 0; e && e->m == m && i < e->nm && at < 0; i++) if (e->mat[i] == mat) at = i;
    if (at < 0 || p->va) return 0;
    uint32_t n = material_get_vertex_count(mat), first = material_get_vertex_first(mat), ni = material_lod_count(mat, 0) * 3;
    ee_vertices **fr = model_get_vertices(m);
    const float *pa = (const float *)vertices_get_data(fr[p->frame]) + first * 8, *pb = p->frac != 0 ? (const float *)vertices_get_data(fr[p->next]) + first * 8 : pa;
    if (!e->listed[at]) {
        DWORD cn = ni;
        const WORD *idx = polygons_get_indices(model_get_polygons(m)[0]) + material_lod_first(mat, 0) * 3;
        RD_LOCK();
        const WORD *l = in_capped(m, mat, idx, ni, pa, n, &cn);
        RD_UNLOCK();
        WORD *out = malloc((cn + 1) * sizeof *out);
        if (!out) return 0;
        smd_split(l, cn, ni, e->group + e->base[at], n, out, e->ni[at], &e->cap_at[at]);
        for (int g = 0; g <= SM_MASTS; out += e->ni[at][g++]) e->list[at][g] = out;
        e->listed[at] = 1;
    }
    for (int g = 0; g <= e->n; g++) {
        if (!e->ni[at][g]) continue;
        D3DMATRIX w = smd_world(g, world);
        in_draw(c, tex, material_get_colour(mat), p->alpha * material_get_alpha(mat), &w, pa, pb, p->frac, n, e->list[at][g], e->ni[at][g], g ? e->ni[at][g] : e->cap_at[at]);
    }
    return 1;
}
// a half's piece drawn so; 0: it has no masts
internal int smd_piece(const in_ctx *c, uh_piece *pc, void *tex, const in_pose *p, const D3DMATRIX *world, const float *pa, const float *pb) {
    const uint8_t *gr = g_smd && g_smd->ship->m == pc->m ? sm_groups(g_smd->ship, pc->mat) : NULL;
    if (!gr) return 0;
    if (pc->gof != g_smd->ship) {
        WORD *gi = malloc((pc->ni + 1) * sizeof *gi);
        if (!gi) return 0;
        free(pc->gi);
        pc->gi = gi, pc->gof = g_smd->ship, pc->gcap = 0;
        smd_split(pc->idx, pc->ni, pc->cap_at, gr, pc->n0, gi, pc->gn, &pc->gcap);
    }
    const WORD *l = pc->gi;
    for (int g = 0; g <= SM_MASTS; l += pc->gn[g++]) {
        if (!pc->gn[g]) continue;
        D3DMATRIX w = smd_world(g, world);
        in_draw(c, tex, material_get_colour(pc->mat), p->alpha * material_get_alpha(pc->mat), &w, pa, pb, pb == pa ? 0.0f : p->frac, pc->nv, l, pc->gn[g], g ? pc->gn[g] : pc->gcap);
    }
    return 1;
}
// a part of the walk (render_instance.c in_part while g_uh_on): taken, or drawn from the half's own lists; 1 always
// while a half is drawn (a part it hasn't is left out)
internal int uh_part(const in_ctx *c, ee_model *m, ee_material *mat, void *tex, const in_pose *p, const D3DMATRIX *world) {
    uh_half *h = g_uh.cur;
    if (!h) return 0;
    if (g_uh.take) {
        uint32_t tris = material_lod_count(mat, 0);
        if (!tris || g_uh.nt >= UH_PARTS) return 1;
        uh_taken *e = &g_uh.t[g_uh.nt++];
        ee_vertices **fr = model_get_vertices(m);
        e->m = m, e->mat = mat, e->w = *world;
        e->n = material_get_vertex_count(mat);
        e->v = (p->va ? p->va : (const float *)vertices_get_data(fr[p->frame])) + material_get_vertex_first(mat) * 8;
        e->idx = polygons_get_indices(model_get_polygons(m)[0]) + material_lod_first(mat, 0) * 3;
        e->ni = tris * 3;
        return 1;
    }
    for (int i = 0; i < h->np; i++) {
        const uh_piece *e = &h->piece[i];
        if (e->m != m || e->mat != mat) continue;
        if (e->ni) {   // (at the record's frames, as the whole ship: its oars, its sails go on)
            uh_piece *pc = &h->piece[i];
            const float *pa = uh_piece_frame(pc, p->frame), *pb = p->frac != 0 ? uh_piece_frame(pc, p->next) : pa;
            if (!smd_piece(c, pc, tex, p, world, pa, pb))
                in_draw(c, tex, material_get_colour(mat), p->alpha * material_get_alpha(mat), world, pa, pb, pb == pa ? 0.0f : p->frac, e->nv, e->idx, e->ni, e->cap_at);
        }
        if (m == h->root && mat == h->root_mat && h->cni && !h->cap_drawn) {
            vec3 col = { UH_CAP_SHADE, UH_CAP_SHADE, UH_CAP_SHADE };
            h->cap_drawn = 1;
            in_draw(c, g_ud_death_tex ? (void *)g_ud_death_tex : tex, col, p->alpha, world, h->cv, h->cv, 0.0f, h->cnv, h->ci, h->cni, h->cni);
        }
        break;
    }
    return 1;
}
// the cut's frame in the root model's space: F(q) = n . q + d along the ship bow-ward, the piece the stretch cut[0] <= F <
// cut[1] (an end piece open on its end: +- 1e30); up and across in the planes; the length along n, the beam
#define UH_OPEN 1e29f
typedef struct { float n[3], d, up[3], across[3], cut[2], len, beam, mid, deck; } uh_frame;
internal uint32_t uh_cell(float x) { return (uint32_t)(int32_t)lrintf(x / UH_KEY); }
internal int uh_same(const float *a, const float *b) { return uh_cell(a[0]) == uh_cell(b[0]) && uh_cell(a[1]) == uh_cell(b[1]) && uh_cell(a[2]) == uh_cell(b[2]); }
// a point of the world into the root's space (w: the root's world, inv its 3 x 3's inverse)
internal void uh_to_root(const float *w, const float *inv, const float *x, float *q) {
    float y[3] = { x[0] - w[12], x[1] - w[13], x[2] - w[14] };
    for (int c = 0; c < 3; c++) q[c] = y[0] * inv[c] + y[1] * inv[3 + c] + y[2] * inv[6 + c];
}
// a corner on the edge lo - hi (lo < hi, F of each fl, fh): its place along the edge moved by the break's teeth -
// the noise of the place where the plane crosses it, so both halves and every part on the edge agree
internal float uh_along(const uh_frame *f, const float *ql, const float *qh, float fl, float fh) {
    float t0 = -fl / (fh - fl), q[3];
    for (int c = 0; c < 3; c++) q[c] = ql[c] + t0 * (qh[c] - ql[c]);
    float u = q[0] * f->across[0] + q[1] * f->across[1] + q[2] * f->across[2], w = q[0] * f->up[0] + q[1] * f->up[1] + q[2] * f->up[2];
    uint32_t h = (uint32_t)(int32_t)lrintf(u / (0.01f * f->len)) * 2654435761u ^ (uint32_t)(int32_t)lrintf(w / (0.01f * f->len)) * 2246822519u;
    h ^= h >> 15, h *= 2246822519u, h ^= h >> 13;
    float jag = UH_JAG * f->len * ((float)(h & 0xFFFF) / 32767.5f - 1.0f), t = (jag - fl) / (fh - fl);
    return t < 0.05f ? 0.05f : t > 0.95f ? 0.95f : t;
}
// one part cut into its piece: what of it lies in the piece's stretch (its vertices' places in the root's space q, their
// F; its list L of cn indices, its bottom's triangles from e->ni on; by each vertex's piece: mode - 1 kept, 0 left out,
// 2 cut -, hull - its cut's edges go into the filling); a triangle cut by each of the two cuts in turn (a middle piece's
// across both), each cut's corners on the edges by their own noise; 0: it can't be (too many)
internal int uh_cut(const uh_frame *f, const uh_taken *e, const float *q, const float *F, const WORD *L, DWORD cn, const uint8_t *mode,
                    const uint8_t *hull, uh_piece *out) {
    uint32_t n = e->n, vmax = n + 2 * cn;
    if (vmax > MO_MAX_VERTS) vmax = MO_MAX_VERTS;
    float *v = malloc((size_t)vmax * 8 * sizeof *v), *fv = malloc((size_t)vmax * sizeof *fv), *qv = malloc((size_t)vmax * 3 * sizeof *qv);
    WORD *norm = malloc(cn * 3 * sizeof *norm), *bot = malloc(cn * 3 * sizeof *bot);
    WORD *rlo = malloc((vmax - n + 1) * sizeof *rlo), *rhi = malloc((vmax - n + 1) * sizeof *rhi);   // the corners' recipe
    float *ru = malloc((vmax - n + 1) * sizeof *ru);
    uint32_t eh = 1;
    while (eh < 4 * cn) eh <<= 1;
    uint64_t *ekey = calloc(eh, sizeof *ekey);   // an edge's corner at a cut: ((lo << 16 | hi) << 1 | cut) + 1, its vertex beside
    WORD *ev = malloc(eh * sizeof *ev);
    int ok = v && fv && qv && norm && bot && ekey && ev && rlo && rhi && ru && vmax >= n;
    uint32_t nv = n, nn = 0, nb = 0;
    if (ok) memcpy(v, e->v, (size_t)n * 8 * sizeof *v), memcpy(fv, F, n * sizeof *fv), memcpy(qv, q, (size_t)n * 3 * sizeof *qv);
    for (DWORD t = 0; ok && t + 2 < cn; t += 3) {
        WORD c3[3] = { L[t], L[t + 1], L[t + 2] };
        if (c3[0] >= n || c3[1] >= n || c3[2] >= n) continue;
        WORD *o = t < e->ni ? norm : bot;
        uint32_t *no = t < e->ni ? &nn : &nb;
        int md = mode[c3[0]];
        if (md == 1) { o[(*no)++] = c3[0], o[(*no)++] = c3[1], o[(*no)++] = c3[2]; continue; }
        if (!md) continue;
        WORD poly[8] = { c3[0], c3[1], c3[2] };
        int np = 3;
        for (int b = 0; b < 2 && np >= 3; b++) {
            float at_cut = f->cut[b];
            if (fabsf(at_cut) >= UH_OPEN) continue;
            WORD nx[8];
            int nn2 = 0, out_at = -1;
            for (int i = 0; i < np && ok; i++) {
                WORD a = poly[i], c = poly[(i + 1) % np];
                int ia = b ? fv[a] < at_cut : fv[a] >= at_cut, ic = b ? fv[c] < at_cut : fv[c] >= at_cut;
                if (ia) nx[nn2++] = a;
                if (ia == ic) continue;
                WORD lo = a < c ? a : c, hi = a < c ? c : a;
                uint64_t key = (((uint64_t)lo << 16 | hi) << 1 | (uint64_t)b) + 1;
                uint32_t sl = (uint32_t)((key * 0x9E3779B97F4A7C15ull) >> 40) & (eh - 1);
                while (ekey[sl] && ekey[sl] != key) sl = (sl + 1) & (eh - 1);
                if (!ekey[sl]) {
                    if (nv >= vmax) { ok = 0; InterlockedIncrement(&g_uh.too_big); break; }
                    float u = uh_along(f, qv + lo * 3, qv + hi * 3, fv[lo] - at_cut, fv[hi] - at_cut), *x = v + nv * 8;
                    const float *pl = v + lo * 8, *ph = v + hi * 8;
                    for (int j = 0; j < 8; j++) x[j] = pl[j] + u * (ph[j] - pl[j]);
                    float nl = sqrtf(x[3] * x[3] + x[4] * x[4] + x[5] * x[5]);
                    if (nl > 1e-6f) x[3] /= nl, x[4] /= nl, x[5] /= nl;
                    for (int j = 0; j < 3; j++) qv[nv * 3 + j] = qv[lo * 3 + j] + u * (qv[hi * 3 + j] - qv[lo * 3 + j]);
                    fv[nv] = fv[lo] + u * (fv[hi] - fv[lo]);
                    rlo[nv - n] = lo, rhi[nv - n] = hi, ru[nv - n] = u;
                    ekey[sl] = key, ev[sl] = (WORD)nv++;
                }
                if (ia) out_at = nn2;   // (leaving: the cut's edge runs from this corner to the next)
                nx[nn2++] = ev[sl];
            }
            if (!ok) break;
            if (out_at >= 0 && nn2 >= 3 && hull[c3[0]] && g_uh.nseg < UH_SEGS) {   // the cut's edge, in the part's own space
                WORD ca = nx[out_at], cb = nx[(out_at + 1) % nn2];                   // (uh_make turns it into the root's)
                float *sg = g_uh.seg[g_uh.nseg];
                memcpy(sg, v + ca * 8, 3 * sizeof(float)), memcpy(sg + 3, v + cb * 8, 3 * sizeof(float));
                g_uh.segb[g_uh.nseg++] = (uint8_t)(b | (hull[c3[0]] & 2));
            }
            memcpy(poly, nx, (size_t)nn2 * sizeof *nx), np = nn2;
        }
        if (!ok || np < 3) continue;
        int s0 = 0;
        while (s0 < np && poly[s0] >= n) s0++;   // (a filled bottom's triangle takes its first corner's texel: an old one)
        if (s0 == np) s0 = 0;
        for (int k2 = 1; k2 + 1 < np; k2++)
            o[(*no)++] = poly[s0], o[(*no)++] = poly[(s0 + k2) % np], o[(*no)++] = poly[(s0 + k2 + 1) % np];
    }
    if (ok) {
        out->m = e->m, out->mat = e->mat, out->nv = nv, out->ni = nn + nb, out->cap_at = nn;
        out->v = v, out->idx = malloc((nn + nb + 1) * sizeof *out->idx);
        out->n0 = n, out->nfr = model_get_frames(e->m), out->fr = out->nfr ? calloc(out->nfr, sizeof *out->fr) : NULL;
        out->rlo = rlo, out->rhi = rhi, out->ru = ru;
        if (out->idx) { memcpy(out->idx, norm, nn * sizeof *norm); memcpy(out->idx + nn, bot, nb * sizeof *bot); v = NULL, rlo = rhi = NULL, ru = NULL; }
        else { out->rlo = out->rhi = NULL, out->ru = NULL; free(out->fr), out->fr = NULL, out->nfr = 0; ok = 0; }
    }
    free(v), free(fv), free(qv), free(norm), free(bot), free(ekey), free(ev), free(rlo), free(rhi), free(ru);
    return ok;
}
// the ears of an outline in the plane (p: its corners' u, w): triangles of its corner numbers into out; their count
internal int uh_ears(const float (*p)[2], int n, int *loop, int *out, int max) {
    float area = 0.0f;
    int made = 0;
    for (int i = 0; i < n; i++) area += p[loop[i]][0] * p[loop[(i + 1) % n]][1] - p[loop[(i + 1) % n]][0] * p[loop[i]][1];
    if (fabsf(area) < 1e-9f) return 0;
    while (n >= 3 && made + 3 <= max) {
        int at = -1;
        for (int i = 0; i < n && at < 0; i++) {
            const float *a = p[loop[(i + n - 1) % n]], *b = p[loop[i]], *c = p[loop[(i + 1) % n]];
            float turn = (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0]);
            if (turn * area <= 0.0f && n > 3) continue;
            int inside = 0;
            for (int j = 0; j < n && !inside; j++) {
                if (j == i || j == (i + 1) % n || j == (i + n - 1) % n) continue;
                const float *x = p[loop[j]];
                float d1 = (b[0] - a[0]) * (x[1] - a[1]) - (b[1] - a[1]) * (x[0] - a[0]);
                float d2 = (c[0] - b[0]) * (x[1] - b[1]) - (c[1] - b[1]) * (x[0] - b[0]);
                float d3 = (a[0] - c[0]) * (x[1] - c[1]) - (a[1] - c[1]) * (x[0] - c[0]);
                inside = (d1 > 0 && d2 > 0 && d3 > 0) || (d1 < 0 && d2 < 0 && d3 < 0);
            }
            if (!inside) at = i;
        }
        if (at < 0) break;   // (an outline that crosses itself: what is filled stays)
        out[made++] = loop[(at + n - 1) % n], out[made++] = loop[at], out[made++] = loop[(at + 1) % n];
        for (int i = at; i + 1 < n; i++) loop[i] = loop[i + 1];
        n--;
    }
    return made;
}
// the filling of the cut's edges (g_uh.seg, root space): outlines chained by their corners' places - each cut's apart -,
// filled facing out of the piece at their cut (way: the side the model's triangles face, +1 or -1, by their normals)
internal void uh_fill(uh_half *h, const uh_frame *f, float way) {
    int np = 0, nseg = g_uh.nseg;
    float (*pt)[3] = malloc((size_t)nseg * 2 * sizeof *pt), (*p2)[2] = malloc((size_t)nseg * 2 * sizeof *p2);
    int *next = malloc((size_t)nseg * 2 * sizeof *next), *has_prev = calloc((size_t)nseg * 2, sizeof *has_prev);
    int *done = calloc((size_t)nseg * 2, sizeof *done), *loop = malloc(UH_LOOP * sizeof *loop), *tri = malloc(3 * UH_LOOP * sizeof *tri);
    int *chain = malloc((size_t)nseg * 2 * sizeof *chain), *start = malloc(((size_t)nseg * 2 + 1) * sizeof *start), *open = malloc((size_t)nseg * 2 * sizeof *open);
    uint8_t *pb = malloc((size_t)nseg * 2);   // a corner's cut (+ 2: g_uh.segb)
    float *cv = malloc((size_t)nseg * 2 * 8 * sizeof *cv);
    WORD *ci = malloc((size_t)nseg * 6 * sizeof *ci);
    uint32_t cni = 0;
    if (!pt || !p2 || !next || !has_prev || !done || !loop || !tri || !chain || !start || !open || !cv || !ci || !pb || !nseg) goto end;
    for (int s = 0; s < nseg; s++) {   // the corners: one place, one corner (few: a plain search)
        int id[2];
        for (int k = 0; k < 2; k++) {
            const float *x = g_uh.seg[s] + k * 3;
            int j = 0;
            while (j < np && !(pb[j] == g_uh.segb[s] && uh_same(pt[j], x))) j++;
            if (j == np) memcpy(pt[np], x, sizeof pt[np]), next[np] = -1, pb[np] = g_uh.segb[s], np++;
            id[k] = j;
        }
        if (id[0] == id[1]) continue;
        if (next[id[0]] < 0) next[id[0]] = id[1], has_prev[id[1]] = 1;
    }
    int nc = 0, at = 0;   // the chains: the open ones first (from a corner nothing leads to), then the closed
    for (int pass = 0; pass < 2; pass++)
        for (int s = 0; s < np; s++) {
            if (done[s] || next[s] < 0 || (!pass && has_prev[s])) continue;
            start[nc] = at, open[nc] = !pass;
            for (int p = s; p >= 0 && !done[p]; p = next[p]) done[p] = 1, chain[at++] = p;
            nc++;
        }
    start[nc] = at;
    for (int i = 0; i < np; i++) {
        p2[i][0] = pt[i][0] * f->across[0] + pt[i][1] * f->across[1] + pt[i][2] * f->across[2];
        p2[i][1] = pt[i][0] * f->up[0] + pt[i][1] * f->up[1] + pt[i][2] * f->up[2];
    }
    int *used = done;   // (again: a chain joined to another)
    memset(used, 0, (size_t)nc * sizeof *used);
    for (int c = 0; c < nc; c++) {
        if (used[c]) continue;
        used[c] = 1;
        int n = 0;
        for (int k = start[c]; k < start[c + 1] && n < UH_LOOP; k++) loop[n++] = chain[k];
        while (open[c] && n < UH_LOOP) {   // an open one: the next open one whose start lies by its end
            int best = -1;
            float bd = UH_JOIN * f->len;
            for (int o = 0; o < nc; o++) {
                if (used[o] || !open[o] || pb[chain[start[o]]] != pb[chain[start[c]]]) continue;
                const float *a = pt[loop[n - 1]], *b = pt[chain[start[o]]];
                float d = sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
                if (d < bd) bd = d, best = o;
            }
            if (best < 0) break;
            used[best] = 1;
            for (int k = start[best]; k < start[best + 1] && n < UH_LOOP; k++) loop[n++] = chain[k];
        }
        if (n < 3) continue;
        if (pb[chain[start[c]]] & 2) {   // (a piece standing out of the hull: an oar bank's edge is no outline, a sheet's of two sides one of no width)
            float area = 0.0f, round = 0.0f;
            for (int k = 0; k < n; k++) {
                const float *x = p2[loop[k]], *y = p2[loop[(k + 1) % n]];
                area += 0.5f * (x[0] * y[1] - y[0] * x[1]), round += sqrtf((y[0] - x[0]) * (y[0] - x[0]) + (y[1] - x[1]) * (y[1] - x[1]));
            }
            if (open[c] || fabsf(area) < UH_THIN * round * round) continue;
        }
        int made = uh_ears((const float (*)[2])p2, n, loop, tri, 3 * UH_LOOP);
        float sgn = pb[chain[start[c]]] & 1 ? 1.0f : -1.0f, out[3] = { sgn * f->n[0], sgn * f->n[1], sgn * f->n[2] };   // (out of the piece)
        for (int k = 0; k + 2 < made; k += 3) {
            const float *a = pt[tri[k]], *b = pt[tri[k + 1]], *d = pt[tri[k + 2]];
            float e1[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, e2[3] = { d[0] - a[0], d[1] - a[1], d[2] - a[2] };
            float x[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
            int flip = (x[0] * out[0] + x[1] * out[1] + x[2] * out[2]) * way < 0.0f;
            ci[cni++] = (WORD)tri[k], ci[cni++] = (WORD)tri[k + (flip ? 2 : 1)], ci[cni++] = (WORD)tri[k + (flip ? 1 : 2)];
        }
    }
    if (cni && np <= MO_MAX_VERTS) {
        for (int i = 0; i < np; i++) {
            float *x = cv + i * 8;
            float sgn = pb[i] & 1 ? 1.0f : -1.0f;
            memcpy(x, pt[i], 3 * sizeof(float));
            for (int j = 0; j < 3; j++) x[3 + j] = sgn * f->n[j];
            x[6] = p2[i][0] / f->len * UH_CAP_UV, x[7] = p2[i][1] / f->len * UH_CAP_UV;
        }
        h->cv = cv, h->ci = ci, h->cnv = (uint32_t)np, h->cni = cni;
        cv = NULL, ci = NULL;
        InterlockedIncrement(&g_uh.caps);
    }
end:
    free(pt), free(p2), free(next), free(has_prev), free(done), free(loop), free(tri), free(chain), free(start), free(open), free(cv), free(ci), free(pb);
}
// a half that can't be made: its parts given up, never drawn (the slot kept: not tried again at every draw)
internal const char *uh_name(int half) { return half == 1 ? "bow" : half == 2 ? "stern" : "middle"; }
internal void uh_fail(uh_half *h, const char *why) {
    for (int i = 0; i < h->np; i++) free(h->piece[i].v), free(h->piece[i].idx);
    h->np = 0, h->state = UH_NOT;
    if (InterlockedIncrement(&g_uh.failed) <= 16 && g_log)
        log_locked("# wrecks: a ship's half (serial %u, %s) not made: %s (%d parts taken)\n", h->serial, uh_name(h->half), why, g_uh.nt);
}
// THE MODEL'S PIECES, JOINED BY DISTANCE (the player, 2026-11-13, of the broken halves: "many have small bug, maybe the
// models should merge by distance? first before your breaking algorytm"): a piece is the triangles joined by their
// corners - of every part, its vertices within UH_WELD of the length of one another one (a part laid against the hull with
// a gap, or in another material, was a piece of its own: shorter than the hull, kept whole by the half its middle lies
// in, it stood out over the break). By its piece each vertex is cut or kept whole (mode: 1 kept, 0 left out, 2 cut), and
// its cut's edges fill the break only when the piece reaches under the hull's top (hull: the rigging joined to the hull
// is cut where it crosses, its edges no filling). A bank of oars is a sheet at the hull's side, joined to it by the
// distance: cut with it, its edge was closed as the hull's own - a wooden face from the hull to the oars' tips (the
// player, 2026-12-19: "the rudders are alsoclosed of with a face on breaking up, wich looks wrong"). So the triangles'
// own pieces (joined by SP_WELD, as ship_masts.c takes a ship apart) tell them: one that reaches over UH_OUT of the hull's
// own half beam out has its edges apart (hull: 3), filled only where they close by themselves (a wing is a body, its cut
// an outline). Each part's list (its bottom filled) into L, cn. The pieces across the
// break kept whole; -1: no memory
#define UH_WELD 0.01f
#define UH_OUT 1.15f
internal int uh_pieces(const uh_frame *f, float *const *q, float *const *F, const WORD **L, DWORD *cn, uint8_t **mode, uint8_t **hull) {
    int nt = g_uh.nt, whole = 0;
    uint32_t at[UH_PARTS + 1], N = 0;
    for (int i = 0; i < nt; i++) at[i] = N, N += g_uh.t[i].n;
    at[nt] = N;
    uint32_t hn = 1;
    while (hn < 2 * N) hn <<= 1;
    int *up = malloc(N * sizeof *up), *own = malloc(N * sizeof *own), *head = malloc(hn * sizeof *head), *next = malloc(N * sizeof *next);
    int32_t (*key)[3] = malloc(hn * sizeof *key), (*cellv)[3] = malloc(N * sizeof *cellv);
    float *st = malloc((size_t)N * 6 * sizeof *st);   // a piece's: lowest, across lo / hi, F lo / hi / sum
    uint32_t *cnt = calloc(N, sizeof *cnt);
    const float **qq = malloc(N * sizeof *qq), **ff = malloc(N * sizeof *ff);
    float (*ob)[5] = malloc(N * sizeof *ob);   // an own piece's: lowest, across lo / hi, F lo / hi
    int ok = up && own && ob && head && next && key && cellv && st && cnt && qq && ff;
    for (int i = 0; ok && i < nt; i++) {
        mode[i] = malloc(g_uh.t[i].n), hull[i] = malloc(g_uh.t[i].n);
        if (!mode[i] || !hull[i]) ok = 0;
    }
    const sm_ship *ms = g_smd ? g_smd->ship : NULL;
    if (ok) {
        float wd = UH_WELD * f->len, wo = SP_WELD * f->len;
        for (uint32_t h = 0; h < hn; h++) head[h] = -1;
        for (int i = 0; i < nt; i++)
            for (uint32_t j = 0; j < g_uh.t[i].n; j++) qq[at[i] + j] = q[i] + j * 3, ff[at[i] + j] = F[i] + j;
        for (uint32_t v = 0; v < N; v++) {   // each vertex joined to those before it within wd (a grid of wd: the 27 cells round)
            up[v] = own[v] = (int)v;
            int32_t c[3];
            for (int a = 0; a < 3; a++) c[a] = (int32_t)floorf(qq[v][a] / wd), cellv[v][a] = c[a];
            for (int dx = -1; dx <= 1; dx++)
                for (int dy = -1; dy <= 1; dy++)
                    for (int dz = -1; dz <= 1; dz++) {
                        int32_t n3[3] = { c[0] + dx, c[1] + dy, c[2] + dz };
                        uint32_t h = ((uint32_t)n3[0] * 73856093u ^ (uint32_t)n3[1] * 19349663u ^ (uint32_t)n3[2] * 83492791u) & (hn - 1);
                        for (; head[h] >= 0; h = (h + 1) & (hn - 1)) {
                            if (memcmp(key[h], n3, sizeof n3)) continue;
                            for (int o = head[h]; o >= 0; o = next[o]) {
                                float d2 = 0.0f;
                                for (int a = 0; a < 3; a++) d2 += (qq[v][a] - qq[o][a]) * (qq[v][a] - qq[o][a]);
                                if (d2 <= wd * wd) up[uf_find(up, (int)v)] = uf_find(up, o);
                                if (d2 <= wo * wo) own[uf_find(own, (int)v)] = uf_find(own, o);
                            }
                            break;
                        }
                    }
            uint32_t h = ((uint32_t)c[0] * 73856093u ^ (uint32_t)c[1] * 19349663u ^ (uint32_t)c[2] * 83492791u) & (hn - 1);
            while (head[h] >= 0 && memcmp(key[h], c, sizeof c)) h = (h + 1) & (hn - 1);
            if (head[h] < 0) memcpy(key[h], c, sizeof c), next[v] = -1;
            else next[v] = head[h];
            head[h] = (int)v;
        }
        for (int i = 0; i < nt; i++) {   // each triangle's corners one piece (the part's list: its bottom filled)
            const uh_taken *e = &g_uh.t[i];
            cn[i] = e->ni;
            RD_LOCK();
            L[i] = in_capped(e->m, e->mat, e->idx, e->ni, e->v, e->n, &cn[i]);
            RD_UNLOCK();
            for (DWORD t = 0; t + 2 < cn[i]; t += 3) {
                if (L[i][t] >= e->n || L[i][t + 1] >= e->n || L[i][t + 2] >= e->n) continue;
                int a = uf_find(up, (int)(at[i] + L[i][t]));
                up[uf_find(up, (int)(at[i] + L[i][t + 1]))] = a;
                up[uf_find(up, (int)(at[i] + L[i][t + 2]))] = uf_find(up, a);
                // (not over the filled bottom's: an oar bank's could be tied to the hull)
                for (int k = 1; k < 3 && t < e->ni; k++) own[uf_find(own, (int)(at[i] + L[i][t + k]))] = uf_find(own, (int)(at[i] + L[i][t]));
            }
        }
        for (uint32_t v = 0; v < N; v++) ob[v][0] = ob[v][1] = ob[v][3] = 1e30f, ob[v][2] = ob[v][4] = -1e30f;
        for (uint32_t v = 0; v < N; v++) {
            int r = uf_find(up, (int)v);
            const float *y = qq[v];
            float *p = st + r * 6, a = y[0] * f->across[0] + y[1] * f->across[1] + y[2] * f->across[2];
            float z = y[0] * f->up[0] + y[1] * f->up[1] + y[2] * f->up[2], Fv = *ff[v];
            if (!cnt[r]++) p[0] = z, p[1] = p[2] = a, p[3] = p[4] = Fv, p[5] = 0.0f;
            p[0] = fminf(p[0], z), p[1] = fminf(p[1], a), p[2] = fmaxf(p[2], a), p[3] = fminf(p[3], Fv), p[4] = fmaxf(p[4], Fv), p[5] += Fv;
            float *b = ob[uf_find(own, (int)v)];
            b[0] = fminf(b[0], z), b[1] = fminf(b[1], a), b[2] = fmaxf(b[2], a), b[3] = fminf(b[3], Fv), b[4] = fmaxf(b[4], Fv);
        }
        float hmid = 0.0f, hout = 1e30f, best = 0.0f;   // the hull's own piece: the longest across the middle under its top
        for (uint32_t v = 0; v < N; v++) {
            const float *b = ob[v];
            if (b[0] < f->deck && b[1] < f->mid && b[2] > f->mid && b[4] - b[3] > best) best = b[4] - b[3], hmid = 0.5f * (b[1] + b[2]), hout = UH_OUT * 0.5f * (b[2] - b[1]);
        }
        for (int i = 0; i < nt; i++)
            for (uint32_t j = 0; j < g_uh.t[i].n; j++) {
                int r = uf_find(up, (int)(at[i] + j));
                const float *p = st + r * 6;
                float along = p[4] - p[3];
                int crosses = (p[3] < f->cut[0] && p[4] >= f->cut[0]) || (p[3] < f->cut[1] && p[4] >= f->cut[1]);
                int cut = crosses && (along >= UH_LONG_ANY * f->len || (p[0] < f->deck && (along >= UH_LONG * f->len || p[2] - p[1] >= UH_WIDE * f->beam)));
                float mid = p[5] / (float)cnt[r];
                // (a mast's yards and sails with it, by its foot: by their own middles a stay of it stayed on the other half)
                const uint8_t *gr = !cut && ms && g_uh.t[i].m == ms->m ? sm_groups(ms, g_uh.t[i].mat) : NULL;
                if (gr && gr[j]) {
                    const float *ft = ms->mast[gr[j] - 1].foot;
                    mid = f->n[0] * ft[0] + f->n[1] * ft[1] + f->n[2] * ft[2] + f->d;
                }
                mode[i][j] = (uint8_t)(cut ? 2 : mid >= f->cut[0] && mid < f->cut[1]);
                const float *b = ob[uf_find(own, (int)(at[i] + j))];
                hull[i][j] = (uint8_t)(p[0] < f->deck ? b[2] - hmid > hout || hmid - b[1] > hout ? 3 : 1 : 0);
                if (crosses && !cut && r == (int)(at[i] + j)) whole++;
            }
    }
    free(up), free(own), free(ob), free(head), free(next), free(key), free(cellv), free(st), free(cnt), free(qq), free(ff);
    return ok ? whole : -1;
}
// the half's model of the parts taken (g_uh.t), the break's plane in the world (cl): UH_OK, UH_NOT - or UH_NEW again when
// the walk gave nothing (not drawn: tried at the next)
internal void uh_make(uh_half *h, const ud_clip *cl) {
    const uh_taken *rt = NULL;
    for (int i = 0; i < g_uh.nt && !rt; i++) if (g_uh.t[i].m == h->root) rt = &g_uh.t[i];
    if (!rt) { if (g_uh.nt) uh_fail(h, "no part of its root model"); return; }
    const float *w = &rt->w._11;
    float a = w[0], b = w[1], c = w[2], d = w[4], e = w[5], f3 = w[6], g = w[8], hh = w[9], k = w[10];
    float det = a * (e * k - f3 * hh) - b * (d * k - f3 * g) + c * (d * hh - e * g);
    if (fabsf(det) < 1e-12f) { uh_fail(h, "its root's world has no inverse"); return; }
    float inv[9] = { (e * k - f3 * hh) / det, (c * hh - b * k) / det, (b * f3 - c * e) / det,
                     (f3 * g - d * k) / det, (a * k - c * g) / det, (c * d - a * f3) / det,
                     (d * hh - e * g) / det, (b * g - a * hh) / det, (a * e - b * d) / det };
    uh_frame fr;
    memset(&fr, 0, sizeof fr);
    float len = 0.0f;
    for (int j = 0; j < 3; j++) fr.n[j] = w[j * 4] * cl->pl[0] + w[j * 4 + 1] * cl->pl[1] + w[j * 4 + 2] * cl->pl[2], len += fr.n[j] * fr.n[j];
    fr.d = cl->pl[3] + w[12] * cl->pl[0] + w[13] * cl->pl[1] + w[14] * cl->pl[2];
    len = sqrtf(len);
    if (len < 1e-9f) { uh_fail(h, "no plane"); return; }
    for (int j = 0; j < 3; j++) fr.n[j] /= len;   // (F in the model's units: the tag's in tiles)
    fr.d /= len;
    fr.cut[0] = cl->lo <= -UH_OPEN ? -1e30f : cl->lo / len, fr.cut[1] = cl->hi >= UH_OPEN ? 1e30f : cl->hi / len;
    float zu = fr.n[2], ul = 0.0f;
    for (int j = 0; j < 3; j++) fr.up[j] = (j == 2 ? 1.0f : 0.0f) - zu * fr.n[j], ul += fr.up[j] * fr.up[j];
    ul = sqrtf(ul);
    for (int j = 0; j < 3; j++) fr.up[j] /= ul > 1e-6f ? ul : 1.0f;
    fr.across[0] = fr.up[1] * fr.n[2] - fr.up[2] * fr.n[1], fr.across[1] = fr.up[2] * fr.n[0] - fr.up[0] * fr.n[2], fr.across[2] = fr.up[0] * fr.n[1] - fr.up[1] * fr.n[0];
    fr.deck = cl->deck;
    // every part's vertices into the root's space, their F; the length, the beam under the hull's top
    float *q[UH_PARTS], *F[UH_PARTS], flo = 1e30f, fhi = -1e30f, blo = 1e30f, bhi = -1e30f, way = 0.0f;
    int ok = 1;
    for (int i = 0; i < g_uh.nt; i++) {
        const uh_taken *t = &g_uh.t[i];
        q[i] = malloc((size_t)t->n * 3 * sizeof(float)), F[i] = malloc((size_t)t->n * sizeof(float));
        if (!q[i] || !F[i]) { ok = 0; continue; }
        const float *tw = &t->w._11;
        for (uint32_t j = 0; j < t->n; j++) {
            const float *s = t->v + j * 8;
            float x[3];
            for (int r = 0; r < 3; r++) x[r] = s[0] * tw[r] + s[1] * tw[4 + r] + s[2] * tw[8 + r] + tw[12 + r];
            uh_to_root(w, inv, x, q[i] + j * 3);
            const float *y = q[i] + j * 3;
            F[i][j] = fr.n[0] * y[0] + fr.n[1] * y[1] + fr.n[2] * y[2] + fr.d;
            flo = fminf(flo, F[i][j]), fhi = fmaxf(fhi, F[i][j]);
            if (y[0] * fr.up[0] + y[1] * fr.up[1] + y[2] * fr.up[2] < fr.deck) {
                float u = y[0] * fr.across[0] + y[1] * fr.across[1] + y[2] * fr.across[2];
                blo = fminf(blo, u), bhi = fmaxf(bhi, u);
            }
        }
        if (t->m == h->root)   // the way the root's triangles face their normals (the filling the same)
            for (uint32_t j = 0; j + 2 < t->ni; j += 3) {
                if (t->idx[j] >= t->n || t->idx[j + 1] >= t->n || t->idx[j + 2] >= t->n) continue;
                const float *p0 = t->v + t->idx[j] * 8, *p1 = t->v + t->idx[j + 1] * 8, *p2 = t->v + t->idx[j + 2] * 8;
                float e1[3] = { p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2] }, e2[3] = { p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2] };
                float x[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
                way += x[0] * (p0[3] + p1[3] + p2[3]) + x[1] * (p0[4] + p1[4] + p2[4]) + x[2] * (p0[5] + p1[5] + p2[5]);
            }
    }
    fr.len = fhi > flo ? fhi - flo : 1.0f, fr.beam = bhi > blo ? bhi - blo : 0.0f, fr.mid = bhi > blo ? 0.5f * (blo + bhi) : 0.0f;
    const WORD *L[UH_PARTS];
    DWORD cn[UH_PARTS];
    uint8_t *mode[UH_PARTS], *hull[UH_PARTS];
    for (int i = 0; i < g_uh.nt; i++) mode[i] = hull[i] = NULL, L[i] = NULL, cn[i] = 0;
    int whole = ok ? uh_pieces(&fr, q, F, L, cn, mode, hull) : -1;
    if (whole < 0) ok = 0;
    g_uh.nseg = 0;
    h->np = 0, h->root_mat = rt->mat;
    for (int i = 0; ok && i < g_uh.nt; i++) {
        uh_piece *pc = &h->piece[h->np];
        memset(pc, 0, sizeof *pc);
        pc->m = g_uh.t[i].m, pc->mat = g_uh.t[i].mat;
        int seg0 = g_uh.nseg;
        if (uh_cut(&fr, &g_uh.t[i], q[i], F[i], L[i], cn[i], mode[i], hull[i], pc)) {
            // the cut's corners into the root's space: uh_cut wrote them in the part's own (its blended vertices)
            const float *tw = &g_uh.t[i].w._11;
            for (int s = seg0; s < g_uh.nseg; s++)
                for (int k2 = 0; k2 < 2; k2++) {
                    float *y = g_uh.seg[s] + k2 * 3, x[3];
                    for (int r = 0; r < 3; r++) x[r] = y[0] * tw[r] + y[1] * tw[4 + r] + y[2] * tw[8 + r] + tw[12 + r];
                    uh_to_root(w, inv, x, y);
                }
            if (g_uh.nseg > seg0) InterlockedIncrement(&g_uh.parts_cut);
        } else memset(pc, 0, sizeof *pc), pc->m = g_uh.t[i].m, pc->mat = g_uh.t[i].mat, g_uh.nseg = seg0;   // (left out)
        h->np++;
    }
    for (int i = 0; i < g_uh.nt; i++) free(q[i]), free(F[i]), free(mode[i]), free(hull[i]);
    if (!ok) { uh_fail(h, "no memory"); return; }
    uh_fill(h, &fr, way >= 0.0f ? 1.0f : -1.0f);
    h->state = UH_OK;
    InterlockedIncrement(&g_uh.made);
    if (g_log && g_uh.made <= 16)
        log_locked("# wrecks: a ship's half (serial %u, %s) made: %d parts, %d of the cut's edges, its filling %u triangles; length %.3f, beam %.3f; %d pieces across the break kept whole\n",
                   h->serial, uh_name(h->half), h->np, g_uh.nseg, h->cni / 3, (double)fr.len, (double)fr.beam, whole);
}
internal int ud_draw_whole(void *rec);
// a record's draw, a half's of its own model: one the mod can't draw is left out, not drawn whole by the game's draw
internal int ud_draw(void *rec) {
    const ud_clip *cl = ud_clip_of(rec);
    g_smd = sm_tag_of(rec, g_sil_gen);
    if (!cl) {
        if (g_smd && !g_smd->ship) g_in_loose = g_smd->part, g_in_seat = g_smd->seat, g_smd = NULL;
        g_smd_on = g_smd != NULL;
        int drawn = ud_draw_whole(rec);
        g_smd_on = 0, g_smd = NULL, g_in_loose = NULL;
        return drawn;
    }
    ee_dmg_model *g = draw_record_get_gfx(rec);
    ee_model *m = g ? graphics_anim_model(g, draw_record_get_anim(rec)) : NULL;
    uh_half *h = m ? uh_find(cl->serial, cl->cuts, cl->half, m) : NULL;
    if (!h) return 1;
    g_uh.cur = h, g_uh_on = 1;
    if (h->state == UH_NEW) {
        g_uh.take = g_uh_take = 1, g_uh.nt = 0;
        ud_draw_whole(rec);
        g_uh.take = g_uh_take = 0;
        uh_make(h, cl);
    }
    if (h->state == UH_OK) h->cap_drawn = 0, ud_draw_whole(rec);
    g_uh_on = 0, g_uh.cur = NULL, g_smd = NULL;
    return 1;
}
internal int ud_draw_whole(void *rec) {
    ee_dmg_model *g = draw_record_get_gfx(rec);
    if (!g) return 0;
    if (!*dmg_model_drawable_at(g) || !(draw_record_get_scale(rec) > *(const float *)engine_display_float_zero_at())) return 1;
    ee_dmg_model *gb = draw_record_get_gfx_built(rec);
    if (gb && *dmg_model_drawable_at(gb) && dmg_model_get_built_model(gb)) return ud_fell(UD_BUILT);
    int bent = bl_noted(g);
    int anim = draw_record_get_anim(rec);
    ee_model *m = graphics_anim_model(g, anim);
    float op = draw_record_get_opacity(rec), bias;
    int burnt = g_ud_death_tex && (sil_of(rec) == SIL_WRECK || sil_of(rec) == SIL_BURNT);
    in_rec r = { draw_record_transform_at(rec), draw_record_get_scale(rec),
                 { (uint32_t)draw_record_get_frame(rec), (uint32_t)draw_record_get_next_frame(rec),
                   *engine_display_frame_blending_at() ? draw_record_get_fraction(rec) : 0.0f, op, NULL },
                 burnt ? g_ud_death_tex : graphics_anim_texture(g, anim), m ? model_get_material_count(m) : 0, 0, 0 };
    if (bent && r.pose.frac != 0) return ud_fell(UD_BENT);
    if (bent) ub_ground();   // (a kept record doesn't ask for its copy: the ground's changes looked at here)
    if (!in_can(*game_camera_fixed_at()) || !in_init()) return ud_fell(UD_CANT);
    kt_tree *k = m ? kr_find(rec, g, m, anim, &r) : NULL;   // kept: no test of its model, no lookup of its bent copy
    if (k && k->state == KT_OK) {
        if (bent && k->ub_marks != g_ub.marks) {   // the ground changed somewhere: its copy looked up, bent again if marked
            float t[16], place[12];
            in_local(m, r.outer, r.scale, &r.pose, t);
            ub_get(m, r.pose.frame, t, ub_is_card(rec, g) ? ub_card(r.outer, place) : NULL);
            k->ub_marks = g_ub.marks;
        }
        return ud_set(rec, g, m, anim, op, &bias) ? kr_parts(k, &r, bias) : ud_fell(UD_CANT);
    }
    if (!m || !in_model_ok(m, &r.pose, 1)) {
        if (k) k->state = KT_NOT;
        return ud_fell(UD_MODEL_NOT);
    }
    if (bent) {   // its bent frame kept (the root's transformation as the walk makes it)
        float t[16], place[12];
        in_local(m, r.outer, r.scale, &r.pose, t);
        const ub_entry *e = ub_get(m, r.pose.frame, t, ub_is_card(rec, g) ? ub_card(r.outer, place) : NULL);
        if (!e) return ud_fell(UD_BENT);
        r.pose.va = e->v;
        r.decal = e->decal;
        g_ud.bent = 1;
        if (g_in_capture && e->v) {   // compared: the kept copy against one bent now
            uint32_t nv = vertices_get_count(model_get_vertices(m)[r.pose.frame]);
            float *now = malloc((size_t)nv * 8 * sizeof(float));
            if (now && bl_bend_at(m, r.pose.frame, t, now) && memcmp(now, e->v, (size_t)nv * 8 * sizeof(float))) InterlockedIncrement(&g_ub.stale);
            free(now);
        }
    }
    if (!ud_set(rec, g, m, anim, op, &bias)) return ud_fell(UD_CANT);
    if (k) {   // a new one: taken from the walk, then drawn kept
        kt_make(k, &r, bias);
        if (k->state == KT_OK) return kr_parts(k, &r, bias);
    }
    return in_draw_rec(m, &r, bias) ? 1 : ud_fell(UD_BENT);
}
internal int kt_pipe(char *out, const char *arg) {
    if (!strcmp(arg, "on") || !strcmp(arg, "off")) {
        g_kt.force = arg[1] == 'n';
        REPLY("the trees kept %s\n", g_kt.force ? "on" : "off");
        return 1;
    }
    if (arg[0]) { REPLY("error: usage: picture kept [on | off]\n"); return 1; }
    REPLY("the trees kept: %s; %lu in the table of %lu, %lu parts (%ld made, started over %ld times), drawn kept %ld (found by the guess %ld), by the walk %ld (",
          kt_on() ? "on" : "off", (unsigned long)g_kt.n, (unsigned long)g_kt.room, (unsigned long)g_kt.nparts, (long)g_kt.made, (long)g_kt.starts_over,
          (long)g_kt.drawn, (long)g_kt.guessed, (long)g_kt.walked);
    for (int i = 0; i < KT_REASONS; i++) REPLY("%s%s %ld", i ? ", " : "", k_kt_reason[i], (long)g_kt.reason[i]);
    REPLY("); records drawn kept %ld (made %ld), not to be kept %ld; taken again for their graphics' new load %ld, for a part changed under them %ld (walls remade in place %ld)\n",
          (long)g_kt.rec_drawn, (long)g_kt.rec_made, (long)g_kt.rec_not, (long)g_kt.reloads, (long)g_kt.changed, (long)g_kt.reshaped);
    return 1;
}
// render_silhouette.c's hook of the game's tree draw: 1 when it is drawn here
internal int ut_record(ee_ro_units *ro, float *at, void *rec) {
    int mode = ud_mode();
    if (!mode) return 0;
    if (mode == 1) {
        if (!kt_draw(at, rec)) { InterlockedIncrement(&g_ud.trees_game); return 0; }
        InterlockedIncrement(&g_ud.trees_own);
        return 1;
    }
    g_ud.side = 0; g_ud.n[0] = g_ud.n[1] = 0; g_ud.over = 0; g_ud.bent = 0;
    g_in_capture = 1;
    int mine = kt_draw(at, rec);
    g_ud.side = 1;
    g_in_capture = 2;
    LONG fell = g_in_fell;
    LONG walks = g_in_walks;
    ro_units_draw_tree(ro, at, rec);
    g_ud.fell = g_in_fell - fell, g_ud.walks = g_in_walks - walks;
    g_in_capture = 0;
    if (mine && !g_ud.over) ud_compare(rec, 1);
    return 1;
}
#else   // Linux, macOS: no own renderer; what collect.c, its remains and drawlist.c call of the record draw, all off
internal int ud_mode(void) { return 0; }   // the game's draw
internal ee_texture *g_ud_death_tex;
internal void kt_gfx_loads(ee_dmg_model *g) { (void)g; }
internal void ud_clip_tag(const void *rec, uint32_t gen, uint32_t serial, uint32_t cuts, int half, const float *pl,
                          float lo, float hi, float deck) {
    (void)rec; (void)gen; (void)serial; (void)cuts; (void)half; (void)pl; (void)lo; (void)hi; (void)deck;
}
internal int ud_cuts(void) { return 0; }
#endif
// THE TREES' OWN LIST (the pipe: picture trees on | off | (nothing: its counts); with the kept trees). The walk of the
// units' update (collect.c collect_walk) tested every tree on the view's tiles against the view, made its record and put
// it into two of the game's sort maps (the trees' and the shadows'), and the game's tree loop (EEROUnits.draw_trees, EE
// 0x50B235, AoC 0x515A50) set the lights and the blending for each before its draw - about 1.5 + 2.3 + 1 ms a frame for
// the 10 800 trees of the player's save, on top of the draw. A tree the walk can list here instead (collect.c tl_tree:
// every model let through the view's test, the casters off the screen collected - so the test is its tile's sight and its
// size -, whole, of one tile, not selected) gets its record in this list, filled as the game's would be, with the
// picker's entry and the ambient sounds' as before but in no sort map: the game's shadows' render object draws only
// blobs from that one, which the dynamic shadows don't draw. The list holds one user of each graphics it draws (the game's
// records one each), given back at the next walk and at the scene's release. One tree of the walk stays in the game's
// list, the anchor: right after the game's loop draws it, under the states it set for it - a whole tree's lights, no
// see-through blending - the list is drawn by the draw the game's would have made of each (ut_record), in the sort map's
// order (its graphics' key, then the walk's). The trees the player remembers on tiles out of sight (doppelgangers,
// collect.c tl_dopp) too: the game's loop lights a tree by its record's flag (+0x38: EE 0x50B2A9, AoC 0x515AC4 - the
// fogged lights, all of them halved, EE 0x504D17 / AoC 0x50FB74 instead of 0x504C8B / 0x50FAE8), so they have an anchor
// of their own, the walk's first such tree, and are drawn after it under its lights; the list's others after the normal
// anchor. Its room (g_tl.cap) is twice the small objects' (draw_limit's: 98 304 at its default), 32768 at the least: a
// Titanic map zoomed out lists 63 600 trees, which past a fixed 32768 were the game's list's again.
#define TL_MIN 32768
#define TL_NO_SWAY 0xFFFF
#define TL_GFX 256
internal struct {
    int force;              // the pipe's: 0 off, 1 on; -1: on
    int on;                 // this walk lists trees here
    uint8_t *rec;           // the records (DRAW_SMALL_REC each)
    uint32_t *key, *order;  // each's sort key; the draw's order
    uint16_t *swq;          // each's place in the sway's circle (its id's: render_tree_chunks.c), TL_NO_SWAY none
    uint32_t clock;         // the sway's clock the walk filled them with
    uint32_t n, cap;
    const void *anchor[2];  // the trees in the game's list the list is drawn after: a normal one's, a remembered one's
    int want[2];            // the walk's next such tree it can take is to be the anchor
    ee_dmg_model *gfx[TL_GFX];
    int ngfx;
    LONG walks, listed, fogged, drawn, normal, full;
} g_tl = { .force = -1 };
#ifdef _WIN32
internal int tl_on(void) { return (g_tl.force < 0 ? 1 : g_tl.force) && kt_on(); }
#else
internal int tl_on(void) { return 0; }   // Linux, macOS: no own renderer to draw the list; the list itself is plain C
#endif
// a graphics drawn from the list: a user of it held until the next walk
internal int tl_hold(ee_dmg_model *g) {
    for (int i = 0; i < g_tl.ngfx; i++) if (g_tl.gfx[i] == g) return 1;
    if (g_tl.ngfx >= TL_GFX) return 0;
    graphics_acquire(g);
    g_tl.gfx[g_tl.ngfx++] = g;
    return 1;
}
// the users given back and the list emptied (a walk's start, the scene's release)
internal void tl_clear(void) {
    for (int i = 0; i < g_tl.ngfx; i++) graphics_release(g_tl.gfx[i]);
    g_tl.ngfx = 0;
    g_tl.n = 0;
    g_tl.anchor[0] = g_tl.anchor[1] = NULL;
    g_tl.want[0] = g_tl.want[1] = 0;
}
#ifdef _WIN32   // the list's draw and the pipe: the own renderer's (render_silhouette.c, render_fxaa.c)
// the list's trees of an anchor drawn after it (render_silhouette.c's tree hook): the sort map's order by key - few
// keys, each's trees in the order listed
internal inline int tl_of(uint32_t i, int fog) { return (draw_small_record_get_flag(g_tl.rec + (size_t)i * DRAW_SMALL_REC) != 0) == fog; }
internal int tc_draw(ee_ro_units *ro, float *at, int fog);   // render_tree_chunks.c: 1 drawn there
internal void tl_after(ee_ro_units *ro, float *at, const void *rec) {
    int fog = rec == g_tl.anchor[0] ? 0 : rec == g_tl.anchor[1] ? 1 : -1;
    if (fog < 0 || !g_tl.n) return;
    if (tc_draw(ro, at, fog)) return;
    uint32_t keys[TL_GFX], at_k[TL_GFX], nk = 0, m = 0;
    for (uint32_t i = 0; i < g_tl.n; i++) {
        if (!tl_of(i, fog)) continue;
        uint32_t k = 0;
        while (k < nk && keys[k] != g_tl.key[i]) k++;
        if (k == nk) {
            if (nk == TL_GFX) { g_tl.key[i] = keys[0]; k = 0; }   // (more keys than room: drawn with the first's)
            else keys[nk] = g_tl.key[i], at_k[nk++] = 0;
        }
        at_k[k]++;
    }
    for (uint32_t a = 1; a < nk; a++)   // the keys ascending, their counts with them
        for (uint32_t b = a; b > 0 && keys[b - 1] > keys[b]; b--) {
            uint32_t t = keys[b]; keys[b] = keys[b - 1]; keys[b - 1] = t;
            t = at_k[b]; at_k[b] = at_k[b - 1]; at_k[b - 1] = t;
        }
    for (uint32_t k = 0, sum = 0; k < nk; k++) { uint32_t c = at_k[k]; at_k[k] = sum; sum += c; }
    for (uint32_t i = 0; i < g_tl.n; i++) {
        if (!tl_of(i, fog)) continue;
        uint32_t k = 0;
        while (keys[k] != g_tl.key[i]) k++;
        g_tl.order[at_k[k]++] = i;
        m++;
    }
    for (uint32_t i = 0; i < m; i++) {
        uint8_t *r = g_tl.rec + (size_t)g_tl.order[i] * DRAW_SMALL_REC;
        if (!ut_record(ro, at, r)) ro_units_draw_tree(ro, at, r);
    }
    InterlockedExchangeAdd(&g_tl.drawn, (LONG)m);
}
internal int tl_pipe(char *out, const char *arg) {
    if (!strcmp(arg, "on") || !strcmp(arg, "off")) {
        g_tl.force = arg[1] == 'n';
        REPLY("the trees' own list %s\n", g_tl.force ? "on" : "off");
        return 1;
    }
    if (arg[0]) { REPLY("error: usage: picture trees [on | off]\n"); return 1; }
    REPLY("the trees' own list: %s; %lu now, %d graphics held; walks %ld, listed %ld (remembered %ld), drawn %ld, left to the game's list %ld, full %ld\n",
          tl_on() ? "on" : "off", (unsigned long)g_tl.n, g_tl.ngfx, (long)g_tl.walks, (long)g_tl.listed, (long)g_tl.fogged, (long)g_tl.drawn,
          (long)g_tl.normal, (long)g_tl.full);
    return 1;
}
// the pipe: picture draw [game | own | check]
internal int um_pipe(char *out, const char *arg);   // collect_maps.c
internal int pd_pipe(char *out, const char *arg);   // render_effects.c
internal int tc_pipe(char *out, const char *arg);   // render_tree_chunks.c
internal int ud_pipe(char *out, const char *mode, const char *arg) {
    if (!strcmp(mode, "maps")) return um_pipe(out, arg);
    if (!strcmp(mode, "pieces")) return pd_pipe(out, arg);
    if (!strcmp(mode, "kept")) return kt_pipe(out, arg);
    if (!strcmp(mode, "trees")) return tl_pipe(out, arg);
    if (!strcmp(mode, "tchunks")) return tc_pipe(out, arg);
    if (strcmp(mode, "draw")) return 0;
    if (!strcmp(arg, "game") || !strcmp(arg, "own") || !strcmp(arg, "check")) {
        g_ud.force = arg[0] == 'g' ? 0 : arg[0] == 'o' ? 1 : 2;
        if (g_ud.force == 2) {
            g_ud.recs = g_ud.differ = g_ud.logged = g_ud.bents = g_ub.stale = 0;
            g_ud.worst = 0.0f;
            memset(g_ud.kind, 0, sizeof g_ud.kind);
        }
        REPLY("the units' records drawn by %s\n", arg[0] == 'g' ? "the game" : arg[0] == 'o' ? "the mod" : "both, compared");
        return 1;
    }
    if (arg[0]) { REPLY("error: usage: picture draw [game | own | check]\n"); return 1; }
    REPLY("the units' records: %s; by the mod %ld, left to the game %ld; trees by the mod %ld, left to the game %ld (", ud_mode() == 0 ? "the game's draw" : ud_mode() == 1 ? "the mod's draw" : "compared",
          (long)g_ud.own, (long)g_ud.game, (long)g_ud.trees_own, (long)g_ud.trees_game);
    for (int k = 0; k < UD_REASONS; k++) REPLY("%s%s %ld", k ? ", " : "", k_ud_reason[k], (long)g_ud.reason[k]);
    REPLY("); compared %ld, differ %ld (", (long)g_ud.recs, (long)g_ud.differ);
    for (int k = 0; k < UD_KINDS; k++) REPLY("%s%s %ld", k ? ", " : "", k_ud_kind[k], (long)g_ud.kind[k]);
    REPLY("), the places' largest difference %.2g; bent objects compared %ld, their kept copies %d (made %ld, the table full %ld times), stale %ld, made again for another model %ld, bent again where the ground changed %ld, turned with the camera %ld, %.1f MB; the game's effects told of its own ground changes %ld times\n",
          (double)g_ud.worst, (long)g_ud.bents, g_ub.n, (long)g_ub.made, (long)g_ub.full, (long)g_ub.stale, (long)g_ub.remade, (long)g_ub.rebent, (long)g_ub.turned, (double)g_ub.bytes / 1048576, (long)g_gc_fx_told);
    int bm, bg;
    long bleft;
    bl_counts(&bm, &bg, &bleft);
    REPLY("the bent objects' models noted %d (of %d graphics; models left out, the table full: %ld)\n", bm, bg, bleft);
    REPLY("draped on the ground: debris' parts made %ld, an earthquake's strips drawn %ld, left as they came (too many corners) %ld\n", (long)g_dr_made, (long)g_dr_strips, (long)g_dr_over);
    return 1;
}
#endif
