// FLOOR AND CEIL WITHOUT THE LIBRARY: its floorf and ceilf (the target has SSE2, not SSE4.1's roundss) switch the x87's
// rounding mode there and back with two fldcw at each call - a fully zoomed-out paused frame of 3000 units spent 19 %
// of the render thread in them (the shadows' rows widened toward the sun, render_shadows.c shr_hook_rows: ~10^5 calls a
// frame). Here by the conversion toward zero, one step down (up) when that passed x; the same results to the bit -
// the sign of a zero too (floorf(-0.0) and ceilf(-0.5) are -0), whole numbers past 2^23, infinities and NaN as given.
internal inline float floor_exact(float x) {
    if (!(fabsf(x) < 8388608.0f)) return x;
    float t = (float)(int32_t)x;
    if (t > x) t -= 1.0f;
    return t == 0.0f ? copysignf(0.0f, x) : t;
}
internal inline float ceil_exact(float x) {
    if (!(fabsf(x) < 8388608.0f)) return x;
    float t = (float)(int32_t)x;
    if (t < x) t += 1.0f;
    return t == 0.0f ? copysignf(0.0f, x) : t;
}
#define floorf(x) floor_exact(x)
#define ceilf(x) ceil_exact(x)

// COMMON SMALL TOOLS (scripts/build/dup_check.py: one of each)
// a union-find's root of a (up[] its parents), the path halved on the way
internal int uf_find(int *up, int a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; }
// the largest difference of n floats a[] from b[], relative to b where b is above 1
internal float floats_off(const float *a, const float *b, int n) {
    float w = 0.0f;
    for (int i = 0; i < n; i++) w = fmaxf(w, fabsf(a[i] - b[i]) / fmaxf(1.0f, fabsf(b[i])));
    return w;
}
// the performance counter's ticks (QueryPerformanceFrequency a second)
internal LONGLONG qpc_ticks(void) { LARGE_INTEGER t; os_perf_count(&t); return t.QuadPart; }
// x held to 0..1
internal inline float clamp01(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }

// log2 with the same bits on every PC (lockstep multiplayer: every PC must decide alike) - no library call, whose
// result can differ by a bit between CPUs
internal float det_log2f(float x) {
    if (!(x > 0)) return -1000.0f;
    union { float f; uint32_t u; } b = { x };
    int e = (int)((b.u >> 23) & 0xFF) - 127;
    b.u = (b.u & 0x007FFFFF) | 0x3F800000;
    float t = (b.f - 1.0f) / (b.f + 1.0f), t2 = t * t;
    return (float)e + 2.0f * t * (1.0f + t2 * (1.0f / 3 + t2 * (1.0f / 5 + t2 * (1.0f / 7)))) * 1.44269504f;
}
// a chance of p within `whole`, asked every `step` (the same unit): the chance of each time, 1 - (1 - p)^(step / whole).
// Plain arithmetic, the same bits on every PC: ln(1 - p) = -2 atanh(p / (2 - p)) and e^x by their series
internal double det_chance_step(double p, double step, double whole) {
    if (!(p > 0)) return 0;
    if (p >= 1) return 1;
    double t = p / (2 - p), t2 = t * t, term = t, x = 0;
    for (int k = 1; k < 4000 && term > 1e-18; k += 2) { x += term / k; term *= t2; }
    x *= 2 * step / whole;   // what is left over: e^-x
    double q = 1, e = 1;
    for (int k = 1; k < 200 && q > 1e-18; k++) { q *= x / k; e += q; }
    return 1 - 1 / e;
}

// COLOURS BY HUE, SATURATION AND VALUE (the colour pickers: the terrain colour screen, screens/terrain_colour.c, and
// ageofai_config.exe's, ui/color_picker.c). Hue 0 .. 1 round, saturation and value 0 .. 1
internal void hsv_to_rgb(float h, float s, float v, uint8_t out[3]) {
    float f = h * 6.0f;
    int i = (int)f;
    f -= (float)i;
    float p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    const float c[6][3] = { { v, t, p }, { q, v, p }, { p, v, t }, { p, q, v }, { t, p, v }, { v, p, q } };
    for (int j = 0; j < 3; j++) out[j] = (uint8_t)(c[i % 6][j] * 255.0f + 0.5f);
}
// a colour's place by hue, saturation and value: a grey keeps the hue it had, black its saturation too (a picker's
// marks stay where they were)
internal void rgb_to_hsv(const uint8_t c[3], float *hue, float *sat, float *val) {
    float r = c[0] / 255.0f, g = c[1] / 255.0f, b = c[2] / 255.0f;
    float top = r > g ? (r > b ? r : b) : (g > b ? g : b), low = r < g ? (r < b ? r : b) : (g < b ? g : b), d = top - low;
    *val = top;
    if (top > 0) *sat = d / top;
    if (d <= 0) return;
    float h = top == r ? (g - b) / d : top == g ? 2 + (b - r) / d : 4 + (r - g) / d;
    *hue = (h < 0 ? h + 6 : h) / 6;
}
// a colour's number as typed into a picker's field -> 1, *out: 0 .. 255, or (hex) six hex digits of either case after
// an optional #; spaces round it count for nothing
internal int color_number_parse(const char *t, int hex, unsigned *out) {
    while (*t == ' ') t++;
    if (hex && *t == '#') t++;
    unsigned v = 0, n = 0;
    for (; *t && *t != ' '; t++, n++) {
        unsigned x = *t >= '0' && *t <= '9' ? (unsigned)(*t - '0') : hex && (*t | 32) >= 'a' && (*t | 32) <= 'f' ? (unsigned)((*t | 32) - 'a' + 10) : 16;
        if (x == 16) return 0;
        v = v * (hex ? 16 : 10) + x;
        if (!hex && v > 255) return 0;
    }
    while (*t == ' ') t++;
    if (*t || (hex ? n != 6 : !n)) return 0;
    *out = v;
    return 1;
}
