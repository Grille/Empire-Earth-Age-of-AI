// The own renderer's Direct3D 7 (render.c, docs/renderer.md): Direct3D7 (devices, vertex buffers, depth formats),
// the device (its states as the game sets them, Clear) and vertex buffers (memory the game writes, 36-byte vertices of
// FVF 0x152 in the game). The draws go to Direct3D 11 through one vertex and one pixel shader that do the fixed
// function the game uses: world-view-projection, directional lights with the material sources, vertex fog, texture
// stage 0's operations, alpha test and the colour key; the depth / blend / raster states and samplers are made once
// per combination, the vertices and indices of each draw copied into one upload buffer.
// Windows only, as render.c: on Linux and macOS the #else below stands in for what other files use of it, and the
// files included here give their own.

#ifdef _WIN32
// ---- vertex buffers ----
// The display DLLs' buffer is 2442 vertices (DX7Rasterizer::LockVB starts it over when fewer are left), and a ground
// material's draw writes all of its vertices from the start whatever their count: with the ground's margin
// (render_frame.c) the big ones - the grass's - went past it, written beyond the memory and their draws dropped. So
// each buffer has room for RD_VB_ROOM (an 88-tile region of one material: 47 000) and the draws are checked by it; and
// LockVB starts it over by that room (render.c render_display_loaded: by its own, a place past 2442 never started over).
#define RD_VB_ROOM 65536
typedef struct { void **vt; LONG refs; DWORD caps, fvf, n, stride, room; uint8_t *mem; } rd_vb;
internal DWORD rd_fvf_stride(DWORD fvf) {
    DWORD s = 0;
    switch (fvf & D3DFVF_POSITION_MASK) {
    case D3DFVF_XYZ: s = 12; break;
    case D3DFVF_XYZRHW: s = 16; break;
    case D3DFVF_XYZB1: s = 16; break;
    case D3DFVF_XYZB2: s = 20; break;
    case D3DFVF_XYZB3: s = 24; break;
    case D3DFVF_XYZB4: s = 28; break;
    case D3DFVF_XYZB5: s = 32; break;
    }
    if (fvf & D3DFVF_NORMAL) s += 12;
    if (fvf & D3DFVF_RESERVED1) s += 4;
    if (fvf & D3DFVF_DIFFUSE) s += 4;
    if (fvf & D3DFVF_SPECULAR) s += 4;
    DWORD tex = (fvf & D3DFVF_TEXCOUNT_MASK) >> D3DFVF_TEXCOUNT_SHIFT;
    for (DWORD i = 0; i < tex; i++) {
        DWORD f = (fvf >> (16 + i * 2)) & 3;   // D3DFVF_TEXCOORDSIZEn: 0 two, 1 three, 2 four, 3 one
        s += f == 0 ? 8 : f == 1 ? 12 : f == 2 ? 16 : 4;
    }
    return s;
}
internal HRESULT __stdcall rd_vb_qi(rd_vb *b, const GUID *iid, void **out) { (void)b; (void)iid; *out = NULL; return E_NOINTERFACE; }
internal ULONG __stdcall rd_vb_addref(rd_vb *b) { return (ULONG)InterlockedIncrement(&b->refs); }
internal ULONG __stdcall rd_vb_release(rd_vb *b) {
    LONG n = InterlockedDecrement(&b->refs);
    if (n > 0) return (ULONG)n;
    free(b->mem);
    free(b);
    return 0;
}
internal HRESULT __stdcall rd_vb_lock(rd_vb *b, DWORD flags, void **p, DWORD *size) {
    (void)flags;
    *p = b->mem;
    if (size) *size = b->n * b->stride;
    return D3D_OK;
}
internal HRESULT __stdcall rd_vb_unlock(rd_vb *b) { (void)b; return D3D_OK; }
internal HRESULT __stdcall rd_vb_get_desc(rd_vb *b, D3DVERTEXBUFFERDESC *d) {
    d->dwCaps = b->caps; d->dwFVF = b->fvf; d->dwNumVertices = b->n;
    return D3D_OK;
}
internal HRESULT __stdcall rd_vb_optimize(rd_vb *b, void *dev, DWORD flags) { (void)b; (void)dev; (void)flags; return D3D_OK; }

// ---- the device ----
#define RD_RS 256
#define RD_TSS 32
typedef struct {
    void **vt;
    LONG refs;
    rd_surface *target;
    D3DMATRIX world, view, proj;
    D3DVIEWPORT7 viewport;
    D3DMATERIAL7 material;
    D3DLIGHT7 light[8];
    int light_on[8];
    DWORD rs[RD_RS];
    DWORD tss[2][RD_TSS];
    rd_surface *tex[2];
    int in_scene;
    int sh_role;     // the draw's part in the dynamic shadows (render_shadows.c SH_), sh_b its size for the units' tint
    float sh_b;
    int sh_card;     // a tree: casts its card (render_shadows.c rd3_shadow_card), not itself
    int fog_world;   // follows the frame's world fog whatever its own fog states (THE FRAME'S WORLD FOG: a draw kept from another frame)
    int changed;   // states other than the world matrix set to other values since rd3_prepare last ran (RD_CH_)
    void *next;    // the devices alive (g_rd_devs)
} rd_device;
internal rd_device *g_rd_devs;   // the devices alive, the newest first: a surface going is forgotten by each (rd3_surface_gone)
// the game's render objects (spec engine_display.cs), the one drawing (its draw hooked: rd_render_objects_install)
enum { RO_TERRAIN, RO_SHADOWS, RO_UNITS, RO_WATER, RO_UI, RO_N };
internal const char *const k_ro_names[RO_N] = { "terrain", "shadows", "units", "water", "interface" };
internal int g_ro_cur = -1;
enum { RD_CH_VC = 1, RD_CH_RS = 2, RD_CH_TEX = 4, RD_CH_TARGET = 8 };   // transforms, viewport, lights, material: the vertex constants
internal volatile LONG g_rd_draws, g_rd_frames;
internal DWORD g_rd_minute_tick;
// time inside the draw calls (the game's thread) for the minute's line, by the processor's cycle counter: a
// QueryPerformanceCounter costs about 55 ns, and two a draw were 1.2 ms of the frame zoomed out (11 000 parts a frame);
// the line converts the cycles by the two counters' rate over its minute
internal inline LONGLONG rd_cyc(void) { return (LONGLONG)__rdtsc(); }
internal uint32_t g_rd_vgen;   // changes of a device's view or projection, and new devices (render_shadows.c keeps their product by it)
internal LONGLONG g_rd_draw_cyc, g_rd_draw_cyc_told;
// the draws of more vertices than the display DLL's own buffer holds (display_vb_vertices: a real Direct3D 7 one
// overrun; LockVB unpatched left its place past it for good - render.c render_display_loaded), by render object
// (RO_N: none), the most in one; and those past our room (dropped) - the minute's line
internal volatile LONG g_rd_vb_over[RO_N + 1], g_rd_vb_dropped;
internal DWORD g_rd_vb_most;
internal int rd_vb_fits(const rd_vb *vb, DWORD start, DWORD n) {
    if (n > display_vb_vertices()) {
        g_rd_vb_over[g_ro_cur >= 0 ? g_ro_cur : RO_N]++;
        if (n > g_rd_vb_most) g_rd_vb_most = n;
    }
    if (start + n <= vb->room) return 1;
    g_rd_vb_dropped++;
    return 0;
}
#else
// Linux, macOS: no own renderer - what the units' walk (collect.c), the editor's undo and the pipe read of it: no
// render object drawing, no frames, no batch, the world's lock never hooked (g_rwl_world NULL: its calls never made)
enum { RO_TERRAIN, RO_SHADOWS, RO_UNITS, RO_WATER, RO_UI, RO_N };
internal int g_ro_cur = -1;
internal volatile LONG g_rd_frames;
typedef struct { uint8_t fvf[36]; uint32_t w; } rb_vertex;
internal struct { rb_vertex *v; } g_rb;
typedef void (*rd_rwl_fn)(void *lock);
internal rd_rwl_fn g_rwl_read, g_rwl_runlock;
internal void *g_rwl_world;
internal int g_rwl_during_handoff;
internal volatile LONG g_rwl_nonstep, g_uc_in_during;
internal inline void rd_world_rebuild(int on) { (void)on; }
internal inline void cmd_rprobe(char *out, const char *args) {
    (void)args;
    REPLY("rprobe: needs the own renderer (Windows only)\n");
}
#endif
internal LONGLONG rd_qpc_ms(int ms) {
    static LONGLONG per_ms;
    if (!per_ms) { LARGE_INTEGER f; os_perf_freq(&f); per_ms = f.QuadPart / 1000; }
    return per_ms * ms;
}

#ifdef _WIN32
// ---- the 3D pipeline ----
// the vertex shader's constants (D3D7's row vectors: v * world * view * projection, row_major in HLSL); the world
// matrix and the material are the vertex's own (its draw's entry in the batch's table, rb_world), so draws that differ
// only in them batch
typedef struct {
    float vpm[16], view[16];   // view x projection, view
    float ldir[8][4], ldiff[8][4], lamb[8][4];
    float gamb[4];
    int32_t lit[4];   // lighting, lights, normalize normals
    int32_t src[4];   // diffuse, ambient, emissive from the vertex colour (1) or the material (0)
    float fog[4];     // mode (0 none, 1 exp, 2 exp2, 3 linear), start, end, density
    float vp[4];      // half a pixel in clip space (x, y), range fog
    float shm[16];    // the dynamic shadows (render_shadows.c): world -> the shadow map's u, v and depth
    float shk[4];     // the colour a shadow multiplies with (1 = none), w the strength
    float shp[4];     // the draw's role, the map's size, on (a map drawn), 1 / the map's depth range
    float shx[4], shy[4];   // the draw's x and y in the world, as shz (the hills' map)
    float shz[4];     // the draw's height in the world: its placed vertex (camera space for the ground) dotted with it
    float shl[4];     // the water's level, 1 / the depth a shadow fades out by under it, on (water seen this frame), the camera's height (the fog under the water: render_water.c)
    float shs[4];     // the game's light in the draw's space, w on: the ground's shadow weighed by how much it faces it
    float sha[4], shf[4];   // the units' ambient and the sun's colour: a shadow leaves a face its ambient part
} rd3_vcb;
// the pixel shader's: stage 0's colour op and arguments, texture bound; alpha op and arguments, alpha function
typedef struct {
    int32_t op[4], aop[4];
    float fogc[4], tf[4];
    float misc[4];   // alpha reference, fog on, colour key, the blend's kind (rd3_blend_kind)
    float shk[4];    // the dynamic shadows (the ground's, a decal's): their colour; the draw's role, a texel, on, the bias;
    float shd[4];
    float sht[4];    // the water's share of a shadow, shadows all on, a caster's bias, the older sun step's map's share (render_shadows.c THE SUN IN STEPS)
    float shh[4];    // the hills' map: the world's x, y -> u, v; the soft edge, the bias (tiles); on
    float wat[4], sea[4], wop[4], wfc[4];   // the water by its depth, the seabed's detail, the camera and 1 / the way through it that hides all, the colour under the water and the projection's depth term (render_water.c)
    float rfa[4], rfb[4];   // the reflections: strength, wobble, on, 1 / the depth of full strength; the picture's place on the target (render_water.c)
    float wav[4];    // the water's surface: its movement's phase and strength (render_ground.c), for the split at it (ps)
    float cau[4], cat[4];   // the caustics: strength (0 none), the pattern's units a tile, the wind's way (cos, sin); their time, the refraction's and the reflections' shift by the waves (tiles a unit of slope), the caustics on objects times this (render_water.c)
    float shb[16];   // the casters' map's u, v and depth -> the older sun step's
    float shn[4][4]; // the near maps' u, v from their main map's (scale, offset; x 0 none): this step's two, the older step's two (render_shadows.c THE CASCADES)
    float shq[4];    // ... their texels' spacing for the comparisons, the band at their edge faded into the next map, a map's share of their texture's width
} rd3_pcb;
// a draw's entry in the batch's table (the shaders' wt, 8 rows): its world matrix (_14: a tinted caster's size -
// render_shadows.c), its material's diffuse, ambient and emissive, and a blended draw's runs (render_morph.c). The
// units' draws alternate between two materials - the white of a model's parts and the player's colour of its banner
// parts -, and as a constant of the batch's the material ended it at every other draw: 12 000 batches a frame over the
// 8000-unit save's army (16 500 draws in 24 states, 21 changes of a state other than the material)
typedef struct { float m[16], diff[4], amb[4], emi[4], mo[4]; } rb_world;
// a blended draw's vertex (render_morph.c): its index has the top bit, its entry (mo: the two runs' places in the pool,
// the fraction; 18 bits, all set: the instance's) and the vertex in the run - the vertex buffer isn't read for it (the
// input assembler's read past the buffer gives zeros). Bit 30: a triangle of a ship's filled bottom (render_instance.c
// in_cap_make) - morph says so, and the pixel shader takes its first vertex's texel whole for all of it (cf)
// A fraction below 0 is a kept tree's (render_tree_chunks.c): -(1 + its place in the sway's circle), its sway the table's
// at that place and the clock's (swc.x)
#define RD3_MORPH_HLSL \
    "Buffer<float4> mp : register(t5);\n" \
    "cbuffer sw : register(b6) { float4 swt[90]; uint4 swc; };\n" \
    "uint morph(inout I i, uint id) { if (id < 0x80000000) return 0; uint s = (id >> 12) & 0x3FFFF, k = id & 0xFFF; if (s == 0x3FFFF) s = i.inst;" \
    " float4 m = wt.Load(s * 8 + 7); uint a = ((uint)m.x + k) * 2, b = ((uint)m.y + k) * 2;" \
    " if (m.z < 0) { uint q = ((uint)(-m.z) - 1 + swc.x) % 360; m.z = swt[q >> 2][q & 3]; }" \
    " float4 a0 = mp.Load(a), a1 = mp.Load(a + 1), b0 = mp.Load(b), b1 = mp.Load(b + 1);" \
    " i.p = lerp(a0.xyz, b0.xyz, m.z); i.n = lerp(float3(a0.w, a1.xy), float3(b0.w, b1.xy), m.z); i.t = a1.zw;" \
    " i.c = float4(1, 1, 1, 1); i.w = s; return (id >> 30) & 1; }\n"
// the overlay's pictures at a place on the map (tiles; render_ground.c THE OVERLAY'S LEVELS), premultiplied, 0 where no
// level holds it: the finest level that holds the place, faded into the next over its edge's 20th (the last: all of it).
// After gov (x: how many), gol[RG_OV_LEVELS] (each's origin, its share a tile, the share its tiles take) and gom (the
// levels' array) - the ground's and the water's (k_rd3_shader) and the space's (render_overlay.c k_ro_shader)
#define RD3_OV_AT_HLSL \
    "float4 ov_at(float2 p, SamplerState ss) { float4 o = 0; float ow = 1; int on = (int)gov.x;" \
    " [loop] for (int k = 0; k < on && ow > 0; k++) { float2 u = (p - gol[k].xy) * gol[k].z, m = min(u, gol[k].w - u);" \
    "  float a = k + 1 < on ? saturate(min(m.x, m.y) / (gol[k].w * 0.05)) : all(m >= 0) ? 1 : 0;" \
    "  if (a > 0) { o += ow * a * gom.SampleLevel(ss, float3(u, k), 0); ow *= 1 - a; } }" \
    " return o; }\n"
internal const char k_rd3_shader[] =
    "cbuffer v : register(b0) { row_major float4x4 vpm; row_major float4x4 view;"
    " float4 ldir[8]; float4 ldiff[8]; float4 lamb[8]; float4 gamb; int4 lit; int4 src; float4 fog;"
    " float4 vp; row_major float4x4 shm; float4 shk; float4 shp; float4 shx; float4 shy; float4 shz; float4 shl; float4 shs; float4 sha; float4 shf; };\n"
    "cbuffer p : register(b1) { int4 op; int4 aop; float4 fogc; float4 tf; float4 misc; float4 pshk; float4 shd; float4 sht;"
    " float4 shh; float4 wat; float4 sea; float4 wop; float4 wfc; float4 rfa; float4 rfb; float4 wav; float4 cau; float4 cat; row_major float4x4 shb; float4 shn[4]; float4 shq; };\n"
    "cbuffer g : register(b3) { float4 gnd; float4 gla; float4 gld[8]; float4 glc[8]; float4 gbl; float4 gov; float4 grl; float4 gol[6]; float4 gck[5]; };\n"   // the ground from the map (render_ground.c): on, the wobble's phase and strength, all seen; the game's lights: ambient and how many, toward each, each's colour; its borders: on, soft, noise's share, noise per tile; the overlay's levels, how many (x), and the water surface's strength (y: the ground's waterline); the relief: a full brightness's height in tiles (0 none), a slice's texels across; each overlay level's origin, its share a tile, the share its tiles take (RG_OV_LEVELS)
    "Texture2D<float> gf : register(t7);\n"   // its cells' sight: 0, a half, all
    "Texture2DArray<float> ght : register(t13);\n"   // the ground's textures' heights, a slice each material (render_ground.c rgb_height)
    "Texture2D<uint4> gtq : register(t18); Buffer<float> gmn : register(t19); SamplerState ghw : register(s3);\n"   // a tile's corners' materials, a material's share a tile (render_ground.c rg_quad); repeating
    "Texture2DArray<float2> gnm : register(t20);\n"   // the relief: the ground's textures' slopes, a slice each material (render_ground.c rgb_slopes)
    "Texture2D gcc : register(t21);\n"   // the map's points' colours, alpha 1 the water's by depth (render_ground.c THE CORNERS' COLOURS; with gtq)
    "Texture2DArray gom : register(t15);\n"   // the overlay's pictures of the ground, a slice a level, the finest first (premultiplied; render_ground.c THE OVERLAY'S LEVELS, gol)
    RD3_OV_AT_HLSL
    "Texture2DArray rkp : register(t31); Texture2DArray rkg : register(t32); SamplerState rks : register(s4);\n"   // the cliffs' rock (render_rock.c): the two pictures, alpha the order they freeze in, the ice painted on each; the map's points; repeating
    "Texture2D wnx : register(t14);\n"   // the water's: its animation's next frame, blended in by gbl.y (render_ground.c rg_water_blend)
    "cbuffer e : register(b2) { float4 edp; };\n"   // which part of a texture this draw is (render_frame.c rf_edges); y: by the material's alpha too (render_oit.c)
    "cbuffer wp : register(b5) { float4 wsp; };\n"   // x: which side of the water's level this draw is, 1 under it, -1 not; z: the split that much higher; w: 1 not bent by the vertex shader (render_frame.c rf_water_part)
    "cbuffer wtc : register(b7) { float4 wtn; float4 wtm; float4 wts[64]; float4 wtv; };\n"   // the water's tint by depth (render_water.c rw_step): the last step, the scale, on, 1 / the depths (tiles) from its start to its whole; the start, the colour under the water as the surface is lit; the steps' colours; the viewport's first and last pixels (x, y)
    // the tint at a point of height z, dz under the level: the water's colour by the height as the game picks it, between
    // the two steps around it, eased in by the depth (render_water.c THE TINT BY DEPTH)
    "float3 wtint(float z, float dz) { if (wtn.z <= 0) return float3(1, 1, 1); float u = clamp(z * wtn.y * wtn.x - 0.5, 0, wtn.x); uint k = (uint)u;"
    " return lerp(float3(1, 1, 1), lerp(wts[k].rgb, wts[min(k + 1, (uint)wtn.x)].rgb, u - k), smoothstep(0, 1, (dz - wtm.x) * wtn.w)); }\n"
    "Buffer<float4> wt : register(t1);\n"   // the draws' entries, 8 rows each (rb_world)
    "Texture2D t : register(t0); SamplerState s : register(s0);\n"
    // the fog's colour at a pixel of the scene (render_frame.c THE FOG TOWARD THE SKY): the sky's mean colour across the
    // picture's rows there, a band of SKF_BAND rows a texel, blended over 7 of them; without it bound (another target,
    // no sky) the fog's colour
    "Texture2D skf : register(t27);\n"
    "float3 fog_sky(float2 p) { uint w, h; skf.GetDimensions(w, h); if (w == 0) return fogc.rgb;"
    " float y = p.y / 16 - 0.5; int a = (int)floor(y); float t = y - a; float3 s = 0; float n = 0;"
    " [unroll] for (int k = -3; k <= 4; k++) { float g = (4 - abs(k - t)) * (k == -3 ? 1 - t : k == 4 ? t : 1); s += skf.Load(int3(0, clamp(a + k, 0, (int)h - 1), 0)).rgb * g; n += g; }"
    " return s / n; }\n"
    // the sky's picture (t28, its mips) into that column: a texel the mean of its band's rows, all of their width, at the
    // 16th (render_frame.c rf_sky_fog)
    "Texture2D skx : register(t28);\n"
    "float4 skrow(float4 p : SV_Position) : SV_Target { uint w, h, n; skx.GetDimensions(0, w, h, n); uint l = min(4, n - 1);"
    " uint wl = max(w >> l, 1), hl = max(h >> l, 1), r = min((uint)(p.y * 16) >> l, hl - 1); float3 s = 0;"
    " [loop] for (uint x = 0; x < wl; x++) s += skx.Load(int3(x, r, l)).rgb; return float4(s / wl, 1); }\n"
    "Texture2D<float> sm : register(t2); SamplerComparisonState sc : register(s1);\n"   // the dynamic shadows' maps:
    "Texture2D rfl : register(t6); Texture2D wsc : register(t8); Texture2D<float> wsd : register(t9);\n"
    "Texture2D<float> sma : register(t22);\n"   // the casters' of the older sun step (render_shadows.c THE SUN IN STEPS)
    "Texture2D<float> smn : register(t29); Texture2D<float> smna : register(t30);\n"   // ... their near maps, side by side (THE CASCADES)
    // a shadow's share at q (a main map's u, v and depth), 0 .. 9, less the bias b: the finest near map that holds it (k0,
    // k1: their u, v from q), faded into the next over the band at its edge, the main map last (render_shadows.c THE CASCADES)
    "float shlook(Texture2D<float> m, Texture2D<float> n, float4 k0, float4 k1, float3 q, float b) { float z = min(q.z, 0.9999) - b, w = 1, l = 0;"
    " [unroll] for (int j = 0; j < 2; j++) { float4 k = j ? k1 : k0; [branch] if (k.x > 0 && w > 0) { float2 u = q.xy * k.xy + k.zw;"
    "  float a = saturate((0.5 - max(abs(u.x - 0.5), abs(u.y - 0.5)) - shq.x * 2) / shq.y); [branch] if (a > 0) { float s = 0;"
    "   for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { float2 v = u + float2(x, y) * shq.x; s += n.SampleCmpLevelZero(sc, float2((v.x + j) * shq.z, v.y), z); } l += w * a * s; w *= 1 - a; } } }"
    " [branch] if (w > 0) { float s = 0; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) s += m.SampleCmpLevelZero(sc, q.xy + float2(x, y) * shd.y, z); l += w * s; }"
    " return l; }\n"
    "Texture2D<float2> hm : register(t4); SamplerState hs : register(s2);\n"   // the casters', the hills' (render_shadows.c)
    "struct I { float3 p : POSITION; float3 n : NORMAL; float4 c : COLOR; float2 t : TEXCOORD; uint w : WORLD; uint inst : INST; };\n"
    RD3_MORPH_HLSL
    "struct O { float4 p : SV_Position; float4 c : COLOR; float2 t : TEXCOORD0; float f : FOG; float4 q : TEXCOORD1;"
    " float3 k : TEXCOORD2; float3 w : TEXCOORD3; float4 gw : TEXCOORD4; float4 gt : TEXCOORD5; float3 gl : TEXCOORD6;"
    " nointerpolation float3 cf : TEXCOORD7; nointerpolation uint gm : TEXCOORD8; float3 gnn : TEXCOORD9; float2 wk : TEXCOORD10;"
    " nointerpolation float4 wr : TEXCOORD11; };\n"
    // a unit's tint: how many of four texels around its origin's place in the map are nearer the sun by more than b
    "float shade_at(float3 q, float b) { if (q.x < 0 || q.y < 0 || q.x > 1 || q.y > 1) return 0;"
    " int n = (int)shp.y; int2 c = int2(q.xy * shp.y); float k = 0;"
    " for (int j = 0; j < 4; j++) { int2 a = clamp(c + int2(j & 1, j >> 1) * 4 - 2, 0, n - 1);"
    "  k += sm.Load(int3(a, 0)) < q.z - b ? 1 : 0; } return k / 4; }\n"
    "float fog_at(float z) { if (fog.x == 3) return (fog.z - z) / (fog.z - fog.y); if (fog.x == 1) return exp(-fog.w * z);"
    " if (fog.x == 2) return exp(-(fog.w * z) * (fog.w * z)); return 1; }\n"
    // a normal through a world matrix that doesn't keep right angles (a 1:2 wall's piece is sheared across its length,
    // walls.c: taken as a direction a face's normal followed the sheared side, and pieces of one run were lit as a
    // straight piece or a diagonal one - the player, 2026-11-08, "why is the selected wall dark?"): the matrix's cofactors,
    // the inverse's transpose but for the determinant, as Direct3D's fixed function does. Its length as before, for a
    // draw without NORMALIZENORMALS; a flat matrix has none of its own. A rotation and a scale give the same direction
    "float3 world_normal(float3 n, float3x3 w) { float3 a = cross(w[1], w[2]), o = mul(n, w);"
    " float3 m = n.x * a + n.y * cross(w[2], w[0]) + n.z * cross(w[0], w[1]); float l = dot(m, m);"
    " return l > 1e-12 ? m * sign(dot(w[0], a)) * sqrt(dot(o, o) / l) : o; }\n"
    // the ground from the map: its seabed moved as TransformToCamera does, its brightness the fog of war (GETerrainMesh::UpdateFogOfWar),
    // the game's lights on the table's colour, clamped before it as DX7Rasterizer::Light does (a warm stone washes out otherwise);
    // the water (gnd.x 2): the height it holds is the ground's under it, the surface moves about the level, over land half as much and below it
    // gt, gl for the borders (render_ground.c): the table's colour of the corners that are this texture's, how much of it is; the light;
    // a space map's edge and faces (w 2: rg_space_quad) none, gt.a -1 - its texture's own alpha is the edge's shape; a face (its
    // normal level: rg_space_quad) -2, lit by its own normal, fo the way it looks (the hills' shadows taken out in front of it)
    // (the water's side at the map's edge: its bottom corners, bit 25, keep their height and move as the seabed - grl.w, the
    // seabed's strength in the water's constants - render_ground.c THE WATER'S SIDE AT THE MAP'S EDGE)
    "void ground(inout I i, out float4 gt, out float3 gl, out float2 fo, out uint gm, out float3 gnn, out float sw) { gm = (i.w >> 2) & 0x3FFFFF; gnn = i.n; if (grl.z > 0 && ((i.w >> 24) & 1)) i.c.rgb = 1; bool wk = (i.w >> 25) & 1; i.w &= 3; int X = (int)i.p.x, Y = (int)i.p.y; float wv = sin(i.p.x * i.p.y + gnd.y);"
    " float ss = gnd.x > 1.5 ? gnd.z : gov.y; sw = i.p.z < 0 ? wv * ss : (wv - 1) * ss * 0.5; if (gnd.x > 1.5 && !wk) i.p.z = i.p.z < 0 ? wv * gnd.z : (wv - 1) * gnd.z * 0.5;"
    " else if (i.p.z < -0.5) i.p.z -= wv * (gnd.x > 1.5 ? grl.w : gnd.z); float l = 1;"
    " if (gnd.w == 0) { l = 0; for (int j = 0; j < 4; j++) { int2 a = int2(X - (j & 1), Y - (j >> 1)); if (a.x >= 0 && a.y >= 0) l += round(gf.Load(int3(a, 0)) * 2) * 0.125; } }"
    " float3 L = gla.rgb; for (int k = 0; k < (int)gla.w; k++) L += glc[k].rgb * max(0, dot(i.n, gld[k].xyz)); fo = i.w > 1 && abs(i.n.z) < 0.5 ? i.n.xy : float2(0, 0); gt = i.w > 1 ? float4(0, 0, 0, any(fo != 0) ? -2 : -1) : float4(i.c.zyx * i.w, i.w); gl = saturate(L) * l; i.w = 0; i.c.rgb *= saturate(L).bgr * l; i.n = 0; }\n"
    "float2 wslope(float2 w);\n"   // (below)
    "O vs(I i, uint id : SV_VertexID) { O o; uint cp = morph(i, id); o.gt = 0; o.gl = 0; o.gm = 0; o.gnn = 0; float2 fo = 0; float sw = 0; if (gnd.x > 0) ground(i, o.gt, o.gl, fo, o.gm, o.gnn, sw); uint r = i.w * 8; float4 r0 = wt.Load(r); float b = r0.w; r0.w = 0;"   // _14: the draw's size (SH_TINT)
    " float4x4 world = gnd.x > 0 ? float4x4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1) : float4x4(r0, wt.Load(r + 1), wt.Load(r + 2), wt.Load(r + 3));"
    " float4 p = mul(float4(i.p, 1), world), pp = p;"
    // what is drawn under the water's level after the water's step (wsp.x 1, its circles' parts not: wsp.y; the
    // transparency's layers are read bent instead: wsp.w) is bent as the step bends the picture: each corner moved on the
    // screen as the step moves what it reads at the place its line of sight enters the water - the surface's slope there
    // times the refraction's strength (cat.y), growing with the corner's depth under the level, whole from half a tile
    // down (render_water.c THE WAVES' BENDING) - by the move on the map
    // turned back to the draw's own space (shx, shy, shz: its rows) and grown by how much farther the corner lies than that
    // place along the line (render_water.c THE WATER'S STEP AND WHAT COMES AFTER IT); wk the move on the map, for a textured
    // draw's pixels (ps: what the move between the corners misses)
    " float2 wk = 0; if (gnd.x == 0 && wsp.x > 0 && wsp.y == 0 && wsp.w == 0 && cat.y > 0 && wop.w > 0) { float3 wv = float3(dot(p, shx), dot(p, shy), dot(p, shz));"
    "  if (wv.z < sea.z && wop.z > sea.z) { float k = (wop.z - wv.z) / (wop.z - sea.z); float3 ws = wop.xyz + (wv - wop.xyz) / k;"
    // the step shows at a surface point what lies the slope's move from it: this corner shows where that point plus its
    // move is the corner's own entry - found from it by three steps back (by the slope at the entry itself the move was
    // another wave's close up, the corner apart from the step's picture of what it covers: an oar's see-through edges
    // beside its solid blade, the player, 2026-11-27: "they should be one piece, but are two split apart")
    "   float sk = cat.y * saturate((sea.z - wv.z) * 2); float2 dm = wslope(ws.xy) * sk; dm = wslope(ws.xy - dm) * sk; dm = wslope(ws.xy - dm) * sk;"
    "   float3 bc = cross(shy.xyz, shz.xyz), ca = cross(shz.xyz, shx.xyz);"
    "   float dt = dot(shx.xyz, bc); if (abs(dt) > 1e-12) { float3 mv = k * (dm.x * bc + dm.y * ca) / dt; float4 c0 = mul(p, vpm), c1 = mul(float4(p.xyz - mv, p.w), vpm);"
    // no more than the step moves the picture, 48 pixels (wpix; vp.xy: half a pixel in clip space): close up a wave moved
    // an oar's edges past the step's limit, its solid half bent by the step stayed behind (the player, 2026-11-27: "the
    // refraction of the opaque and transparent parts isnt in sync")
    "    float l = vp.x != 0 && c0.w > 0 && c1.w > 0 ? length((c1.xy / c1.w - c0.xy / c0.w) / (2 * abs(vp.xy))) : 0, f = l > 48 ? 48 / l : 1;"
    "    pp.xyz -= mv * f; wk = k * dm * f; } } }"
    " o.p = mul(pp, vpm); o.q.xyz = mul(p, shm).xyz;"
    // under water the shadow fades out with the depth (the sun's light scattered in the water)
    " o.w = float3(dot(p, shx), dot(p, shy), dot(p, shz)); o.w.xy += fo * 0.5; o.wk = wk; o.wr = float4(1, 1, 0, 0);"
    // (a space map's faces hang under the level in no water: rg_space_quad's gt.a -1 - none of the water's own there)
    " o.q.w = shl.z > 0 && o.gt.a >= 0 ? saturate(1 - (shl.x - o.w.z) * shl.y) : 1;"
    " o.p.xy += vp.xy * o.p.w;"
    " float4 vc = i.c.zyxw, c = vc; o.k = shk.rgb;"   // D3DCOLOR's bytes are B G R A
    // the ground in a shadow keeps its ambient part of the light it faces: a slope turned from the game's light (its
    // baked shading already dark) loses nothing - the shadows' sun, never lower than 25 degrees, isn't the shading's
    // (a space map's face by its own normal: turned from the sun it is dark by its light already)
    " float3 kn = any(fo != 0) ? float3(fo, 0) : i.n;"
    " if (shs.w > 0 && dot(kn, kn) > 0) {"
    "  float3 lt = sha.rgb + shf.rgb * max(0, dot(normalize(kn), -shs.xyz));"
    "  o.k = 1 - shk.w * (1 - saturate(sha.rgb / max(lt, 0.001))); }"
    " if (lit.x) { float4 d = src.x ? vc : wt.Load(r + 4), a = src.y ? vc : wt.Load(r + 5), e = src.z ? vc : wt.Load(r + 6);"
    "  float3 n = world_normal(i.n, (float3x3)world); if (lit.z) n = normalize(n);"
    "  float3 am = gamb.rgb, df = 0;"
    "  for (int k = 0; k < lit.y; k++) { am += lamb[k].rgb; df += ldiff[k].rgb * max(0, dot(n, -ldir[k].xyz)); }"
    "  if (shp.x == 3 && shp.z > 0) df *= 1 - shk.w * shade_at(mul(float4(world[3].xyz, 1), shm).xyz, b * shp.w);"
    "  c = float4(saturate(e.rgb + a.rgb * am + d.rgb * df), d.a);"
    // a caster in a shadow (shadows all on): its colour without the lights' diffuse part, as much as the strength takes
    "  o.k = saturate(e.rgb + a.rgb * am + d.rgb * df * (1 - shk.w)) / max(c.rgb, 0.001); }"
    " o.c = c; o.t = i.t; o.gw = float4(i.p, sw); o.cf = float3(cp, i.t);"
    " float3 q = mul(p, view).xyz; float z = vp.z > 0.5 ? length(q) : q.z, f = fog_at(z);"
    // what lies under the water takes the fog of the place the line of sight enters it (render_water.c) - the game's
    // own again toward the fog's end, where the ground's mesh stops
    " if (shp.x > 0 && shl.w > shl.x && o.w.z < shl.x && o.gt.a >= 0) { float e = fog_at(z * (shl.w - shl.x) / (shl.w - o.w.z));"
    "  f = lerp(f, e, saturate(e / 0.7)); }"
    " o.f = f; return o; }\n"   // clamped per pixel, as the driver under a wrapper does (the picture compare)
    // The split batches' parts under the water's level after its step, while the refraction bends them (render_frame.c,
    // render_water.c rd3_water_grow): a textured face that is half of a square of its texture (its corners three of the
    // square's: the one shares its u with the second, its v with the third) grown to twice its size about the square's
    // middle - the middle of the half's long side, the other half's too: the halves grow apart along it, no pixel twice -,
    // every place in it carried along as it changes across the face (on the screen, in the texture, on the map, the bend's
    // move); its colour and fog each corner's own. The square's place in the texture goes to the pixel shader (wr), which
    // shows nothing outside it: the bend takes a pixel's texture past the drawn face's edge (a small particle's whole
    // square), and there the room grown around it shows what is bent out (the player, 2026-11-27: "still some looping and
    // cutofs, how about disableing texture repeat for effects? aswell as doubeling the size of their quads"). Nothing
    // rather than a clamped texture: past a frame's square lies the next frame of an animation's sheet, or its other side
    "O gsm(O a, O m) { O o = a; o.p = 2 * a.p - m.p; o.t = 2 * a.t - m.t; o.w = 2 * a.w - m.w; o.wk = 2 * a.wk - m.wk; o.q = 2 * a.q - m.q; o.gw = 2 * a.gw - m.gw; return o; }\n"
    "[maxvertexcount(3)] void gsq(triangle O v[3], inout TriangleStream<O> ts) { int j = -1;"
    " float2 lo = min(min(v[0].t, v[1].t), v[2].t), hi = max(max(v[0].t, v[1].t), v[2].t);"
    " if (op.w && cat.y > 0 && wop.w > 0 && wsp.x > 0 && wsp.y == 0 && wsp.w == 0 && v[0].cf.x <= 0.5 && all(hi > lo))"
    "  for (int k = 0; k < 3; k++) { float2 a = v[k].t, b = v[(k + 1) % 3].t, c = v[(k + 2) % 3].t;"
    "   if (((a.x == b.x && a.y == c.y) || (a.x == c.x && a.y == b.y)) && b.x != c.x && b.y != c.y) j = k; }"
    " O m = v[0]; if (j >= 0) { O b = v[(j + 1) % 3], c = v[(j + 2) % 3];"
    "  m.p = (b.p + c.p) * 0.5; m.t = (b.t + c.t) * 0.5; m.w = (b.w + c.w) * 0.5; m.wk = (b.wk + c.wk) * 0.5; m.q = (b.q + c.q) * 0.5; m.gw = (b.gw + c.gw) * 0.5; }"
    " for (int n = 0; n < 3; n++) { O o = v[n]; if (j >= 0) { o = gsm(v[n], m); o.wr = float4(lo, hi); } ts.Append(o); } }\n"
    // D3DTA_: 0 diffuse, 1 current (the diffuse at stage 0), 2 texture, 3 texture factor; D3DTOP_ 1..8
    "float4 arg(int a, float4 x, float4 d) { a = a & 15; return a == 2 ? x : a == 3 ? tf : d; }\n"
    "float4 top(int o, float4 a, float4 b) { return o == 2 ? a : o == 3 ? b : o == 4 ? a * b : o == 5 ? saturate(a * b * 2)"
    " : o == 6 ? saturate(a * b * 4) : o == 7 ? saturate(a + b) : o == 8 ? saturate(a + b - 0.5) : a * b; }\n"
    // the ground's borders (render_ground.c): noise over the map, smooth between whole numbers
    "float gbh(float2 p) { float3 q = frac(p.xyx * 0.1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); }\n"
    "float gbn(float2 p) { float2 a = floor(p), f = p - a; f = f * f * (3 - 2 * f);"
    " return lerp(lerp(gbh(a), gbh(a + float2(1, 0)), f.x), lerp(gbh(a + float2(0, 1)), gbh(a + float2(1, 1)), f.x), f.y); }\n"
    // ... a texture's own (k: its material + 1; 0 the noise of a border by one texture's heights), two scales
    "float gbz(float2 p, float k) { p = p * gbl.w + k * float2(7.13, 3.71); return saturate((gbn(p) * 0.65 + gbn(p * 2.7 + 17) * 0.35 - 0.5) * 1.6 + 0.5); }\n"
    // the caustics' waves (render_water.c): eight running within 0.66 of a radian of the wind's way (x here), from 2.45 to
    // 0.43 of the pattern's units long, each as curved as the others (its height 1 / k^2), each as fast as deep water's
    // waves of its length (sqrt k) - longer ones faster, all downwind. kx, ky, sqrt k, phase
    "static const float4 cwk[8] = { float4(2.087, -1.490, 1.601, 0.0), float4(3.270, -1.047, 1.853, 1.7), float4(4.572, -0.367, 2.142, 4.1),"
    " float4(5.870, 0.827, 2.435, 2.6), float4(7.232, 2.805, 2.785, 5.3), float4(7.879, 6.115, 3.158, 0.9), float4(10.773, -5.472, 3.476, 3.3),"
    " float4(14.260, 3.189, 3.823, 2.2) };\n"
    // their sum's slope at p at the time t, h its curvature (xx, yy, xy)
    "float2 cwg(float2 p, float t, out float3 h) { float2 g = 0; h = 0;"
    " for (int j = 0; j < 8; j++) { float4 k = cwk[j]; float a = 1 / dot(k.xy, k.xy), e = dot(k.xy, p) - k.z * t - k.w;"
    "  g += a * cos(e) * k.xy; h -= a * sin(e) * float3(k.x * k.x, k.y * k.y, k.x * k.y); } return g; }\n"
    // The light they gather at p on a seabed f below (in the pattern's terms): a ray of sunlight from above moves by f times
    // the slope where it enters; the place it entered found back by three steps from p, and the light there the inverse of
    // how much the rays round it are squeezed together (the determinant of the move's derivative) - where they fold, a line.
    // Red a little less bent than blue: a faint fringe. Prototyped in numpy against the rays themselves counted on the
    // seabed: alike up to f 0.45, beyond it the steps miss the place (blots). The light is moved, not added: more than the
    // mean on the lines, less in the cells (the mean about none) - only what is over the mean, and the web fell apart into a
    // few long folds. p bent a little by a large, still noise first: the folds' lines curve
    "float3 cwl(float2 p, float t, float f) { p += float2(gbn(p * 0.23), gbn(p * 0.23 + float2(17.1, 5.3))) * 1.6 - 0.8;"
    " float3 h; float2 q = p; for (int j = 0; j < 3; j++) q = p + f * cwg(q, t, h); cwg(q, t, h);"
    " float3 F = f * float3(0.97, 1, 1.03), e = (1 - F * h.x) * (1 - F * h.y) - F * F * h.z * h.z, v = 1 / max(abs(e), 0.08) - 1;"
    " return v > 0 ? 1 - exp(-v * 0.9) : v * 0.5; }\n"
    // The caustics' light at the world point w, d under the level ([display] water_caustics, cau, cat): the waves' pattern
    // turned to the wind and scaled; the depth sets the focus - soft at the waterline, sharp lines from half a tile down, never
    // past 0.35 (blots beyond) -, less the deeper (the light scattered on its way down), none at the waterline (f: the depth
    // that fades them in), gone where a line would be thinner than a pixel (far out it would only shimmer). Over the mean on
    // the lines, under it in the cells
    "float3 caus(float3 w, float d, float f) { float2 cp = float2(dot(w.xy, cau.zw), dot(w.xy, float2(-cau.w, cau.z))) * cau.y, cw = fwidth(cp);"
    " return cwl(cp, cat.x, 0.35 * (1 - exp(-d * 4))) * (cau.x * smoothstep(0.08, 0.45, f) * exp(-d * 0.8) * saturate(2 - (cw.x + cw.y) * 8)); }\n"
    // The surface's slope at the world point w (render_water.c, the player 2026-11-12: "can we do refraction for underwater
    // and diortion for the surface reflections?"): the caustics' waves - one sea, the light on the seabed and the bending
    // over it from the same waves -, their slope turned back to the map's axes
    "float2 wslope(float2 w) { float2 cp = float2(dot(w, cau.zw), dot(w, float2(-cau.w, cau.z))) * cau.y; float3 h; float2 g = cwg(cp, cat.x, h);"
    " return float2(g.x * cau.z - g.y * cau.w, g.x * cau.w + g.y * cau.z); }\n"
    // a move dw on the map (tiles) as a move on the screen (pixels), by how the map's place changes from pixel to pixel
    // (wx, wy: its ddx, ddy); no more than 48 pixels (the surface seen edge on)
    "float2 wpixu(float2 dw, float2 wx, float2 wy) { float det = wx.x * wy.y - wy.x * wx.y; if (abs(det) < 1e-12) return 0;"
    " return float2(dw.x * wy.y - wy.x * dw.y, wx.x * dw.y - dw.x * wx.y) / det; }\n"
    "float2 wclamp(float2 q) { float l = length(q); return l > 48 ? q * (48 / l) : q; }\n"
    "float2 wpix(float2 dw, float2 wx, float2 wy) { return wclamp(wpixu(dw, wx, wy)); }\n"
    // THE CLIFFS' ROCK AND FROST (render_rock.c): the colour at the place uv (dx, dy a pixel) of the picture k, at the point p of
    // the map, n its normal there, sk how much the water takes of its detail. The rock's values read between the map's points at
    // a place up to 2.5 tiles off by noise; u the picture's brightness, 0.5 its mean; the frost's share by the temperature at this
    // height (gc_cooling), a wider step between frozen and not the smaller the picture is drawn - a pixel then has the share
    "float3 rkr(float u, float3 a, float3 b, float3 c) { return u < 0.5 ? lerp(a, b, u * 2) : lerp(b, c, u * 2 - 1); }\n"
    // ... a layer of rock at the grid's place q: i counts the bands from the sea up - the first layer, the second, the third, then
    // the second and the third in turn, or (over 0) the third on; rest the picture's own colours, tp the second tone's share, bd the thin bands
    "float3 rkl(float2 q, int i, float over, float u, float3 rest, float tp, float bd) { float L = 1 + 4 * (i <= 0 ? 0 : i > 2 && over < 0.5 ? 2 : 1 + ((i - 1) & 1));"
    " float4 d = rkg.SampleLevel(ghw, float3(q, L), 0), m = rkg.SampleLevel(ghw, float3(q, L + 1), 0); float3 l = rkg.SampleLevel(ghw, float3(q, L + 2), 0).rgb;"
    " return (rkr(u, d.rgb, m.rgb, l) + rest * d.w) * lerp(float3(1, 1, 1), rkg.SampleLevel(ghw, float3(q, L + 3), 0).rgb, tp) * (1 + m.w * bd); }\n"
    // THE WEATHER ON THE ROCK o (the player 2026-12-19: "in colod weather the rock is wet and icy, turning its a bit darker. in hot
    // dry its dusty etc."), by the temperature T at this height and the moisture W (under 0: the moons, no weather), a
    // strength: wet where it is about freezing - meltwater, none in the deep cold nor where no rain falls - and where it is hot and
    // rainy, darker and its colour fuller - a dark rock the less, it would be black -, in streaks: noise over the map alone, so that it runs down a steep face;
    // moss where it is rainy and not cold, in the dark cracks and on the ledges (e: how much of one the picture and the ground have
    // here) in patches; dust where it is hot and dry, the sand's colour and the rock's own, on the ledges and the flatter
    // faces - the steep ones keep their dark and light
    "float3 rkw(float3 o, float2 q, float3 p, float T, float W, float u, float e, float nz, float a) { [branch] if (a <= 0 || W < 0) return o;"
    " float C = smoothstep(0.12, -0.15, T) * smoothstep(-0.95, -0.5, T) * smoothstep(0.08, 0.3, W), M = smoothstep(0.46, 0.7, W) * smoothstep(-0.25, 0.2, T);"
    " float D = smoothstep(0.12, 0.5, T) * smoothstep(0.55, 0.36, W), R = max(C, M * (0.35 + 0.4 * smoothstep(0.2, 0.6, T))), l = dot(o, float3(0.299, 0.587, 0.114));"
    " [branch] if (R > 0) { float r = a * R * (0.4 + 0.6 * smoothstep(0.4, 0.62, gbn(p.xy * 2.3 + 13.1) * 0.6 + gbn(p.xy * 5.1 + 3.7) * 0.4));"
    "  o = max(0, lerp(l, o, 1 + 0.3 * r)) * (1 - r * lerp(0.14, 0.32, smoothstep(0.08, 0.4, l))); }"
    " [branch] if (M > 0) { float m = (gbn(p.xy * 0.5 + 61) - 0.5) * 0.9 + (gbn(p.xy * 1.9 + 29) - 0.5) * 0.6 + (nz - 0.7) * 0.8 - u * 1.2;"
    "  o = lerp(o, float3(0.4, 0.47, 0.2) * (0.35 + 1.1 * l), a * 0.6 * M * smoothstep(0.08, 0.5, m)); }"
    " [branch] if (D > 0) { float3 s = lerp(float3(0.86, 0.7, 0.49), rkg.SampleLevel(ghw, float3(q, 2), 0).rgb * 1.15, 0.4);"
    "  float d = 0.06 + 0.52 * smoothstep(0.6, 1.05, e + (gbn(p.xy * 0.7 + 83) - 0.5) * 0.5); o = lerp(o, s * (0.42 + 0.95 * l), a * D * d); }"
    " return o; }\n"
    "float3 rock(float2 uv, float2 dx, float2 dy, uint k, float3 p, float3 n, float sk) { float4 b = rkp.SampleGrad(rks, float3(uv, k), dx, dy);"
    " if (sk > 0) b = lerp(b, rkp.SampleLevel(rks, float3(uv, k), 8), sk);"
    " float2 q = p.xy + (float2(gbn(p.xy * 0.35), gbn(p.xy * 0.35 + float2(31.7, 11.3))) - 0.5) * 5;"
    " q = clamp(q * gck[0].y + 0.5, 0.5, gck[0].w - 0.5) / gck[0].w;"
    " float4 A = rkg.SampleLevel(ghw, float3(q, 0), 0);"
    " float y = dot(b.rgb, float3(0.299, 0.587, 0.114)), u = (y - 0.608) * 1.0366; float3 own = rkr(saturate(u + 0.5), gck[2].rgb, gck[3].rgb, gck[4].rgb);"
    // the rock's second tone in soft patches of one to five tiles, over the picture's darker stones first
    " float bl = dot(rkp.SampleLevel(rks, float3(uv, k), 4).rgb, float3(0.299, 0.587, 0.114));"
    " float tp = smoothstep(0.32, 0.8, gbn(p.xy * 0.22 + 7.7) * 0.65 + gbn(p.xy * 0.9 + 23) * 0.35 + (0.608 - bl) * 2);"
    // THE LAYERS: the height in steps over the sea, the region's shift, tilted and waved by noise over 20 and 3 tiles, the
    // stones of the picture whole on either side. Layer j starts at a height of its own, j steps of 3.4 and a noise over 22
    // tiles - up to 0.8 of a step off -, the highest that has started is seen: so a layer is as thick as it comes, and where the
    // next one starts under it, it has run out to a point and the rocks over and under it meet. In quiet stretches (40
    // tiles) the third and its repeats start later still, the second goes on alone. (The player 2026-12-19: "more varirety in
    // height, including section where a layer fades out fully".) The edge to the one under it: an eighth of a step
    " float h = p.z * gck[0].z + A.z + (gbn(p.xy * 0.05 + 3.1) - 0.5) * 5 + (gbn(p.xy * 0.3 + 9.4) - 0.5) * 1.6 + (0.608 - bl) * 4;"
    " float lu = h * 0.29, lm = 1; int ia = 1, ib = -99; [branch] if (A.w > -0.99) { ia = -99; float qt = 1.3 * smoothstep(0.42, 0.72, gbn(p.xy * 0.026 + 51.7));"
    "  for (int j = 0; j < 5; j++) { int c = (int)floor(lu + 0.8) - j; float B = c + clamp((gbn(p.xy * 0.045 + c * 17.31) - 0.5) * 2.8, -0.8, 0.8) + ((c & 1) ? 0 : qt);"
    "   if (lu > B) { if (ia == -99) { ia = c; lm = lu - B; } else if (ib == -99) ib = c; } } }"
    " float bd = gbn(float2(h * 3.1, dot(p.xy, float2(0.11, 0.07)))) * 2 - 1;"
    " float3 o = rkl(q, ia, A.w, saturate(u + 0.5), b.rgb - own, tp, bd);"
    " [branch] if (lm < 0.13) o = lerp(rkl(q, ib, A.w, saturate(u + 0.5), b.rgb - own, tp, bd), o, smoothstep(0, 0.13, lm));"
    " float T = A.x - max(0, p.z * gck[0].z - 5) * 0.07 * (1 - 0.67 * smoothstep(0, 0.6, A.x));"
    " o = rkw(saturate(o), q, p, T, A.y, u, b.a + (n.z - 0.6) * 0.5, n.z, gck[1].y * saturate(p.z * gck[0].z * 2));"
    " float lo = smoothstep(0, 0.8, p.z * gck[0].z), f = lo * (gck[1].x >= 0 ? gck[1].x : 0.9 * smoothstep(0.15, 1.15, -T));"
    // (the brightest faces have e over 0 at f = 0 already: from there to a little over freezing, and down to the water, their
    // patches shrink to nothing (lo) - they ended in a straight line along the height, the player 2026-12-20: "the cuttof
    // for ice is very noticable")
    " lo *= gck[1].x >= 0 ? smoothstep(0, 0.1, f) : smoothstep(-0.12, 0.24, -T);"
    " float w = lerp(0.07, 0.5, saturate(log2(max(length(dx), length(dy)) * 256) / 6)), e = b.a + (n.z - 0.6) * 0.5 + (gbn(p.xy * 0.6) - 0.5) * 0.4 - 1 + f - 0.5 * (1 - lo);"
    // thin rime round it, the rock through it, then the ice, its own bumps the rock's
    " float g = (0.35 * smoothstep(-0.22 - w, 0.05, e) + 0.6 * smoothstep(-w, w, e)) * smoothstep(0, 0.25, lo);"
    // the frozen rock bluer, as the game's winter cliffs; the frost from blue ice to white snow, by patches of a few tiles
    // and by the thickness; on it the ice the game painted, its pools and icicles
    " o *= lerp(float3(1, 1, 1), float3(0.86, 0.97, 1.06), saturate(f * 2));"
    " float v = saturate((gbn(p.xy * 0.22 + 5.3) - 0.5) * 1.6 + (gbn(p.xy * 0.9 + 41) - 0.5) * 0.7 + smoothstep(0.3, 0.9, y) * 0.7 + e * 0.5);"
    " o = lerp(o, lerp(float3(0.64, 0.8, 0.87), float3(0.93, 0.96, 0.97), v) * (0.5 + 0.5 * smoothstep(0.2, 0.85, y)), g);"
    " float4 c = rkp.SampleGrad(rks, float3(uv, k + 2), dx, dy) * (smoothstep(0.03, 0.15, f) * (1 - sk)); return o * (1 - c.a) + c.rgb; }\n"
    // a ship's filled bottom: one texel of its hull, whole - stretched between its rim's own places in the texture it took
    // in what lay between them, the sails' and the rigging's clear parts too (the player, 2026-11-13: "the undersides of the
    // ships render quite messy, partly picking up transparent section of the texture")
    "float4 ps(O i) : SV_Target { float4 x = op.w ? t.Sample(s, i.cf.x > 0.5 ? i.cf.yz : i.t) : float4(1, 1, 1, 1), d = i.c, c = d;"
    // a textured draw under the water's level after the water's step (as the vertex shader's bend: wsp), bent by its corners
    // there, is bent between them per pixel: the step shows at a pixel what lies a move aside on the screen - the surface's
    // slope where this pixel's line of sight enters the water times the refraction's strength, growing with the depth
    // under the level -, the corners' moves between them (wk, on the map: the point drawn here is i.w less it) only
    // its mean, so the pixel shows its own texture where the rest takes it (the texture's place changes by ddx, ddy a pixel).
    // The rest only: the whole move read inside a small particle's square left it within a few pixels and came round from
    // its other side (the player, 2026-11-27: "dosnt work very well on small effects, it quickly leaves its quad and
    // loops") - across a small square the move hardly changes, the rest is about none; a large one ripples within itself
    " float2 wu = i.t; [branch] if (gnd.x == 0 && op.w && wsp.x > 0 && wsp.y == 0 && wsp.w == 0 && cat.y > 0 && wop.w > 0 && wop.z > sea.z) {"
    "  float3 dw = i.w - float3(i.wk, 0); float k = max((wop.z - dw.z) / (wop.z - sea.z), 1); float3 ws = wop.xyz + (dw - wop.xyz) / k;"
    "  float2 sx = ddx(ws.xy), sy = ddy(ws.xy), tx = ddx(i.t), ty = ddy(i.t);"
    "  if (i.w.z < sea.z && i.cf.x <= 0.5) { float2 o = wpix(wslope(ws.xy) * (cat.y * saturate((sea.z - dw.z) * 2)), sx, sy) - wpix(i.wk / k, sx, sy);"
    "   wu = i.t + tx * o.x + ty * o.y; x = t.SampleGrad(s, wu, tx, ty); } }"
    // a face grown by the geometry shader (gsq) shows only its own square of the texture
    " if (i.wr.x <= i.wr.z && (any(wu < i.wr.xy) || any(wu > i.wr.zw))) discard;"
    " if (i.cf.x > 0.5) x.a = 1;"
    " if (gnd.x > 1.5 && gbl.y > 0 && op.w) x = lerp(x, wnx.Sample(s, i.t), gbl.y);"
    " float2 gdx = ddx(i.t), gdy = ddy(i.t), wdx = ddx(i.w.xy), wdy = ddy(i.w.xy), pdx = ddx(i.gw.xy), pdy = ddy(i.gw.xy);"
    // each texture of the ground in the colour of its own corners: a near-white sand tinted yellow by the map's colours came
    // out white next to a cliff, where the colour is still the cliff's (the player, 2026-11-10)
    // Under the level the game's own blending and colours (the seabed's depth is painted in them, and a ragged border showed
    // through the water as streaks - the player, 2026-11-10), over a band of 0.005 below it: land on an island map lies within
    // hundredths of the level, a wider band took its borders too. With the water's tint by depth (grl.z) the blending goes on
    // under it too: the seabed's corners of the water's colours are white then, its depth the step's tint (the player,
    // 2026-11-27: "that can be disabled aslong as pixel tint is enabled since it was meant to preserve the height color
    // blending")
    " float gk = gnd.x == 1 && gbl.x > 0 ? (grl.z > 0 ? 1 : saturate((i.gw.z + 0.005) * 200)) : 0;"
    // ... weighed as the borders weigh the textures (bilinear: below), from the map's points' colours: the vertices'
    // colours went by the tile's two triangles, split along the diagonal that runs down the screen - along it a corner's
    // colour reached further than its texture, across it the colour stopped at the split while the texture went on (the
    // player, 2026-11-27, asphalt tinted white beside a pink strip: "the colors bleed / are cut of on the vertical,
    // horizontaly it isnt a problem")
    " float4 gtc = i.gt; [branch] if (gk > 0 && i.gt.a >= 0 && (i.gm & 2047) > 0) { int2 q = int2(floor(i.gw.xy)); uint4 tq = gtq.Load(int3(q, 0));"
    "  if (tq.x != 0) { float2 f = saturate(i.gw.xy - q); uint4 T = ((tq >> 13) & 2047) - 1;"   // D B A C, each corner's texture
    "   float4 cw = float4(f.x * f.y, (1 - f.x) * f.y, (1 - f.x) * (1 - f.y), f.x * (1 - f.y)) * (float4)(T == (i.gm & 2047) - 1);"
    "   float4 kd = gcc.Load(int3(q + int2(1, 1), 0)), kb = gcc.Load(int3(q + int2(0, 1), 0)), ka = gcc.Load(int3(q, 0)), kc = gcc.Load(int3(q + int2(1, 0), 0));"
    "   if (grl.z > 0) { kd.rgb = kd.a > 0.5 ? 1 : kd.rgb; kb.rgb = kb.a > 0.5 ? 1 : kb.rgb; ka.rgb = ka.a > 0.5 ? 1 : ka.rgb; kc.rgb = kc.a > 0.5 ? 1 : kc.rgb; }"
    "   float sw = dot(cw, 1); if (sw > 1e-4) gtc = float4(kd.rgb * cw.x + kb.rgb * cw.y + ka.rgb * cw.z + kc.rgb * cw.w, sw); } }"
    " if (gk > 0 && gtc.a > 0.001) c.rgb = d.rgb = lerp(d.rgb, gtc.rgb / gtc.a * i.gl, gk);"
    " if (misc.z > 0.5 && x.a == 0) discard;"
    // a space map's edge (render_ground.c rg_space_quad): its clear texels write no depth - the faces and the stars drawn
    // after it, from the chunks behind, showed black through it where the game draws all faces first
    " if (i.gt.a < -0.5 && x.a < 0.25) discard;"
    // the seabed loses its texture's detail with the depth, keeping its colour: toward the texture's last mip level
    " float sk = sea.x > 0 && shd.x == 1 && i.w.z < sea.z && i.gt.a >= 0 ? sea.x * (1 - exp(-(sea.z - i.w.z) * sea.y)) : 0;"
    " if (sk > 0) x.rgb = lerp(x.rgb, t.SampleLevel(s, i.t, 8).rgb, sk);"
    // the cliffs' rock and frost (render_rock.c): a cliff's piece known by its mark, its quarter of the whole picture; a
    // CliffRock's colour type (a tan its rock has already) only as bright
    " [branch] if (gck[0].x > 0 && gnd.x == 1 && (i.gm & 2047) > 0 && i.gt.a >= 0) { uint ck = (uint)gmn[(uint)gck[0].x + (i.gm & 2047) - 1];"
    "  if (ck > 0) { ck--; x.rgb = rock((frac(i.t) + float2(ck & 1, (ck >> 1) & 1)) * 0.5, gdx * 0.5, gdy * 0.5, (ck >> 2) & 1, i.gw.xyz, normalize(i.gnn), sk);"
    "   if (ck & 8) c.rgb = d.rgb = dot(d.rgb, float3(0.299, 0.587, 0.114)); } }"
    " if (op.x != 1) { c.rgb = top(op.x, arg(op.y, x, d), arg(op.z, x, d)).rgb;"
    "  if (aop.x != 1) c.a = top(aop.x, arg(aop.y, x, d), arg(aop.z, x, d)).a; }"
    // the relief (render_ground.c THE RELIEF): the ground's normal bent by its texture's slopes here (a slice's texel to a
    // tile by the texture's repeat), and its colour by how much more or less the game's lights give the bent normal than
    // its own - so the game's light as a whole, the fog of war and the shadows stay theirs; between 0.6 and 1.5 of it (a
    // low sun on a slope facing it multiplied a texel's light several times). Over the level only (under it the game's
    // own colours, as the borders')
    " [branch] if (gnd.x == 1 && grl.x > 0 && (i.gm & 2047) > 0 && i.gt.a >= 0) { uint rm = (i.gm & 2047) - 1; float3 n0 = normalize(i.gnn);"
    "  float2 sl = gnm.SampleGrad(ghw, float3(i.t, rm), gdx, gdy) * (0.25 * grl.x * grl.y * gmn[rm]);"
    "  float3 tx = normalize(float3(1, 0, 0) - n0 * n0.x), n1 = normalize(n0 - sl.x * tx - sl.y * cross(n0, tx)), l0 = gla.rgb, l1 = gla.rgb;"
    "  for (int kl = 0; kl < (int)gla.w; kl++) { l0 += glc[kl].rgb * max(0, dot(n0, gld[kl].xyz)); l1 += glc[kl].rgb * max(0, dot(n1, gld[kl].xyz)); }"
    "  c.rgb *= lerp(1, clamp(saturate(l1) / max(saturate(l0), 0.02), 0.6, 1.5), saturate((i.gw.z + 0.005) * 200)); }"
    // a layer of the ground (render_ground.c THE GROUND'S BORDERS): the tile's textures weighed together, each by its share
    // of the corners here (bilinear: along a tile's edge only its two ends count, so that neighbouring tiles meet) and its
    // height here, noise mixed in - (share x e^(4 height))^p, p the sharper the less soft. The layer covers what was drawn
    // before it in the tile (the lower addresses: the table's order) by its weight against theirs; the first, the base, whole.
    // A tile without the table (a space map's edge corner) as before: the layer's own heights over its fade
    // the tile's terrains by their sets' first textures, their noise by those (render_ground.c rg_canon: a set's textures
    // over its blocks of tiles broke the borders at the blocks' edges), their heights each texture's own: gm's bits 0-10
    // the texture's material + 1, 11-21 its set's first's
    " [branch] if (gk > 0 && i.gt.a >= 0 && (i.gm >> 11) > 0) { uint own = (i.gm >> 11) - 1; int2 q = int2(floor(i.gw.xy)); uint4 tq = gtq.Load(int3(q, 0));"
    "  if (tq.x == 0) { if (c.a > 0 && c.a < 1) { float gh = lerp(ght.SampleGrad(ghw, float3(i.t, (i.gm & 2047) - 1), gdx, gdy), gbz(i.gw.xy, 0), gbl.z);"
    "   c.a = lerp(c.a, saturate((c.a * (1 + gbl.y) - (1 - gh)) / gbl.y), gk); } }"
    "  else { uint4 M = (tq & 2047) - 1, R = (tq >> 11) & 3; uint orank = 4;"
    "   [unroll] for (int kb = 0; kb < 4; kb++) if (M[kb] == own) orank = R[kb];"
    "   [branch] if (orank > 0 && orank < 4) {"   // the base (every pixel of the ground) stays whole without the rest
    "   float2 f = saturate(i.gw.xy - q); float4 cw = float4(f.x * f.y, (1 - f.x) * f.y, (1 - f.x) * (1 - f.y), f.x * (1 - f.y)); float4 L; float mx = -1e30;"   // D B A C
    "   uint4 T = ((tq >> 13) & 2047) - 1;"   // each corner's texture's own heights, its terrain's noise
    "   [unroll] for (int ka = 0; ka < 4; ka++) { float gw = dot(cw, (float4)(M == M[ka])), gn = gmn[T[ka]]; float2 gu = i.gw.xy * gn;"
    "    float gh = lerp(ght.SampleGrad(ghw, float3(gu, T[ka]), pdx * gn, pdy * gn), gbz(i.gw.xy, M[ka] + 1), gbl.z);"
    "    L[ka] = gw > 0 ? log(gw) + 4 * gh : -1e30; mx = max(mx, L[ka]); }"
    "   float gp = 1.5 * (1 + gbl.y) / gbl.y, mine = 0, below = 0;"
    "   [unroll] for (int kc = 0; kc < 4; kc++) { bool first = true; [unroll] for (int kd = 0; kd < kc; kd++) first = first && M[kd] != M[kc];"
    "    float W = first && L[kc] > -1e29 ? exp(gp * (L[kc] - mx)) : 0; if (M[kc] == own) mine += W; else if (R[kc] < orank) below += W; }"
    "   c.a = lerp(c.a, mine / max(mine + below, 1e-6), gk); } } }"
    " int A = (int)round(c.a * 255), R = (int)misc.x, f = aop.w;"
    " if (f && !(f == 8 || (f == 2 && A < R) || (f == 3 && A == R) || (f == 4 && A <= R) || (f == 5 && A > R)"
    "  || (f == 6 && A != R) || (f == 7 && A >= R))) discard;"
    " float ea = edp.y > 0 ? min(x.a, d.a) : x.a; if (edp.x > 0 ? ea < edp.x : edp.x < 0 && ea >= -edp.x) discard;"
    // a move's circle lies at the level itself, a selected ship's a hundredth under it: what counts as under starts a little below.
    // The rest is split at the surface as it moves (the ground's vertex shader: sin(x y + phase) times the strength at the
    // mesh's corners, the level 0 - over the deep water; between them as the faces' plane, here the four corners'
    // blend): at the level alone, a soft edge's part under it went in the water's copy where the surface's crest stood
    // lower, and an oar's solid half met its edges' a wave's height off (the player, 2026-11-27: "the split is not at
    // the animated water surface but on a fixed one, wich still can cause a disconect betwen the opaque and transparent
    // halfes"). Still water too (the strength 0: the level itself) - the level less 0.05 left an oar's edges over the
    // water for a long way past where its solid part went under ("the transparent border is threated as underwater much
    // later than the opaque part")
    " if (wsp.x != 0) { float wc = sea.z - 0.05; if (wsp.y == 0 && wav.z > 0) { float2 wf = floor(i.w.xy), wg = i.w.xy - wf;"
    "  float4 wn = sin(float4(wf.x * wf.y, (wf.x + 1) * wf.y, wf.x * (wf.y + 1), (wf.x + 1) * (wf.y + 1)) + wav.x);"
    "  wc = lerp(lerp(wn.x, wn.y, wg.x), lerp(wn.z, wn.w, wg.x), wg.y) * wav.y; }"
    "  if (wsp.x > 0 ? i.w.z >= wc + wsp.z : i.w.z < wc + wsp.z) discard; }"
    // and a circle on the ground: over the land (wsp.y 1) or over the water (2), by the hills' map's ground under the pixel
    " if (wsp.y > 0) { float2 wg = hm.SampleLevel(hs, i.w.xy * shh.x, 0); bool wr = shh.w == 0 || wg.x - wg.y < sea.z - 0.05; if (wsp.y > 1.5 ? !wr : wr) discard; }"
    // the ground, a decal or field on it, the water: 3x3 comparisons with the casters' map, its colour in a shadow as
    // the vertex shader worked it out; with shadows all on the units, buildings and trees too, their colour without
    // the sun's part. The hills' map: in their shadow below its height (a soft edge); the darker of the two shadows
    // the water by its depth (render_water.c): the depth is the hills' map's ground (its
    // ceiling less how far the ground lies under it) under the surface's own height
    " if (wat.x > 0 && shd.x == 6 && shh.w > 0) { float2 wh = hm.SampleLevel(hs, i.w.xy * shh.x, 0);"
    "  float wd = max(0, i.w.z - (wh.x - wh.y));"
    "  c.a = saturate(c.a * lerp(wat.y, wat.z, 1 - exp(-wd * wat.x))) * saturate(wd * wat.w);"
    " }"
    // the light the waves gather on the seabed ([display] water_caustics, caus): the ground
    // under the level, from the map, lit by the pattern of the waves (cwl) at its own place - what lies over it comes after
    // as for the seabed's own colour: the water's step fogs it by the way through the water, the shadows here darken it, the
    // surface covers part of it. Drawn by the surface before, of the place behind it (the player, 2026-11-10: "instead of
    // bothering the water shader, should this maybe be part of the terrain renderer? blur and fogging come than for free
    // later") - the surface shows itself at less than half, so what it drew showed about as much as the seabed's own light
    // does under it. Faded in at the waterline by the shallower of its own depth and the hills' map's, by which the surface
    // thins out at the shore: by its own alone a line lay on sand the surface no longer covered, a white streak on the beach.
    // Added to each of the ground's layers alike: their blend keeps it. The pattern before (the player: "to uniform", "in
    // realithy they move in one direction, not random cells"): a net of moving cells, bent and broken by noise
    " if (gnd.x == 1 && wat.x > 0 && cau.x > 0 && sea.w == 0 && i.w.z < sea.z && i.gt.a >= 0) { float cd = sea.z - i.w.z, cf = cd;"
    "  if (shh.w > 0) { float2 ch = hm.SampleLevel(hs, i.w.xy * shh.x, 0); cf = min(cf, max(0, sea.z - (ch.x - ch.y))); }"
    "  c.rgb = max(0, c.rgb + i.gl * caus(i.w, cd, cf)); }"
    // and on what stands in the water under the level - a ship's hull, a unit wading (the casters: SH_CAST, SH_TINT, SH_TREE),
    // its own lit colour brighter on the lines, faded in over its first 0.075 tiles under the level, not the seabed's 0.45 (a
    // hull lies hardly deeper; the player, 2026-11-11: "next making casutics work on units again" - drawn by
    // the surface they had lit what lay behind it; on the seabed alone they had left the units)
    " if (gnd.x == 0 && (shd.x == 2 || shd.x == 3 || shd.x == 9) && wat.x > 0 && cau.x > 0 && sea.w == 0 && i.w.z < sea.z) {"
    "  float cd = sea.z - i.w.z; c.rgb = max(0, c.rgb * (1 + caus(i.w, cd, cd * 6) * cat.w)); }"
    " bool g = shd.x == 1 || shd.x == 4 || shd.x == 6, rc = sht.y > 0 && (shd.x == 2 || shd.x == 3 || shd.x == 9);"
    " if ((g || rc) && (shd.z > 0 || shh.w > 0)) { float z = min(i.q.z, 0.9999), l = 9, b = g ? shd.w : sht.z, hl = 0;"
    "  if (shd.z > 0) { l = shlook(sm, smn, shn[0], shn[1], i.q.xyz, b);"
    "   if (sht.w > 0) l = lerp(l, shlook(sma, smna, shn[2], shn[3], mul(float4(i.q.xyz, 1), shb).xyz, b), sht.w); }"
    // The ground and what lies on it read how far the map's own ground is under the ceiling (its second number, 0 where
    // the sun reaches): no comparison of the map's texels with the ground's triangles, which part on a slope, so the edge
    // can be sharp everywhere - where a hill's shadow lands and a unit on top of the hill must meet it (a fade from the
    // true edge to 0.75 tiles inside it left the two apart, the player 2026-11-08). A unit or the water stands above the
    // ground: its own height against the ceiling, as soft as ever
    "  if (shh.w > 0) { float2 hh = hm.SampleLevel(hs, i.w.xy * shh.x, 0); bool og = (shd.x == 1 || shd.x == 4) && i.gt.a > -1.5;"   // a space map's face: its own height
    "   hl = saturate(((og ? hh.y : hh.x - i.w.z) - (og ? 0.01 : shh.z)) / (og ? min(0.12, shh.y) : shh.y)); }"
    "  c.rgb *= lerp(1, i.k, max(1 - l / 9, hl) * i.q.w * (shd.x == 6 ? sht.x : 1)); }"
    // the mirrored picture on the surface (render_water.c), moved by the waves' slope (cat.z) and a little by the water's
    // texture, none of it at
    // the shore, all from the depth of full strength on; in that picture's own pass what lies under the level is left out and what
    // the fog has taken goes with it (its alpha the object's own fog)
    " if (rfa.z > 0 && shd.x == 6) { float2 ru = (i.p.xy - rfb.xy + wpix(wslope(i.w.xy) * cat.z, wdx, wdy)) * rfb.zw + (x.rg - 0.5) * rfa.y;"
    "  float rk = rfa.x; if (shh.w > 0) { float2 rh = hm.SampleLevel(hs, i.w.xy * shh.x, 0);"
    "   rk *= smoothstep(0, 1, (i.w.z - (rh.x - rh.y)) * rfa.w); }"
    "  float4 rc = rfl.SampleLevel(hs, ru, 0); c.rgb = lerp(c.rgb, rc.rgb, rc.a * rk); c.a = lerp(c.a, 1, rc.a * rk); }"
    " if (sea.w > 0) { if (i.w.z < sea.z) discard; c.a = misc.y > 0.5 ? saturate(i.f) : 1; }"
    // what is drawn under the water's level after the water's step (wsp.x 1: the see-through draws' parts under it, the
    // transparency's among them - not the circles' parts, wsp.y) isn't in the step's copy: it takes the step's
    // tint and fog itself, by its own way through the water from where the line of sight enters it (render_water.c THE
    // WATER'S STEP AND WHAT COMES AFTER IT)
    // - each by what its blend makes of its colour (misc.w, rd3_blend_kind): laid over by its alpha, toward the fog's colour;
    // added, its light swallowed toward none (toward the fog's colour it added the fog once more over the water the step had
    // fogged: the player 2026-11-27, an explosion's whole square lighter, "the fully transprant parts of the explosion cause
    // double fogging"); its colour already times its alpha, toward the fog's colour times its alpha; multiplied, toward
    // white (none) and not tinted (what it darkens is tinted)
    " if (wsp.x > 0 && wsp.y == 0 && wtn.x > 0 && wop.w > 0 && i.w.z < sea.z && wop.z > sea.z) { float dz = sea.z - i.w.z;"
    "  float wp = saturate(length(i.w - wop.xyz) * dz / (wop.z - i.w.z) * wop.w), wq = wp * wp * (3 - 2 * wp);"
    "  c.rgb = misc.w > 2.5 ? lerp(c.rgb * wtint(i.w.z, dz), wtm.yzw * saturate(c.a), wq) : misc.w > 1.5 ? lerp(c.rgb, 1, wq)"
    "   : misc.w > 0.5 ? c.rgb * wtint(i.w.z, dz) * (1 - wq) : lerp(c.rgb * wtint(i.w.z, dz), wtm.yzw, wq); }"
    " if (misc.y > 0.5) c.rgb = lerp(fog_sky(i.p.xy), c.rgb, saturate(i.f));"
    // the overlay laid on the ground and the water's surface by their place on the map (render_ground.c gov) - their own
    // vertices' (gw: the map's tiles, the level at 0; w goes through the shadows' constants, set only with them on); the ground
    // under the water's surface none - the line is the surface's. The surface as it moves (gw.w: its height at the
    // ground's vertex, sin(x y + phase) times its strength, over land half of (sin - 1) - the water's own triangles are the
    // ground's): under the level fixed at -0.02 the line was drawn twice where a wave stood over the ground, on the ground and
    // on the surface above it (the player, 2026-12-07: "the overlay overlaps at the water line"). Exact, no margin under it:
    // both heights run linear over the same triangles, and 0.005 under the surface was a band of the beach's width seen
    // through the water under the surface's own line (the player, of that: "thats always a small overlap now where
    // terrain and watter meet"). Over the water its alpha
    // joins the surface's: the line as strong over the seabed behind it as on land (ov_at: RD3_OV_AT_HLSL)
    " if (gnd.x > 0 && gov.x > 0 && (gnd.x > 1.5 || i.gw.z >= i.gw.w)) { float4 o = ov_at(i.gw.xy, s);"
    "  if (any(o != 0)) {"
    "   if (gnd.x > 1.5) { float a = 1 - (1 - c.a) * (1 - o.a); if (a > 0) c.rgb = (c.rgb * c.a * (1 - o.a) + o.rgb) / a; c.a = a; }"
    "   else c.rgb = c.rgb * (1 - o.a) + o.rgb; } }"
    " return c; }\n"
    // the water's step over the picture (render_water.c rd3_water_pass): a pixel of the surface, what was drawn behind it
    // from the copy toward the water's colour by the way from the surface to it (views' depths: the ratio of the two along
    // the same line of sight); nothing drawn behind it is the farthest there is. The surface's vertices bring the light
    // and the game's fade to black at what isn't explored, its fog the distance's. The refraction (cat.y): what lies
    // behind read aside by the waves' slope, by the way through the water to it - none at the shore, all from a quarter
    // tile on -, but only what lies behind the surface there too: a hull or the shore in front of it stays where it is.
    // Read within the viewport (wtv): outside it nothing is drawn - the strip under the interface's bar -, and read there a
    // surface pixel at the screen's edge took it for nothing behind, the water's whole colour: a blue band waving along
    // the bottom (the player, 2026-11-27: "it should maybe smear the last availabe terrain downward"); the last row read
    // instead. Nor nothing behind for something: where the ground's mesh ends inside the view, what lies aside of it
    // stays where it is
    "Texture2D oac : register(t16); Texture2D<float> orv : register(t17); Texture2D<float2> wof : register(t3);\n"   // the soft edges' layer and their depths (render_water.c THE SOFT EDGES UNDER THE LEVEL); the step's shifts
    "struct WO { float4 c : SV_Target0; float2 o : SV_Target1; };\n"   // the picture; the refraction's shift there (render_water.c otex)
    "WO wfog(O i) { int3 a = int3(i.p.xy, 0); float d = wsd.Load(a), wp = 1, wl = length(i.w - wop.xyz);"
    " float2 wx = ddx(i.w.xy), wy = ddy(i.w.xy);"
    // The move's strength by the way through the water to what is read, not to what lies behind this pixel: read once
    // by the pixel's own, then again by the depth found there. By the pixel's own, the seabed far behind beside an oar
    // moved the oar into those pixels by the seabed's whole move, and the oar's own pixels, its depth a little under the
    // surface, read near themselves: the oar shown twice, and its see-through parts after the step - moved by their own
    // way through the water - beside neither (the player, 2026-11-27: "they should be one piece, but are two split apart")
    // (the depth under the level: the surface point's, less the way behind it times the line of sight's fall a unit;
    // nothing behind, the whole move - or a soft edge's in front of it, from their layer drawn before the step: orv, its
    // depth + 1 where one shows, 0 none. By what lies behind alone an oar's see-through rim took the seabed's move and
    // its core its own: "still some slight mismatches where the core moves difrent to the transparent edges", the player
    // 2026-11-27 - the layer is read where the step reads, render_water.c THE SOFT EDGES UNDER THE LEVEL)
    " if (cat.y > 0) { float tw = d < 0.99999 ? wl * max((i.p.z - wfc.w) / (d - wfc.w) - 1, 0) : 1e3, vz = max(wop.z - i.w.z, 0) / wl;"
    "  float ez = orv.Load(a); float2 ou = wpixu(wslope(i.w.xy) * cat.y, wx, wy), bp = i.p.xy + wclamp(ou * saturate((ez > 0 ? ez - 1 : sea.z - i.w.z + tw * vz) * 2)); if (wtv.z > wtv.x) bp = clamp(bp, wtv.xy, wtv.zw);"
    "  float db = wsd.Load(int3(bp, 0)); tw = db < 0.99999 ? wl * max((i.p.z - wfc.w) / (db - wfc.w) - 1, 0) : 1e3; ez = orv.Load(int3(bp, 0));"
    "  bp = i.p.xy + wclamp(ou * saturate((ez > 0 ? ez - 1 : sea.z - i.w.z + tw * vz) * 2)); if (wtv.z > wtv.x) bp = clamp(bp, wtv.xy, wtv.zw);"
    "  int3 b = int3(bp, 0); db = wsd.Load(b);"
    "  if (db > i.p.z && (db < 0.99999 || d >= 0.99999)) { a = b; d = db; } }"
    " if (d < 0.99999) wp = saturate(wl * max((i.p.z - wfc.w) / (d - wfc.w) - 1, 0) * wop.w);"
    " float3 fc = wfc.rgb * i.c.rgb; if (misc.y > 0.5) fc = lerp(fog_sky(i.p.xy), fc, saturate(i.f));"
    // the tint by depth (render_water.c THE TINT BY DEPTH): of the point behind on the same line of sight; under the fog of
    // where the line enters
    " float3 bc = wsc.Load(a).rgb;"
    " if (wtn.z > 0 && d < 0.99999) { float3 bp = wop.xyz + (i.w - wop.xyz) * ((i.p.z - wfc.w) / (d - wfc.w)), tc = wtint(bp.z, sea.z - bp.z);"
    "  float3 fr = misc.y > 0.5 ? fog_sky(i.p.xy) * (1 - saturate(i.f)) : float3(0, 0, 0); bc = bc * tc + fr * (1 - tc); }"
    " WO o; o.c = float4(lerp(bc, fc, wp * wp * (3 - 2 * wp)), 1); o.o = float2(a.xy - int2(i.p.xy)); return o; }\n"
    // the camera under the water (render_water.c rw_under): the finished picture, each pixel toward the water's colour by
    // the way its line of sight runs under the level from the eye - all of it to what lies under the water, to where it
    // rises over the level for what lies above (nothing behind: the far depth); tinted by its depth as behind the
    // surface. wui the picture's clip space to the map; wue the eye, 1 / the way that hides all; wuf the level, the
    // colour; wuv the viewport's first pixel, 1 / its size. A pixel of depth 0 is the panels' (the unit's and the
    // minimap's, kept from frame to frame: tinted at each, the unit's turned black - the player, 2026-11-30: "in the
    // underwater vie wthe unit stats get blacked out (or blue sometime)"): left alone, as the smoothing leaves it
    "cbuffer wuc : register(b8) { row_major float4x4 wui; float4 wue; float4 wuf; float4 wuv; };\n"
    "float4 wund(float4 p : SV_Position) : SV_Target { int3 a = int3(p.xy, 0); float d = wsd.Load(a); if (d <= 0) discard; d = min(d, 0.99999); float3 c = wsc.Load(a).rgb;"
    " float2 n = (p.xy - wuv.xy) * wuv.zw * float2(2, -2) + float2(-1, 1); float4 q = mul(float4(n, d, 1), wui); float3 bp = q.xyz / q.w, e = wue.xyz;"
    " float l = length(bp - e); if (bp.z > wuf.x) l *= saturate((wuf.x - e.z) / max(bp.z - e.z, 1e-5)); else c *= wtint(bp.z, wuf.x - bp.z);"
    " float w = saturate(l * wue.w); return float4(lerp(c, wuf.yzw, w * w * (3 - 2 * w)), 1); }\n"
    // a unit seen through a building (render_silhouette.c): vs's own, its entry's fourth number the player's colour; the
    // colour lit as the unit is - on a white part the brightest channel of its vertex colour, on a part in the player's
    // colour (the vertex colour the light times it: nearer the player's colour's direction than grey's) the vertex colour
    // over the player's colour, eased between the two; the brightest channel alone took the colour in twice there, those
    // parts darker (the player, 2026-11-19: "the parts of the silluete that are alredy colored on the model apear darker") -
    // where a building's surface is what the pixel shows and the unit lies behind it
    "O vsil(I i, uint id : SV_VertexID) { uint r = id >= 0x80000000 ? (id >> 12) & 0x3FFFF : (uint)i.w; if (r == 0x3FFFF) r = i.inst; r *= 8; O o = vs(i, id);"
    " uint q = (uint)wt.Load(r + 7).w; o.k = float3((q >> 16) & 255, (q >> 8) & 255, q & 255) / 255; return o; }\n"
    "Texture2D<float> slb : register(t10); Texture2D<float> slz : register(t11);\n"
    "cbuffer sf : register(b4) { float4 slf; };\n"   // the depth's terms a, b (depth = a + b / the view's distance in tiles); the tiles behind the face at which the fade starts and ends
    "float4 psil(O i) : SV_Target { int3 a = int3(i.p.xy, 0); float bz = slb.Load(a);"
    " if (i.p.z <= bz + 1e-6 || slz.Load(a) + 2e-6 < bz) discard;"
    " float fd = 1; if (slf.w > slf.z) { fd = 1 - saturate((slf.y / (i.p.z - slf.x) - slf.y / (bz - slf.x) - slf.z) / (slf.w - slf.z)); if (fd <= 0) discard; }"
    " float e = 1; if (op.w) { e = t.Sample(s, i.t).a; if (e < 0.5) discard; }"
    " float3 v = i.c.rgb, vn = normalize(v + 1e-5), kn = normalize(i.k + 1e-5);"
    " float l = lerp(max(v.r, max(v.g, v.b)), dot(v, i.k) / max(dot(i.k, i.k), 1e-4), saturate((dot(vn, kn) - dot(vn, 0.57735)) * 8 + 0.5));"
    " float3 c = i.k * l; if (misc.y > 0.5) c = lerp(fogc.rgb, c, saturate(i.f));"
    " return float4(c, e * fd); }\n"
    // a building's see-through part into the buildings' depth: where it is solid enough to be seen
    "void psbd(O i) { if (ps(i).a < 0.3) discard; }\n"
    // the silhouettes' finished picture over the scene, see-through as one
    "Texture2D slc : register(t12);\n"
    "float4 pslc(float4 p : SV_Position, float2 uv : TEXCOORD0) : SV_Target { float4 c = slc.Load(int3(p.xy, 0)); if (c.a == 0) discard;"
    " return float4(c.rgb, c.a * 0.55); }\n"
    // the see-through part of a draw into its pixels' lists (render_oit.c): its colour with its alpha, how far it lies (p.w:
    // the view's) and the list's entry before it. The depth is tested first: what stands behind something solid isn't listed
    // A pass before it (psoitt) multiplies, in 16 steps of the distance (each twice as far as the second before), what the
    // layers of a step let through: a layer behind steps that let nothing through (1.5 / 255 - what 8 bits round a product of
    // small parts up to is under it) isn't listed
    "uint oitk(float z) { return (uint)clamp(log2(max(z, 1e-3)) * 2 + 2, 0, 15); }\n"
    "struct OT { float4 a : SV_Target0; float4 b : SV_Target1; float4 c : SV_Target2; float4 d : SV_Target3; };\n"
    "OT psoitt(O i) { float a = saturate(ps(i).a); uint k = oitk(i.p.w); float4 m = float4(k % 4 == uint4(0, 1, 2, 3)) * a;"
    " OT o; o.a = k / 4 == 0 ? m : 0; o.b = k / 4 == 1 ? m : 0; o.c = k / 4 == 2 ? m : 0; o.d = k / 4 == 3 ? m : 0; return o; }\n"
    "Texture2D ota : register(t23); Texture2D otb : register(t24); Texture2D otc : register(t25); Texture2D otd : register(t26);\n"
    "float oitv(int3 a, uint k) { float4 v[4] = { ota.Load(a), otb.Load(a), otc.Load(a), otd.Load(a) }; float t1 = 1;"
    " for (uint j = 0; j < 16; j++) t1 *= j < k ? v[j / 4][j % 4] : 1; return t1; }\n"
    "struct ON { uint c; float z; uint n; };\n"
    "RWTexture2D<uint> uh : register(u0); RWStructuredBuffer<ON> un : register(u1);\n"
    "[earlydepthstencil] void psoit(O i) { if (oitv(int3(i.p.xy, 0), oitk(i.p.w)) < 0.006) discard; float4 c = ps(i); uint4 k = uint4(saturate(c) * 255 + 0.5); if (k.a == 0) discard;"
    " uint m, st, at = un.IncrementCounter(); un.GetDimensions(m, st); if (at < m) {"
    " ON e; e.c = k.r | k.g << 8 | k.b << 16 | k.a << 24; e.z = i.p.w; uint o; InterlockedExchange(uh[uint2(i.p.xy)], at + 1, o); e.n = o; un[at] = e; } }\n"
    // the lists over the scene: a pixel's layers sorted by how far they lie (24, the nearest of more; equally far ones
    // by their colour: the list's order is the graphics card's, another one every frame) and put together from the
    // front, each seen through those before it. The layers under the water's level (wsp.x 1) read where the water's step
    // read the picture behind the surface: bent as the seabed behind them (render_water.c THE WATER'S STEP AND WHAT COMES AFTER IT)
    "Texture2D<uint> oh : register(t16); StructuredBuffer<ON> ol : register(t17);\n"
    "float4 poitc(float4 p : SV_Position, float2 uv : TEXCOORD0) : SV_Target { int3 a = int3(p.xy, 0);"
    " if (wsp.x > 0 && wsp.y == 0) a.xy += int2(round(wof.Load(a))); uint at = oh.Load(a); if (at == 0) discard;"
    " uint kc[24]; float kz[24]; int n = 0;"
    " [loop] for (int g = 0; g < 1024 && at != 0; g++) { ON e = ol[at - 1]; at = e.n; int j = n;"
    "  if (n == 24) { if (e.z >= kz[23]) continue; j = 23; } else n++;"
    "  [loop] while (j > 0 && (kz[j - 1] > e.z || (kz[j - 1] == e.z && kc[j - 1] > e.c))) { kz[j] = kz[j - 1]; kc[j] = kc[j - 1]; j--; }"
    "  kz[j] = e.z; kc[j] = e.c; }"
    " float3 s = 0; float t1 = 1; [loop] for (int l = 0; l < n; l++) { float4 c = float4(kc[l] & 255, kc[l] >> 8 & 255, kc[l] >> 16 & 255, kc[l] >> 24) / 255;"
    "  s += c.rgb * c.a * t1; t1 *= 1 - c.a; }"
    " return float4(s / max(1 - t1, 1e-5), 1 - t1); }\n"
    // the soft edges under the water's level, into their layer (render_water.c rw_edges_layer): the colour, and the depth
    // under the level + 1 where a texel shows (0 none)
    "struct EO { float4 c : SV_Target0; float4 z : SV_Target1; };\n"
    "EO pswel(O i) { EO o; o.c = ps(i); o.z = float4(max(sea.z - i.w.z, 0) + 1, 0, 0, o.c.a > 0.004 ? 1 : 0); return o; }\n"
    // the layer over the scene, read where the water's step read the picture behind the surface (its move took the
    // edges' depths into account: wfog) - each pixel of the edges moved as the solid part beside it
    "float4 pwel(float4 p : SV_Position, float2 uv : TEXCOORD0) : SV_Target { int3 a = int3(p.xy, 0); a.xy += int2(round(wof.Load(a))); return oac.Load(a); }\n";

// The upload buffers, rings the frame's list draws from (render_frame.c): a busy base's frame about 4 MB of vertices.
// A ring full while the list still holds draws draws the list first (rd3_upload) - the frame then in parts, and a
// part's ground gets the shadows of only its own casters: over the 8000-unit save's archers (3 million vertices a
// frame) 2 parts more a frame, the shadows of the rows of units after the cut gone, a cut that moved every frame
// (the player: "the shadows repeatedly load in like scanlines"). Such a ring is made twice as big then, up to 8
// times its first size, so the next frames fit in one.
#define RD3_VB_BYTES (48u << 20)
#define RD3_IB_BYTES (16u << 20)
#define RD3_WB_BYTES (4u << 20)   // the batches' entries (rb_world), appended like the vertices (no discard a batch)
#define RD3_GROW_MAX 8
#define RD3_RESTART 0xFFFFFFFFu   // an upload ring's place: it starts over at its next use (rd3_upload)
// THE BATCH: the game draws an object at a time (5000 draws a frame in a busy base, each a few dozen triangles), and
// a draw call costs its time on the game's thread whatever its size. Draws in a row whose states match - the same
// texture, blend, lights ... - differing only in their world matrix and material are collected and drawn as one: their
// vertices (with their entry's index in the batch's table, rb_world) and indices into the upload buffers, then one
// DrawIndexed. Strips
// become lists (one batch takes many). A state that changes (rd3_prepare) ends the batch (rd3_flush): into the frame's
// list (render_frame.c), drawn when the frame is done or something else needs the context (rd3_submit).
#define RB_VERTS 65536       // a draw's: RD_VB_ROOM's (the ground's materials with the margin, render_frame.c)
#define RB_INDICES (RB_VERTS * 3)
#define RB_WORLDS 4096       // entries: a blended draw has one of its own (its runs)
typedef struct { uint8_t fvf[36]; uint32_t w; } rb_vertex;   // FVF 0x152 and its entry's index
internal struct {
    rb_vertex *v;
    uint32_t *i;
    rb_world *w;
    int nv, ni, nw;
    D3D11_PRIMITIVE_TOPOLOGY topo;
    int morph;      // the batch's draws are blended ones (render_morph.c): indices only, no vertices; 2: instances (render_instance.c)
    LONG batches;   // draw calls made (the minute's line)
} g_rb;
typedef struct { uint32_t key; void *obj; } rd3_cached;
internal struct {
    int ready, bound;
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps;
    ID3D11InputLayout *inputs;
    ID3D11Buffer *vcb, *pcb, *wb, *vb, *ib;
    ID3D11ShaderResourceView *wsrv;
    UINT vb_pos, ib_pos, wb_pos;
    UINT vb_cap, ib_cap, wb_cap;   // their sizes (bytes): RD3_*_BYTES, grown (rd3_upload)
    rd3_vcb vc;
    rd3_pcb pc;
    // the states the batch is collected under (the frame's list draws with them)
    ID3D11RenderTargetView *rtv;
    ID3D11DepthStencilView *dsv;
    void *blend, *depth, *raster, *samp;
    void *depth_soft;   // the depth state as it is without writing (rf_edges); NULL: it writes none anyway
    int sil;            // the batch's part in the silhouettes (render_silhouette.c SIL_)
    int blended;
    uint32_t bkey;      // the blend's key (rd3_mk_blend): blended, source, destination
    ID3D11ShaderResourceView *srv;
    rd_surface *srv_of;   // the surface srv shows (its chain's top) and whether keyed: render_frame.c's kept interface
    int srv_keyed;
    D3D11_VIEWPORT vport;
    int clip_on;          // cut to clip (left, top, right, bottom: the interface's pixels) - g_ui_clip as bound, its seq
    float clip[4];
    LONG clip_seq;
    rd3_cached blends[32], depths[32], rasters[8], samps[32];
    int n_blend, n_depth, n_raster, n_samp;
    // the map's camera this frame (render_overlay.c draws with it): view x projection, the viewport; the overlay drawn
    float scene_vp[16], scene_view[16];   // and its view (render_frame.c rf_shift: the camera's axes)
    D3D11_VIEWPORT scene_port;
    int scene_seen, overlay_done;
    rd_device *prep_dev;   // whose states are bound (rd3_prepare), with which clamp
    int prep_clamp;
} g_rd3;

// an upload ring of `bytes` into *b (bind: its use - the world matrices' with their view, g_rd3.wsrv); the old one
// released only once the new is made
internal HRESULT rd3_make_upload(ID3D11Buffer **b, UINT bytes, UINT bind) {
    D3D11_BUFFER_DESC ud = { bytes, D3D11_USAGE_DYNAMIC, bind, D3D11_CPU_ACCESS_WRITE, 0, 0 };
    ID3D11Buffer *nb = NULL;
    ID3D11ShaderResourceView *nv = NULL;
    HRESULT hr = ID3D11Device_CreateBuffer(g_d3d.dev, &ud, NULL, &nb);
    if (SUCCEEDED(hr) && bind == D3D11_BIND_SHADER_RESOURCE) {
        D3D11_SHADER_RESOURCE_VIEW_DESC sd = { .Format = DXGI_FORMAT_R32G32B32A32_FLOAT, .ViewDimension = D3D11_SRV_DIMENSION_BUFFER };
        sd.Buffer.NumElements = bytes / 16;
        hr = ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)nb, &sd, &nv);
        if (FAILED(hr)) D3D_RELEASE(nb);
    }
    if (FAILED(hr)) return hr;
    D3D_RELEASE(*b);
    *b = nb;
    if (nv) { D3D_RELEASE(g_rd3.wsrv); g_rd3.wsrv = nv; }
    return hr;
}
internal int rd3_init(void) {
    if (g_rd3.ready) return g_rd3.ready > 0;
    g_rd3.ready = -1;
    if (!g_d3d.dev) return 0;
    ID3DBlob *code = d3d_compile(k_rd3_shader, sizeof k_rd3_shader - 1, "vs", "vs_4_0");
    HRESULT hr = code ? ID3D11Device_CreateVertexShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_rd3.vs) : E_FAIL;
    static const D3D11_INPUT_ELEMENT_DESC el[] = {   // FVF 0x152
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 28, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "WORLD", 0, DXGI_FORMAT_R32_UINT, 0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 },     // rb_vertex
        { "INST", 0, DXGI_FORMAT_R32_UINT, 1, 0, D3D11_INPUT_PER_INSTANCE_DATA, 1 } };   // render_instance.c
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateInputLayout(g_d3d.dev, el, 6, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), &g_rd3.inputs);
    D3D_RELEASE(code);
    code = SUCCEEDED(hr) ? d3d_compile(k_rd3_shader, sizeof k_rd3_shader - 1, "ps", "ps_4_0") : NULL;
    hr = code ? ID3D11Device_CreatePixelShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_rd3.ps) : E_FAIL;
    D3D_RELEASE(code);
    D3D11_BUFFER_DESC bd = { sizeof(rd3_vcb), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBuffer(g_d3d.dev, &bd, NULL, &g_rd3.vcb);
    bd.ByteWidth = sizeof(rd3_pcb);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBuffer(g_d3d.dev, &bd, NULL, &g_rd3.pcb);
    if (SUCCEEDED(hr)) hr = rd3_make_upload(&g_rd3.vb, g_rd3.vb_cap = RD3_VB_BYTES, D3D11_BIND_VERTEX_BUFFER);
    if (SUCCEEDED(hr)) hr = rd3_make_upload(&g_rd3.ib, g_rd3.ib_cap = RD3_IB_BYTES, D3D11_BIND_INDEX_BUFFER);
    if (SUCCEEDED(hr)) hr = rd3_make_upload(&g_rd3.wb, g_rd3.wb_cap = RD3_WB_BYTES, D3D11_BIND_SHADER_RESOURCE);
    if (FAILED(hr)) return rd_fail("the 3D pipeline", hr), 0;
    g_rb.v = malloc(RB_VERTS * sizeof *g_rb.v);
    g_rb.i = malloc(RB_INDICES * sizeof *g_rb.i);
    g_rb.w = malloc(RB_WORLDS * sizeof *g_rb.w);
    if (!g_rb.v || !g_rb.i || !g_rb.w) return rd_fail("the 3D pipeline's batch", E_OUTOFMEMORY), 0;
    g_rd3.vb_pos = g_rd3.ib_pos = g_rd3.wb_pos = RD3_RESTART;   // the first write discards
    g_rd3.ready = 1;
    g_ui_clip.able = g_text_dc;   // (the mod's screens cut their columns' rows: rd3_prepare, rf_draw; the texts on the own text DC)
    return 1;
}

// a state object for key, made by mk the first time
internal void *rd3_cache(rd3_cached *c, int *n, int cap, uint32_t key, void *(*mk)(uint32_t)) {
    for (int i = 0; i < *n; i++)
        if (c[i].key == key) return c[i].obj;
    void *o = mk(key);
    if (o && *n < cap) { c[*n].key = key; c[*n].obj = o; (*n)++; }
    return o;   // past the cap: made again each time (never with the game's ~10 combinations)
}
// D3DBLEND (1..11 as Direct3D 11's; 12 / 13 both-alpha) -> Direct3D 11, for colour or for alpha
internal D3D11_BLEND rd3_blend_op(DWORD b, int src, int alpha) {
    if (b == D3DBLEND_BOTHSRCALPHA) b = src ? D3DBLEND_SRCALPHA : D3DBLEND_INVSRCALPHA;
    else if (b == D3DBLEND_BOTHINVSRCALPHA) b = src ? D3DBLEND_INVSRCALPHA : D3DBLEND_SRCALPHA;
    if (b < 1 || b > 11) b = src ? D3DBLEND_ONE : D3DBLEND_ZERO;
    if (alpha && (b == 3 || b == 4 || b == 9 || b == 10)) b += 2;   // colour factors -> their alpha's
    return (D3D11_BLEND)b;
}
internal void *rd3_mk_blend(uint32_t key) {
    D3D11_BLEND_DESC bl = { 0 };
    D3D11_RENDER_TARGET_BLEND_DESC *r = &bl.RenderTarget[0];
    r->BlendEnable = key & 1;
    DWORD s = key >> 1 & 15, d = key >> 5 & 15;
    r->SrcBlend = rd3_blend_op(s, 1, 0); r->DestBlend = rd3_blend_op(d, 0, 0); r->BlendOp = D3D11_BLEND_OP_ADD;
    r->SrcBlendAlpha = rd3_blend_op(s, 1, 1); r->DestBlendAlpha = rd3_blend_op(d, 0, 1); r->BlendOpAlpha = D3D11_BLEND_OP_ADD;
    r->RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ID3D11BlendState *o = NULL;
    ID3D11Device_CreateBlendState(g_d3d.dev, &bl, &o);
    return o;
}
internal void *rd3_mk_depth(uint32_t key) {   // enable, write, D3DCMP (as Direct3D 11's)
    D3D11_DEPTH_STENCIL_DESC ds = { 0 };
    ds.DepthEnable = key & 1;
    ds.DepthWriteMask = key & 2 ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
    DWORD f = key >> 2 & 15;
    ds.DepthFunc = f >= 1 && f <= 8 ? (D3D11_COMPARISON_FUNC)f : D3D11_COMPARISON_LESS_EQUAL;
    ID3D11DepthStencilState *o = NULL;
    ID3D11Device_CreateDepthStencilState(g_d3d.dev, &ds, &o);
    return o;
}
// D3DCULL (key & 3): 1 none, 2 clockwise, 3 counter-clockwise (D3D11: clockwise is the front); key & 4 cut to a
// rectangle (g_ui_clip: render_frame.c rf_draw sets it)
internal void *rd3_mk_raster(uint32_t key) {
    D3D11_RASTERIZER_DESC rs = { 0 };
    DWORD cull = key & 3;
    rs.FillMode = D3D11_FILL_SOLID;
    rs.CullMode = cull == D3DCULL_CW ? D3D11_CULL_FRONT : cull == D3DCULL_CCW ? D3D11_CULL_BACK : D3D11_CULL_NONE;
    rs.DepthClipEnable = TRUE;
    rs.ScissorEnable = (key & 4) != 0;
    ID3D11RasterizerState *o = NULL;
    ID3D11Device_CreateRasterizerState(g_d3d.dev, &rs, &o);
    return o;
}
// D3DTADDRESS (1..4 as Direct3D 11's), D3DTFG / D3DTFN (point, linear; anisotropic as linear), D3DTFP (none, point,
// linear), the mip bias in 1/16, the anisotropy (bits 20..24)
internal void *rd3_mk_samp(uint32_t key) {
    D3D11_SAMPLER_DESC sd = { 0 };
    DWORD u = key & 7, v = key >> 3 & 7, mag = key >> 6 & 3, min = key >> 8 & 3, mip = key >> 10 & 3;
    sd.AddressU = u >= 1 && u <= 4 ? (D3D11_TEXTURE_ADDRESS_MODE)u : D3D11_TEXTURE_ADDRESS_WRAP;
    sd.AddressV = v >= 1 && v <= 4 ? (D3D11_TEXTURE_ADDRESS_MODE)v : D3D11_TEXTURE_ADDRESS_WRAP;
    sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.Filter = (D3D11_FILTER)((min >= 2 ? 0x10 : 0) | (mag >= 2 ? 0x4 : 0) | (mip == 3 ? 0x1 : 0));
    sd.MipLODBias = (float)(int8_t)(key >> 12 & 255) / 16.0f;
    // the game's linear minifying with mip levels as anisotropic: the ground at a slant kept sharp ([display] anisotropy)
    DWORD an = key >> 20 & 31;
    sd.MaxAnisotropy = an > 1 && min >= 2 && mip >= 2 ? an : 1;
    if (sd.MaxAnisotropy > 1) sd.Filter = D3D11_FILTER_ANISOTROPIC;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sd.MaxLOD = mip == D3DTFP_NONE || mip == 0 ? 0 : D3D11_FLOAT32_MAX;
    ID3D11SamplerState *o = NULL;
    ID3D11Device_CreateSamplerState(g_d3d.dev, &sd, &o);
    return o;
}

internal void rd3_mul(float *r, const float *a, const float *b) {   // r = a * b, 4x4 row-major
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + a[i * 4 + 3] * b[12 + j];
}
internal void rd3_color(float *f, D3DCOLOR c) {
    f[0] = (float)(c >> 16 & 255) / 255.0f; f[1] = (float)(c >> 8 & 255) / 255.0f;
    f[2] = (float)(c & 255) / 255.0f; f[3] = (float)(c >> 24) / 255.0f;
}
internal void rd3_value(float *f, const D3DCOLORVALUE *c) { f[0] = c->r; f[1] = c->g; f[2] = c->b; f[3] = c->a; }
internal float rd3_float(DWORD v) { float f; memcpy(&f, &v, 4); return f; }

// THE FRAME'S WORLD FOG. The game gives the fog with each draw's states (Direct3D 7's render states): its colour by the
// hour, its start and end by the camera's distance. The world's fog - the ground's, the units', the trees' - is the one
// it sets for the ground, taken there every frame (render_ground.c rg_draw_now: rd3_world_fog). A draw follows it when it
// is fogged in its colour; one fogged in another colour has a fog of its own (the game fogs the outline of a building that
// can't be placed wholly red). A draw drawn again from states kept since another frame (the trees kept by chunk,
// render_tree_chunks.c) is marked to follow it (rd_device fog_world): it takes this frame's world fog, not the fog it was
// kept with. Only a draw that follows the world's fog fogs toward the sky's gradient on the scene (rd3_prepare's misc[1] 2,
// render_frame.c rf_draw). Kept chunks held their fog from when they were made: a colour of minutes before, not the
// ground's, so each tree was fogged flat in it and missed the sky's gradient until its chunk was made again (the player,
// 2026-12-07: "the trees in fog are stille wrong, taking on a single fog color for the whole object, that single fog color
// also updates delayed, very noticable in the golden hours").
typedef struct { DWORD on, color, table, vertex, start, end, density, range; } rd_fog;
internal const int k_rd_fog_rs[] = { D3DRENDERSTATE_FOGENABLE, D3DRENDERSTATE_FOGCOLOR, D3DRENDERSTATE_FOGTABLEMODE,
    D3DRENDERSTATE_FOGVERTEXMODE, D3DRENDERSTATE_FOGSTART, D3DRENDERSTATE_FOGEND, D3DRENDERSTATE_FOGDENSITY,
    D3DRENDERSTATE_RANGEFOGENABLE };   // (rd_fog's order)
#define RD_FOG_STATES ((int)(sizeof k_rd_fog_rs / sizeof k_rd_fog_rs[0]))
internal rd_fog g_rd_fog;      // the frame's world fog
internal int g_rd_fog_known;   // ... taken (a ground drawn since the start)
internal rd_fog rd_fog_of(const DWORD *rs) {
    DWORD v[RD_FOG_STATES];
    for (int k = 0; k < RD_FOG_STATES; k++) v[k] = rs[k_rd_fog_rs[k]];
    rd_fog f = { v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7] };
    return f;
}
internal void rd3_world_fog(const rd_device *d) { g_rd_fog = rd_fog_of(d->rs); g_rd_fog_known = 1; }
// the draw follows the world's fog: marked so, or fogged in its colour
internal int rd3_fog_world(const rd_device *d) {
    return g_rd_fog_known && (d->fog_world || (d->rs[D3DRENDERSTATE_FOGENABLE] && d->rs[D3DRENDERSTATE_FOGCOLOR] == g_rd_fog.color));
}
// states kept for a draw that follows the world's fog: its own fog's left out (render_tree_chunks.c: chunks made at other
// hours share their states)
internal void rd3_fog_clear(DWORD *rs) { for (int k = 0; k < RD_FOG_STATES; k++) rs[k_rd_fog_rs[k]] = 0; }

internal volatile LONG g_rp_state;   // the probe (below)
internal void rec_count(int role, DWORD nv);   // render_record.c: a draw's role counted for the frame
internal ID3D11Buffer *g_in_ib, *g_in_ids;   // the units' instances (render_instance.c): the triangles' pool, the instance stream
internal int g_in_pool, g_in_force = -1;      // the pool is the index buffer bound now; the pipe's (-1: the ini's)
internal LONG g_in_parts, g_in_fell, g_in_cards;          // the pipe's: parts drawn that way, models left to the display DLL
internal void in_flush(void);
internal void in_cards_end(void);
internal ID3D11ShaderResourceView *g_mo_srv;   // the animation's pool (render_morph.c), bound with the list
internal volatile LONG g_rp_state;   // the pipe's rprobe (below)
#endif
#include "render_frame.c"     // the frame recorded and drawn at once
#include "render_shadows.c"   // the dynamic shadows ([display] shadows = dynamic)
#include "render_silhouette.c"   // units seen through the buildings in front of them ([display] unit_silhouettes)
#include "render_oit.c"       // what is half see-through, blended in no order ([display] unit_transparency)
#include "render_water.c"     // the water by its depth, its reflections ([display] water_look, water_reflections)
#include "render_morph.c"     // the units' animation blended on the graphics card ([display] gpu_animation)
#ifdef _WIN32
internal volatile LONG g_rwl_writes;   // writes to the world ended, any holder's (rd_hook_write_unlock): its readers tell a change
internal volatile int g_rwl_writes_on;   // ... counted: the world's lock known (the frame's first wait for it)
#endif
#include "render_drape.c"     // an earthquake's cracks and debris cut along the ground's edges, so all of them lies on it
#include "render_ground.c"    // the ground from the map itself, on the GPU (the own renderer's only ground)
#include "render_fxaa.c"      // the picture's sharpness ([display] antialias, anisotropy)
#ifdef _WIN32

// A picture on the screen (the interface's backgrounds: no depth test, every texture coordinate within 0..1) is
// sampled with CLAMP whatever the game asks: a background is tiles of 256x256 textures stretched to the screen, and with
// WRAP the bilinear filter takes its edge's half texel from the tile's opposite side - lines between the tiles (under
// DDrawCompat too). Inside the tile both are the same; the terrain (depth tested) tiles its textures and keeps WRAP.
internal int rd3_flat_picture(rd_device *d, rd_vb *vb, DWORD start, DWORD n) {
    if (d->rs[D3DRENDERSTATE_ZENABLE] || !d->tex[0] || n > 64) return 0;
    for (DWORD i = start; i < start + n; i++) {
        const float *uv = (const float *)(vb->mem + (size_t)i * vb->stride + 28);   // FVF 0x152's texture coordinates
        if (uv[0] < -0.001f || uv[0] > 1.001f || uv[1] < -0.001f || uv[1] > 1.001f) return 0;
    }
    return 1;
}
// the sampler of a texture stage's states (ts: its D3DTSS_ values), one of the cache's. clamp: CLAMP addressing
internal void *rd3_sampler_of(const DWORD *ts, int clamp) {
    int bias = (int)(rd3_float(ts[D3DTSS_MIPMAPLODBIAS]) * 16.0f);
    uint32_t au = clamp ? D3DTADDRESS_CLAMP : ts[D3DTSS_ADDRESSU], av = clamp ? D3DTADDRESS_CLAMP : ts[D3DTSS_ADDRESSV];
    uint32_t sk = (au & 7) | (av & 7) << 3 | (ts[D3DTSS_MAGFILTER] & 3) << 6 |
                  (ts[D3DTSS_MINFILTER] & 3) << 8 | (ts[D3DTSS_MIPFILTER] & 3) << 10 | (uint32_t)(bias & 255) << 12 |
                  (uint32_t)(g_fx.aniso & 31) << 20;
    return rd3_cache(g_rd3.samps, &g_rd3.n_samp, 32, sk, rd3_mk_samp);
}
// the device's states into the shaders' constants and the states the batch is collected under; 0: nothing to draw
// into. clamp: CLAMP addressing
// what a draw's blend makes of its colour, for what the water does to it (render_water.c THE WATER'S STEP AND WHAT COMES
// AFTER IT): 0 laid over by its alpha (or not blended), 1 added to what is there (the destination's factor one: glows, an
// explosion's fire), 2 multiplied with it (the source's factor zero or the destination's colour), 3 laid over with its
// colour already times its alpha (the source's factor one, the destination's one less the alpha) - in 1 and 3 a texel
// that shows nothing still adds its colour
internal int rd3_blend_kind(const DWORD *rs) {
    if (!rs[D3DRENDERSTATE_ALPHABLENDENABLE]) return 0;
    DWORD sb = rs[D3DRENDERSTATE_SRCBLEND], db = rs[D3DRENDERSTATE_DESTBLEND];
    if (db == D3DBLEND_ONE) return 1;
    if (sb == D3DBLEND_ZERO || sb == D3DBLEND_DESTCOLOR) return 2;
    if (sb == D3DBLEND_ONE && db == D3DBLEND_INVSRCALPHA) return 3;
    return 0;
}
internal int rd3_prepare(rd_device *d, int clamp) {
    rd_surface *t = d->target;
    if (!t || !t->rtv || !rd3_init()) return 0;
    // nothing but the world matrix changed since the last draw (the game sets it for each object, most other states
    // over and over to the values they have): the states bound are this draw's - the work below cost more than the draw
    rd_surface *tx = d->tex[0] ? (d->tex[0]->top ? d->tex[0]->top : d->tex[0]) : NULL;
    if (!d->changed && g_rd3.bound && g_rd3.prep_dev == d && g_rd3.prep_clamp == clamp && g_rd3.rtv == t->rtv && g_rd3.clip_seq == g_ui_clip.seq
        && g_rd3.dsv == (t->zbuf ? t->zbuf->dsv : NULL) && !(tx && tx->kind != RK_TARGET && tx->dirty))
        return 1;
    const DWORD *rs = d->rs;
    rd_fog fg = d->fog_world && g_rd_fog_known ? g_rd_fog : rd_fog_of(rs);   // (THE FRAME'S WORLD FOG)
    int full = !g_rd3.bound;
    g_rd3.bound = 1;
    // each state: the batch so far ended with the old one before it changes
    ID3D11DepthStencilView *dsv = t->zbuf ? t->zbuf->dsv : NULL;
    if (full || g_rd3.rtv != t->rtv || g_rd3.dsv != dsv) { rd3_flush(); g_rd3.rtv = t->rtv; g_rd3.dsv = dsv; }
    D3D11_VIEWPORT vp = { (float)d->viewport.dwX, (float)d->viewport.dwY, (float)d->viewport.dwWidth,
                          (float)d->viewport.dwHeight, d->viewport.dvMinZ, d->viewport.dvMaxZ };
    if (full || memcmp(&vp, &g_rd3.vport, sizeof vp)) { rd3_flush(); g_rd3.vport = vp; }
    uint32_t bk = rs[D3DRENDERSTATE_ALPHABLENDENABLE] ? 1 | (rs[D3DRENDERSTATE_SRCBLEND] & 15) << 1 | (rs[D3DRENDERSTATE_DESTBLEND] & 15) << 5 : 0;
    void *o = rd3_cache(g_rd3.blends, &g_rd3.n_blend, 32, bk, rd3_mk_blend);
    if (full || o != g_rd3.blend) { rd3_flush(); g_rd3.blend = o; g_rd3.blended = bk & 1; g_rd3.bkey = bk; }
    uint32_t dk = (rs[D3DRENDERSTATE_ZENABLE] ? 1 : 0) | (rs[D3DRENDERSTATE_ZWRITEENABLE] ? 2 : 0) | (rs[D3DRENDERSTATE_ZFUNC] & 15) << 2;
    o = rd3_cache(g_rd3.depths, &g_rd3.n_depth, 32, dk, rd3_mk_depth);
    if (full || o != g_rd3.depth) { rd3_flush(); g_rd3.depth = o; g_rd3.depth_soft = dk & 2 ? rd3_cache(g_rd3.depths, &g_rd3.n_depth, 32, dk & ~2u, rd3_mk_depth) : NULL; }
    int clip = g_ui_clip.on;   // a control of the mod's screens cut to its column (game/api/ui.c g_ui_clip)
    if (full || clip != g_rd3.clip_on || (clip && memcmp(g_rd3.clip, g_ui_clip.rc, sizeof g_rd3.clip))) {
        rd3_flush();
        g_rd3.clip_on = clip;
        memcpy(g_rd3.clip, g_ui_clip.rc, sizeof g_rd3.clip);
    }
    g_rd3.clip_seq = g_ui_clip.seq;
    o = rd3_cache(g_rd3.rasters, &g_rd3.n_raster, 8, (rs[D3DRENDERSTATE_CULLMODE] & 3) | (clip ? 4u : 0u), rd3_mk_raster);
    if (full || o != g_rd3.raster) { rd3_flush(); g_rd3.raster = o; }

    // texture stage 0 (stage 1 is always off in the game)
    const DWORD *ts = d->tss[0];
    rd_surface *tex = d->tex[0];
    int ckey = rs[D3DRENDERSTATE_COLORKEYENABLE] && tex && (tex->top ? tex->top : tex)->has_key;
    ID3D11ShaderResourceView *srv = tex ? rd_gpu_texture(tex, ckey) : NULL;
    if (tex) (tex->top ? tex->top : tex)->rf_used = g_rd_epoch;   // in the list: its pixels kept until it is drawn
    if (full || srv != g_rd3.srv) { rd3_flush(); g_rd3.srv = srv; }
    g_rd3.srv_of = tex ? (tex->top ? tex->top : tex) : NULL;
    g_rd3.srv_keyed = ckey;
    o = rd3_sampler_of(ts, clamp);
    if (full || o != g_rd3.samp) { rd3_flush(); g_rd3.samp = o; }

    // the vertex shader's constants - not when only a texture or its stage changed (most often, between two batches)
    if (full || g_rd3.prep_dev != d || (d->changed & (RD_CH_VC | RD_CH_RS))) {
        rd3_vcb vc;
        memset(&vc, 0, sizeof vc);
        rd3_mul(vc.vpm, &d->view._11, &d->proj._11);
        memcpy(vc.view, &d->view._11, sizeof vc.view);
        if (rs[D3DRENDERSTATE_ZENABLE] && (d->view._41 != 0 || d->view._42 != 0 || d->view._43 != 0)) {
            // the map's camera (a view away from the origin - the interface's 3D pieces have none): the overlay's
            memcpy(g_rd3.scene_vp, vc.vpm, sizeof vc.vpm);
            memcpy(g_rd3.scene_view, vc.view, sizeof vc.view);
            g_rd3.scene_port = vp;
            g_rd3.scene_seen = 1;
        }
        int lights = 0;
        if (rs[D3DRENDERSTATE_LIGHTING]) {
            for (int i = 0; i < 8; i++) {
                const D3DLIGHT7 *l = &d->light[i];
                if (!d->light_on[i] || l->dltType != D3DLIGHT_DIRECTIONAL) continue;   // the game's: one directional
                float len = sqrtf(l->dvDirection.x * l->dvDirection.x + l->dvDirection.y * l->dvDirection.y + l->dvDirection.z * l->dvDirection.z);
                if (len <= 0) continue;
                vc.ldir[lights][0] = l->dvDirection.x / len; vc.ldir[lights][1] = l->dvDirection.y / len;
                vc.ldir[lights][2] = l->dvDirection.z / len;
                rd3_value(vc.ldiff[lights], &l->dcvDiffuse);
                rd3_value(vc.lamb[lights], &l->dcvAmbient);
                lights++;
            }
            rd3_color(vc.gamb, rs[D3DRENDERSTATE_AMBIENT]);
            int cv = rs[D3DRENDERSTATE_COLORVERTEX] != 0;   // the vertex has a diffuse colour (COLOR1), no specular (COLOR2)
            vc.src[0] = cv && rs[D3DRENDERSTATE_DIFFUSEMATERIALSOURCE] == D3DMCS_COLOR1;
            vc.src[1] = cv && rs[D3DRENDERSTATE_AMBIENTMATERIALSOURCE] == D3DMCS_COLOR1;
            vc.src[2] = cv && rs[D3DRENDERSTATE_EMISSIVEMATERIALSOURCE] == D3DMCS_COLOR1;
        }
        vc.lit[0] = rs[D3DRENDERSTATE_LIGHTING] != 0;
        vc.lit[1] = lights;
        vc.lit[2] = rs[D3DRENDERSTATE_NORMALIZENORMALS] != 0;
        if (fg.on) {   // vertex fog (the game's); a table fog mode computed per vertex the same way
            DWORD m = fg.table != D3DFOG_NONE ? fg.table : fg.vertex;
            vc.fog[0] = (float)(m == D3DFOG_LINEAR ? 3 : m == D3DFOG_EXP2 ? 2 : m == D3DFOG_EXP ? 1 : 0);
            vc.fog[1] = rd3_float(fg.start);
            vc.fog[2] = rd3_float(fg.end);
            vc.fog[3] = rd3_float(fg.density);
            if (vc.fog[0] == 3 && vc.fog[2] == vc.fog[1]) vc.fog[2] += 1e-6f;
        }
        // Direct3D 7's pixel centres are at whole coordinates, Direct3D 11's at .5: a vertex at x lands on pixel x's centre
        // shifted half a pixel right and down (in clip space: + x, - y; the picture compare found 1 pixel up-left without)
        vc.vp[0] = d->viewport.dwWidth ? 1.0f / (float)d->viewport.dwWidth : 0;
        vc.vp[1] = d->viewport.dwHeight ? -1.0f / (float)d->viewport.dwHeight : 0;
        vc.vp[2] = fg.range ? 1.0f : 0.0f;
        rd3_shadow_constants(d, &vc);
        if (full || memcmp(&vc, &g_rd3.vc, sizeof vc)) { rd3_flush(); g_rd3.vc = vc; g_rf.vc_new = 1; }
    }
    int fog = g_rd3.vc.fog[0] != 0;   // (0 while fog is off)

    // the pixel shader's
    rd3_pcb pc;
    memset(&pc, 0, sizeof pc);
    pc.op[0] = (int32_t)ts[D3DTSS_COLOROP]; pc.op[1] = (int32_t)ts[D3DTSS_COLORARG1]; pc.op[2] = (int32_t)ts[D3DTSS_COLORARG2];
    pc.op[3] = srv != NULL;
    pc.aop[0] = (int32_t)ts[D3DTSS_ALPHAOP]; pc.aop[1] = (int32_t)ts[D3DTSS_ALPHAARG1]; pc.aop[2] = (int32_t)ts[D3DTSS_ALPHAARG2];
    pc.aop[3] = rs[D3DRENDERSTATE_ALPHATESTENABLE] ? (int32_t)rs[D3DRENDERSTATE_ALPHAFUNC] : 0;
    rd3_color(pc.fogc, fg.color);
    rd3_color(pc.tf, rs[D3DRENDERSTATE_TEXTUREFACTOR]);
    pc.misc[0] = (float)(rs[D3DRENDERSTATE_ALPHAREF] & 255);
    pc.misc[1] = !fog ? 0.0f : rd3_fog_world(d) ? 2.0f : 1.0f;   // on; 2: the world's (THE FRAME'S WORLD FOG)
    pc.misc[2] = ckey ? 1.0f : 0.0f;
    pc.misc[3] = (float)rd3_blend_kind(rs);
    rd3_shadow_pconstants(d, &pc);
    if (full || memcmp(&pc, &g_rd3.pc, sizeof pc)) { rd3_flush(); g_rd3.pc = pc; g_rf.pc_new = 1; }
    d->changed = 0;
    g_rd3.prep_dev = d; g_rd3.prep_clamp = clamp;
    return 1;
}

// n bytes into an upload ring (*b, *cap bytes; bind its use) at a multiple of align; the offset, or -1. A ring marked
// at the scene's end (*pos RD3_RESTART: the list was drawn, less was left in it than the frame used) holds nothing the
// list draws from: it starts over, discarded, at its first use. It was marked full instead, and the first use found it
// full while the list held the frame's draws so far from the other rings (the ground's, the units' entries) - each time
// a ring started over the frame was drawn in parts, its shadows and ambient occlusion cut (16 - 31 frames a minute in the
// player's air test, 2026-11-12: "tress flicker in and out in frames, and ao flickers for evrething"), and the ring grew
// up to its limit
internal long rd3_upload(ID3D11Buffer **b, UINT *cap, UINT bind, UINT *pos, const void *src, UINT n, UINT align) {
    if (n > *cap) return -1;
    UINT at = *pos == RD3_RESTART ? 0 : (*pos + align - 1) / align * align;
    D3D11_MAP how = *pos == RD3_RESTART ? D3D11_MAP_WRITE_DISCARD : D3D11_MAP_WRITE_NO_OVERWRITE;
    if (*pos != RD3_RESTART && at + n > *cap) {   // the ring full: what the list draws from drawn first (render_frame.c), then the ring bigger
        if (g_rf.n) {
            g_rf.wraps++;
            rf_replay();
            UINT first = bind == D3D11_BIND_VERTEX_BUFFER ? RD3_VB_BYTES : bind == D3D11_BIND_INDEX_BUFFER ? RD3_IB_BYTES : RD3_WB_BYTES;
            if (*cap < first * RD3_GROW_MAX && SUCCEEDED(rd3_make_upload(b, *cap * 2, bind))) {
                *cap *= 2;
                log_locked("# render: the %s' upload ring full inside a frame (the frame drawn in parts, its shadows cut):"
                           " made %u MB\n", bind == D3D11_BIND_VERTEX_BUFFER ? "vertices" : bind == D3D11_BIND_INDEX_BUFFER
                           ? "indices" : "world matrices", *cap >> 20);
            }
        }
        at = 0;
        how = D3D11_MAP_WRITE_DISCARD;
    }
    D3D11_MAPPED_SUBRESOURCE ms;
    if (FAILED(ID3D11DeviceContext_Map(g_d3d.ctx, (ID3D11Resource *)*b, 0, how, 0, &ms))) return -1;
    memcpy((uint8_t *)ms.pData + at, src, n);
    ID3D11DeviceContext_Unmap(g_d3d.ctx, (ID3D11Resource *)*b, 0);
    *pos = at + n;
    return (long)at;
}
internal D3D11_PRIMITIVE_TOPOLOGY rd3_topology(D3DPRIMITIVETYPE t) {
    return t == D3DPT_TRIANGLELIST ? D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST : t == D3DPT_LINELIST ? D3D11_PRIMITIVE_TOPOLOGY_LINELIST
         : t == D3DPT_TRIANGLESTRIP ? D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP : t == D3DPT_LINESTRIP ? D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP
         : t == D3DPT_POINTLIST ? D3D11_PRIMITIVE_TOPOLOGY_POINTLIST : D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
}
// what the pipeline can't draw, told once: a vertex format other than the game's 0x152, a triangle fan
internal int rd3_drawable(rd_vb *vb, D3DPRIMITIVETYPE type) {
    static volatile LONG told_fvf, told_type;
    if (vb->fvf != 0x152) {
        if (!InterlockedExchange(&told_fvf, 1)) log_locked("# render: vertex format %08lx not implemented\n", (unsigned long)vb->fvf);
        return 0;
    }
    if (rd3_topology(type) == D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED) {
        if (!InterlockedExchange(&told_type, 1)) log_locked("# render: primitive type %d not implemented\n", (int)type);
        return 0;
    }
    return 1;
}

// the batch into the upload buffers and the frame's list (render_frame.c), with the states it was collected under
internal void rd3_flush(void) {
    if (!g_rb.ni) return;
    if (g_rb.morph == 2) { fsw_pend_clear(); in_flush(); return; }
    rf_keep_ground();
    fsw_pend_clear();
    long wa = rd3_upload(&g_rd3.wb, &g_rd3.wb_cap, D3D11_BIND_SHADER_RESOURCE, &g_rd3.wb_pos, g_rb.w, (UINT)g_rb.nw * sizeof *g_rb.w, sizeof *g_rb.w);
    if (wa >= 0 && g_rb.morph) {   // indices only: their entries' slots moved to the matrices' place
        uint32_t add = (uint32_t)wa / sizeof *g_rb.w << 12;
        if (add) for (int k = 0; k < g_rb.ni; k++) g_rb.i[k] += add;
        long ia = rd3_upload(&g_rd3.ib, &g_rd3.ib_cap, D3D11_BIND_INDEX_BUFFER, &g_rd3.ib_pos, g_rb.i, (UINT)g_rb.ni * 4, 4);
        if (ia >= 0) rf_record((UINT)ia / 4, (UINT)g_rb.ni, 0);
        g_rb.nv = g_rb.ni = g_rb.nw = 0;
        return;
    }
    if (wa > 0) for (int k = 0; k < g_rb.nv; k++) g_rb.v[k].w += (uint32_t)wa / sizeof *g_rb.w;   // the batch's matrices' place
    long at = wa >= 0 ? rd3_upload(&g_rd3.vb, &g_rd3.vb_cap, D3D11_BIND_VERTEX_BUFFER, &g_rd3.vb_pos, g_rb.v, (UINT)g_rb.nv * sizeof *g_rb.v, sizeof *g_rb.v) : -1;
    long ia = at >= 0 ? rd3_upload(&g_rd3.ib, &g_rd3.ib_cap, D3D11_BIND_INDEX_BUFFER, &g_rd3.ib_pos, g_rb.i, (UINT)g_rb.ni * 4, 4) : -1;
    if (ia >= 0) rf_record((UINT)ia / 4, (UINT)g_rb.ni, (INT)((UINT)at / sizeof *g_rb.v));
    g_rb.nv = g_rb.ni = g_rb.nw = 0;
}
// a draw's entry: its world matrix (_14, 0 in the game's matrices: a tinted caster's size for the shader -
// render_shadows.c) and material
internal void rd3_entry(const rd_device *d, rb_world *e) {
    memset(e, 0, sizeof *e);
    memcpy(e->m, &d->world._11, 64);
    if (d->sh_role == SH_TINT) e->m[3] = d->sh_b;
    rd3_value(e->diff, &d->material.diffuse);
    rd3_value(e->amb, &d->material.ambient);
    rd3_value(e->emi, &d->material.emissive);
    e->mo[3] = sil_colour();
}
internal int rd3_ui_flat(const rd_device *d, D3DPRIMITIVETYPE type, const rd_vb *vb);   // below
internal void rd3_ui_flat_snap(const rd_device *d, rb_vertex *first, DWORD n);
internal int rd3_text_flat(const rd_device *d, D3DPRIMITIVETYPE type, const rd_vb *vb);
internal void rd3_text_snap(const rd_device *d, rb_vertex *first, DWORD n);
// a draw into the batch (rd3_prepare bound its states): nv vertices from start, ni indices (NULL: 0..nv-1) of type
internal void rd3_append(rd_device *d, D3DPRIMITIVETYPE type, rd_vb *vb, DWORD start, DWORD nv, const WORD *idx, DWORD ni) {
    int line = type == D3DPT_LINELIST || type == D3DPT_LINESTRIP, strip = type == D3DPT_TRIANGLESTRIP || type == D3DPT_LINESTRIP;
    D3D11_PRIMITIVE_TOPOLOGY topo = line ? D3D11_PRIMITIVE_TOPOLOGY_LINELIST : type == D3DPT_POINTLIST
                                  ? D3D11_PRIMITIVE_TOPOLOGY_POINTLIST : D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    DWORD n = idx ? ni : nv;   // the primitives' vertices as given
    DWORD out = !strip ? n : line ? (n >= 2 ? (n - 1) * 2 : 0) : (n >= 3 ? (n - 2) * 3 : 0);
    if (!out || nv > RB_VERTS || out > RB_INDICES) return;
    sil_batch();
    if (g_rb.ni && (g_rb.morph || g_rb.topo != topo || g_rb.nv + (int)nv > RB_VERTS || g_rb.ni + (int)out > RB_INDICES || g_rb.nw >= RB_WORLDS))
        rd3_flush();
    g_rb.morph = 0;
    rb_world e;
    rd3_entry(d, &e);
    if (!g_rb.nw || memcmp(&g_rb.w[g_rb.nw - 1], &e, sizeof e)) g_rb.w[g_rb.nw++] = e;
    g_rb.topo = topo;
    uint32_t w = (uint32_t)g_rb.nw - 1, base = (uint32_t)g_rb.nv;
    for (DWORD k = 0; k < nv; k++) {
        rb_vertex *v = &g_rb.v[g_rb.nv++];
        memcpy(v->fvf, vb->mem + (size_t)(start + k) * vb->stride, sizeof v->fvf);
        v->w = w;
    }
    fsw_rb_tag(base, nv);
    if (rd3_ui_flat(d, type, vb)) rd3_ui_flat_snap(d, &g_rb.v[base], nv);   // a larger target's interface (below)
    else if (g_text_glyphs && rd3_text_flat(d, type, vb)) rd3_text_snap(d, &g_rb.v[base], nv);   // a bitmap font's characters
    uint32_t *o = g_rb.i + g_rb.ni;
    #define RB_AT(k) (base + (idx ? idx[k] : (k)))
    if (!strip) for (DWORD k = 0; k < n; k++) *o++ = RB_AT(k);
    else if (line) for (DWORD k = 0; k + 1 < n; k++) { *o++ = RB_AT(k); *o++ = RB_AT(k + 1); }
    else for (DWORD k = 0; k + 2 < n; k++) {   // every second triangle of a strip turns the other way
        *o++ = RB_AT(k + (k & 1)); *o++ = RB_AT(k + 1 - (k & 1)); *o++ = RB_AT(k + 2);
    }
    #undef RB_AT
    g_rb.ni += (int)out;
}
// The interface's lines on a larger target ([editor] editor_uiscale). The engine draws a border N of its pixels wide as
// N lines one of its pixels apart (UIControl::DrawBorder), a line is one pixel of the picture thick whatever the scale,
// so the rows of the picture between them stayed open. Such a line is drawn as what it covers at the game's own size,
// a strip one of its pixels wide, stopping short of its end as a line does. The strip starts at the picture's pixel its
// start falls in, where a colour fill's edge is rounded down to (this path puts an edge half a pixel later, and the
// fill would show outside the border). Only for a picture larger than the game's size: smaller, the strips could fall
// between its rows.
#define RD3_UI_LINES 64
// the coordinate whose edge falls on the start of the picture's pixel v falls in (a little over: v is the engine's)
internal float rd3_ui_snap(float v, float s) { return (floorf(v * s + 0.01f) - 0.5f) / s; }
// The interface's faces on a larger target ([display] menus_sharp, [editor] editor_uiscale). The engine lays a panel's
// see-through background as quads side by side whose edges lie half a pixel apart - one ending at 699.5, the next
// starting at 700 - which at its own size cover the same pixels; at 1.875 times the half pixel was a row of the picture
// covered twice or not at all, darker and lighter lines through the darkened panels (the player, 2026-11-29: "there are
// spot of the darkend trasnparent background with one pixel gaps or overlaps"). A corner goes to the first of the
// game's pixels whose middle it covers, as at the game's own size, and so onto the picture's pixel that one starts in,
// as the lines' strips do. Only flat faces under the interface's projection, world and view moving nothing but places.
internal int rd3_ui_flat(const rd_device *d, D3DPRIMITIVETYPE type, const rd_vb *vb) {
    const rd_surface *t = d->target;
    const D3DMATRIX *w = &d->world, *v = &d->view;
    return (type == D3DPT_TRIANGLELIST || type == D3DPT_TRIANGLESTRIP || type == D3DPT_TRIANGLEFAN) && t && t->sx > 1 && t->sy > 1
        && vb->stride == 36 && fabsf(d->proj._11 * (float)t->desc.dwWidth - 2) < 0.001f && fabsf(d->proj._22 * (float)t->desc.dwHeight + 2) < 0.001f
        && w->_11 == 1 && w->_22 == 1 && w->_12 == 0 && w->_21 == 0 && v->_11 == 1 && v->_22 == 1 && v->_12 == 0 && v->_21 == 0;
}
// the batch's last n vertices (rd3_append's copies) onto the picture's pixels
internal void rd3_ui_flat_snap(const rd_device *d, rb_vertex *first, DWORD n) {
    float off[2] = { d->world._41 + d->view._41, d->world._42 + d->view._42 }, scale[2] = { d->target->sx, d->target->sy };
    for (DWORD k = 0; k < n; k++) {
        float p[2];
        memcpy(p, first[k].fvf, sizeof p);
        for (int a = 0; a < 2; a++) p[a] = rd3_ui_snap(ceilf(p[a] + off[a] - 0.01f), scale[a]) - off[a];
        memcpy(first[k].fvf, p, sizeof p);
    }
}
// A BITMAP FONT'S CHARACTERS ON THE PIXELS (display_text.c TEXT AS TEXTURES): a character is a quad of its texture at
// the size it was made, sampled by point. Pixel centres lie on whole coordinates (Direct3D 7), a pixel's edges half a
// pixel off; a quad whose edge lies elsewhere - a text placed at a fraction (the mod's diplomacy screen lays its
// controls out at the scale's fractions: 1.875 at 1440 rows) - samples between texels, and where that falls on a texel's
// border, the interpolation's last bits pick one side or the other: columns and rows of a character twice or not at all,
// uneven strokes (the player 2026-12-12: the players' names). Its corners go onto the nearest pixel edges, the
// character's size being whole pixels: each pixel its texel's centre. Only at the picture's own size (a larger one draws
// GDI's text: display_text.c text_bitmap_for), only flat quads moved by the world and view alone.
internal int rd3_text_flat(const rd_device *d, D3DPRIMITIVETYPE type, const rd_vb *vb) {
    const rd_surface *t = d->target;
    const D3DMATRIX *w = &d->world, *v = &d->view;
    return (type == D3DPT_TRIANGLELIST || type == D3DPT_TRIANGLESTRIP || type == D3DPT_TRIANGLEFAN) && t && t->sx == 1 && t->sy == 1
        && vb->stride == 36 && fabsf(d->proj._11 * (float)t->desc.dwWidth - 2) < 0.001f && fabsf(d->proj._22 * (float)t->desc.dwHeight + 2) < 0.001f
        && w->_11 == 1 && w->_22 == 1 && w->_12 == 0 && w->_21 == 0 && v->_11 == 1 && v->_22 == 1 && v->_12 == 0 && v->_21 == 0;
}
internal void rd3_text_snap(const rd_device *d, rb_vertex *first, DWORD n) {
    float off[2] = { d->world._41 + d->view._41, d->world._42 + d->view._42 };
    for (DWORD k = 0; k < n; k++) {
        float p[2];
        memcpy(p, first[k].fvf, sizeof p);
        for (int a = 0; a < 2; a++) p[a] = floorf(p[a] + off[a] + 1.0f) - 0.5f - off[a];   // the nearest k - 0.5
        memcpy(first[k].fvf, p, sizeof p);
    }
}
internal int rd3_ui_line(const rd_device *d, D3DPRIMITIVETYPE type, const rd_vb *vb) {
    const rd_surface *t = d->target;
    return type == D3DPT_LINELIST && t && t->sx > 1 && t->sy > 1 && vb->stride == 36
        && fabsf(d->proj._11 * (float)t->desc.dwWidth - 2) < 0.001f && fabsf(d->proj._22 * (float)t->desc.dwHeight + 2) < 0.001f;
}
internal void rd3_append_ui_lines(rd_device *d, rd_vb *vb, DWORD start, DWORD nv) {
    static uint8_t v[RD3_UI_LINES * 4 * 36];   // under the renderer's lock
    static WORD idx[RD3_UI_LINES * 6];
    DWORD cull = d->rs[D3DRENDERSTATE_CULLMODE];
    float scale[2] = { d->target->sx, d->target->sy };
    for (DWORD at = 0; at + 2 <= nv; ) {
        DWORD lines = (nv - at) / 2 < RD3_UI_LINES ? (nv - at) / 2 : RD3_UI_LINES;
        for (DWORD k = 0; k < lines; k++) {
            const uint8_t *a = vb->mem + (size_t)(start + at + k * 2) * 36;
            uint8_t *q = v + (size_t)k * 4 * 36;
            memcpy(q, a, 36); memcpy(q + 36, a + 36, 36); memcpy(q + 72, a, 36); memcpy(q + 108, a + 36, 36);
            float *p0 = (float *)q, *p1 = (float *)(q + 36), *p2 = (float *)(q + 72), *p3 = (float *)(q + 108);
            p0[0] -= 0.001f, p0[1] -= 0.001f, p1[0] -= 0.001f, p1[1] -= 0.001f;   // the engine's nudge into the pixel
            p2[0] = p0[0], p2[1] = p0[1], p3[0] = p1[0], p3[1] = p1[1];
            float dx = p1[0] - p0[0], dy = p1[1] - p0[1];
            int wide = fabsf(dx) >= fabsf(dy), along = wide ? 0 : 1, across = 1 - along;
            p2[across] += 1, p3[across] += 1;
            p0[across] = rd3_ui_snap(p0[across], scale[across]), p1[across] = rd3_ui_snap(p1[across], scale[across]);
            if (dx != 0 || dy != 0) {
                float *back = p0[along] <= p1[along] ? p0 : p1, *back2 = back == p0 ? p2 : p3;
                back[along] = back2[along] = rd3_ui_snap(back[along], scale[along]);
            }
            // the screen's y goes down: positive is clockwise, the side Direct3D's default keeps
            float turn = wide ? dx : -dy;
            int flip = cull == D3DCULL_CW ? turn > 0 : turn < 0;
            WORD b = (WORD)(k * 4), *o = idx + k * 6;
            o[0] = b; o[1] = (WORD)(b + (flip ? 2 : 1)); o[2] = (WORD)(b + (flip ? 1 : 2));
            o[3] = (WORD)(b + 2); o[4] = (WORD)(b + (flip ? 3 : 1)); o[5] = (WORD)(b + (flip ? 1 : 3));
        }
        rd_vb quads = { NULL, 0, vb->caps, vb->fvf, lines * 4, 36, lines * 4, v };
        rd3_append(d, D3DPT_TRIANGLELIST, &quads, 0, lines * 4, idx, lines * 6);
        at += lines * 2;
    }
}
// a blended draw into the batch (render_morph.c): its entry - with the runs' places and the fraction - and its
// triangles' indices to the entry and the vertex in the run
internal void rd3_append_morph(rd_device *d, const mo_run *a, const mo_run *b, float f, const WORD *idx, DWORD ni) {
    sil_batch();
    if (g_rb.ni && (g_rb.morph != 1 || g_rb.ni + (int)ni > RB_INDICES || g_rb.nw >= RB_WORLDS)) rd3_flush();
    uint32_t s = (uint32_t)g_rb.nw++;
    rb_world *e = &g_rb.w[s];
    rd3_entry(d, e);
    e->mo[0] = (float)a->at; e->mo[1] = (float)b->at; e->mo[2] = f;
    g_rb.morph = 1;
    g_rb.topo = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
    uint32_t *o = g_rb.i + g_rb.ni, top = 0x80000000u | s << 12;
    for (DWORD k = 0; k < ni; k++) *o++ = top | (idx[k] & 0xFFF);
    g_rb.ni += (int)ni;
    g_mo.draws++;
}
#endif

#include "render_instance.c"  // the units drawn as instances ([display] unit_instancing)
#include "render_units.c"     // the units' record draw, the mod's own (with unit_instancing)
#include "render_tree_chunks.c"   // the trees kept on the graphics card by chunk (with the trees' own list)
#include "render_effects.c"   // the flying pieces' draw, the mod's own (with unit_instancing)
#include "render_overlay.c"   // the debug overlay: the AI's plans on the map
#include "render_record.c"    // the pipe's record: frames one after another, to find a flicker
#ifdef _WIN32

// A SURFACE GOING: Direct3D 7 keeps a texture set on a device alive (SetTexture holds a reference); ours holds none, so a
// surface freed (the game's textures made anew at another resolution, GitHub issue 16: the trees kept by chunk drew with
// one gone) is forgotten by everything that draws with it later - the devices' stages, the trees' kept states (made anew,
// every chunk with them), the cards' queue (dropped: a frame's trees at most). A pointer is only compared, never read:
// a mip level is freed with its chain without its own call, so the chain's levels are looked for too.
internal int rd_of_chain(const rd_surface *s, const void *p) {
    for (const rd_surface *l = s; l && p; l = l->next) if ((const void *)l == p) return 1;
    return 0;
}
internal void rd3_surface_gone(rd_surface *s) {
    for (rd_device *d = g_rd_devs; d; d = d->next)
        for (int k = 0; k < 2; k++) if (rd_of_chain(s, d->tex[k])) d->tex[k] = NULL, d->changed |= RD_CH_TEX;
    if (rd_of_chain(s, g_rd3.srv_of)) g_rd3.srv_of = NULL;
    tc_surface_gone(s);
    in_surface_gone(s);
}

internal HRESULT __stdcall rd_dev_qi(rd_device *d, const GUID *iid, void **out) { (void)d; (void)iid; *out = NULL; return E_NOINTERFACE; }
internal ULONG __stdcall rd_dev_addref(rd_device *d) { return (ULONG)InterlockedIncrement(&d->refs); }
internal ULONG __stdcall rd_dev_release(rd_device *d) {
    LONG n = InterlockedDecrement(&d->refs);
    if (n > 0) return (ULONG)n;
    if (d->target) rd_sf_release(d->target);
    if (g_rd3.prep_dev == d) g_rd3.prep_dev = NULL;   // the ground from the map draws on it (a new display: the editor's test play)
    RD_LOCK();
    for (rd_device **l = &g_rd_devs; *l; l = (rd_device **)&(*l)->next)
        if (*l == d) { *l = d->next; break; }
    RD_UNLOCK();
    free(d);
    return 0;
}

// what the device can do: the T&L HAL of a DirectX 7 card that has everything the game asks for
internal void rd_device_desc(D3DDEVICEDESC7 *c, int tnl) {
    memset(c, 0, sizeof *c);
    c->dwDevCaps = D3DDEVCAPS_FLOATTLVERTEX | D3DDEVCAPS_EXECUTESYSTEMMEMORY | D3DDEVCAPS_TLVERTEXSYSTEMMEMORY |
        D3DDEVCAPS_TEXTUREVIDEOMEMORY | D3DDEVCAPS_DRAWPRIMTLVERTEX | D3DDEVCAPS_CANRENDERAFTERFLIP |
        D3DDEVCAPS_DRAWPRIMITIVES2 | D3DDEVCAPS_DRAWPRIMITIVES2EX | D3DDEVCAPS_HWRASTERIZATION |
        D3DDEVCAPS_TEXTURENONLOCALVIDMEM | D3DDEVCAPS_CANBLTSYSTONONLOCAL | (tnl ? D3DDEVCAPS_HWTRANSFORMANDLIGHT : 0);
    D3DPRIMCAPS p = { 0 };
    p.dwSize = sizeof p;
    p.dwMiscCaps = D3DPMISCCAPS_MASKZ | D3DPMISCCAPS_CULLNONE | D3DPMISCCAPS_CULLCW | D3DPMISCCAPS_CULLCCW;
    p.dwRasterCaps = D3DPRASTERCAPS_DITHER | D3DPRASTERCAPS_ZTEST | D3DPRASTERCAPS_FOGVERTEX | D3DPRASTERCAPS_FOGRANGE |
        D3DPRASTERCAPS_MIPMAPLODBIAS | D3DPRASTERCAPS_ZBIAS | D3DPRASTERCAPS_ANISOTROPY | D3DPRASTERCAPS_WFOG |
        D3DPRASTERCAPS_ZFOG | D3DPRASTERCAPS_FOGTABLE;
    p.dwZCmpCaps = p.dwAlphaCmpCaps = 0xFF;   // every comparison
    p.dwSrcBlendCaps = p.dwDestBlendCaps = 0x1FFF;
    p.dwShadeCaps = D3DPSHADECAPS_COLORGOURAUDRGB | D3DPSHADECAPS_SPECULARGOURAUDRGB | D3DPSHADECAPS_ALPHAGOURAUDBLEND |
        D3DPSHADECAPS_FOGGOURAUD;
    p.dwTextureCaps = D3DPTEXTURECAPS_PERSPECTIVE | D3DPTEXTURECAPS_POW2 | D3DPTEXTURECAPS_ALPHA |
        D3DPTEXTURECAPS_TRANSPARENCY | D3DPTEXTURECAPS_TEXREPEATNOTSCALEDBYSIZE;
    p.dwTextureFilterCaps = D3DPTFILTERCAPS_NEAREST | D3DPTFILTERCAPS_LINEAR | D3DPTFILTERCAPS_MIPNEAREST |
        D3DPTFILTERCAPS_MIPLINEAR | D3DPTFILTERCAPS_LINEARMIPNEAREST | D3DPTFILTERCAPS_LINEARMIPLINEAR |
        D3DPTFILTERCAPS_MINFPOINT | D3DPTFILTERCAPS_MINFLINEAR | D3DPTFILTERCAPS_MIPFPOINT | D3DPTFILTERCAPS_MIPFLINEAR |
        D3DPTFILTERCAPS_MAGFPOINT | D3DPTFILTERCAPS_MAGFLINEAR;
    p.dwTextureBlendCaps = D3DPTBLENDCAPS_MODULATE | D3DPTBLENDCAPS_MODULATEALPHA | D3DPTBLENDCAPS_DECAL |
        D3DPTBLENDCAPS_DECALALPHA | D3DPTBLENDCAPS_COPY | D3DPTBLENDCAPS_ADD;
    p.dwTextureAddressCaps = D3DPTADDRESSCAPS_WRAP | D3DPTADDRESSCAPS_CLAMP | D3DPTADDRESSCAPS_MIRROR |
        D3DPTADDRESSCAPS_INDEPENDENTUV;
    c->dpcLineCaps = c->dpcTriCaps = p;
    c->dwDeviceRenderBitDepth = DDBD_16 | DDBD_32;
    c->dwDeviceZBufferBitDepth = DDBD_16 | DDBD_24 | DDBD_32;
    c->dwMinTextureWidth = c->dwMinTextureHeight = 1;
    c->dwMaxTextureWidth = c->dwMaxTextureHeight = 4096;
    c->dwMaxTextureRepeat = 8192;
    c->dwMaxTextureAspectRatio = 4096;
    c->dwMaxAnisotropy = 16;
    c->dvGuardBandLeft = c->dvGuardBandTop = -8192;
    c->dvGuardBandRight = c->dvGuardBandBottom = 8192;
    c->dwFVFCaps = 8;   // texture coordinate sets
    c->dwTextureOpCaps = 0x00FFFFFF;
    c->wMaxTextureBlendStages = c->wMaxSimultaneousTextures = 8;
    c->dwMaxActiveLights = 8;
    c->dvMaxVertexW = 1e10f;
    c->deviceGUID = tnl ? IID_IDirect3DTnLHalDevice : IID_IDirect3DHALDevice;
    c->wMaxUserClipPlanes = 6;
    c->wMaxVertexBlendMatrices = 4;
    c->dwVertexProcessingCaps = D3DVTXPCAPS_TEXGEN | D3DVTXPCAPS_MATERIALSOURCE7 | D3DVTXPCAPS_VERTEXFOG |
        D3DVTXPCAPS_DIRECTIONALLIGHTS | D3DVTXPCAPS_POSITIONALLIGHTS | D3DVTXPCAPS_LOCALVIEWER;
}
internal HRESULT __stdcall rd_dev_get_caps(rd_device *d, D3DDEVICEDESC7 *c) { (void)d; rd_device_desc(c, 1); return D3D_OK; }
internal HRESULT __stdcall rd_dev_enum_tex(rd_device *d, HRESULT (CALLBACK *cb)(DDPIXELFORMAT *, void *), void *ctx) {
    (void)d;
    static const int f[] = { RF_ARGB8888, RF_XRGB8888, RF_RGB565, RF_XRGB1555, RF_ARGB1555, RF_ARGB4444 };
    for (int i = 0; i < 6; i++) {
        DDPIXELFORMAT pf;
        rf_pixel_format(f[i], &pf);
        if (cb(&pf, ctx) == D3DENUMRET_CANCEL) break;
    }
    return D3D_OK;
}
// THE WORLD'S LOCK (Low-Level Engine's TSReadWriteLock, wrapped through the exe's import slots): the picture reads the
// game's objects under a read lock, the simulation thread writes them under the write lock for its steps (and the AI's
// work in them) - while it holds it, the frame waits. Measured for the minute's line: the render thread's (the one
// ending the scenes) time in ReadLock, and how long the lock it waited on was held for writing.
typedef void (__thiscall *rd_rwl_fn)(void *lock);
internal rd_rwl_fn g_rwl_read, g_rwl_write, g_rwl_wunlock;
internal DWORD g_rd_thread;
internal void *g_rwl_world;   // the lock the render thread waited on
internal LONGLONG g_rwl_wait_qpc, g_rwl_held_qpc, g_rwl_write_at;
// The minute's averages hide what a player sees: a frame that waits 30-80 ms a few times a second while the average
// stays at 120 fps (camtrace in the player's game, 2026-10-28) - the camera stands, then jumps. So also the long ones:
// the frames whose wait was RWL_LONG_MS or more, and the write holds that long by where the game took the lock (the
// return address of its call through the import slot; the writers are serialized by the lock itself).
#define RWL_LONG_MS 8
enum { RWL_SITES = 16 };
internal struct { uintptr_t ret; LONG n; LONGLONG sum, max; } g_rwl_long[RWL_SITES];
internal uintptr_t g_rwl_write_ret;
internal LONG g_rwl_waits_long;
internal LONGLONG g_rwl_wait_max;
internal LONGLONG g_rwl_read_at, g_rwl_read_qpc;   // the render thread's read holds (the frame's time the simulation waits)
internal LONG g_rwl_reads;
internal uintptr_t g_rwl_read_ret;   // where the game took it
internal int g_rwl_read_depth;
internal rd_rwl_fn g_rwl_runlock;
internal int g_rwl_pass;   // a frame during a step: the world's lock passed over (rd_hook_graphics_update)
internal volatile LONG g_rwl_writers, g_rwl_claim;   // the frame's decision against the writers (rd_hook_write_lock)
// The mod's work between two steps (test/control.c safe_point) runs inside the steps' lock, first thing once they have
// it: g_rwl_step_in. What it calls of the game may ask for the same lock again, which waits for itself for good (the
// lock doesn't nest): the thread in it passes over the lock it holds (g_rwl_in, g_rwl_in_thread).
internal void (*g_rwl_step_in)(void);
internal int g_rwl_step_seen;   // the steps' lock comes through the hook (safe_point hands itself over only then)
internal void *volatile g_rwl_in;
internal DWORD g_rwl_in_thread;
internal inline int rwl_is_in(const void *lock) { return lock == g_rwl_in && GetCurrentThreadId() == g_rwl_in_thread; }
internal void __thiscall rd_hook_read_unlock(void *lock) {
    if (rwl_is_in(lock)) return;
    if (g_rwl_pass && lock == g_rwl_world && GetCurrentThreadId() == g_rd_thread) return;
    if (GetCurrentThreadId() == g_rd_thread && g_rwl_read_depth > 0 && --g_rwl_read_depth == 0)
        g_rwl_read_qpc += qpc_ticks() - g_rwl_read_at;
    g_rwl_runlock(lock);
}
// THE STEP'S PAUSES FOR THE READERS: a step holds the world for its whole work - in a big late game 40-48 s of every
// minute, single steps up to 1.9 s (the player's 264-minute game with 5 AIs, 2026-12-23: "it hard to click butons or
// even just select units"). The interface's thread reads the world some 125 times a second for 0.04 ms each, and each
// of those reads waited for the step: 75% of its time (a copy of the autosave). So the step pauses for them: after a
// unit's whole step (rd_hook_unit_step - between two of them nothing is half done), when a reader of another thread
// waits and the step has held the world RWL_PAUSE_MS, it lets go and takes it again at once - the reader waiting gets
// in first (the lock's event releases the thread that waits on it), and the step's write waits for its unlock. No
// writer comes in between: each counts itself (g_rwl_wany) before it takes the world and waits while a pause is under
// way (g_rwl_pausing), and a pause begins only with the step's own count alone (each sees the other's mark - both are
// interlocked). The pause bypasses the mod's own lock bookkeeping: for it the step still holds the world.
// Measured on the player's autosave at speed 1.5 (3 game minutes, the minute's line): the other threads waited about 45 s of
// every minute without the pauses (a measuring build of the one before), 32 s with a pause after 4 ms, 10.5 s after
// 1 ms (some 19000 pauses a minute) - the same game step for step in all three, at the same pace. The longest waits
// left (about 200 ms) are the steps' work outside the units' loop.
#define RWL_PAUSE_MS 1
internal volatile LONG g_rwl_rwait;     // other threads' reads of the world waiting (not the frame's: it draws during a step)
internal volatile LONG g_rwl_wany;      // the world's writers in or waiting, the step's own among them
internal volatile LONG g_rwl_pausing;   // a step's pause under way
internal __thread int t_rwl_wcounted;   // this thread's write of the world counted in g_rwl_wany
internal DWORD g_rwl_step_holder;       // the thread whose step holds the world (rd_hook_write_lock), 0: none
internal LONGLONG g_rwl_pause_at;       // the step's hold since its write or its last pause
internal LONG g_rwl_pauses;             // for the minute's line
internal LONGLONG g_rwl_rwait_qpc, g_rwl_rwait_max;   // the other threads' time waiting to read the world, the longest
internal LONG g_rwl_rreads;
internal void __thiscall rd_hook_read_lock(void *lock) {
    if (rwl_is_in(lock)) return;
    if (GetCurrentThreadId() != g_rd_thread) {
        if (lock != g_rwl_world || !lock) { g_rwl_read(lock); return; }
        LONGLONG t0 = qpc_ticks();
        InterlockedIncrement(&g_rwl_rwait);
        g_rwl_read(lock);
        InterlockedDecrement(&g_rwl_rwait);
        LONGLONG w = qpc_ticks() - t0;
        g_rwl_rwait_qpc += w;   // (several threads may add at once: a count for the log)
        if (w > g_rwl_rwait_max) g_rwl_rwait_max = w;
        g_rwl_rreads++;
        return;
    }
    if (g_rwl_pass && lock == g_rwl_world) return;
    LONGLONG t0 = qpc_ticks();
    g_rwl_read(lock);
    if (lock == g_rwl_world) g_rwl_claim = 0;   // the frame's read is in (the writers' wait, below)
    g_rwl_read_ret = (uintptr_t)__builtin_return_address(0);
    LONGLONG t1 = qpc_ticks();
    if (g_rwl_read_depth++ == 0) g_rwl_read_at = t1;
    g_rwl_reads++;
    LONGLONG w = t1 - t0;
    g_rwl_wait_qpc += w;
    if (w >= rd_qpc_ms(RWL_LONG_MS)) g_rwl_waits_long++;
    if (w > g_rwl_wait_max) g_rwl_wait_max = w;
    if (w > 0 && !g_rwl_world) g_rwl_world = lock, g_rwl_writes_on = 1;
}
// The hand-off (the frame during a step, below): a frame that found a step under way leaves g_rwl_want, and the
// simulation's next write lock waits for the update that reads the step's result (g_rwl_taken, set after it) - at
// most RWL_HANDOFF_MS, once (a picture that stopped, minimized, holds nothing up)
#define RWL_HANDOFF_MS 50
// ... and only once the picture has gone g_rwl_handoff_after ms ([display] step_handoff_ms) without an update: asked
// after every step a frame came during, it held the simulation 1000-1500 times a minute in the player's 450-unit
// game (2026-11-07, their log: 4.5-10.8 s of every minute, 8-18% of its time - the frames come every few ms, nearly
// every step had one) - the frames between the steps update by themselves unless the steps come back to back
internal int g_rwl_handoff_after = 50;
internal LONGLONG g_rwl_update_at;   // the last frame's update with the world (rd_hook_graphics_update)
internal float g_rwl_update_cam[16];   // ... its camera
internal volatile LONG g_rwl_want;
internal HANDLE g_rwl_taken;
internal LONG g_rwl_handoffs;
internal LONGLONG g_rwl_handoff_qpc;   // the simulation's time waiting for them
// The frame's decision (rd_hook_graphics_update) against the writers: it chose to read the world when no write was held
// - and the step's write lock came between that and its read, which then waited for the whole step (the player, a step
// of 1 s: "the mouse sidescroll lags for one second once the sim takes control again"). Now a writer counts itself
// before it takes the lock (g_rwl_writers: the threads in or waiting for it, the frame's own not) and a frame claims its
// read before it looks (g_rwl_claim, till its read lock is in): one of the two sees the other - the frame is drawn as
// during a step, or the writer waits for its read (a few ms; RWL_CLAIM_MS at most).
#define RWL_CLAIM_MS 100
internal int g_rwl_counted;   // the holder of the write lock counted itself (only the holder writes it)
// what the other threads (the simulation, the main thread's input) wait for the world's write lock - a frame's read
// in, its claim - the hand-off not: the minute's line (what the picture costs the simulation besides the hand-off)
internal LONGLONG g_rwl_wwait_qpc;
internal LONG g_rwl_wlocks;
// The units' update during a step (collect.c collect_during_begin) reads the map and the game's data beside the
// simulation's step: every other writer - which may free them, a load - counts itself here and waits for such an update
// to end, and the update doesn't begin while one is counted (from before its wait to its unlock)
internal volatile LONG g_rwl_nonstep, g_uc_in_during;
internal int g_rwl_nonstep_held;   // the holder of the write lock is one (only the holder writes it)
internal int g_rwl_during_handoff; // while such updates run: the picture goes this long (ms) without a full update before a hand-off (0: they don't run)
internal void __thiscall rd_hook_write_lock(void *lock) {
    if (rwl_is_in(lock)) return;
    int other = lock == g_rwl_world && GetCurrentThreadId() != g_rd_thread;
    int nonstep = other && (uintptr_t)__builtin_return_address(0) != (uintptr_t)engine_display_step_write_return_at();
    if (nonstep) {
        InterlockedIncrement(&g_rwl_nonstep);
        for (DWORD t0 = GetTickCount(); (g_uc_in_during || g_rwl_pass) && GetTickCount() - t0 < RWL_CLAIM_MS;) Sleep(0);
    }
    if (other && g_rwl_want && g_rwl_taken) {
        LONGLONG t0 = qpc_ticks();
        WaitForSingleObject(g_rwl_taken, RWL_HANDOFF_MS);
        g_rwl_want = 0;
        g_rwl_handoffs++;
        g_rwl_handoff_qpc += qpc_ticks() - t0;
    }
    // ... and a step lets the other threads' writes waiting (the player's input: a click, an order, the pause) in first:
    // a simulation that is behind takes the lock again the moment its last step let go (a critical section is no
    // queue), and their write waited through step after step (the player's game at 299 min: 59 s of the minute held,
    // "i cant even pause the game")
    if (other && !nonstep && lock == g_rwl_world)
        for (DWORD t0 = GetTickCount(); g_rwl_nonstep > 0 && GetTickCount() - t0 < RWL_CLAIM_MS;) Sleep(0);
    LONGLONG w0 = other ? qpc_ticks() : 0;
    if (lock == g_rwl_world && lock && !t_rwl_wcounted) {   // (a writer's mark against the step's pauses: above)
        t_rwl_wcounted = 1;
        InterlockedIncrement(&g_rwl_wany);
        while (g_rwl_pausing) Sleep(0);
    }
    if (other) {
        InterlockedIncrement(&g_rwl_writers);
        for (DWORD t0 = GetTickCount(); g_rwl_claim && GetTickCount() - t0 < RWL_CLAIM_MS;) Sleep(0);
    }
    g_rwl_write(lock);
    if (other) { g_rwl_wwait_qpc += qpc_ticks() - w0; g_rwl_wlocks++; }   // the holder alone writes them
    if (lock == g_rwl_world) {
        g_rwl_counted = other;
        g_rwl_nonstep_held = nonstep;
        if (!other) g_rwl_claim = 0;   // the frame's own (update_objects' write mode)
        g_rwl_write_at = qpc_ticks();
        g_rwl_write_ret = (uintptr_t)__builtin_return_address(0);
        g_sim_thread = GetCurrentThreadId();
    }
    if ((uintptr_t)__builtin_return_address(0) != (uintptr_t)engine_display_step_write_return_at()) return;
    if (lock == g_rwl_world) g_rwl_step_holder = GetCurrentThreadId(), g_rwl_pause_at = g_rwl_write_at;
    g_rwl_step_seen = 1;
    if (!g_rwl_step_in) return;
    g_rwl_in_thread = GetCurrentThreadId();
    g_rwl_in = lock;
    g_rwl_step_in();
    g_rwl_in = NULL;
}
// A load from an action (the editor's quick load, its undo): the map goes away under the frame, whose draws read it with
// no lock held (the water's rows: a crash in two of two). While it is rebuilt no frame begins (the picture stands, the
// last one) and the world's draws of the frame under way are left out; one inside its draw is waited for.
// The world's draws (g_rd_in_world: the ground, shadows, units, water - what reads the map) are waited for until they
// are out: a slow one that ran past RWL_CLAIM_MS read the map the load freed. The interface's draw counts only in
// g_rd_in_draw and keeps the short bound - it may wait for the interface's lock, which the loading thread can hold;
// RD_REBUILD_WAIT_MS is the way out should a world draw ever wait for the loader too (logged: the map freed under it).
#define RD_REBUILD_WAIT_MS 2000
internal volatile LONG g_rd_rebuild, g_rd_in_draw, g_rd_in_world;
internal void rd_world_rebuild(int on) {
    InterlockedExchange(&g_rd_rebuild, on);
    if (!on) return;
    DWORD t0 = GetTickCount();
    while (g_rd_in_world && GetTickCount() - t0 < RD_REBUILD_WAIT_MS) Sleep(0);
    if (g_rd_in_world && g_log)
        log_locked("# render: a draw of the world still runs %d ms into a load - the map rebuilt under it\n", RD_REBUILD_WAIT_MS);
    for (t0 = GetTickCount(); g_rd_in_draw && GetTickCount() - t0 < RWL_CLAIM_MS;) Sleep(0);
}
internal void rd_draw_out(int world) {   // RO_DRAW's end: out of the counts rd_world_rebuild waits on
    if (world) InterlockedDecrement(&g_rd_in_world);
    InterlockedDecrement(&g_rd_in_draw);
}
internal void collect_copy_written(uintptr_t ret);   // collect_copy.c: the units' copy of the world at a write's end
internal void __thiscall rd_hook_write_unlock(void *lock) {
    if (rwl_is_in(lock)) return;
    if (lock == g_rwl_world) InterlockedIncrement(&g_rwl_writes);
    if (lock == g_rwl_world && g_rwl_counted) collect_copy_written(g_rwl_write_ret);
    if (lock == g_rwl_world && g_rwl_counted) {
        g_rwl_counted = 0;
        InterlockedDecrement(&g_rwl_writers);
        if (g_rwl_nonstep_held) { g_rwl_nonstep_held = 0; InterlockedDecrement(&g_rwl_nonstep); }
    }
    if (lock == g_rwl_world && GetCurrentThreadId() == g_rwl_step_holder) g_rwl_step_holder = 0;
    if (lock == g_rwl_world && g_rwl_write_at) {
        LONGLONG h = qpc_ticks() - g_rwl_write_at;
        g_rwl_held_qpc += h;
        g_rwl_write_at = 0;
        if (h >= rd_qpc_ms(RWL_LONG_MS)) {
            int i = 0;
            while (i < RWL_SITES && g_rwl_long[i].ret && g_rwl_long[i].ret != g_rwl_write_ret) i++;
            if (i < RWL_SITES) {
                g_rwl_long[i].ret = g_rwl_write_ret;
                g_rwl_long[i].n++;
                g_rwl_long[i].sum += h;
                if (h > g_rwl_long[i].max) g_rwl_long[i].max = h;
            }
        }
    }
    g_rwl_wunlock(lock);
    if (lock == g_rwl_world && t_rwl_wcounted) { t_rwl_wcounted = 0; InterlockedDecrement(&g_rwl_wany); }
}
// The step's pause (above): after a unit's step, on the step's thread, with a reader of another thread waiting.
// RWL_PAUSE_SPIN_MS: how long the step waits for the readers counted to come in (one between its count and its wait
// for the lock isn't released by the unlock yet) - their reads then take the lock's write after them.
#define RWL_PAUSE_SPIN_MS 2
internal void rwl_step_pause(void) {
    void *lock = g_rwl_world;
    if (!lock || g_rwl_in || GetCurrentThreadId() != g_rwl_step_holder) return;
    LONGLONG now = qpc_ticks();
    if (now - g_rwl_pause_at < rd_qpc_ms(RWL_PAUSE_MS)) return;
    InterlockedExchange(&g_rwl_pausing, 1);
    if (g_rwl_wany > 1) { InterlockedExchange(&g_rwl_pausing, 0); return; }   // another writer waits: it would come in
    g_rwl_wunlock(lock);
    for (LONGLONG end = now + rd_qpc_ms(RWL_PAUSE_SPIN_MS); g_rwl_rwait > 0 && qpc_ticks() < end;) YieldProcessor();
    g_rwl_write(lock);
    InterlockedExchange(&g_rwl_pausing, 0);
    g_rwl_pause_at = qpc_ticks();
    g_rwl_pauses++;
}
internal void __thiscall rd_hook_unit_step(ee_unit *u) {
    unit_step(u);
    if (g_rwl_rwait > 0) rwl_step_pause();
}
// THE FRAME DURING A STEP ([display] draw_during_steps; the pipe: picture steps on | off): the frame reads the world
// only in the render objects' update (EEGraphics.update_objects, under the read lock); draw_objects draws from what the
// last update left. While the simulation holds the lock for a step the update is skipped and the frame drawn from the
// last one's - the camera (moved on this thread: camera.c) and the cursor go on, the units stand till the step is done -
// where it waited for the step before (the camera stood, then jumped). Not before an update has run at all.
// Only the updates that read the world's units are skipped - the ground's (its patches and the units' visible region
// with them), the units', their shadows' and the effects' (it crashed reading a unit, run during a step); the game's update runs with the lock passed over, the interface's with it
// (UIManager::CopyData and RedrawAll under the interface's own lock: the messages and buttons over the 3D view were
// missing from such frames - they flickered while moving) and the water's animation. The ground's draw draws nothing
// without its update (the clear's sky blue where it was): the last frame's ground is drawn again (render_frame.c "the
// ground kept").
// A game whose simulation is behind runs its steps back to back, the lock free for a moment between them that no frame
// hit (10844 units at speed 2, the player 2026-11-06: "the 3d view doesnt change anymore" - every frame drawn during a
// step, minutes long): a frame drawn during a step hands off (g_rwl_want above) - the simulation waits before its next
// step until a frame has updated from this one's result, so every step's result is drawn and no frame waits for a step.
// The interface's lock (UIManager.lock): the update holds it around the world's read lock, and the game's main thread
// takes the world's write lock inside it for the player's input - a click, the mouse at the screen's edge - so during a
// step the main thread held it waiting for the step, and the frame waited for the main thread: the picture stood till
// the step's end (the player: "one mouse click and it freezes once the next simstep comes"; the threads' stacks: the
// frame in TSCriticalSection::Enter from EEGraphics.update_objects, the main thread in WriteLock). So the frame takes
// it first without waiting: while another thread holds it and a writer is in or waiting, the frame goes without the
// game's update at all (drawn as during a step, the interface's last updated draws again: render_frame.c g_ku - g_rwl_bare).
internal int g_rwl_free = 1;
internal LONG g_rwl_skips, g_rwl_updates, g_rwl_bare;
internal ee_render_object *g_ro_obj[RO_N];   // the render objects, as their draws are called
internal int rec_step(void);   // render_record.c: the pipe's record steps - every second frame drawn as during a step (1) or bare (2)
// A cinematic (a scenario's camera sequence) waits for the step, as the game does: its frames during a step drew the units,
// buildings and trees wrong or not at all (the player 2026-11-16: "some units also flicker in and out" - the device kept
// the letterbox's camera for the units' draw, which the skipped update would have set, and with that put back the walls,
// the huts and the trees still came from the steps' copy broken); nobody scrolls a cinematic, and its steps are short.
internal void __thiscall rd_hook_graphics_update(ee_graphics *g) {
    while (g_rd_rebuild) Sleep(1);
    int free = g_rwl_updates && g_rwl_free && g_rwl_world && !*game_cinematic_at(), ui = -1;
    if (free)
        while ((ui = ui_lock_try()) == 0 && !g_rwl_writers) Sleep(0);   // its holder at the interface, not waiting
    if (free && ui != 0) InterlockedExchange(&g_rwl_claim, 1);
    // a writer that isn't the simulation's step (a load takes the interface apart under it): waited for, as the game does
    int held = free && (ui == 0 || (g_rwl_writers > 0 && g_rwl_nonstep <= 0));
    if (held) g_rwl_claim = 0;
    int rs = g_rwl_updates ? rec_step() : 0, skip = held || rs;
    g_rwl_bare_now = ui == 0 || rs == 2;
    int after = g_rwl_handoff_after;
    if (held && g_rwl_during_handoff > after && !memcmp(g_rwl_update_cam, camera_transformation_at(game_camera()), sizeof g_rwl_update_cam))
        after = g_rwl_during_handoff;   // the units come from the copy: only the ground, shadows and effects wait - not while the camera moves
    // headless: nobody watches - no step waits for a frame (at its five frames a second each handoff ran its whole
    // RWL_HANDOFF_MS: a fifth of a turbo test's simulation, 2026-11-16), but a record's
    if (held && g_rwl_taken && (!g_headless || rec_busy()) && qpc_ticks() - g_rwl_update_at >= rd_qpc_ms(after)) {
        ResetEvent(g_rwl_taken);
        g_rwl_want = 1;
    }
    rf_ground_frame(skip);
    if (skip) g_rwl_skips++;
    else g_rwl_updates++;
    g_rwl_pass = skip;
    if (skip && g_rp_state == 3) g_rp_state = 2;   // the pipe's rprobe step
    LONGLONG t0 = qpc_ticks();
    if (!g_rwl_bare_now) ee_graphics_update_objects(g);
    else g_rwl_bare++;
    g_ct_part[3] += qpc_ticks() - t0;
    g_rwl_pass = 0;
    g_rwl_claim = 0;
    if (ui == 1) ui_lock_leave();
    if (!skip) {
        g_rwl_update_at = qpc_ticks();
        memcpy(g_rwl_update_cam, camera_transformation_at(game_camera()), sizeof g_rwl_update_cam);
    }
    if (!skip && g_rwl_taken) SetEvent(g_rwl_taken);
    g_ct_upd_end = qpc_ticks();
}
internal void __thiscall rd_hook_ro_terrain_update(ee_ro_terrain *o) {
    if (g_rwl_pass) return;
    shadow_hills_editor();   // render_shadows.c: here, under the read lock - a new map's writer frees what it reads
    shadow_hills_game();
    rf_pull_begin();   // a zoom out under way: the ground made for the camera pulled back (render_frame.c)
    LONGLONG t0 = qpc_ticks();
    ro_terrain_update(o);
    g_ct_part[0] += qpc_ticks() - t0;
    rf_pull_end();
}
internal void collect_print(void);   // collect.c: the pipe's drawcount hash
internal int collect_during_begin(void);   // collect.c: a frame during a step's units' update from the steps' copy
internal void collect_during_end(void);
internal void __thiscall rd_hook_ro_units_update(ee_ro_units *o) {
    if (g_rwl_pass) {
        if (collect_during_begin()) {
            ro_units_update(o);
            collect_during_end();
        }
        return;
    }
    LONGLONG t0 = qpc_ticks();
    ro_units_update(o);
    g_ct_part[1] += qpc_ticks() - t0;
    collect_print();
}
internal void __thiscall rd_hook_ro_shadows_update(ee_ro_shadows *o) {
    if (g_rwl_pass) return;
    LONGLONG t0 = qpc_ticks();
    ro_shadows_update(o);
    g_ct_part[2] += qpc_ticks() - t0;
}
internal void collect_fx_take(void), collect_fx_check(void);   // collect_copy.c: the effects' queues the simulation makes
internal void vr_effects_update(ee_ro_effects *o);   // render_frame.c
internal void __thiscall rd_hook_ro_effects_update(ee_ro_effects *o) {
    if (g_rwl_pass) { collect_fx_take(); return; }
    vr_effects_update(o);
    collect_fx_check();
}
internal int rd_world_lock_install(void) {
    HMODULE lle = GetModuleHandleA("Low-Level Engine.dll"), exe = GetModuleHandleA(NULL);
    if (!lle) return 0;
    g_rwl_read = (rd_rwl_fn)(void *)GetProcAddress(lle, "?ReadLock@TSReadWriteLock@@QAEXXZ");
    g_rwl_runlock = (rd_rwl_fn)(void *)GetProcAddress(lle, "?ReadUnlock@TSReadWriteLock@@QAEXXZ");
    g_rwl_write = (rd_rwl_fn)(void *)GetProcAddress(lle, "?WriteLock@TSReadWriteLock@@QAEXXZ");
    g_rwl_wunlock = (rd_rwl_fn)(void *)GetProcAddress(lle, "?WriteUnlock@TSReadWriteLock@@QAEXXZ");
    if (!g_rwl_read || !g_rwl_runlock || !g_rwl_write || !g_rwl_wunlock) return 0;
    g_rwl_taken = CreateEventA(NULL, TRUE, FALSE, NULL);
    return patch_iat(exe, "Low-Level Engine.dll", "?ReadLock@TSReadWriteLock@@QAEXXZ", (void *)rd_hook_read_lock) +
           patch_iat(exe, "Low-Level Engine.dll", "?ReadUnlock@TSReadWriteLock@@QAEXXZ", (void *)rd_hook_read_unlock) +
           patch_iat(exe, "Low-Level Engine.dll", "?WriteLock@TSReadWriteLock@@QAEXXZ", (void *)rd_hook_write_lock) +
           patch_iat(exe, "Low-Level Engine.dll", "?WriteUnlock@TSReadWriteLock@@QAEXXZ", (void *)rd_hook_write_unlock) +
           patch_graphics_update(rd_hook_graphics_update) + patch_ro_terrain_update(rd_hook_ro_terrain_update) +
           patch_ro_units_update(rd_hook_ro_units_update) + patch_ro_shadows_update(rd_hook_ro_shadows_update) +
           patch_ro_effects_update(rd_hook_ro_effects_update) + patch_terrain_visible(rf_hook_terrain_visible) +
           patch_update_units_step(rd_hook_unit_step);
}

// THE GAME'S DRAWING, BY ITS PARTS: RTSGraphics draws a frame through its render objects (spec engine_display.cs) -
// each one's draw timed for the minute's line, the game's own work in it and the renderer's under it together
internal LONGLONG g_ro_qpc[RO_N];
internal int g_rp_skip;       // bit per render object: its draw skipped (the pipe's rprobe skip - the picture without it)
// Each one's batch flushed at its end: a batch takes the render object current when it is flushed (rd3_flush, at the
// next draw with other states), so the ground's last went in with the units' first and the water's last with the
// interface's - left out of the kept ground and water, and the water's not moved with the camera during a step (drawn
// where the camera had been: pieces of water over the map's edge, squares of the seabed on the water - AoC, 2026-11-05)
#define RO_DRAW(i, call) do { g_ro_obj[i] = (ee_render_object *)o; if (g_rp_skip & 1 << (i)) return; \
    int world_ = (i) != RO_UI; InterlockedIncrement(&g_rd_in_draw); if (world_) InterlockedIncrement(&g_rd_in_world); \
    if (g_rd_rebuild) { rd_draw_out(world_); return; } int was_ = g_ro_cur; g_ro_cur = (i); \
    LONGLONG t_ = qpc_ticks(); call; RD_LOCK(); in_cards_end(); rd3_flush(); RD_UNLOCK(); g_ro_qpc[i] += qpc_ticks() - t_; g_ro_cur = was_; rd_draw_out(world_); } while (0)
// during a step the last real frame's ground instead of the game's draw, which in Art of Conquest draws its last lists
// again (rprobe step: the same 73 draws) - the ground twice, its see-through layers twice as strong (render_frame.c
// rf_ground_again)
internal void __thiscall rd_hook_ro_terrain(ee_ro_terrain *o) {
    RO_DRAW(RO_TERRAIN, if (g_kg_skip && (g_kg.nb || rg_ready())) { rg_again(0, g_rwl_nonstep > 0); rf_ground_again(&g_kg); rf_ground_lines(); } else { ro_terrain_draw(o); rf_ground_vport(g_rd3.prep_dev); });
}
// during a step the last real frame's fields (the game's blob shadows aren't drawn: render_shadows.c SH_BLOB)
internal void __thiscall rd_hook_ro_shadows(ee_ro_shadows *o) {
    RO_DRAW(RO_SHADOWS, if (g_kg_skip && g_ks.nb) rf_ground_again(&g_ks); else ro_shadows_draw(o));
}
internal void __thiscall rd_hook_ro_units(ee_ro_units *o) { RO_DRAW(RO_UNITS, ro_units_draw(o)); }
// during a step the last real frame's water, as its ground (render_frame.c rf_ground_again): the surface first, then what is
// kept of the water's pass, as a real frame has them (EEROWater's draw: the mesh, then the fifth queue's effects, the ships'
// ripples among them) - the other way round the surface lay over the ripples, and every ripple on the screen dimmed in the
// frames during a step and came back with the next real one (the player, 2026-11-10: "the ships water ripple effect flicker
// sin and out, all at once together")
// The fifth queue's effects - the flames, the smoke, the pieces a dying mech throws, the ships' ripples - are drawn anew
// when the queues in use are the simulation's (collect_copy.c collect_fx_take, which holds them): kept with the water they
// stood through every frame during a step and jumped at the next real one, for 10 to 30 frames at a step load of 30 ms (the
// player, 2026-11-10: "on heigh stepload its stuttering"; the frames during a step drew none of them). The kept water's
// surface first, then the game's water draw with its surface left out (render_ground.c g_rw_fx_only).
internal int collect_fx_sims(void);   // collect_copy.c
internal void pd_water(ee_ro_water *o);   // render_effects.c: EEROWater's draw, the flying pieces by runs
internal void __thiscall rd_hook_ro_water(ee_ro_water *o) {
    RO_DRAW(RO_WATER, if (g_kg_skip && (g_kw.nb || rg_ready())) {
        rg_again(1, g_rwl_nonstep > 0);
        if (g_kw_surface >= 0 && collect_fx_sims()) {
            rf_ground_again_part(&g_kw, 0, g_kw_surface);
            g_rw_fx_only = 1;
            pd_water(o);
            g_rw_fx_only = 0;
        } else rf_ground_again(&g_kw);
    } else pd_water(o));
}
internal void __thiscall rd_hook_ro_ui(ee_ro_ui *o) {
    RO_DRAW(RO_UI, if (g_rwl_bare_now && g_ku.nb) rf_ground_again(&g_ku); else ro_ui_draw(o));
    g_ku_text = !g_rwl_bare_now;   // the text after it is kept with it (render_frame.c)
}
internal int rd_render_objects_install(void) {
    return patch_ro_terrain_draw(rd_hook_ro_terrain) + patch_ro_shadows_draw(rd_hook_ro_shadows) +
           patch_ro_units_draw(rd_hook_ro_units) + patch_ro_water_draw(rd_hook_ro_water) + patch_ro_ui_draw(rd_hook_ro_ui);
}

// THE PROBE (the pipe's rprobe): the next whole frame's draws logged, each with its render object, states, light,
// material, texture, world and projection matrices and its vertices' extent (from their least x, y, z) and flatness (the largest distance from the plane of its
// first triangle, in the model's own units) - what the game draws where, for the shadows' plan (docs/renderer.md)
internal volatile LONG g_rp_state;   // 1 asked, 2 logging this frame, 3 asked for a frame drawn during a step
internal void rd3_probe(rd_device *d, D3DPRIMITIVETYPE type, rd_vb *vb, DWORD start, DWORD nv, WORD *idx, DWORD ni) {
    if (g_rp_state != 2 || vb->fvf != 0x152) return;
    const uint8_t *m = vb->mem + start * vb->stride;
    float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
    for (DWORD i = 0; i < nv; i++) {
        const float *p = (const float *)(m + i * vb->stride);
        for (int k = 0; k < 3; k++) { if (p[k] < lo[k]) lo[k] = p[k]; if (p[k] > hi[k]) hi[k] = p[k]; }
    }
    float flat = -1;
    DWORD a = idx && ni >= 3 ? idx[0] : 0, b = idx && ni >= 3 ? idx[1] : 1, c = idx && ni >= 3 ? idx[2] : 2;
    if (nv >= 3 && a < nv && b < nv && c < nv) {
        const float *p0 = (const float *)(m + a * vb->stride), *p1 = (const float *)(m + b * vb->stride),
                    *p2 = (const float *)(m + c * vb->stride);
        float u[3] = { p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2] }, v[3] = { p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2] };
        float n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
        float len = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        if (len > 1e-9f) {
            flat = 0;
            for (DWORD i = 0; i < nv; i++) {
                const float *p = (const float *)(m + i * vb->stride);
                float dd = fabsf((p[0] - p0[0]) * n[0] + (p[1] - p0[1]) * n[1] + (p[2] - p0[2]) * n[2]) / len;
                if (dd > flat) flat = dd;
            }
        }
    }
    // the heights in the world: through the draw's world and view and the units' camera back (the ground's and the
    // water's vertices are in the camera's space - render_shadows.c)
    float iv[16], wv[16], wm[16], zl = 1e30f, zh = -1e30f;
    rd3_rigid_inverse(iv, g_sh.view);
    rd3_mul(wv, &d->world._11, &d->view._11);
    rd3_mul(wm, wv, iv);
    for (DWORD i = 0; i < nv; i++) {
        const float *p = (const float *)(m + i * vb->stride);
        float z = p[0] * wm[2] + p[1] * wm[6] + p[2] * wm[10] + wm[14];
        if (z < zl) zl = z;
        if (z > zh) zh = z;
    }
    const float *n0 = (const float *)(m + 12);
    DWORD col0 = *(const DWORD *)(m + 24);
    const DWORD *rs = d->rs, *ts = d->tss[0];
    const D3DLIGHT7 *l = &d->light[0];
    const D3DMATRIX *w = &d->world;
    rd_surface *t = d->tex[0];
    log_locked("# rprobe %s: prim %d verts %lu idx %lu | lit %lu amb %08lx light0 on %d type %d dir %.2f %.2f %.2f diff %.2f %.2f %.2f"
               " amb %.2f %.2f %.2f | mat d %.2f %.2f %.2f %.2f a %.2f %.2f %.2f src %lu %lu | blend %lu %lu-%lu z %lu/%lu"
               " atest %lu/%lu cull %lu | cop %lu %lu %lu aop %lu %lu %lu tf %08lx | tex %p %lux%lu | ext %.2f %.2f %.2f from %.2f %.2f %.5f flat %.3f"
               " n0 %.2f %.2f %.2f col0 %08lx | world %.2f %.2f %.2f / %.2f %.2f %.2f / %.2f %.2f %.2f / %.1f %.1f %.2f"
               " | viewport %lu %lu %lux%lu | view at %.1f %.1f %.1f | world z %.2f - %.2f | proj %.4g %.4g %.4g %.4g / %.4g %.4g %.4g %.4g"
               " / %.4g %.4g %.4g %.4g / %.4g %.4g %.4g %.4g\n",
               g_ro_cur >= 0 ? k_ro_names[g_ro_cur] : "other", (int)type, (unsigned long)nv, (unsigned long)ni,
               (unsigned long)rs[D3DRENDERSTATE_LIGHTING], (unsigned long)rs[D3DRENDERSTATE_AMBIENT], d->light_on[0],
               (int)l->dltType, l->dvDirection.x, l->dvDirection.y, l->dvDirection.z, l->dcvDiffuse.r, l->dcvDiffuse.g,
               l->dcvDiffuse.b, l->dcvAmbient.r, l->dcvAmbient.g, l->dcvAmbient.b, d->material.diffuse.r,
               d->material.diffuse.g, d->material.diffuse.b, d->material.diffuse.a, d->material.ambient.r,
               d->material.ambient.g, d->material.ambient.b, (unsigned long)rs[D3DRENDERSTATE_DIFFUSEMATERIALSOURCE],
               (unsigned long)rs[D3DRENDERSTATE_AMBIENTMATERIALSOURCE], (unsigned long)rs[D3DRENDERSTATE_ALPHABLENDENABLE],
               (unsigned long)rs[D3DRENDERSTATE_SRCBLEND], (unsigned long)rs[D3DRENDERSTATE_DESTBLEND],
               (unsigned long)rs[D3DRENDERSTATE_ZENABLE], (unsigned long)rs[D3DRENDERSTATE_ZWRITEENABLE],
               (unsigned long)rs[D3DRENDERSTATE_ALPHATESTENABLE], (unsigned long)rs[D3DRENDERSTATE_ALPHAREF],
               (unsigned long)rs[D3DRENDERSTATE_CULLMODE], (unsigned long)ts[D3DTSS_COLOROP],
               (unsigned long)ts[D3DTSS_COLORARG1], (unsigned long)ts[D3DTSS_COLORARG2], (unsigned long)ts[D3DTSS_ALPHAOP],
               (unsigned long)ts[D3DTSS_ALPHAARG1], (unsigned long)ts[D3DTSS_ALPHAARG2],
               (unsigned long)rs[D3DRENDERSTATE_TEXTUREFACTOR], (void *)t, t ? (unsigned long)t->desc.dwWidth : 0UL,
               t ? (unsigned long)t->desc.dwHeight : 0UL, hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2], lo[0], lo[1], lo[2], flat, n0[0], n0[1],
               n0[2], (unsigned long)col0, w->_11, w->_12, w->_13, w->_21, w->_22, w->_23, w->_31, w->_32, w->_33, w->_41,
               w->_42, w->_43, (unsigned long)d->viewport.dwX, (unsigned long)d->viewport.dwY,
               (unsigned long)d->viewport.dwWidth, (unsigned long)d->viewport.dwHeight, d->view._41, d->view._42,
               d->view._43, zl, zh, d->proj._11, d->proj._12, d->proj._13, d->proj._14, d->proj._21, d->proj._22,
               d->proj._23, d->proj._24, d->proj._31, d->proj._32, d->proj._33, d->proj._34, d->proj._41, d->proj._42,
               d->proj._43, d->proj._44);
}

// rprobe [step | skip <parts | none>]: the own renderer's next frame (step: the next drawn during a step) logged draw
// by draw ("# rprobe", render_3d.c rd3_probe);
// skip leaves render objects out of the picture (terrain, shadows, units, water, interface - a comma list) until none
internal void cmd_rprobe(char *out, const char *args) {
    while (*args == ' ') args++;
    if (!strncmp(args, "skip", 4)) {
        int skip = 0;
        for (int i = 0; i < RO_N; i++)
            if (strstr(args + 4, k_ro_names[i])) skip |= 1 << i;
        g_rp_skip = skip;
        REPLY("rprobe: skipping");
        for (int i = 0; i < RO_N; i++) if (skip & 1 << i) REPLY(" %s", k_ro_names[i]);
        REPLY("%s\n", skip ? "" : " none");
        return;
    }
    g_rp_state = strncmp(args, "step", 4) ? 1 : 3;
    REPLY("rprobe: the next frame's%s draws go to the log (# rprobe)\n", g_rp_state == 3 ? " drawn during a step" : "");
}

internal void rd_frame_tick(void) {
    if (g_rp_state == 2) { g_rp_state = 0; log_locked("# rprobe: frame end\n"); }
    else if (g_rp_state == 1) g_rp_state = 2;
    g_rd_thread = GetCurrentThreadId();
    InterlockedIncrement(&g_rd_frames);
    DWORD now = GetTickCount();
    if (now - g_rd_minute_tick < 60000) return;
    static LONG frames0, draws0, batches0, replays0, forced0, wraps0;
    static LONGLONG present0, wait0, held0;
    static DWORD tick0;
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    LONG fr = g_rd_frames - frames0, dr = g_rd_draws - draws0, ba = g_rb.batches - batches0;
    double k = fr > 0 ? 1000.0 / (double)f.QuadPart / fr : 0, secs = tick0 ? (double)(now - tick0) / 1000.0 : 0;
    static LONGLONG cyc0, qpc0;
    LONGLONG cyc1 = rd_cyc(), qpc1 = qpc_ticks();
    double per_cyc = qpc0 && cyc1 > cyc0 ? (double)(qpc1 - qpc0) / (double)(cyc1 - cyc0) : 0;   // QPC ticks a cycle
    cyc0 = cyc1, qpc0 = qpc1;
    log_locked("# render: frames %ld, draws %ld (the last minute a frame: %ld draws in %ld batches, %.2f ms in them, %.2f ms in Present,"
               " %.2f ms waiting for the simulation's lock; it held it %.0f ms a second; %ld frames)\n", (long)g_rd_frames,
               (long)g_rd_draws, fr > 0 ? (long)(dr / fr) : 0L, fr > 0 ? (long)(ba / fr) : 0L,
               (double)(g_rd_draw_cyc - g_rd_draw_cyc_told) * per_cyc * k, (double)(g_d3d_present_qpc - present0) * k,
               (double)(g_rwl_wait_qpc - wait0) * k,
               secs > 0 ? (double)(g_rwl_held_qpc - held0) * 1000.0 / (double)f.QuadPart / secs : 0, (long)fr);
    static LONG mo_draws0, mo_up0, mo_copied0, why0[4];
    log_locked("# render: the units' animation on the graphics card %s: %.0f draws a frame blended there, %.1f runs put into"
               " its pool a frame (%u vertices in it, started over %ld times), %.1f copies a frame made on the CPU after all"
               " (in the minute: not the GPU's %ld, not the draw's %ld, a card %ld, the probe %ld)\n",
               !g_mo.on ? "off" : g_mo_smooth ? "on" : "NOT hooked", fr > 0 ? (double)(g_mo.draws - mo_draws0) / fr : 0,
               fr > 0 ? (double)(g_mo.uploads - mo_up0) / fr : 0, g_mo.used, (long)g_mo.resets,
               fr > 0 ? (double)(g_mo.copied - mo_copied0) / fr : 0, (long)(g_mo.why[0] - why0[0]),
               (long)(g_mo.why[1] - why0[1]), (long)(g_mo.why[2] - why0[2]), (long)(g_mo.why[3] - why0[3]));
    mo_draws0 = g_mo.draws; mo_up0 = g_mo.uploads; mo_copied0 = g_mo.copied;
    memcpy(why0, g_mo.why, sizeof why0);
    log_locked("# render: the frame's list drawn %.2f times a frame, %.2f of them inside the scene (a texture, a read back,"
               " the 2D path), the ring full %ld times\n", fr > 0 ? (double)(g_rf.replays - replays0) / fr : 0,
               fr > 0 ? (double)(g_rf.forced - forced0) / fr : 0, (long)(g_rf.wraps - wraps0));
    replays0 = g_rf.replays; forced0 = g_rf.forced; wraps0 = g_rf.wraps;
    static LONGLONG ro0[RO_N];
    double ro[RO_N];
    for (int i = 0; i < RO_N; i++) { ro[i] = (double)(g_ro_qpc[i] - ro0[i]) * k; ro0[i] = g_ro_qpc[i]; }
    log_locked("# render: the game's drawing a frame (ms, the renderer's draws inside): terrain %.2f, shadows %.2f, units %.2f,"
               " water %.2f, interface %.2f\n", ro[RO_TERRAIN], ro[RO_SHADOWS], ro[RO_UNITS], ro[RO_WATER], ro[RO_UI]);
    // the frame's time by its parts: what none of them holds is the game's own work around them (its loop, the
    // interface's update, the sound ...) or a wait of the thread's; the reads back from the GPU (a lock of the target -
    // the GDI text of the interface -, wherever they are) wait for it to finish the frame so far
    static LONGLONG rf0, rh0, rr0;
    static LONG rn0;
    double rsum = 0, fms = fr > 0 ? secs * 1000.0 / fr : 0, lst = (double)(g_rf.qpc_ticks - rf0) * k,
           hld = (double)(g_rwl_read_qpc - rh0) * k, prs = (double)(g_d3d_present_qpc - present0) * k;
    for (int i = 0; i < RO_N; i++) rsum += ro[i];
    if (secs > 0)
        log_locked("# render: a frame %.2f ms: the render objects' draws %.2f, the update's read holds of the world %.2f, the"
                   " lists to the GPU %.2f, Present %.2f, the rest (the game's own around them, waits) %.2f; reads back from the"
                   " GPU %.2f a frame, %.2f ms\n", fms, rsum, hld, lst, prs, fms - rsum - hld - lst - prs,
                   fr > 0 ? (double)(g_rd_reads - rn0) / fr : 0, (double)(g_rd_read_qpc - rr0) * k);
    rf0 = g_rf.qpc_ticks; rh0 = g_rwl_read_qpc; rr0 = g_rd_read_qpc; rn0 = g_rd_reads;
    log_locked("# render: draws of more than the display DLL's %u vertices (terrain, shadows, units, water, interface, none) %ld %ld"
               " %ld %ld %ld %ld, the most %lu; past our room, dropped %ld\n", display_vb_vertices(), (long)g_rd_vb_over[RO_TERRAIN],
               (long)g_rd_vb_over[RO_SHADOWS], (long)g_rd_vb_over[RO_UNITS], (long)g_rd_vb_over[RO_WATER],
               (long)g_rd_vb_over[RO_UI], (long)g_rd_vb_over[RO_N], (unsigned long)g_rd_vb_most, (long)g_rd_vb_dropped);
    log_locked("# render: the ground's polygons, the most in a region: the ground %lu, the water %lu (the mesh's own room %u and"
               " %u; the mod's pools %s)\n", g_gm_polys_max[0], g_gm_polys_max[1], terrain_ground_polygons_room(),
               terrain_water_polygons_room(), g_gm_pools == 2 ? "on" : "OFF - no ground margin");
    g_gm_polys_max[0] = g_gm_polys_max[1] = 0;
    // the long waits and holds of the minute, the sites by their time held long
    double ms = 1000.0 / (double)f.QuadPart;
    char sites[512];
    int len = 0;
    for (int shown = 0; shown < 5; shown++) {
        int best = -1;
        for (int i = 0; i < RWL_SITES; i++)
            if (g_rwl_long[i].n && (best < 0 || g_rwl_long[i].sum > g_rwl_long[best].sum)) best = i;
        if (best < 0) break;
        len += snprintf(sites + len, sizeof sites - (size_t)len, "%s%08x %ldx %.0f ms (longest %.0f)", shown ? ", " : "",
                        (unsigned)g_rwl_long[best].ret, (long)g_rwl_long[best].n, (double)g_rwl_long[best].sum * ms,
                        (double)g_rwl_long[best].max * ms);
        g_rwl_long[best].n = 0;
    }
    log_locked("# render: frames waiting %d ms or more for the lock %ld (longest %.0f ms); its holds that long by where the"
               " game took it: %s\n", RWL_LONG_MS, (long)g_rwl_waits_long, (double)g_rwl_wait_max * ms, len ? sites : "none");
    static LONG reads0, skips0, handoffs0, bare0, wlocks0, pauses0, rreads0;
    static LONGLONG read0, handoff0, wwait0, rwait0;
    log_locked("# render: the other threads' reads of the world %ld, %.0f ms waiting (longest %.0f ms); the steps' pauses for"
               " them %ld\n", (long)(g_rwl_rreads - rreads0), (double)(g_rwl_rwait_qpc - rwait0) * ms,
               (double)g_rwl_rwait_max * ms, (long)(g_rwl_pauses - pauses0));
    g_rwl_rwait_max = 0;
    rreads0 = g_rwl_rreads; rwait0 = g_rwl_rwait_qpc; pauses0 = g_rwl_pauses;
    log_locked("# render: the frame's read holds of the world %.2f ms a frame (%.2f holds; the game took the last at %08x);"
               " frames drawn during a step %ld (draw_during_steps %s; %ld without the game's update - the interface's lock"
               " held by a thread waiting to write), the simulation waiting for their update %ld times, %.0f ms; the other"
               " threads' write locks %ld, %.0f ms waiting for them\n",
               (double)(g_rwl_read_qpc - read0) * k, fr > 0 ? (double)(g_rwl_reads - reads0) / fr : 0,
               (unsigned)g_rwl_read_ret, (long)(g_rwl_skips - skips0), g_rwl_free ? "on" : "off", (long)(g_rwl_bare - bare0),
               (long)(g_rwl_handoffs - handoffs0), (double)(g_rwl_handoff_qpc - handoff0) * ms,
               (long)(g_rwl_wlocks - wlocks0), (double)(g_rwl_wwait_qpc - wwait0) * ms);
    reads0 = g_rwl_reads; read0 = g_rwl_read_qpc; skips0 = g_rwl_skips; bare0 = g_rwl_bare;
    handoffs0 = g_rwl_handoffs; handoff0 = g_rwl_handoff_qpc; wlocks0 = g_rwl_wlocks; wwait0 = g_rwl_wwait_qpc;
    memset(g_rwl_long, 0, sizeof g_rwl_long);
    g_rwl_waits_long = 0;
    g_rwl_wait_max = 0;
    g_rd_minute_tick = tick0 = now;
    frames0 = g_rd_frames; draws0 = g_rd_draws; batches0 = g_rb.batches;
    g_rd_draw_cyc_told = g_rd_draw_cyc; present0 = g_d3d_present_qpc; wait0 = g_rwl_wait_qpc; held0 = g_rwl_held_qpc;
}
internal HRESULT __stdcall rd_dev_begin(rd_device *d) { d->in_scene = 1; return D3D_OK; }
internal HRESULT __stdcall rd_dev_end(rd_device *d) {
    d->in_scene = 0;
    RD_LOCK();
    if (!g_kg_skip) rf_camera_axes();
    rd3_overlay_frame_end(d);
    rf_scene_end();
    RD_UNLOCK();
    rd_frame_tick();
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_set_target(rd_device *d, rd_surface *t, DWORD flags) {
    (void)flags;
    if (!rd_is_surface(t) || t->kind != RK_TARGET) return DDERR_INVALIDPARAMS;
    rd_sf_addref(t);
    if (d->target) rd_sf_release(d->target);
    if (d->target != t) d->changed |= RD_CH_TARGET;
    d->target = t;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_target(rd_device *d, rd_surface **t) {
    *t = d->target;
    if (d->target) rd_sf_addref(d->target);
    return D3D_OK;
}
// Clear: the target's colour and its depth buffer - whole surfaces when the rects cover them (the game's: its viewport)
internal HRESULT __stdcall rd_dev_clear(rd_device *d, DWORD n, D3DRECT *rects, DWORD flags, D3DCOLOR col, D3DVALUE z, DWORD st) {
    (void)st;
    rd_surface *t = d->target;
    if (!t) return D3D_OK;
    if (g_rp_state == 2)   // the probe: the frame's clears too
        log_locked("# rprobe clear (%s): flags %lx, z %.3f, %lu rects, first %ld %ld - %ld %ld, viewport %lu %lu %lux%lu\n",
                   g_ro_cur >= 0 ? k_ro_names[g_ro_cur] : "other", (unsigned long)flags, (double)z, (unsigned long)n,
                   n && rects ? (long)rects[0].x1 : -1L, n && rects ? (long)rects[0].y1 : -1L,
                   n && rects ? (long)rects[0].x2 : -1L, n && rects ? (long)rects[0].y2 : -1L,
                   (unsigned long)d->viewport.dwX, (unsigned long)d->viewport.dwY, (unsigned long)d->viewport.dwWidth,
                   (unsigned long)d->viewport.dwHeight);
    RD_LOCK();
    rd3_submit();
    for (DWORD i = 0; i < (n ? n : 1); i++) {
        RECT r = { 0, 0, (LONG)t->desc.dwWidth, (LONG)t->desc.dwHeight };
        if (n && rects) { r.left = rects[i].x1; r.top = rects[i].y1; r.right = rects[i].x2; r.bottom = rects[i].y2; }
        int whole = r.left <= 0 && r.top <= 0 && r.right >= (LONG)t->desc.dwWidth && r.bottom >= (LONG)t->desc.dwHeight;
        if ((flags & D3DCLEAR_TARGET) && t->rtv) {
            float c[4] = { (float)(col >> 16 & 255) / 255.0f, (float)(col >> 8 & 255) / 255.0f, (float)(col & 255) / 255.0f, 1 };
            if (whole) ID3D11DeviceContext_ClearRenderTargetView(g_d3d.ctx, t->rtv, c);
            else rd2_rect(t, &r, NULL, 0, 0, NULL, c, 0);
        }
        if ((flags & D3DCLEAR_ZBUFFER) && t->zbuf && t->zbuf->dsv) {
            if (whole) ID3D11DeviceContext_ClearDepthStencilView(g_d3d.ctx, t->zbuf->dsv, D3D11_CLEAR_DEPTH, z, 0);
            else rd2_depth_rect(t, &r, z);
        }
    }
    RD_UNLOCK();
    return D3D_OK;
}
internal D3DMATRIX *rd_transform(rd_device *d, D3DTRANSFORMSTATETYPE t) {
    return t == D3DTRANSFORMSTATE_WORLD ? &d->world : t == D3DTRANSFORMSTATE_VIEW ? &d->view
         : t == D3DTRANSFORMSTATE_PROJECTION ? &d->proj : NULL;
}
internal HRESULT __stdcall rd_dev_set_transform(rd_device *d, D3DTRANSFORMSTATETYPE t, D3DMATRIX *m) {
    D3DMATRIX *x = rd_transform(d, t);
    if (!x) return D3D_OK;
    if (g_kg_lines && x == &d->proj) {   // the lines of a frame during a step drawing (render_frame.c rf_ground_lines)
        g_kgl_proj = *m;
        rf_lines_proj(x, m);
        d->changed |= RD_CH_VC;
        return D3D_OK;
    }
    if (x != &d->world && memcmp(x, m, sizeof *m)) d->changed |= RD_CH_VC, g_rd_vgen++;   // the world is the vertices' own (the batch)
    *x = *m;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_transform(rd_device *d, D3DTRANSFORMSTATETYPE t, D3DMATRIX *m) {
    D3DMATRIX *x = rd_transform(d, t);
    if (x) *m = *x;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_set_viewport(rd_device *d, D3DVIEWPORT7 *v) {
    if (g_kg_lines) { g_kgl_vport = *v; return D3D_OK; }   // as the projection above
    if (memcmp(&d->viewport, v, sizeof *v) != 0) d->changed |= RD_CH_VC;
    d->viewport = *v;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_viewport(rd_device *d, D3DVIEWPORT7 *v) { *v = d->viewport; return D3D_OK; }
internal HRESULT __stdcall rd_dev_set_material(rd_device *d, D3DMATERIAL7 *m) {   // the draw's own, as the world (rb_world)
    d->material = *m;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_material(rd_device *d, D3DMATERIAL7 *m) { *m = d->material; return D3D_OK; }
internal HRESULT __stdcall rd_dev_set_light(rd_device *d, DWORD i, D3DLIGHT7 *l) {
    if (i >= 8) return DDERR_INVALIDPARAMS;
    if (memcmp(&d->light[i], l, sizeof *l) != 0) d->changed |= RD_CH_VC;
    d->light[i] = *l;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_light(rd_device *d, DWORD i, D3DLIGHT7 *l) {
    if (i >= 8) return DDERR_INVALIDPARAMS;
    *l = d->light[i];
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_light_enable(rd_device *d, DWORD i, BOOL on) {
    if (i >= 8) return DDERR_INVALIDPARAMS;
    if (d->light_on[i] != (on != 0)) d->changed |= RD_CH_VC;
    d->light_on[i] = on != 0;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_light_enable(rd_device *d, DWORD i, BOOL *on) {
    if (i >= 8) return DDERR_INVALIDPARAMS;
    *on = d->light_on[i];
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_set_rs(rd_device *d, D3DRENDERSTATETYPE s, DWORD v) {
    if ((unsigned)s < RD_RS && d->rs[s] != v) { d->rs[s] = v; d->changed |= RD_CH_RS; }
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_rs(rd_device *d, D3DRENDERSTATETYPE s, DWORD *v) {
    *v = (unsigned)s < RD_RS ? d->rs[s] : 0;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_set_texture(rd_device *d, DWORD stage, rd_surface *t) {
    rd_surface *s = rd_is_surface(t) ? t : NULL;
    if (stage < 2 && d->tex[stage] != s) { d->tex[stage] = s; d->changed |= RD_CH_TEX; }
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_texture(rd_device *d, DWORD stage, rd_surface **t) {
    *t = stage < 2 ? d->tex[stage] : NULL;
    if (*t) rd_sf_addref(*t);
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_set_tss(rd_device *d, DWORD stage, D3DTEXTURESTAGESTATETYPE t, DWORD v) {
    if (stage >= 2 || (unsigned)t >= RD_TSS) return D3D_OK;
    DWORD *ts = d->tss[stage];
    if (t == D3DTSS_ADDRESS) {   // the game's: both at once
        if (ts[D3DTSS_ADDRESSU] != v || ts[D3DTSS_ADDRESSV] != v) d->changed |= RD_CH_TEX;
        ts[D3DTSS_ADDRESSU] = ts[D3DTSS_ADDRESSV] = v;
    }
    if (ts[t] != v) d->changed |= RD_CH_TEX;
    ts[t] = v;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_tss(rd_device *d, DWORD stage, D3DTEXTURESTAGESTATETYPE t, DWORD *v) {
    *v = stage < 2 && (unsigned)t < RD_TSS ? d->tss[stage][t] : 0;
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_validate(rd_device *d, DWORD *passes) { (void)d; *passes = 1; return D3D_OK; }
// A unit's flat part lying face up - a few vertices at one height, their normals up -, the eye below it: not drawn. The
// game never looks at one from there, and every fish has one (a quad of 1.6 tiles 0.62 under the level, its face on the
// fish's texture, depth written: rprobe 2026-11-30) that showed from under it as a black square over the fish (the
// player, 2026-11-30: "it every fish, if you look at it from below") - from a cinematic's camera under the water, or the
// free camera turned up at the fish. Its place through the draw's world and view and the units' camera back (as rprobe).
// v: the vertices (a position, a normal: the FVF 0x152's or a model's own), stride floats apart
internal int rd3_face_up_below(rd_device *d, const float *v, uint32_t stride, DWORD nv) {
    if (g_ro_cur != RO_UNITS || nv < 3 || nv > 8 || !g_cam_now_ok) return 0;
    float iv[16], wv[16], wm[16], e[3], lo = 1e30f, hi = -1e30f;
    rw_eye(e);
    rd3_rigid_inverse(iv, g_sh.view);
    rd3_mul(wv, &d->world._11, &d->view._11);
    rd3_mul(wm, wv, iv);
    for (DWORD k = 0; k < nv; k++) {
        const float *p = v + (size_t)k * stride;
        float z = p[0] * wm[2] + p[1] * wm[6] + p[2] * wm[10] + wm[14], nz = p[3] * wm[2] + p[4] * wm[6] + p[5] * wm[10];
        if (nz < 0.9f) return 0;
        if (z < lo) lo = z;
        if (z > hi) hi = z;
    }
    return hi - lo < 0.01f && e[2] < lo;
}
// DRAWPRIMITIVE WITH THE SCREEN'S COORDINATES: the game draws from vertex buffers only, but dreXmod 3.4 (NeoEE ships it)
// draws its HUD - the players' panel, the buttons' hotkeys - as rectangles of pre-transformed vertices from its own
// memory (D3DFVF_XYZRHW | DIFFUSE | SPECULAR | TEX1, a 4-vertex strip each), its text written into the texture with
// GDI (render.c rd_sf_get_dc). Drawn at once on the device's target, as the 2D pipeline draws (the 3D draws recorded so
// far first): any list, strip or fan of such vertices, its colour and alpha by stage 0's operations (a texture or the
// vertex's colour, or both multiplied, or added), the device's blend and alpha test; no depth, no fog, no lighting
// (the vertices are lit). Direct3D 7 covers a pixel whose centre - at its whole coordinates - lies inside, Direct3D 11
// the one whose centre at the half does: the vertices go half a pixel on. Others (another position kind) are told
// once and not drawn. dreXmod places its panel by the desktop's saved mode (EnumDisplaySettingsW, \\.\DISPLAY1,
// ENUM_REGISTRY_SETTINGS - no mode switch changes it): at a resolution other than the desktop's it lies beside the
// picture, under any DirectDraw (dgVoodoo's too).
internal struct {
    int ready;
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps;
    ID3D11InputLayout *il;
    ID3D11Buffer *cb, *vb;
    UINT vb_cap;   // vertices
    LONG told;
} g_rdp;
typedef struct { float x, y, z, u, v; uint32_t c; } rdp_vertex;
typedef struct { float sc[4], mode[4]; } rdp_consts;   // sc: x and y to clip space; mode: texture, colour op, alpha op, alpha reference (-1 none)
internal const char k_rdp_shader[] =
    "cbuffer c : register(b0) { float4 sc; float4 mode; };\n"
    "Texture2D t : register(t0); SamplerState s : register(s0);\n"
    "struct I { float3 p : POSITION; float2 t : TEXCOORD0; float4 c : COLOR0; };\n"
    "struct V { float4 p : SV_Position; float2 t : TEXCOORD0; float4 c : COLOR0; };\n"
    "V vs(I i) { V o; o.p = float4((i.p.x + 0.5) * sc.x - 1, 1 - (i.p.y + 0.5) * sc.y, saturate(i.p.z), 1); o.t = i.t; o.c = i.c; return o; }\n"
    "float4 ps(V i) : SV_Target { float4 c = i.c;"
    " if (mode.x > 0.5) { float4 x = t.Sample(s, i.t); int co = (int)mode.y, ao = (int)mode.z;"
    " c.rgb = co == 1 ? x.rgb : co == 2 ? i.c.rgb : co == 3 ? saturate(x.rgb + i.c.rgb) : x.rgb * i.c.rgb;"
    " c.a = ao == 1 ? x.a : ao == 2 ? i.c.a : ao == 3 ? saturate(x.a + i.c.a) : x.a * i.c.a; }"
    " if (mode.w >= 0 && c.a < mode.w) discard; return c; }\n";
internal int rdp_init(void) {
    if (g_rdp.ready) return g_rdp.ready > 0;
    g_rdp.ready = -1;
    ID3DBlob *code = d3d_compile(k_rdp_shader, sizeof k_rdp_shader - 1, "vs", "vs_4_0");
    HRESULT hr = code ? ID3D11Device_CreateVertexShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_rdp.vs) : E_FAIL;
    static const D3D11_INPUT_ELEMENT_DESC el[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_B8G8R8A8_UNORM, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateInputLayout(g_d3d.dev, el, 3, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), &g_rdp.il);
    D3D_RELEASE(code);
    code = SUCCEEDED(hr) ? d3d_compile(k_rdp_shader, sizeof k_rdp_shader - 1, "ps", "ps_4_0") : NULL;
    hr = code ? ID3D11Device_CreatePixelShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_rdp.ps) : E_FAIL;
    D3D_RELEASE(code);
    D3D11_BUFFER_DESC bd = { sizeof(rdp_consts), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBuffer(g_d3d.dev, &bd, NULL, &g_rdp.cb);
    if (FAILED(hr)) return rd_fail("DrawPrimitive's pipeline", hr), 0;
    g_rdp.ready = 1;
    return 1;
}
// stage 0's operation over its two arguments -> the shader's: 0 both multiplied, 1 the texture, 2 the vertex's colour, 3 added
internal float rdp_op(DWORD op, DWORD a1, DWORD a2) {
    DWORD tex = D3DTA_TEXTURE;
    switch (op) {
    case D3DTOP_SELECTARG1: return (a1 & D3DTA_SELECTMASK) == tex ? 1.0f : 2.0f;
    case D3DTOP_SELECTARG2: return (a2 & D3DTA_SELECTMASK) == tex ? 1.0f : 2.0f;
    case D3DTOP_DISABLE: return 2.0f;
    case D3DTOP_ADD: return 3.0f;
    default: return 0.0f;   // MODULATE and what else: multiplied
    }
}
internal HRESULT __stdcall rd_dev_draw_prim(rd_device *d, D3DPRIMITIVETYPE type, DWORD fvf, const void *verts, DWORD n, DWORD flags) {
    (void)flags;
    InterlockedIncrement(&g_rd_draws);
    if ((fvf & D3DFVF_POSITION_MASK) != D3DFVF_XYZRHW || !verts || !d->target || !d->target->rtv ||
        !(type == D3DPT_TRIANGLELIST || type == D3DPT_TRIANGLESTRIP || type == D3DPT_TRIANGLEFAN)) {
        if (!InterlockedExchange(&g_rdp.told, 1))
            log_locked("# render: Device7.DrawPrimitive of vertex format %08lx, primitive %d, %lu vertices - not drawn (only"
                       " triangles of pre-transformed vertices onto a target)\n", (unsigned long)fvf, (int)type, (unsigned long)n);
        return D3D_OK;
    }
    DWORD tris = type == D3DPT_TRIANGLELIST ? n / 3 : n >= 3 ? n - 2 : 0;
    if (!tris) return D3D_OK;
    DWORD stride = rd_fvf_stride(fvf), off_c = 16, off_t;
    int has_c = (fvf & D3DFVF_DIFFUSE) != 0, has_t = (fvf & D3DFVF_TEXCOUNT_MASK) != 0;
    off_t = off_c + (has_c ? 4 : 0) + (fvf & D3DFVF_SPECULAR ? 4 : 0);
    RD_LOCK();
    if (!rdp_init() || !rd2_init()) { RD_UNLOCK(); return D3D_OK; }   // (its raster and depth states the 2D pipeline's)
    UINT nv = (UINT)tris * 3;
    if (nv > g_rdp.vb_cap) {
        D3D_RELEASE(g_rdp.vb);
        UINT cap = nv < 1024 ? 1024 : nv;
        D3D11_BUFFER_DESC bd = { cap * (UINT)sizeof(rdp_vertex), D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
        g_rdp.vb_cap = SUCCEEDED(ID3D11Device_CreateBuffer(g_d3d.dev, &bd, NULL, &g_rdp.vb)) ? cap : 0;
        if (!g_rdp.vb_cap) { RD_UNLOCK(); return D3D_OK; }
    }
    rd3_submit();   // what was drawn before it, first
    ID3D11DeviceContext *x = g_d3d.ctx;
    D3D11_MAPPED_SUBRESOURCE ms;
    if (FAILED(ID3D11DeviceContext_Map(x, (ID3D11Resource *)g_rdp.vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &ms))) { RD_UNLOCK(); return D3D_OK; }
    rdp_vertex *o = ms.pData;
    const uint8_t *src = verts;
    for (DWORD t = 0; t < tris; t++)
        for (int k = 0; k < 3; k++) {   // the triangle's vertices: a list's own, a strip's (every other one turned back), a fan's about the first
            DWORD i = type == D3DPT_TRIANGLELIST ? t * 3 + (DWORD)k : type == D3DPT_TRIANGLEFAN ? (k == 0 ? 0 : t + (DWORD)k)
                    : t + (DWORD)(t & 1 && k ? 3 - k : k);
            const uint8_t *v = src + (size_t)i * stride;
            const float *p = (const float *)v;
            o->x = p[0], o->y = p[1], o->z = p[2];
            o->c = has_c ? *(const uint32_t *)(v + off_c) : 0xFFFFFFFFu;
            if (has_t) { const float *uv = (const float *)(v + off_t); o->u = uv[0], o->v = uv[1]; }
            else o->u = o->v = 0;
            o++;
        }
    ID3D11DeviceContext_Unmap(x, (ID3D11Resource *)g_rdp.vb, 0);
    rd_surface *tg = d->target, *tx = d->tex[0];
    ID3D11ShaderResourceView *srv = tx ? rd_gpu_texture(tx, d->rs[D3DRENDERSTATE_COLORKEYENABLE] != 0) : NULL;
    const DWORD *ts = d->tss[0];
    // stage 0 off with a texture set: its default (modulate) - the display DLLs turn stage 0 off for their untextured
    // draws and back on at their next texture (DX7Rasterizer::SetTexture), so a caller that sets only its texture, as
    // dreXmod does, comes after one of them more often than not; by Direct3D 7's rule it would draw the vertices'
    // colour, a white rectangle
    int off = srv && ts[D3DTSS_COLOROP] == D3DTOP_DISABLE;
    rdp_consts c = { { 2.0f * tg->sx / (float)tg->tw, 2.0f * tg->sy / (float)tg->th, 0, 0 },
                     { srv ? 1.0f : 0.0f, off ? 0.0f : rdp_op(ts[D3DTSS_COLOROP], ts[D3DTSS_COLORARG1], ts[D3DTSS_COLORARG2]),
                       off ? 0.0f : rdp_op(ts[D3DTSS_ALPHAOP], ts[D3DTSS_ALPHAARG1], ts[D3DTSS_ALPHAARG2]),
                       d->rs[D3DRENDERSTATE_ALPHATESTENABLE] ? (float)(d->rs[D3DRENDERSTATE_ALPHAREF] & 255) / 255.0f : -1.0f } };
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)g_rdp.cb, 0, NULL, &c, 0, 0);
    uint32_t bk = (d->rs[D3DRENDERSTATE_ALPHABLENDENABLE] ? 1u : 0u) | (d->rs[D3DRENDERSTATE_SRCBLEND] & 15) << 1 | (d->rs[D3DRENDERSTATE_DESTBLEND] & 15) << 5;
    ID3D11BlendState *blend = rd3_cache(g_rd3.blends, &g_rd3.n_blend, 32, bk, rd3_mk_blend);
    const D3DVIEWPORT7 *vp7 = &d->viewport;
    D3D11_VIEWPORT vp = { 0, 0, (float)tg->tw, (float)tg->th, 0, 1 };
    D3D11_RECT sc = { (LONG)((float)vp7->dwX * tg->sx), (LONG)((float)vp7->dwY * tg->sy),
                      (LONG)((float)(vp7->dwX + vp7->dwWidth) * tg->sx + 0.5f), (LONG)((float)(vp7->dwY + vp7->dwHeight) * tg->sy + 0.5f) };
    if (!vp7->dwWidth || !vp7->dwHeight) sc.left = sc.top = 0, sc.right = (LONG)tg->tw, sc.bottom = (LONG)tg->th;
    if (g_ui_clip.on) {   // a control of the mod's screens cut to its column (game/api/ui.c g_ui_clip)
        LONG cl = (LONG)ceilf(g_ui_clip.rc[0] * tg->sx), ct = (LONG)ceilf(g_ui_clip.rc[1] * tg->sy);
        LONG cr = (LONG)ceilf(g_ui_clip.rc[2] * tg->sx), cb = (LONG)ceilf(g_ui_clip.rc[3] * tg->sy);
        if (sc.left < cl) sc.left = cl;
        if (sc.top < ct) sc.top = ct;
        if (sc.right > cr) sc.right = cr;
        if (sc.bottom > cb) sc.bottom = cb;
        if (sc.right < sc.left) sc.right = sc.left;
        if (sc.bottom < sc.top) sc.bottom = sc.top;
    }
    UINT strides = sizeof(rdp_vertex), offs = 0;
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &tg->rtv, NULL);
    ID3D11DeviceContext_OMSetBlendState(x, blend, NULL, 0xFFFFFFFF);
    ID3D11DeviceContext_OMSetDepthStencilState(x, g_rd2.no_depth, 0);
    ID3D11DeviceContext_RSSetState(x, g_rd2.raster);
    ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
    ID3D11DeviceContext_RSSetScissorRects(x, 1, &sc);
    ID3D11DeviceContext_IASetInputLayout(x, g_rdp.il);
    ID3D11DeviceContext_IASetVertexBuffers(x, 0, 1, &g_rdp.vb, &strides, &offs);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(x, g_rdp.vs, NULL, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(x, 0, 1, &g_rdp.cb);
    ID3D11DeviceContext_PSSetShader(x, g_rdp.ps, NULL, 0);
    ID3D11DeviceContext_PSSetConstantBuffers(x, 0, 1, &g_rdp.cb);
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &srv);
    ID3D11DeviceContext_PSSetSamplers(x, 0, 1, ts[D3DTSS_MAGFILTER] == D3DTFG_POINT ? &g_d3d.point : &g_d3d.linear);
    ID3D11DeviceContext_Draw(x, nv, 0);
    ID3D11ShaderResourceView *none = NULL;
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &none);
    RD_UNLOCK();
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_draw_vb(rd_device *d, D3DPRIMITIVETYPE type, rd_vb *vb, DWORD start, DWORD n, DWORD flags) {
    (void)flags;
    InterlockedIncrement(&g_rd_draws);
    if (!n || !rd_vb_fits(vb, start, n) || !rd3_drawable(vb, type)) return D3D_OK;
    LONGLONG t0 = rd_cyc();
    RD_LOCK();
    rd3_overlay_before(d);
    rd3_probe(d, type, vb, start, n, NULL, 0);
    rd3_shadow_classify(d, vb, start, n);
    if (d->sh_role != SH_BLOB && !(vb->fvf == 0x152 && rd3_face_up_below(d, (const float *)(vb->mem + (size_t)start * vb->stride), vb->stride / 4, n))
        && rd3_prepare(d, rd3_flat_picture(d, vb, start, n))) {
        if (rd3_ui_line(d, type, vb)) rd3_append_ui_lines(d, vb, start, n);
        else rd3_append(d, type, vb, start, n, NULL, 0);
    }
    if (d->sh_card) rd3_shadow_card(d, type, vb, start, n, NULL, 0);
    g_rd_draw_cyc += rd_cyc() - t0;
    RD_UNLOCK();
    return D3D_OK;
}
// the indices count from start (Direct3D 7 has no base vertex of its own)
internal HRESULT __stdcall rd_dev_draw_indexed_vb(rd_device *d, D3DPRIMITIVETYPE type, rd_vb *vb, DWORD start, DWORD nv,
                                                  WORD *idx, DWORD ni, DWORD flags) {
    (void)flags;
    InterlockedIncrement(&g_rd_draws);
    if (!nv || !ni || !idx || !rd_vb_fits(vb, start, nv) || !rd3_drawable(vb, type)) { mo_copy_now(); return D3D_OK; }
    LONGLONG t0 = rd_cyc();
    RD_LOCK();
    rd3_overlay_before(d);
    rd_vb *draped = dr_strip(d, type, vb, start, nv, idx, ni);   // an earthquake's cracks (render_drape.c)
    if (draped) vb = draped, start = 0, nv = ni = draped->n, idx = (WORD *)dr_order();
    mo_run *ma = NULL, *mb = NULL;
    float box[6];
    int morph = mo_take(d, type, vb, start, nv, &ma, &mb, box);   // its vertices not in the buffer: the GPU blends them
    float f = g_mo_note.f;
    g_mo_box = morph ? box : NULL;
    rd3_probe(d, type, vb, start, nv, idx, ni);
    rd3_shadow_classify(d, vb, start, nv);
    g_mo_box = NULL;
    if (morph && d->sh_card) { g_mo.why[2]++; mo_copy_now(); }   // a tree's card is made of its vertices (the tree the GPU's)
    g_mo_note.dst = NULL;
    if (morph) { if (d->sh_role != SH_BLOB && rd3_prepare(d, 0)) rd3_append_morph(d, ma, mb, f, idx, ni); }
    else if (d->sh_role != SH_BLOB && !(vb->fvf == 0x152 && rd3_face_up_below(d, (const float *)(vb->mem + (size_t)start * vb->stride), vb->stride / 4, nv))
             && rd3_prepare(d, rd3_flat_picture(d, vb, start, nv))) rd3_append(d, type, vb, start, nv, idx, ni);
    if (d->sh_card) rd3_shadow_card(d, type, vb, start, nv, idx, ni);
    g_rd_draw_cyc += rd_cyc() - t0;
    RD_UNLOCK();
    return D3D_OK;
}
internal HRESULT __stdcall rd_dev_get_direct3d(rd_device *d, void **out);

// the device's defaults (Direct3D 7's)
internal void rd_device_defaults(rd_device *d) {
    static const D3DMATRIX id = { ._11 = 1, ._22 = 1, ._33 = 1, ._44 = 1 };
    d->world = d->view = d->proj = id;
    g_rd_vgen++;
    d->changed = RD_CH_VC | RD_CH_RS | RD_CH_TEX | RD_CH_TARGET;
    d->rs[D3DRENDERSTATE_ZENABLE] = 1; d->rs[D3DRENDERSTATE_ZWRITEENABLE] = 1; d->rs[D3DRENDERSTATE_ZFUNC] = D3DCMP_LESSEQUAL;
    d->rs[D3DRENDERSTATE_SRCBLEND] = D3DBLEND_ONE; d->rs[D3DRENDERSTATE_DESTBLEND] = D3DBLEND_ZERO;
    d->rs[D3DRENDERSTATE_CULLMODE] = D3DCULL_CCW; d->rs[D3DRENDERSTATE_ALPHAFUNC] = D3DCMP_ALWAYS;
    d->rs[D3DRENDERSTATE_SHADEMODE] = D3DSHADE_GOURAUD; d->rs[D3DRENDERSTATE_FILLMODE] = D3DFILL_SOLID;
    d->rs[D3DRENDERSTATE_LIGHTING] = 1; d->rs[D3DRENDERSTATE_COLORVERTEX] = 1; d->rs[D3DRENDERSTATE_CLIPPING] = 1;
    d->rs[D3DRENDERSTATE_DIFFUSEMATERIALSOURCE] = D3DMCS_COLOR1; d->rs[D3DRENDERSTATE_SPECULARMATERIALSOURCE] = D3DMCS_COLOR2;
    d->rs[D3DRENDERSTATE_FOGVERTEXMODE] = D3DFOG_NONE; d->rs[D3DRENDERSTATE_FOGEND] = 0x3F800000;   // 1.0f
    d->rs[D3DRENDERSTATE_FOGDENSITY] = 0x3F800000;
    for (int s = 0; s < 2; s++) {
        d->tss[s][D3DTSS_COLOROP] = s ? D3DTOP_DISABLE : D3DTOP_MODULATE;
        d->tss[s][D3DTSS_ALPHAOP] = s ? D3DTOP_DISABLE : D3DTOP_SELECTARG1;
        d->tss[s][D3DTSS_COLORARG1] = d->tss[s][D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
        d->tss[s][D3DTSS_COLORARG2] = d->tss[s][D3DTSS_ALPHAARG2] = D3DTA_CURRENT;
        d->tss[s][D3DTSS_ADDRESSU] = d->tss[s][D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
        d->tss[s][D3DTSS_MAGFILTER] = d->tss[s][D3DTSS_MINFILTER] = D3DTFG_POINT;
        d->tss[s][D3DTSS_MIPFILTER] = D3DTFP_NONE;
        d->tss[s][D3DTSS_TEXCOORDINDEX] = (DWORD)s;
    }
}

// ---- Direct3D7 ----
typedef struct { void **vt; LONG refs; } rd_d3d;
internal void *rd_d3d_new(void) {
    rd_d3d *o = calloc(1, sizeof *o);
    if (!o) return NULL;
    o->vt = g_rd_vt[RDI_D3D];
    o->refs = 1;
    InterlockedIncrement(&g_rd_dd.refs);   // it holds its DirectDraw
    return o;
}
internal HRESULT __stdcall rd_dev_get_direct3d(rd_device *d, void **out) { (void)d; *out = rd_d3d_new(); return *out ? D3D_OK : E_OUTOFMEMORY; }
internal HRESULT __stdcall rd_d3d_qi(rd_d3d *o, const GUID *iid, void **out) {
    if (IsEqualGUID(iid, &IID_IDirect3D7) || IsEqualGUID(iid, &IID_IUnknown)) { InterlockedIncrement(&o->refs); *out = o; return S_OK; }
    if (IsEqualGUID(iid, &IID_IDirectDraw7)) { InterlockedIncrement(&g_rd_dd.refs); *out = &g_rd_dd; return S_OK; }
    *out = NULL;
    return E_NOINTERFACE;
}
internal ULONG __stdcall rd_d3d_addref(rd_d3d *o) { return (ULONG)InterlockedIncrement(&o->refs); }
internal ULONG __stdcall rd_d3d_release(rd_d3d *o) {
    LONG n = InterlockedDecrement(&o->refs);
    if (n > 0) return (ULONG)n;
    InterlockedDecrement(&g_rd_dd.refs);
    free(o);
    return 0;
}
internal HRESULT __stdcall rd_d3d_enum_devices(rd_d3d *o, HRESULT (CALLBACK *cb)(LPSTR, LPSTR, D3DDEVICEDESC7 *, void *), void *ctx) {
    (void)o;
    D3DDEVICEDESC7 c;
    rd_device_desc(&c, 0);
    if (cb("Direct3D HAL", "Direct3D 11 (Empire Earth: Age of AI)", &c, ctx) == D3DENUMRET_CANCEL) return D3D_OK;
    rd_device_desc(&c, 1);
    cb("Direct3D T&L HAL", "Direct3D 11 T&L (Empire Earth: Age of AI)", &c, ctx);
    return D3D_OK;
}
internal HRESULT __stdcall rd_d3d_create_device(rd_d3d *o, const GUID *cls, rd_surface *target, rd_device **out) {
    (void)o; (void)cls;
    *out = NULL;
    if (!rd_is_surface(target) || target->kind != RK_TARGET) return DDERR_INVALIDPARAMS;
    rd_device *d = calloc(1, sizeof *d);
    if (!d) return DDERR_OUTOFMEMORY;
    d->vt = g_rd_vt[RDI_DEV];
    d->refs = 1;
    rd_sf_addref(target);
    d->target = target;
    d->viewport.dwWidth = target->desc.dwWidth;
    d->viewport.dwHeight = target->desc.dwHeight;
    d->viewport.dvMaxZ = 1;
    rd_device_defaults(d);
    RD_LOCK();
    d->next = g_rd_devs, g_rd_devs = d;
    RD_UNLOCK();
    *out = d;
    return D3D_OK;
}
internal HRESULT __stdcall rd_d3d_create_vb(rd_d3d *o, D3DVERTEXBUFFERDESC *desc, rd_vb **out, DWORD flags) {
    (void)o; (void)flags;
    *out = NULL;
    rd_vb *b = calloc(1, sizeof *b);
    if (!b) return DDERR_OUTOFMEMORY;
    b->vt = g_rd_vt[RDI_VB];
    b->refs = 1;
    b->caps = desc->dwCaps; b->fvf = desc->dwFVF; b->n = desc->dwNumVertices;
    b->stride = rd_fvf_stride(desc->dwFVF);
    b->room = b->n > RD_VB_ROOM ? b->n : RD_VB_ROOM;
    b->mem = calloc(b->room, b->stride ? b->stride : 4);
    if (!b->mem) { free(b); return DDERR_OUTOFMEMORY; }
    *out = b;
    return D3D_OK;
}
internal HRESULT __stdcall rd_d3d_enum_z(rd_d3d *o, const GUID *cls, HRESULT (CALLBACK *cb)(DDPIXELFORMAT *, void *), void *ctx) {
    (void)o; (void)cls;
    static const int f[] = { RF_Z16, RF_Z24, RF_Z32 };
    for (int i = 0; i < 3; i++) {
        DDPIXELFORMAT pf;
        rf_pixel_format(f[i], &pf);
        if (cb(&pf, ctx) == D3DENUMRET_CANCEL) break;
    }
    return D3D_OK;
}
internal HRESULT __stdcall rd_d3d_evict(rd_d3d *o) { (void)o; return D3D_OK; }

internal void rd3_vtables(void) {
    void **v = g_rd_vt[RDI_D3D];
    v[0] = (void *)rd_d3d_qi; v[1] = (void *)rd_d3d_addref; v[2] = (void *)rd_d3d_release; v[3] = (void *)rd_d3d_enum_devices;
    v[4] = (void *)rd_d3d_create_device; v[5] = (void *)rd_d3d_create_vb; v[6] = (void *)rd_d3d_enum_z; v[7] = (void *)rd_d3d_evict;
    v = g_rd_vt[RDI_DEV];
    v[0] = (void *)rd_dev_qi; v[1] = (void *)rd_dev_addref; v[2] = (void *)rd_dev_release; v[3] = (void *)rd_dev_get_caps;
    v[4] = (void *)rd_dev_enum_tex; v[5] = (void *)rd_dev_begin; v[6] = (void *)rd_dev_end; v[7] = (void *)rd_dev_get_direct3d;
    v[8] = (void *)rd_dev_set_target; v[9] = (void *)rd_dev_get_target; v[10] = (void *)rd_dev_clear;
    v[11] = (void *)rd_dev_set_transform; v[12] = (void *)rd_dev_get_transform; v[13] = (void *)rd_dev_set_viewport;
    v[15] = (void *)rd_dev_get_viewport; v[16] = (void *)rd_dev_set_material; v[17] = (void *)rd_dev_get_material;
    v[18] = (void *)rd_dev_set_light; v[19] = (void *)rd_dev_get_light; v[20] = (void *)rd_dev_set_rs; v[21] = (void *)rd_dev_get_rs;
    v[25] = (void *)rd_dev_draw_prim; v[31] = (void *)rd_dev_draw_vb; v[32] = (void *)rd_dev_draw_indexed_vb; v[34] = (void *)rd_dev_get_texture;
    v[35] = (void *)rd_dev_set_texture; v[36] = (void *)rd_dev_get_tss; v[37] = (void *)rd_dev_set_tss;
    v[38] = (void *)rd_dev_validate; v[44] = (void *)rd_dev_light_enable; v[45] = (void *)rd_dev_get_light_enable;
    v = g_rd_vt[RDI_VB];
    v[0] = (void *)rd_vb_qi; v[1] = (void *)rd_vb_addref; v[2] = (void *)rd_vb_release; v[3] = (void *)rd_vb_lock;
    v[4] = (void *)rd_vb_unlock; v[6] = (void *)rd_vb_get_desc; v[7] = (void *)rd_vb_optimize;
}
#endif
