// THE CLIFFS' ROCK AND FROST ([display] cliff_rock; the player 2026-12-19: "generate "procuderal" cliffs based on the
// games own look, getting a saturation map for color, a brightness map, a overlay to apply for frost. and than a thried
// biome value for rock type"). All six of the game's cliff textures are one picture: Cliff_2 is Cliff_1 turned by 90
// degrees, Cliff_11 and _12 ("CliffRock") the same in other colours, the Cliffwinters the same in other colours with ice
// painted on. Its colour goes by its brightness but for a rest of 5 of 255: a ramp of three colours, dark to light. So
// on a map with a climate (ground_climate.c) the cliffs, whichever of the six a tile has, are drawn from Cliff_1's
// picture (or _2's): its brightness through the colours of the rock of the place - mixed between the grid's points, the
// place read shifted by noise, so that no border runs along the grid -, what its colour differs from its own ramp put back
// on (a share of it by the rock), and frost over it by the temperature there at the pixel's own height: first where the
// game's own winter cliffs have their ice, then on the bright faces and the ledges round it (the picture's alpha: the
// order its texels freeze in). A map without a climate draws the game's textures as they are.
// Nothing of the game's is shipped: the pictures are read from the player's data.ssa at the first frame that needs them,
// and a texture of the ground is known for one of the cliffs' pieces by its pixels.
#define RK_SIDE 256
#define RK_LEVELS 9
#define RK_SLICES 13   // a point of the map: the climate, then its three layers of rock in 4 each (rk_grid)
// a rock: its colour at the picture's middle brightness, its contrast (1: the game's own, by its brightness), how much of
// the picture's own colours, a second tone it has in patches (its colour times that; 1, 1, 1 none), how much thin bands along its
// height lighten and darken it (the rocks laid down by water and wind; none in those out of the earth's fire). The ramp from dark to
// light is the game's: Cliff_1's goes from its middle as far into the light as into the dark (rk_ramp) - rocks with lights
// of their own, half as far, looked flat (the player 2026-12-19: "some cliffs like the light sandstone lost some
// constrast/color variation, making the look flater than the games own")
internal const struct { const char *name; float mid[3], contrast, hue, tone[3], bands; } k_rock[GC_ROCKS] = {
    [GC_OWN]       = { "own",       { 196, 146, 96 },  1,     1,    { 1, 1, 1 }, 0.08f },     // Cliff_1 as it is (with its bands)
    [GC_ROCKY]     = { "rocky",     { 164, 108, 85 },  1.2f,  1.2f, { 1.05f, 0.95f, 0.88f }, 0.05f },   // as Cliff_11 with its colour type
    [GC_SANDSTONE] = { "sandstone", { 198, 154, 106 }, 1,     1.4f, { 0.98f, 0.85f, 0.75f }, 0.12f },
    [GC_RED]       = { "red",       { 170, 98, 72 },   1.25f, 1.4f, { 1.06f, 1.12f, 1.02f }, 0.12f },
    [GC_GRANITE]   = { "granite",   { 140, 136, 132 }, 1.2f,  1.4f, { 1.03f, 0.95f, 0.87f }, 0 },
    [GC_BASALT]    = { "basalt",    { 84, 79, 79 },    1.35f, 1.3f, { 1.28f, 1.02f, 0.82f }, 0 },
    [GC_LIMESTONE] = { "limestone", { 190, 172, 138 }, 1.05f, 1.6f, { 0.97f, 0.88f, 0.74f }, 0.1f },
    [GC_SLATE]     = { "slate",     { 104, 114, 124 }, 1.35f, 1.4f, { 1.08f, 0.94f, 0.88f }, 0.08f },
    [GC_MOON]      = { "moon",      { 150, 150, 152 }, 1,     0.2f, { 0.90f, 0.90f, 0.93f }, 0 },
};
// a rock's colours (of 1) at the picture's darkest, middle and brightest - under 0 and over 1 lie beyond what the picture
// reaches; returns its contrast in Cliff_1's
internal float rk_ramp(int r, float dark[3], float mid[3], float light[3]) {
    static const float down[3] = { 139, 123, 104 }, up[3] = { 112, 128, 121 };   // Cliff_1's, from its middle, fitted
    const float *m = k_rock[r].mid;
    float k = k_rock[r].contrast * (m[0] * 0.299f + m[1] * 0.587f + m[2] * 0.114f) / 155.2f;
    for (int c = 0; c < 3; c++) { dark[c] = (m[c] - down[c] * k) / 255; mid[c] = m[c] / 255; light[c] = (m[c] + up[c] * k) / 255; }
    return k;
}
internal struct {
    int force, fail, rock;         // the pipe's on / off (-1: the setting); no pictures (the game's cliffs then); the pipe's one rock for all (-1: the map's)
    float frost;                   // the pipe's one frost for all (< 0: the climate's)
    float weather, temp, wet;      // the pipe's: how strong the climate is on the rock (1), one temperature and moisture for all (wet < 0: the map's)
    int pictures;                  // read
    uint8_t sig[24][8][8][3];      // a piece's colours in 8 x 8: Cliff_1's four, _2's, Cliffwinter_1's, _2's, Cliff_11's, _12's
    uint8_t known[24];
    ID3D11Texture2D *pic, *grid;
    ID3D11ShaderResourceView *pic_srv, *grid_srv;   // Cliff_1's and _2's pictures, their alpha the order they freeze in, then the ice of each; the map's points, RK_SLICES slices
    void *samp;
    int form, draw;                // the pipe's: how a set it shows lies (gc_form), its draw 0 .. 7
    LONG ver;                      // the climate (g_gc_ver) the grid's texture is of, and what the pipe set for it then
    int was_rock;
    float was_temp, was_wet;
    int side, step;
} g_rk = { .force = -1, .rock = -1, .frost = -1, .weather = 1, .wet = -1, .ver = -1, .was_rock = -1 };
internal int rk_on(void) { return !g_rk.fail && g_gc.side && (g_rk.force < 0 ? g_set.cliff_rock : g_rk.force); }

// the colours of a w x h picture in 8 x 8 means
internal void rk_sig(uint8_t o[8][8][3], const uint32_t *px, int w, int h) {
    for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) {
        uint32_t s[3] = { 0, 0, 0 }, n = 0;
        for (int y = j * h / 8; y < (j + 1) * h / 8; y++) for (int x = i * w / 8; x < (i + 1) * w / 8; x++, n++) {
            uint32_t c = px[y * w + x];
            s[0] += c >> 16 & 255; s[1] += c >> 8 & 255; s[2] += c & 255;
        }
        for (int k = 0; k < 3; k++) o[j][i][k] = (uint8_t)(n ? s[k] / n : 0);
    }
}
// which of the cliffs' 24 pieces a texture is (RK's order), -1 none: its colours within 6 of the piece's on the mean (two
// pieces of one picture are 10 and more apart, the surfaces 16-bit ones)
internal int rk_piece(rd_surface *t) {
    if (t->top) t = t->top;
    uint8_t *m = rd_mem(t);
    int w = (int)t->desc.dwWidth, h = (int)t->desc.dwHeight, best = -1, least = 6 * 8 * 8 * 3;
    uint32_t *px = m && w >= 8 && h >= 8 ? malloc((size_t)w * h * 4) : NULL;
    if (!px) return -1;
    for (int y = 0; y < h; y++) rf_to_bgra(t->fmt, m + (size_t)y * t->desc.lPitch, px + (size_t)y * w, w, 0, 0);
    uint8_t s[8][8][3];
    rk_sig(s, px, w, h);
    free(px);
    for (int p = 0; p < 24; p++) {
        int d = 0;
        for (int i = 0; i < 8 * 8 * 3; i++) d += abs((int)(&s[0][0][0])[i] - (int)(&g_rk.sig[p][0][0][0])[i]);
        if (g_rk.known[p] && d < least) { least = d; best = p; }
    }
    return best;
}
// a material's mark for the shader: 0 no cliff's piece, else 1 + its quarter of the picture (bit 0 the right half, bit 1 the
// lower: the pieces lie 3 4 over 1 2), + 4 of the second picture, + 8 a CliffRock's (its own colour type left out)
internal float rk_mark(rd_surface *t) {
    int p = rk_piece(t);
    return p < 0 ? 0 : (float)(1 + (p & 1) + (p & 2 ? 0 : 2) + (p >> 2 & 1) * 4 + (p >= 16) * 8);
}
internal float rk_bright(uint32_t c) { return (float)((c >> 16 & 255) * 77 + (c >> 8 & 255) * 150 + (c & 255) * 29) / 65280.0f; }
internal int rk_rank_order(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return (x > y) - (x < y); }
// the order a picture's texels freeze in, 0 last .. 255 first, spread evenly: at a frost of f the share f of it is frozen.
// wt: its winter twin (NULL: none) - the rock there is the picture's in other colours (the matrix, fitted), what isn't is ice
// The twin itself then becomes its ice alone: the glassy teal pools and the white icicles as painted, the alpha their shape
// (the colours times it), nothing where its rock is (the player 2026-12-19, of one colour for all frost: "the frost lost
// it bluish color variation")
internal void rk_order(uint32_t *pic, uint32_t *wt) {
    static const float win[4][3] = { { 0.7111f, 0.7184f, 0.7150f }, { 0.0423f, -0.0175f, -0.0379f }, { 0.7471f, 0.7056f, 0.6851f }, { -66.5f, -45.4f, -35.0f } };
    int n = RK_SIDE * RK_SIDE;
    float *ice = calloc((size_t)n, sizeof *ice), *wide = malloc((size_t)n * sizeof *wide), *f = malloc((size_t)n * sizeof *f), *t = malloc((size_t)n * sizeof *t);
    if (ice && wide && f && t) {
        for (int i = 0; wt && i < n; i++) {
            float c[3] = { (float)(pic[i] >> 16 & 255), (float)(pic[i] >> 8 & 255), (float)(pic[i] & 255) }, e = 0;
            for (int k = 0; k < 3; k++) {
                float rock = c[0] * win[0][k] + c[1] * win[1][k] + c[2] * win[2][k] + win[3][k];
                e = fmaxf(e, fabsf((float)(wt[i] >> (16 - 8 * k) & 255) - fmaxf(0, rock)));
            }
            ice[i] = fminf(1, fmaxf(0, e - 4) / 40);
            f[i] = e > 10;
            wide[i] = fminf(1, fmaxf(0, e - 25) / 35);
        }
        if (wt) rgb_box(f, t, RK_SIDE, RK_SIDE, 2);   // (a pool is whole: in it many a texel is by chance the rock's colour)
        for (int i = 0; wt && i < n; i++) {
            float a = fminf(1, fmaxf(0, f[i] - 0.3f) / 0.3f);
            a = fmaxf(a, wide[i]);
            wt[i] = (uint32_t)(a * 255 + 0.5f) << 24 | (uint32_t)((float)(wt[i] >> 16 & 255) * a + 0.5f) << 16 | (uint32_t)((float)(wt[i] >> 8 & 255) * a + 0.5f) << 8
                    | (uint32_t)((float)(wt[i] & 255) * a + 0.5f);
        }
        memcpy(wide, ice, (size_t)n * sizeof *wide);
        rgb_box(wide, t, RK_SIDE, RK_SIDE, 8);
        rgb_box(wide, t, RK_SIDE, RK_SIDE, 8);
        rgb_box(ice, t, RK_SIDE, RK_SIDE, 1);
        for (int i = 0; i < n; i++) f[i] = rk_bright(pic[i]);
        rgb_box(f, t, RK_SIDE, RK_SIDE, 2);   // (the faces by the mean round a texel, its own brightness as their grain)
        for (int i = 0; i < n; i++) f[i] = f[i] * 1.3f + rk_bright(pic[i]) * 1.5f + wide[i] * 1.2f + ice[i] * 1.5f;
        memcpy(t, f, (size_t)n * sizeof *t);
        qsort(t, (size_t)n, sizeof *t, rk_rank_order);
        for (int i = 0; i < n; i++) {
            int lo = 0, hi = n;
            while (lo < hi) { int m = (lo + hi) / 2; if (t[m] < f[i]) lo = m + 1; else hi = m; }
            pic[i] = (pic[i] & 0xFFFFFF) | (uint32_t)(lo * 255 / n) << 24;
        }
    }
    free(ice); free(wide); free(f); free(t);
}
// the pictures read, the freezing order made, both and their ice with their mip levels into a texture of four slices; 0: they can't be
internal int rk_pictures(void) {
    if (g_rk.pictures || g_rk.fail) return g_rk.pictures;
    static const char *const set[6] = { "cliff_1", "cliff_2", "cliffwinter_1", "cliffwinter_2", "cliff_11", "cliff_12" };
    LONGLONG t0 = qpc_ticks();
    char dir[3][MAX_PATH];
    int dirs = game_data_dirs(dir), got[4] = { 0, 0, 0, 0 };
    uint32_t *pic[4];
    for (int k = 0; k < 4; k++) pic[k] = calloc((size_t)RK_SIDE * RK_SIDE * 2, 4);   // (with room for the levels)
    for (int d = 0; d < dirs && pic[0] && pic[1] && pic[2] && pic[3]; d++) {
        if (art_open(dir[d]))
            for (int p = 0; p < 24; p++) {
                char file[32];
                int w, h, k = p / 4;
                if (g_rk.known[p]) continue;
                snprintf(file, sizeof file, "%s_%d", set[k], p % 4 + 1);
                uint32_t *px = art_texture(file, &w, &h);
                if (!px) continue;
                rk_sig(g_rk.sig[p], px, w, h);
                g_rk.known[p] = 1;
                if (k < 4 && w == RK_SIDE / 2 && h == RK_SIDE / 2) {
                    for (int y = 0; y < h; y++) memcpy(pic[k] + (size_t)(y + (p & 2 ? 0 : h)) * RK_SIDE + (p & 1 ? w : 0), px + (size_t)y * w, (size_t)w * 4);
                    got[k]++;
                }
                free(px);
            }
        art_close();
    }
    D3D11_TEXTURE2D_DESC td = { RK_SIDE, RK_SIDE, RK_LEVELS, 4, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    int ok = got[0] == 4 && got[1] == 4 && SUCCEEDED(ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &g_rk.pic))
             && SUCCEEDED(ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)g_rk.pic, NULL, &g_rk.pic_srv));
    for (int k = 0; ok && k < 4; k++) {
        if (k < 2) rk_order(pic[k], got[k + 2] == 4 ? pic[k + 2] : NULL);
        else if (got[k] < 4) memset(pic[k], 0, (size_t)RK_SIDE * RK_SIDE * 4);   // (no winter twin: no ice of its own)
        uint32_t *p = pic[k];
        for (int lv = 0, mw = RK_SIDE; lv < RK_LEVELS; lv++, mw /= 2) {
            ID3D11DeviceContext_UpdateSubresource(g_d3d.ctx, (ID3D11Resource *)g_rk.pic, (UINT)(k * RK_LEVELS + lv), NULL, p, (UINT)mw * 4, 0);
            uint32_t *q = p + (size_t)mw * mw;
            for (int y = 0; y < mw / 2; y++) for (int x = 0; x < mw / 2; x++) {
                uint32_t c = 0, a[4] = { p[2 * y * mw + 2 * x], p[2 * y * mw + 2 * x + 1], p[(2 * y + 1) * mw + 2 * x], p[(2 * y + 1) * mw + 2 * x + 1] };
                for (int s = 0; s < 32; s += 8) c |= ((a[0] >> s & 255) + (a[1] >> s & 255) + (a[2] >> s & 255) + (a[3] >> s & 255) + 2) / 4 << s;
                q[y * (mw / 2) + x] = c;
            }
            p = q;
        }
    }
    for (int k = 0; k < 4; k++) free(pic[k]);
    g_rk.pictures = ok;
    g_rk.fail = !ok;
    log_locked("# cliffs' rock: the pictures %s (%d, %d, winter's %d, %d of 4 pieces) in %.1f ms\n", ok ? "made" : "NOT made - the game's cliffs", got[0], got[1], got[2], got[3],
               (double)(qpc_ticks() - t0) / (double)rd_qpc_ms(1));
    return ok;
}
// the map's points for the shader when they changed, a slice each: temperature, moisture (-1 on a moon: no weather on its rock), how far its
// layers are shifted, what lies over the third (gc_over); then for each layer from the lowest on the dark colour and the share of the picture's colours, the
// middle one and the bands' strength, the light one, the second tone
internal int rk_grid(void) {
    if (g_rk.grid && g_rk.ver == g_gc_ver && g_rk.was_rock == g_rk.rock && g_rk.was_temp == g_rk.temp && g_rk.was_wet == g_rk.wet) return 1;
    float *o = malloc((size_t)GC_SIDE * GC_SIDE * RK_SLICES * 4 * sizeof *o);
    if (!o) return 0;
    os_lock_enter(&g_lock);
    int side = g_gc.side, k = side * side;
    g_rk.ver = g_gc_ver;
    g_rk.was_rock = g_rk.rock;
    g_rk.was_temp = g_rk.temp; g_rk.was_wet = g_rk.wet;
    g_rk.side = side;
    g_rk.step = g_gc.step;
    for (int i = 0; i < k; i++) {
        int v = g_rk.rock >= 0 ? g_rk.rock : g_gc.rock[i];
        float *p = o + i * 4;
        p[0] = g_rk.wet >= 0 ? g_rk.temp : (float)g_gc.temp[i] / GC_TEMP;
        int moon = v == GC_MOON;   // (the points beside a moon's too: between the two the moon's rim would be a hot dry land's)
        for (int y = i / side - 1; y <= i / side + 1; y++) for (int x = i % side - 1; x <= i % side + 1; x++) moon |= x >= 0 && y >= 0 && x < side && y < side && g_gc.rock[y * side + x] == GC_MOON;
        p[1] = moon ? -1 : g_rk.wet >= 0 ? g_rk.wet : (float)g_gc.wet[i] / 255;
        p[2] = v < GC_SET0 ? 0 : (float)((v - GC_SET0) % 8) * GC_SHIFT; p[3] = (float)gc_over(v);
        for (int l = 0; l < 3; l++) {
            int r = gc_layer(v, l);
            float *d = p + k * 4 * (1 + 4 * l), *m = d + k * 4, *h = m + k * 4, *t = h + k * 4;
            d[3] = k_rock[r].hue * rk_ramp(r, d, m, h);
            m[3] = k_rock[r].bands;
            memcpy(t, k_rock[r].tone, sizeof k_rock[r].tone);
            h[3] = t[3] = 0;
        }
    }
    os_lock_leave(&g_lock);
    D3D_RELEASE(g_rk.grid_srv);
    D3D_RELEASE(g_rk.grid);
    D3D11_TEXTURE2D_DESC td = { (UINT)side, (UINT)side, 1, RK_SLICES, DXGI_FORMAT_R32G32B32A32_FLOAT, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
    int ok = side && SUCCEEDED(ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &g_rk.grid))
             && SUCCEEDED(ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)g_rk.grid, NULL, &g_rk.grid_srv));
    for (int s = 0; ok && s < RK_SLICES; s++) ID3D11DeviceContext_UpdateSubresource(g_d3d.ctx, (ID3D11Resource *)g_rk.grid, (UINT)s, NULL, o + s * k * 4, (UINT)side * 16, 0);
    free(o);
    if (!ok && side) { g_rk.fail = 1; log_locked("# cliffs' rock: the map's points could not be made: the game's cliffs\n"); }
    return ok;
}
internal void *rd3_sampler_of(const DWORD *ts, int clamp);
// the shader's constants (gck: render_3d.c): on and the marks' place in the materials' table, a tile's share of the grid, the
// height step's inverse; the pipe's frost, the weather's strength; the picture's own ramp. 0: the game's cliffs this frame
internal int rk_consts(float *o) {
    memset(o, 0, 20 * sizeof *o);
    if (!rk_on() || !rk_pictures() || !rk_grid()) return 0;
    DWORD ts[32] = { 0 };
    ts[D3DTSS_ADDRESSU] = ts[D3DTSS_ADDRESSV] = D3DTADDRESS_WRAP;
    ts[D3DTSS_MAGFILTER] = D3DTFG_LINEAR; ts[D3DTSS_MINFILTER] = D3DTFN_LINEAR; ts[D3DTSS_MIPFILTER] = D3DTFP_LINEAR;
    g_rk.samp = rd3_sampler_of(ts, 0);
    float step = map_get_height_step(g_rg.map);
    o[0] = RG_MATERIALS; o[1] = 1.0f / (float)g_rk.step; o[2] = step > 0 ? 1 / step : 1; o[3] = (float)g_rk.side;
    o[4] = g_rk.frost; o[5] = g_rk.weather;
    rk_ramp(GC_OWN, o + 8, o + 12, o + 16);
    return 1;
}
// the pipe: picture rock [on | off | map | <a rock's or a set's name>], picture layers <form><draw>, picture frost [map | <0..1>],
// picture weather [map | <temperature>,<moisture> for all | <strength>]
internal int rk_pipe(char *out, const char *mode, const char *arg) {
    if (!strcmp(mode, "frost")) {
        float e = (float)atof(arg);
        if (arg[0] && strcmp(arg, "map") && (e < 0 || e > 1)) { REPLY("error: usage: picture frost map | <0..1>\n"); return 1; }
        if (arg[0]) g_rk.frost = strcmp(arg, "map") ? e : -1;
    } else if (!strcmp(mode, "weather")) {
        const char *c = strchr(arg, ',');
        float a = (float)atof(arg), w = c ? (float)atof(c + 1) : -1;
        if (arg[0] && strcmp(arg, "map") && (c ? a < -2 || a > 2 || w < 0 || w > 1 : a < 0 || a > 2)) { REPLY("error: usage: picture weather map | <temperature -2..2>,<moisture 0..1> | <strength 0..2>\n"); return 1; }
        if (!strcmp(arg, "map")) { g_rk.weather = 1; g_rk.wet = -1; }
        else if (c) { g_rk.temp = a; g_rk.wet = w; }
        else if (arg[0]) g_rk.weather = a;
    } else if (!strcmp(mode, "rock")) {
        int k = 0;
        while (k < GC_ROCKS && strcmp(arg, k_rock[k].name)) k++;
        for (int s = 0; k == GC_ROCKS && s < GC_SETS; s++) if (!strcmp(arg, k_gc_set[s].name)) k = GC_SET0 + 8 * (g_rk.form * GC_SETS + s) + g_rk.draw;
        if (k != GC_ROCKS) g_rk.rock = k;
        else if (!strcmp(arg, "map")) g_rk.rock = -1;
        else if (!strcmp(arg, "on") || !strcmp(arg, "off")) g_rk.force = arg[1] == 'n';
        else if (arg[0]) {
            REPLY("error: usage: picture rock on | off | map");
            for (k = 0; k < GC_ROCKS; k++) REPLY(" | %s", k_rock[k].name);
            for (k = 0; k < GC_SETS; k++) REPLY(" | %s", k_gc_set[k].name);
            REPLY("\n");
            return 1;
        }
    } else if (!strcmp(mode, "layers")) {   // for the next picture rock <a set>
        int f = arg[0] - '0', d = arg[0] ? arg[1] - '0' : -1;
        if (f < 0 || f >= GC_FORMS || d < 0 || d > 7) { REPLY("error: usage: picture layers <0 layered | 1 plain | 2 partly><draw 0..7>, as 23\n"); return 1; }
        g_rk.form = f; g_rk.draw = d;
    } else return 0;
    int marks = 0;
    for (int m = 0; m < g_rg.nmat; m++) marks += g_rg.inv_n[RG_MATERIALS + m] > 0;
    REPLY("the cliffs' rock %s: the map %s, %d of its %d textures cliffs'; rock %s, frost ", rk_on() ? "on" : "off", g_gc.side ? "has a climate" : "has no climate", marks, g_rg.nmat,
          g_rk.rock < 0 ? "the map's" : g_rk.rock < GC_SET0 ? k_rock[g_rk.rock].name : k_gc_set[(g_rk.rock - GC_SET0) / 8 % GC_SETS].name);
    if (g_rk.frost < 0) REPLY("by the climate");
    else REPLY("%.2f", (double)g_rk.frost);
    REPLY(", the weather on it at strength %.2f, ", (double)g_rk.weather);
    if (g_rk.wet < 0) REPLY("the map's climate\n");
    else REPLY("temperature %.2f and moisture %.2f for all\n", (double)g_rk.temp, (double)g_rk.wet);
    return 1;
}
