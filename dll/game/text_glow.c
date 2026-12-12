// TEXT GLOW: a text of the interface drawn with a soft glow under it (the player 2026-12-12: "a slight glow ...
// whitish blurred text underneath", for the diplomacy screen's player names, that even the darker colours read
// well). The mod's screens mark their texts here (a GEText: a label's ui_label_get_text), the text drawing reads it
// (engine/display_text.c: where the text goes as textures - the game's own image in a window - the text is drawn
// faintly several times around itself before it is drawn, the faint copies adding up to a blur; GDI's text, as
// headless games and the menus draw it, has none). Set on the interface's thread, read on the drawing's: an entry's
// text is written last and cleared first, a colour read half old for a frame is harmless.
#define TEXT_GLOWS 32
struct text_glow {
    void *volatile text;   // the GEText, NULL a free entry
    float rgb[3];          // the glow's colour
    float radius;          // how far it reaches, in the text's own coordinates (the window's pixels)
    float alpha;           // each faint copy's opacity
};
internal struct text_glow g_text_glow[TEXT_GLOWS];

// text glows (radius > 0) or no longer (radius 0); 0: no room
internal int text_glow_set(void *text, const float *rgb, float radius, float alpha) {
    if (!text) return 0;
    int i = 0, free_at = -1;
    for (; i < TEXT_GLOWS && g_text_glow[i].text != text; i++)
        if (free_at < 0 && !g_text_glow[i].text) free_at = i;
    if (i == TEXT_GLOWS) {
        if (radius <= 0) return 1;
        if (free_at < 0) return 0;
        i = free_at;
    }
    struct text_glow *g = &g_text_glow[i];
    if (radius <= 0) { g->text = NULL; return 1; }
    for (int c = 0; c < 3; c++) g->rgb[c] = rgb[c];
    g->radius = radius, g->alpha = alpha;
    g->text = text;
    return 1;
}
// its glow (a copy: the entry may change meanwhile), 0 none
internal int text_glow_of(const void *text, struct text_glow *out) {
    if (!text) return 0;
    for (int i = 0; i < TEXT_GLOWS; i++)
        if (g_text_glow[i].text == text) {
            *out = g_text_glow[i];
            return out->text == text && out->radius > 0;
        }
    return 0;
}
