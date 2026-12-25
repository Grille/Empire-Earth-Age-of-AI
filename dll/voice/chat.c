// AI CHAT: the AI players write chat lines, for now as a debug channel (what the AI decides: attacks, epochs,
// defences, home guard, siege), later for taunts and comments. Included by eeaimod.c after settings.c.
//
// The game's own AI chat: EECPPlayerInteractionManager 0x484EB3 thiscall(pim, base string id, display ms) picks one
// of 10 string-table variants (base + 0..9, not the one used last for that base) and shows it through 0x484FD8:
//   12000 a wonder is threatened, 12100 / 12200 help for an ally's wonder / none to give, 12300 / 12330 / 12360 land /
//   air / naval help sent on an ally's flare, 12400 no help to send, 12500 a player declared war on the AI
//   ("Sie wollen ein Problem? Sie HABEN ein Problem!") - all from diplomacy, wonders and flares, nothing about the game.
// The chat line itself: 0x661E91 thiscall(ui = [0x91977C], const int colour[3] = player +0x438, UWideString *name =
//   player +0x24, UWideString *text, display ms, 0, ret 0x14) copies both strings into a 0x3C-byte message and posts
//   it (TSThread::Post 0x418) to the UI thread - so any thread may call it. The AI passes 15000 ms.
// UWideString (Low-Level Engine.dll, used through EE.exe's import table): ctor [0x8231A4], operator=(const char *)
//   [0x823224], dtor [0x823AEC]; the message keeps 0x14 bytes per string.
//
// ageofai.ini [general] ai_debug_chat = 0 off (default), 1 debug lines, 2 also the 5-minute status line; console: chat [level],
// say P text. Every line also goes to the log (# chat:). Per player at most one line per 4 s and per kind one per
// kind's cooldown, the rest is dropped (not queued: a late line would be wrong).

internal const uint32_t k_chat_cooldown[CHAT_KINDS] = { 0, 0, 30000, 60000, 60000, 60000, 60000, 30000, 60000, 0 };
internal int g_chat;
internal int chat_level(void) { return g_chat; }   // ageofai.ini [general] chat: 0 off, 1 debug lines, 2 the status too
internal int g_chat_ms = 15000;
internal uint32_t g_chat_last[PLAYER_SLOTS], g_chat_kind_last[PLAYER_SLOTS][CHAT_KINDS];
internal unsigned g_chat_lines[PLAYER_SLOTS], g_chat_dropped[PLAYER_SLOTS];

internal const char *const k_epoch_names[15] = { "Prehistoric", "Stone", "Copper", "Bronze", "Dark", "Middle",
    "Renaissance", "Imperial", "Industrial", "Atomic - WWI", "Atomic - WWII", "Atomic - Modern", "Digital", "Nano",
    "Space" };
internal const char *epoch_name(int e) { return e >= 0 && e < 15 ? k_epoch_names[e] : "?"; }


// THE TALK WITH EACH PLAYER (the diplomacy screen's chat, screens/diplomacy.c): what this PC's player saw of a player
// and wrote to it, by that player - its chat lines (the game's filter: those that reached him), an AI's lines to him
// and its lines to others he reads along, the game's line on its change of stance, a hint of the mod about a line he
// wrote to it (the language model off ...); his own lines in the log of each player they reached. The debug chat is
// left out. Kept whole for the game and in its saves (talk_save) - the last 64 lines until 2026-12-20 (the player: "yes,
// remove the limit and keep the whole talk"). Written by the simulation's thread and the language model's answers
// (llm_poll: the simulation's too), read by the UI's: each line is its own piece of memory and stays where it is, put
// in the chain when it is filled in; a new game's lines begin a new chain (g_talk_gen), the last one's are freed only
// at the start after it - whoever still reads them is done by then.
#define TALK_LEN 400   // a line's room where it is taken over: the game's chat line is shorter
enum { TALK_SYSTEM = 0xFF };   // a line's from: the mod's hint
struct talk_line { struct talk_line *volatile next; uint8_t from, to; char text[]; };   // to: the player spoken to (0: everyone)
internal struct talk_log { struct talk_line *volatile first, *volatile last; } g_talk_with[PLAYER_SLOTS], g_talk_old[PLAYER_SLOTS];
internal volatile LONG g_talk_gen;   // raised as all is begun anew: a line kept from before is of another chain
internal volatile LONG g_talk_seq;   // raised by every line: the screen reads again when it changed
internal int g_talk_alone;            // the player his last chat line reached alone (a hint about it goes there)
internal int g_talk_skip;            // set around a debug line: not part of the talk
internal int g_talk_whose;           // after a load: the player whose talk the save held, until looked at (talk_mine; 0: looked at)
internal void talk_mine(void);
internal void talk_add(int with, int from, int to, const char *text) {
    if (with < 1 || with > PLAYERS_MAX || !text || !*text) return;
    talk_mine();
    struct talk_log *t = &g_talk_with[with];
    size_t len = strnlen(text, TALK_LEN - 1);
    struct talk_line *l = malloc(sizeof *l + len + 1);
    if (!l) return;
    l->next = NULL, l->from = (uint8_t)from, l->to = (uint8_t)to;
    memcpy(l->text, text, len);
    l->text[len] = 0;
    os_barrier();
    if (t->last) t->last->next = l; else t->first = l;
    t->last = l;
    os_atomic_inc(&g_talk_seq);
}
// IN THE SAVES (the player 2026-12-20: "i just noticed, chat history isnt saved?"; persist.c's block "talk"): a format
// byte, the player of this PC, then each line {with, from, to, length (2), text}, a player's oldest first
#define TALK_FORMAT 1
internal uint8_t *talk_save(uint32_t *size) {
    const struct talk_line *last[PLAYER_SLOTS];   // as far as it goes now: a line may come meanwhile
    uint32_t cap = 2, o = 0;
    *size = 0;
    for (int with = 1; with <= PLAYERS_MAX; with++) {
        last[with] = g_talk_with[with].last;
        for (const struct talk_line *l = last[with] ? g_talk_with[with].first : NULL; l; l = l == last[with] ? NULL : l->next)
            cap += 5 + (uint32_t)strlen(l->text);
    }
    uint8_t *p = malloc(cap);
    if (!p) return NULL;
    p[o++] = TALK_FORMAT, p[o++] = (uint8_t)own_player();
    for (int with = 1; with <= PLAYERS_MAX; with++)
        for (const struct talk_line *l = last[with] ? g_talk_with[with].first : NULL; l; l = l == last[with] ? NULL : l->next) {
            uint32_t len = (uint32_t)strlen(l->text);
            p[o++] = (uint8_t)with, p[o++] = l->from, p[o++] = l->to, p[o++] = (uint8_t)(len & 255), p[o++] = (uint8_t)(len >> 8);
            memcpy(p + o, l->text, len);
            o += len;
        }
    *size = o;
    return p;
}
internal void talk_load(const uint8_t *p, uint32_t size) {   // (after talk_new_game emptied it; no players yet)
    int lines = 0;
    if (size < 2 || p[0] != TALK_FORMAT) { if (g_log) fprintf(g_log, "# talk: the save's is of another format - none restored\n"); return; }
    for (uint32_t o = 2; o + 5 <= size;) {
        int with = p[o], from = p[o + 1], to = p[o + 2];
        uint32_t len = (uint32_t)(p[o + 3] | p[o + 4] << 8);
        o += 5;
        if (o + len > size || len >= TALK_LEN) break;
        char t[TALK_LEN];
        memcpy(t, p + o, len);
        t[len] = 0;
        o += len;
        if ((from > PLAYERS_MAX && from != TALK_SYSTEM) || to > PLAYERS_MAX) continue;   // a player this build doesn't have
        talk_add(with, from, to, t);
        lines++;
    }
    g_talk_whose = p[1];
    if (g_log) fprintf(g_log, "# talk: %d lines restored (P%d's)\n", lines, p[1]);
}
internal void talk_note(int with, const char *text) { talk_add(with, TALK_SYSTEM, own_player(), text); }
internal void talk_new_game(void) {
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        struct talk_line *l = g_talk_old[i].first;
        g_talk_old[i] = g_talk_with[i];
        g_talk_with[i].first = g_talk_with[i].last = NULL;
        while (l) { struct talk_line *next = l->next; free(l); l = next; }
    }
    os_atomic_inc(&g_talk_gen);
    g_talk_alone = g_talk_whose = 0;
    os_atomic_inc(&g_talk_seq);
}
// a loaded game's talk is its player's: another at this PC now (a multiplayer save kept in the game's own file, another
// seat) begins with none. Asked by who reads it and before the first new line, once there is a player
internal void talk_mine(void) {
    int me = g_talk_whose ? own_player() : 0, whose = g_talk_whose;
    if (!me) return;
    g_talk_whose = 0;
    if (me == whose) return;
    talk_new_game();
    if (g_log) log_locked("# talk: the save's was P%d's, here plays P%d - begun anew\n", whose, me);
}
internal int chat_reaches(void *pm, void *pj);   // (llm.c: the game's chat filter)
// a chat line of player `from` (hook_ingame_chat, every PC): his own into the log of each player it reached, another's
// into its sender's if it reached him
internal void talk_chat(int from, const char *text) {
    int me = own_player(), n = 0, only = 0;
    ee_player *pf = player_at(from), *pm = player_at(me);
    if (!pf || !pm || !me) return;
    if (from != me) {
        if (chat_reaches(pf, pm)) talk_add(from, from, me, text);
        return;
    }
    for (int j = 1; j < nplayers(); j++) {
        ee_player *pj = player_at(j);
        if (j == me || !pj || !chat_reaches(pm, pj)) continue;
        talk_add(j, me, j, text);
        n++, only = j;
    }
    g_talk_alone = n == 1 ? only : 0;
}

// one chat line from player pl (name and colour from the player), shown for ms milliseconds
internal void chat_line(ee_player *pl, const char *text, int ms) {
    void *ui = game_get_ui();
    if (!pl || !ui || !*text) return;
    if (!g_talk_skip) talk_add(pslot(player_get_index(pl)), pslot(player_get_index(pl)), 0, text);
    __attribute__((aligned(8))) uint8_t s[GAME_STRING_ROOM];
    wstring_init(s);
    wstring_set(s, text);
    ui_show_line(ui, player_color_at(pl), player_name_at(pl), s, ms);
    wstring_free(s);
}

// A LINE FROM ONE PLAYER TO ANOTHER, "Chief Bran -> Princess Livia text", each name in its player's colour (the player
// 2026-12-03: "could a "chief bran -> pincess livia: message" be possible? with both bran and livas title colord in
// their color?"). The game's chat line (EEUICChatLine) draws its title as one text in one colour: the title is both
// names, and the line's draw_text draws it here in three pieces, each the whole text clipped to its part - the sender,
// the arrow (white), the one spoken to. A title is known by its text: the last few made are kept (written by the
// simulation, read by the thread that draws; a title's text goes in last). A line too long for the screen goes on in a
// second one without a title, as the game's.
#define CHAT_ARROW " -> "
internal struct chat_to { char title[128], to[64]; float from_rgb[3], to_rgb[3]; } g_chat_to[16];
internal volatile LONG g_chat_to_n;
internal void chat_line_to(ee_player *pl, ee_player *to, const char *text, int ms) {
    void *ui = game_get_ui();
    const char *a = pl ? player_get_name(pl) : NULL, *b = to ? player_get_name(to) : NULL;
    if (!a || !b || !*a || !*b || pl == to) { chat_line(pl, text, ms); return; }
    if (!ui || !*text) return;
    int ia = pslot(player_get_index(pl)), ib = pslot(player_get_index(to));
    talk_add(ia, ia, ib, text);
    if (ib != own_player()) talk_add(ib, ia, ib, text);
    char title[128];
    snprintf(title, sizeof title, "%.56s%s%.56s", a, CHAT_ARROW, b);
    struct chat_to *e = NULL;
    for (int i = 0; i < 16 && !e; i++) if (!strcmp(g_chat_to[i].title, title)) e = &g_chat_to[i];
    if (!e) {
        e = &g_chat_to[(unsigned)os_atomic_inc(&g_chat_to_n) % 16];
        e->title[0] = 0;
    }
    snprintf(e->to, sizeof e->to, "%.56s", b);
    memcpy(e->from_rgb, player_color_at(pl), sizeof e->from_rgb);
    memcpy(e->to_rgb, player_color_at(to), sizeof e->to_rgb);
    os_barrier();
    memcpy(e->title, title, sizeof e->title);
    __attribute__((aligned(8))) uint8_t name[GAME_STRING_ROOM], line[GAME_STRING_ROOM];
    wstring_init(name);
    wstring_init(line);
    wstring_set(name, title);
    wstring_set(line, text);
    ui_show_line(ui, e->from_rgb, name, line, ms);
    wstring_free(line);
    wstring_free(name);
}
internal float chat_text_width(ee_text *t, const char *s) {
    text_set_string(t, s);
    return text_get_extent_right(t) - text_get_extent_left(t);
}
// A piece is its own text at its own place, not the whole title clipped to its part: the game's text as textures
// ([display] text_bitmap, the player's game) draws nothing of a text whose start lies left of the clip (the arrow and
// the second name were missing, the player 2026-12-04: "the second colored title is invisible"); GDI's text, the test
// games', clipped it as asked.
internal void chat_title_piece(eeuic_chat_line *l, ee_text *t, const float clip[4], float x, const char *s, const float *rgb) {
    text_set_string(t, s);
    text_set_x(t, x);
    text_set_red(t, rgb[0]), text_set_green(t, rgb[1]), text_set_blue(t, rgb[2]);
    ui_form_draw_clipped_text(eeuic_chat_line_get_form(l), clip, t, l);
}
// A SYSTEM LINE IN COLOURS (the player 2026-12-15, of "Master Builder Hedda offers an alliance against Princess
// Livia.": "can you also use text coloring in these messages? ... both player titles in their colors, and alliance
// maybe green?"). The game's chat line draws its text as one text in one colour, as its title: a system line's text
// is drawn here in pieces too. What is coloured (line_colours, system_line): every player's name in the line, in
// that player's colour - found in the text, whatever put it there -, and what the line's own text marks,
// <allied>alliance</allied>, <war>enemy</war>, <neutral>peace</neutral>, <lord>protection</lord>, <vassal>vassal</vassal>,
// <tribute>200 gold</tribute>: the diplomacy screen's colours for an alliance, a war, a peace, a lord, a vassal
// (game/neutral.c relation_rgb) and gold (mod/system.eeai's header; the marks never reach the screen or the log: line_plain). A
// line is known by its text, the last few kept as the titles are; one too long for the screen goes on in a second
// chat line, whose text is a part of the whole - found in it, the colours by where it lies.
#define LINE_SPANS 12
#define LINE_TEXT 512
struct line_col { char text[LINE_TEXT]; int n; struct { uint16_t a, b; float rgb[3]; } span[LINE_SPANS]; };
internal struct line_col g_line_col[8];
internal volatile LONG g_line_col_n;
internal const struct { const char *tag; int rel; } k_line_tags[] = {   // rel: its relation's colour, -1 gold
    { "allied", REL_ALLIED }, { "war", REL_ENEMY }, { "neutral", REL_NEUTRAL },
    { "lord", REL_LORD }, { "vassal", REL_VASSAL }, { "tribute", -1 },
};
internal void line_tag_rgb(int tag, float *rgb) {
    static const float gold[3] = { 1.0f, 0.75f, 0.0f };
    if (k_line_tags[tag].rel < 0) memcpy(rgb, gold, sizeof gold);
    else relation_rgb(k_line_tags[tag].rel, rgb);
}
// [a, b) of the text in that colour, kept in the text's order - not over one there (a name inside a marked word)
internal void line_span(struct line_col *c, int a, int b, const float *rgb) {
    if (a >= b || c->n >= LINE_SPANS) return;
    int at = c->n;
    for (int i = 0; i < c->n; i++) {
        if (a < c->span[i].b && c->span[i].a < b) return;
        if (a < c->span[i].a && at == c->n) at = i;
    }
    memmove(&c->span[at + 1], &c->span[at], (size_t)(c->n - at) * sizeof c->span[0]);
    c->span[at].a = (uint16_t)a, c->span[at].b = (uint16_t)b;
    memcpy(c->span[at].rgb, rgb, sizeof c->span[at].rgb);
    c->n++;
}
// the text without its marks (out, cap bytes), and what they colour (c: NULL nothing kept). A mark is one of
// k_line_tags' in <> with its </>; anything else in <> is the text's own
internal void line_marks(char *out, size_t cap, const char *text, struct line_col *c) {
    size_t o = 0;
    int open = -1, start = 0;
    if (c) c->n = 0;
    while (*text && o + 1 < cap) {
        int tag = -1, end = text[0] == '<' && text[1] == '/';
        if (text[0] == '<')
            for (int k = 0; k < (int)(sizeof k_line_tags / sizeof k_line_tags[0]) && tag < 0; k++) {
                size_t n = strlen(k_line_tags[k].tag);
                if (!strncmp(text + 1 + end, k_line_tags[k].tag, n) && text[1 + end + n] == '>') tag = k;
            }
        if (tag >= 0 && (end ? tag == open : open < 0)) {
            if (end) {
                float rgb[3];
                line_tag_rgb(tag, rgb);
                if (c) line_span(c, start, (int)o, rgb);
                open = -1;
            }
            else open = tag, start = (int)o;
            text += strlen(k_line_tags[tag].tag) + 2 + (size_t)end;
            continue;
        }
        out[o++] = *text++;
    }
    out[o] = 0;
}
internal void line_plain(char *out, size_t cap, const char *text) { line_marks(out, cap, text, NULL); }
internal int line_word_char(char ch) { return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (unsigned char)ch >= 0x80; }
// the players named in the text, each name in its player's colour (whole words: "Livia" not in "Livias")
internal void line_names(const char *text, struct line_col *c) {
    for (int i = 1; i < nplayers(); i++) {
        ee_player *pl = game_player(i);
        const char *name = pl ? player_name(pl) : NULL;
        size_t n = name ? strlen(name) : 0;
        if (n < 2) continue;
        for (const char *p = strstr(text, name); p; p = strstr(p + n, name))
            if ((p == text || !line_word_char(p[-1])) && !line_word_char(p[n]))
                line_span(c, (int)(p - text), (int)(p - text + (ptrdiff_t)n), (const float *)player_color_at(pl));
    }
}
// the kept line this chat line's text is (or is a part of: a long line's second half), *off where in it; NULL none
internal const struct line_col *line_col_of(const char *text, int *off) {
    if (strlen(text) < 4) return NULL;
    for (int i = 0; i < 8; i++) {
        const char *p = g_line_col[i].text[0] ? strstr(g_line_col[i].text, text) : NULL;
        if (p) { *off = (int)(p - g_line_col[i].text); return &g_line_col[i]; }
    }
    return NULL;
}
internal int __thiscall hook_chat_line_draw(eeuic_chat_line *l) {
    static ee_text *measure;   // the drawing thread's alone
    ee_text *t = eeuic_chat_line_get_title(l), *b = eeuic_chat_line_get_text(l);
    int drawn = eeuic_chat_line_get_drawn(l), off = 0;
    const char *now = t && drawn ? wstring_text(text_string_at(t)) : NULL;
    const char *body = b && drawn ? wstring_text(text_string_at(b)) : NULL;
    struct chat_to *e = NULL;
    if (now && strstr(now, CHAT_ARROW))
        for (int i = 0; i < 16 && !e; i++) if (!strcmp(g_chat_to[i].title, now)) e = &g_chat_to[i];
    const struct line_col *c = body && *body ? line_col_of(body, &off) : NULL;
    if ((e || c) && !measure) measure = text_new(text_get_font(e ? t : b));
    if ((!e && !c) || !measure || !eeuic_chat_line_get_form(l)) return eeuic_chat_line_draw_text(l);
    const float *clip = (const float *)eeuic_chat_line_clip_at(l);
    float was[3] = { 0, 0, 0 }, bwas[3] = { 0, 0, 0 };
    if (e) {
        char title[128], from[128];   // the title's own text is rewritten by the pieces
        snprintf(title, sizeof title, "%s", now);
        size_t n = strlen(title) - strlen(CHAT_ARROW) - strlen(e->to);
        snprintf(from, sizeof from, "%.*s", (int)n, title);
        static const float white[3] = { 1.0f, 1.0f, 1.0f };
        if (text_get_font(measure) != text_get_font(t)) text_set_font(measure, text_get_font(t));   // another resolution's
        float x = text_get_x(t), all = chat_text_width(measure, title), to = chat_text_width(measure, e->to);
        char tail[80];
        snprintf(tail, sizeof tail, "%s%s", CHAT_ARROW, e->to);
        float x1 = floorf(x + all - chat_text_width(measure, tail)), x2 = floorf(x + all - to);
        was[0] = text_get_red(t), was[1] = text_get_green(t), was[2] = text_get_blue(t);
        chat_title_piece(l, t, clip, x, from, e->from_rgb);
        chat_title_piece(l, t, clip, x1, CHAT_ARROW, white);
        chat_title_piece(l, t, clip, x2, e->to, e->to_rgb);
        text_set_string(t, title);
        text_set_x(t, x);
    }
    if (c) {   // the text in its pieces: the coloured ones and what lies between them, each from its first letter
        char full[LINE_TEXT], piece[LINE_TEXT];   // (a piece's place: the whole less what follows from there - a text's blanks in front may not count)
        snprintf(full, sizeof full, "%s", body);
        int len = (int)strlen(full), at = 0;
        if (text_get_font(measure) != text_get_font(b)) text_set_font(measure, text_get_font(b));
        float x = text_get_x(b), all = chat_text_width(measure, full);
        bwas[0] = text_get_red(b), bwas[1] = text_get_green(b), bwas[2] = text_get_blue(b);
        for (int i = 0; i <= c->n; i++) {
            int a = i < c->n ? (int)c->span[i].a - off : len, z = i < c->n ? (int)c->span[i].b - off : len;
            a = a < 0 ? 0 : a > len ? len : a, z = z < a ? a : z > len ? len : z;
            for (int k = 0; k < 2; k++) {   // what lies before the coloured piece, then the piece
                int from = k ? a : at, to = k ? z : a;
                while (from < to && full[from] == ' ') from++;
                if (from >= to) continue;
                snprintf(piece, sizeof piece, "%.*s", to - from, full + from);
                chat_title_piece(l, b, clip, floorf(x + all - chat_text_width(measure, full + from)), piece, k ? c->span[i].rgb : bwas);
            }
            at = z;
        }
        text_set_string(b, full);
        text_set_x(b, x);
    }
    // the game's draw: what is drawn already left out, an empty text in its place
    if (e) eeuic_chat_line_set_title(l, measure);
    if (c) eeuic_chat_line_set_text(l, measure);
    text_set_string(measure, "");
    int r = eeuic_chat_line_draw_text(l);
    if (e) {
        eeuic_chat_line_set_title(l, t);
        text_set_red(t, was[0]), text_set_green(t, was[1]), text_set_blue(t, was[2]);
    }
    if (c) {
        eeuic_chat_line_set_text(l, b);
        text_set_red(b, bwas[0]), text_set_green(b, bwas[1]), text_set_blue(b, bwas[2]);
    }
    return r;
}

// the game's own line for a stance change, as EEMSetDiplomaticStance::vf10 (0x4BDDCC) writes it: sprintf "%s %s %s"
// (UWideString data +4) of the player's name, string 0x7B71 "wechselt diplomatische Haltung zu" and 0x734A
// "Feindselig" / 0x7349 "Befreundet" (GetString thiscall(resource file [0x919770], id, UWideString &)), shown for
// the chat time setting ([0x917BB8] +0x2CC). Shown whatever the chat level.
// a line from nobody in particular, as the game shows "<name> wurde besiegt" (0x55BCEA): white, and as the
// sender string 0x7C45 of the language file
internal void system_line(const char *text, int ms) {
    void *res = string_resources(), *ui = game_get_ui();
    if (!res || !ui || !*text) return;
    float white[3] = { 1.0f, 1.0f, 1.0f };
    // its colours (A SYSTEM LINE IN COLOURS): kept by its text for the thread that draws - the text goes in last
    static struct line_col c;   // (the simulation's alone)
    char plain[LINE_TEXT];
    line_marks(plain, sizeof plain, text, &c);
    line_names(plain, &c);
    if (c.n) {
        struct line_col *e = NULL;
        for (int i = 0; i < 8 && !e; i++) if (!strcmp(g_line_col[i].text, plain)) e = &g_line_col[i];
        if (!e) e = &g_line_col[(unsigned)os_atomic_inc(&g_line_col_n) % 8];
        e->text[0] = 0;
        os_barrier();
        e->n = c.n;
        memcpy(e->span, c.span, sizeof e->span);
        os_barrier();
        memcpy(e->text, plain, sizeof e->text);
    }
    text = plain;
    __attribute__((aligned(8))) uint8_t name[GAME_STRING_ROOM], line[GAME_STRING_ROOM];
    wstring_init(name);
    wstring_init(line);
    resource_string(res, 0x7C45, name);
    wstring_set(line, text);
    ui_show_line(ui, white, name, line, ms);
    wstring_free(line);
    wstring_free(name);
}

// the notices for the screen (base/notices.c), on the simulation's thread (test/control.c hook_sim_receive): kept in
// their queue while there is no game's interface to show them on
internal void notices_show(void) {
    char line[240];
    if (!game_get_ui() || !string_resources()) return;
    while (notice_next(line, sizeof line)) system_line(line, 30000);
}

// the same with no sender at all: a line that is only its text
internal void bare_line(const char *text, int ms) {
    void *ui = game_get_ui();
    if (!ui || !*text) return;
    float white[3] = { 1.0f, 1.0f, 1.0f };
    __attribute__((aligned(8))) uint8_t name[GAME_STRING_ROOM], line[GAME_STRING_ROOM];
    wstring_init(name);
    wstring_init(line);
    wstring_set(name, "");
    wstring_set(line, text);
    ui_show_line(ui, white, name, line, ms);
    wstring_free(line);
    wstring_free(name);
}

internal void chat_stance_line(ee_player *pl, int stance) {
    void *res = string_resources(), *ui = game_get_ui();
    ee_game_data *opt = game_data();
    if (!pl || !res || !ui || !opt) return;
    __attribute__((aligned(8))) uint8_t verb[GAME_STRING_ROOM], word[GAME_STRING_ROOM], line[GAME_STRING_ROOM];
    wstring_init(verb);
    wstring_init(word);
    wstring_reserve(line, 0x400);
    resource_string(res, 0x7B71, verb);
    resource_string(res, stance ? 0x734A : 0x7349, word);
    wstring_format(line, "%s %s %s", ((void *)player_get_name(pl)), (void *)string_text(verb), (void *)string_text(word));
    const char *shown = string_text(line);
    if (shown) talk_add(pslot(player_get_index(pl)), pslot(player_get_index(pl)), 0, shown);
    ui_show_line(ui, player_color_at(pl), player_name_at(pl), line, game_data_get_line_ms(opt));
    wstring_free(line);
    wstring_free(word);
    wstring_free(verb);
}

// a line of kind `kind` if chat is on and the cooldowns allow it; returns 1 if it was shown
internal int ai_say(ee_player *pl, enum chat_kind kind, const char *fmt, ...) {
    if (!pl || (!g_chat && kind != CHAT_SAY)) return 0;
    unsigned idx = pslot(player_get_index(pl));
    uint32_t now = game_time();
    if (kind != CHAT_SAY) {
        uint32_t *kl = &g_chat_kind_last[idx][kind];
        if ((g_chat_last[idx] && now - g_chat_last[idx] < 4000) ||
            (*kl && k_chat_cooldown[kind] && now - *kl < k_chat_cooldown[kind])) {
            g_chat_dropped[idx]++;
            return 0;
        }
        *kl = now ? now : 1;
    }
    g_chat_last[idx] = now ? now : 1;
    char buf[160];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    g_talk_skip = kind != CHAT_SAY;
    chat_line(pl, buf, g_chat_ms);
    g_talk_skip = 0;
    g_chat_lines[idx]++;
    if (g_log) fprintf(g_log, "# chat: P%u at %.1f min: %s\n", idx, now / 60000.0, buf);
    return 1;
}

// every AI update (econ_tick): epoch changes, the 5-minute status line (ai_debug_chat=status)
internal int home_soldiers_now(ee_player *pl);
internal int current_epoch(ee_player *pl);
internal int g_chat_epoch[PLAYER_SLOTS] = { [0 ... PLAYER_SLOTS - 1] = -1 };
internal uint32_t g_chat_status[PLAYER_SLOTS];
internal volatile int g_speed_steps = 1;   // the + and - keys above the game's own speeds: so many times the steps a second (hook_speed_msg)
internal volatile int g_speed_fast;        // that was used in this session (not reset with a game: hook_speed_send)
internal unsigned g_speed_held;            // ticks held back for the simulation at the game's own speeds (hook_speed_send)
internal void chat_new_game(void) {
    g_speed_steps = 1;
    talk_new_game();
    for (int i = 0; i < PLAYER_SLOTS; i++) { g_chat_epoch[i] = -1; g_chat_status[i] = g_chat_last[i] = 0; }
    memset(g_chat_kind_last, 0, sizeof g_chat_kind_last);
    memset(g_chat_lines, 0, sizeof g_chat_lines);
    memset(g_chat_dropped, 0, sizeof g_chat_dropped);
}
internal void chat_tick(ee_player *pl, unsigned idx, uint32_t now) {
    int *last_epoch = g_chat_epoch;
    uint32_t *last_status = g_chat_status;
    if (!g_chat) return;
    int e = current_epoch(pl);
    if (last_epoch[idx] >= 0 && e != last_epoch[idx])
        ai_say(pl, CHAT_EPOCH, "[ai] now in the %s Age (%.0f min)", epoch_name(e), now / 60000.0);
    last_epoch[idx] = e;
    if (g_chat >= 2 && now / 300000 != last_status[idx] / 300000 && now >= 60000) {
        last_status[idx] = now;
        int cap = unit_limit(pl);
        ai_say(pl, CHAT_STATUS, "[ai] %.0f min: %d at home of %d cap; food %d wood %d stone %d gold %d iron %d",
               now / 60000.0, home_soldiers_now(pl), cap, player_get_stock(pl, 2), player_get_stock(pl, 3),
               player_get_stock(pl, 4), player_get_stock(pl, 5), player_get_stock(pl, 6));
    }
}

// chat [0|1|2]: show or set the level; say P text: player P writes text; say P>Q text: to player Q
internal void cmd_chat(char *out, const char *args) {
    int lv = -1;
    sscanf(args, "%d", &lv);
    if (lv >= 0) g_chat = lv;
    REPLY("chat %d:", g_chat);
    for (int i = 0; i < PLAYER_SLOTS; i++)
        if (g_chat_lines[i] || g_chat_dropped[i]) REPLY(" P%d %u lines (%u dropped)", i, g_chat_lines[i], g_chat_dropped[i]);
    REPLY("\n");
}
internal void cmd_say(char *out, const char *args) {
    int p = -1, q = -1, n = 0;
    if (sscanf(args, "%d>%d %n", &p, &q, &n) == 2 && n) {
        unsigned count = game_player_count();
        if (p < 1 || q < 1 || (unsigned)p >= count || (unsigned)q >= count) { REPLY("error: say P>Q text (1 .. %u)\n", count ? count - 1 : 0); return; }
        chat_line_to(game_players()[p], game_players()[q], args + n, g_chat_ms);
        REPLY("ok\n");
        return;
    }
    n = 0;
    sscanf(args, "%d %n", &p, &n);
    ee_player *pl = p >= 0 && p < PLAYER_SLOTS ? g_players[p] : NULL;
    if (!pl || !n) { REPLY("error: say P text (P = an AI player seen this game)\n"); return; }
    ai_say(pl, CHAT_SAY, "%s", args + n);
    REPLY("ok\n");
}

// chatme text (test): the local player types text into the chat box - as EEUIECESendMessage::vf1 (0x5C28D6) sends it:
// cheats on (0x918E9A): the cheat parser 0x520A17 (thiscall on [0x919858], UWideString *, int *code, int *arg) and a
// cheat message (new 0x18, 0x5C29FB(code, arg)); then the chat line (new 0x24, 0x5C2A2F(UWideString *)); both through
// [0x91984C] vtable +0x18 (message, 0xFF = all) - scenario triggers on chat messages and cheat codes see it as typed
internal void cmd_chatme(char *out, const char *args) {
    ee_server *net = game_server();
    while (*args == ' ') args++;
    if (!net || !*args) { REPLY("error: chatme text (in a game)\n"); return; }
    __attribute__((aligned(8))) uint8_t s[GAME_STRING_ROOM];
    wstring_init_text(s, args);
    int code = 0, arg = 0, cheats = cheats_on() != 0;
    if (cheats && cheat_parser()) {
        cheat_codes_parse(cheat_parser(), s, &code, &arg);
        if (code) {
            void *m = msg_cheat_alloc();
            if (m) server_send_all(net, cheat_msg_init(m, code, arg));
        }
    }
    void *m = msg_chat_alloc();
    if (m) server_send_all(net, chat_msg_init(m, s));
    wstring_free(s);
    REPLY("ok: sent \"%s\" (cheats %s, cheat code %d)\n", args, cheats ? "on" : "off", code);
}

// The game speed told when the + and - keys change it (the player, 2026-11-09). Up to 2.5 the game's own speed: longer steps.
// Above it the same steps as at 2.5, more of them a second (the player: "the last delta scaled value from the game is 2.5
// evrething after should be handled by steps"; "that they might not be reached is a given"): the game plays what it plays
// at 2.5, only faster. The message says the speed wanted and comes back on every PC, also at the end of the range.
#define SPEED_LINE_MS 3000
#define SPEED_STEP_TOP 2.5f
internal float speed_shown(void) { return g_speed_steps > 1 ? SPEED_STEP_TOP * (float)g_speed_steps : *game_speed_var(); }
// the pipe's speed xN (test/control.c): the + key's speed s on this PC alone - above 2.5 so many times the steps; the
// game's own speed to set
internal float speed_steps_set(float s) {
    g_speed_steps = s > SPEED_STEP_TOP + 0.01f ? (int)(s / SPEED_STEP_TOP + 0.5f) : 1;
    if (g_speed_steps > 1) g_speed_fast = 1;
    return s > SPEED_STEP_TOP ? SPEED_STEP_TOP : s;
}
internal void __thiscall hook_speed_msg(ee_speed_msg *msg) {
    float want = speed_msg_get_speed(msg);
    g_speed_steps = want > SPEED_STEP_TOP + 0.01f ? (int)(want / SPEED_STEP_TOP + 0.5f) : 1;
    if (g_speed_steps > 1) g_speed_fast = 1, speed_msg_set_speed(msg, SPEED_STEP_TOP);
    speed_msg_execute(msg);
    char line[16];
    float speed = speed_shown();
    snprintf(line, sizeof line, speed < 0.5f ? "x%.2f" : speed < 10.0f ? "x%.1f" : "x%.0f", speed);
    bare_line(line, SPEED_LINE_MS);
}

// The speeds of the + and - keys (the player, 2026-11-09; the game's own: 0.5 to 2.5 by 0.5). The event stays the game's, its
// checks and its message: for the one press the game data's limits and step are those that make its sum the next speed.
internal const float k_speed_steps[] = { 0.25f, 0.5f, 1.0f, 1.5f, 2.0f, SPEED_STEP_TOP, 5.0f, 10.0f, 20.0f, 40.0f };
internal uint32_t __thiscall hook_speed_key(eeuiemg_change_game_speed *ev, ee_ui_form *form, uint32_t arg) {
    ee_game_data *opt = game_data();
    if (!opt) return eeuiemg_change_game_speed_execute(ev, form, arg);
    int n = (int)(sizeof k_speed_steps / sizeof *k_speed_steps);
    float cur = speed_shown(), now = *game_speed_var(), to = cur;
    int up = eeuiemg_change_game_speed_get_up(ev);
    if (up) {
        for (int i = n - 1; i >= 0 && k_speed_steps[i] > cur + 0.01f; i--) to = k_speed_steps[i];
    } else {
        for (int i = 0; i < n && k_speed_steps[i] < cur - 0.01f; i++) to = k_speed_steps[i];
    }
    float lo = game_data_get_speed_min(opt), hi = game_data_get_speed_max(opt), step = game_data_get_speed_step(opt);
    game_data_set_speed_min(opt, 0.0f), game_data_set_speed_max(opt, to + 1.0f), game_data_set_speed_step(opt, up ? to - now : now - to);
    uint32_t done = eeuiemg_change_game_speed_execute(ev, form, arg);
    game_data_set_speed_min(opt, lo), game_data_set_speed_max(opt, hi), game_data_set_speed_step(opt, step);
    return done;
}

// The simulation's wait before its steps (period 22 ms, up to 2 steps a pass): so many times shorter, by the clock so that
// the time of the steps themselves doesn't slow the pace; with no step granted yet a short wait, as turbo's.
internal long __thiscall hook_speed_wait(void *ev, unsigned long ms) {
    int k = g_speed_steps;
    ee_physics *phys = game_physics();
    g_pclk.speed = k;
    if (pic_clock_on() && pic_clock_hold()) return phys && physics_get_steps_granted(phys) ? 0 : ts_wait(ev, 1);   // a recording's time
    if (k <= 1 || !phys) return ts_wait(ev, ms);
    if (!physics_get_steps_granted(phys)) return ts_wait(ev, 1);
    static LONGLONG next;
    LARGE_INTEGER now, f;
    os_perf_count(&now), os_perf_freq(&f);
    LONGLONG period = f.QuadPart * physics_get_tick_ms(phys) / (1000 * k);
    if (now.QuadPart < next) os_sleep((DWORD)((next - now.QuadPart) * 1000 / f.QuadPart));
    next = (now.QuadPart > next + period * 4 ? now.QuadPart : next) + period;
    return 0;
}
// The server's wait for its next tick of 15 steps: so many times shorter. Its time is reckoned from when the tick was due, which
// the shorter waits leave far ahead: once fast, never longer than a tick, or it would stand for as long after coming back.
// Once in the session, not the game: the server and its due time outlive a game - the next game, at normal speed again,
// stood on its loading screen for the whole lead (the player 2026-11-16: "my current game is stuck in loading screen",
// after a game of 163 minutes sped up: the server's wait 51 minutes, its tick count the last game's).
#define SPEED_TICK_MS 350u
#ifdef _WIN32
internal DWORD WINAPI hook_speed_send(DWORD n, const HANDLE *h, BOOL all, DWORD ms) {
    DWORD most = SPEED_TICK_MS / (DWORD)g_speed_steps;
    if (ms != INFINITE && g_speed_fast && ms > most) ms = most;
    int made = pic_clock_on() && game_time();   // a recording's time: the next tick once the steps are used up
    if (made) ms = 1;
    DWORD r = WaitForMultipleObjects(n, h, all, ms);
    if (r != WAIT_TIMEOUT || g_mp) return r;
    // In single player no tick while the last one's steps aren't used up (the player, 2026-11-09: "x10, x20 can queue steps far
    // into the furture, making the game unresponsive"): a speed the machine can't reach is left out, not owed; one tick, 15 steps, ahead at most.
    // At every speed (2026-12-24): the server's own tuning slows its ticks for a slow machine only down to 15 steps a
    // second (+0x1B8), and a huge late game's steps came at 11-14 a second - the ticks piled up unworked, and what the
    // player did waited behind them (the player's 290-minute game at speed 2: "it took the game 2 minutes to pause";
    // unpaused, 31 ticks sent ahead of those worked off after 36 s, one more each second). A tick held
    // back so goes out as the server's forced one (its third event, both builds: NESynchronousServer::Send's case 2),
    // which reckons the next from now - as the timeout it would owe the time it waited, and tick on back to back once
    // the game got lighter, faster than the speed set. A game that keeps up never waits here: its ticks as before.
    int held = 0;
    for (;;) {
        ee_server *srv = game_server();
        ee_physics *phys = game_physics();
        if (!srv || !phys || game_paused() || !game_time() ||
            (server_get_sent(srv) == server_get_done(srv) && physics_get_steps_granted(phys) == 0)) break;
        held = 1;
        r = WaitForMultipleObjects(n, h, all, 1);
        if (r != WAIT_TIMEOUT) return r;
    }
    if (!held || made || g_speed_steps > 1 || n != 3) return WAIT_TIMEOUT;   // above 2.5 its waits are cut short instead (above)
    g_speed_held++;
    static DWORD told;
    static unsigned told_n;
    DWORD now = GetTickCount();
    if (g_log && now - told >= 60000) {
        log_locked("# pace: %u ticks held back for the simulation since the last line (%.0f s) - it can't keep the speed set (%.1f)\n",
                   g_speed_held - told_n, told ? (now - told) / 1000.0 : 0.0, *game_speed_var());
        told = now, told_n = g_speed_held;
    }
    return WAIT_OBJECT_0 + 2;
}
#else   // Linux and macOS have no wait on the game's Win32 handles to stand in for (patch_send_wait installs nothing)
internal DWORD WINAPI hook_speed_send(DWORD n, const HANDLE *h, BOOL all, DWORD ms) {
    (void)n, (void)h, (void)all, (void)ms;
    return WAIT_TIMEOUT;
}
#endif

internal void chat_install(void) {
    g_chat = g_set.ai_debug_chat;
    g_chat_ms = g_set.ai_debug_chat_seconds * 1000;
    if (g_log) fprintf(g_log, "# chat: level %d, %d s per line\n", g_chat, g_chat_ms / 1000);
    if (!patch_chat_line_draw_text(hook_chat_line_draw) && g_log) fprintf(g_log, "# chat: the chat line's hook FAILED\n");
    if (g_set.vanilla_compatible) return;   // the game's own speeds: its speed message's execution is every PC's
    if ((!patch_msg_game_speed(hook_speed_msg) || !patch_speed_key(hook_speed_key)) && g_log) fprintf(g_log, "# chat: the game speed keys' hooks FAILED\n");
    if (!g_autotest && !(g_pclk.hooked = patch_sim_wait(hook_speed_wait) && patch_send_wait(hook_speed_send)) && g_log) fprintf(g_log, "# chat: the fast speeds' hooks FAILED\n");   // a test has its own at both places (turbo)
}
