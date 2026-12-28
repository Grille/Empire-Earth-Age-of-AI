// LLM VOICE ([llm] llm_enabled, default 0): a language model on this PC - LM Studio, Ollama, llama.cpp or any server with
// the OpenAI chat API (POST .../v1/chat/completions) - speaks for the AI players. Words only: every decision stays
// with the mod's rules (diplo.c) - unless [llm] llm_decide=1 (DECIDE, below). Included by eeaimod.c after diplo.c.
//  - lines ([llm] llm_lines=1): a personality line the local player hears (persona_say) is said in the AI's own words:
//    the same situation, with its character, the game's state (stances, strength, opinion) and its recent exchange
//    with the player. Every number of the fixed line (tribute) and the name of a third player in it must be in the
//    answer, else the fixed line is shown.
//  - chat ([llm] llm_chat=1): a chat line of the local player gets an answer in character from one AI among those the
//    game's chat filter sends it to (everyone / allies / enemies / chosen players): the one it names first (a word of
//    its name, also its start or with one letter wrong), else the last one he heard within 5 minutes, else the only
//    one that gets it. The AI can agree to nothing in the chat: it is told what it would do if he offered peace now, so its words
//    match the rules.
// A worker thread posts the requests (WinHTTP), one at a time; answers are shown at the next simulation step
// (llm_tick, control.c), each AI's in the order it said them (at most 3 waiting per AI, else the fixed line). A line waits at most [llm] llm_timeout seconds (queue + answer), else the fixed line shows;
// What an AI does towards the local player waits for its line (say.h A DEED WAITS FOR ITS WORDS): the two come together.
// While the server can't be reached (for 60 s after a failed connection) fixed lines show at once and the chat gets
// no answer - a system line says so once per game. Only on the local PC: in multiplayer each PC asks its own model
// (or none). personality character => in a personality file: a few words about it for the model.
// DECIDE ([llm] llm_decide=1, default 0; single player, not in scenarios, not with fixed teams): the model makes the AI's
// diplomatic decisions towards the local player itself, through tool calls (OpenAI "tools") - the rules only say
// what is possible and give their verdict as advice:
//  - his chat: it may call the tools possible right now - make_peace (offer peace: it stands until he accepts it -
//    then neutral), declare_war (on an ally of 5+ minutes, never on its lord), send_tribute (at most a quarter
//    of each resource, once in 3 minutes), propose_treaty (ai/treaty.c: tributes both ways, peace, an alliance - he
//    answers on his diplomacy screen; at most one a minute);
//  - his treaty proposal (ai/treaty.c treaty_to_model - the diplomacy screen's, or his stance set allied: a peace or
//    an alliance asked): accept_treaty or no tool, in its own words - the rules' verdict, or the price they would ask,
//    as its advisers'.
// What is not possible is not offered and re-checked when the answer comes (seconds later): fixed teams, a vassal,
// its pride's time after his declaration, a block veto. No answer in time: the rules decide a treaty.
// Its tool calls and his tributes and declarations go into the exchange as events, so its words and deeds agree.
// Every other decision (answering war, capitulation, alliance offers, betrayal) stays with the rules.
// AI TALK ([llm] llm_ai_talk=1, default 0; single player): the AIs talk with each other too - words only, their decisions
// stay with the rules. A line one AI says to another (persona_say: a declaration of war, an alliance offer, thanks for
// a tribute, a capitulation - lines the local player never hears) opens an exchange: that message in the speaker's
// own words, the other's answer, the speaker's reply ([llm] llm_ai_talk_turns messages, default 4, no upper limit) - or
// fewer: a message ending in [end] (talk_answer tells the model) ends the exchange. Each pair of AIs keeps its
// own memory of what they told each other (the last [llm] llm_memory messages, 8) - what one says to another, the local player doesn't
// know, and the AI may tell him something else. One exchange at a time, a new one at most every ai_talk_gap seconds
// (an opener waiting longer than 90 s is dropped, a newer one of the same pair replaces it); the local player's
// requests go to the model first. ai_talk_show=1: he reads along ("<speaker> -> <name>: ...", each in its colour), 0: only
// the log.
// AI DECIDE ([llm] llm_ai_decide=1, default 0; single player, not in scenarios, not with fixed teams): the model makes
// the AIs' decisions towards each other too. An AI's alliance offer or capitulation to another AI (the rules decided
// those at once) stands like one to a human (up to 2 minutes, OFFER_AI_MS) and opens an exchange: the offer in the offerer's words,
// the other's answer with the tool make_peace to accept (the rules check what is possible: an ally's veto, a
// vassal), the offerer's reply. In every exchange between AIs (with ai_talk too) a message may carry a step towards
// the other: offer peace (the other decides in its answer), declare war (on an ally of 5+ minutes, never on its
// lord), send a tribute (at most a quarter of each resource, once in 3 minutes) - whoever acts gets an answer. No
// answer from the model: the rules decide the offer. Answering war, betrayal and taking sides in a block split stay
// with the rules.
// EQUAL ([llm] llm_equal=1, default 0): the prompts don't say who is human - the local player is "another leader in this
// game" like every AI, and no AI is told it is played by the computer. (What the rules do differently for a human -
// his offers come as lines - the model doesn't see.)
#ifdef _WIN32
#include <winhttp.h>
#else   // Linux, macOS: the request over a socket of its own (llm_http)
#include <sys/socket.h>
#include <netdb.h>
#include <poll.h>
#endif

#define LLM_JOBS 16
#define LLM_MAXLEN 220
internal int g_llm_on, g_llm_lines = 1, g_llm_chat = 1, g_llm_timeout = 20, g_llm_max_tokens = 300, g_llm_log = 1;
internal int g_llm_temp = 80;   // temperature x100
// think=0 (default): "reasoning_effort":"none" - a reasoning model answers at once (LM Studio, Orion-26B-A4B: 4 s
// instead of 15 s of thinking that ran into max_tokens with an empty answer); a server that refuses the field (HTTP
// 400/422 naming it) gets the request again without it, and from then on none
internal int g_llm_think;
internal volatile LONG g_llm_effort_refused;
#define LLM_NO_THINK ",\"reasoning_effort\":\"none\""
internal char g_llm_url[256] = "http://localhost:1234/v1/chat/completions", g_llm_model[96], g_llm_key[128], g_llm_extra[256];
#ifdef _WIN32
internal WCHAR g_llm_host[128], g_llm_path[256];
internal INTERNET_PORT g_llm_port;
#else
internal char g_llm_host[128], g_llm_path[256];
internal int g_llm_port;
#endif
internal int g_llm_https;
internal os_event g_llm_event;
internal os_thread g_llm_thread;
internal volatile LONG g_llm_gen;                 // a new game: jobs of the last one are dropped
internal volatile DWORD g_llm_down_until;         // GetTickCount: the server failed, fixed lines until then
internal volatile LONG g_llm_fail_note;           // tell the player (llm_tick): 1 the worker can't connect, 2 one answer failed
internal int g_llm_told, g_llm_told_fail;         // told this game: that it can't connect, that an answer failed
internal int g_llm_off_told;                      // single player, AI voice off: told once per game that nobody reads
internal unsigned g_llm_seq;
internal unsigned g_llm_n_ok, g_llm_n_fail, g_llm_n_fixed, g_llm_n_late;
internal int g_llm_decide;                        // [llm] llm_decide
// [llm] llm_fallback=pause (single player): a model that can't be reached or doesn't answer in time gets no fixed line
// or rules decision in its place - the game pauses (llm_wait_tick) while the worker tries again every 5 s, and runs
// on when it answers. The player may resume it: then it plays on while the answers still come (no pause again until
// they have). fallback=rules (default): the fixed lines and the rules.
internal int g_llm_wait;
internal volatile LONG g_llm_unreach;             // fallback=pause: the worker can't reach the server (trying again)
internal int g_llm_paused;                        // 1 the game paused for the model, 2 the player resumed it meanwhile
internal DWORD g_llm_paused_t;
// [llm] llm_constrained=0: the model's steps are limited only by the game - peace whenever at war (no pride, no ally's
// veto), war on any ally at once (its lord too: a vassal rebels), a vassal's own diplomacy, tributes of everything it
// has whenever it likes. Silly things may happen. 1 (default): the rules' limits (tool_peace_ok ...)
internal int g_llm_constrained = 1;
internal int llm_waits(void) { return g_llm_wait && !g_mp; }
internal int g_llm_rules;                         // the rules decide in the model's place (no answer): no new request
internal int g_llm_bypass;                        // a fixed line for a decision: shown as it is, not reworded
internal uint32_t g_llm_paid_t[PLAYER_SLOTS];     // the AI's last tribute by tool (game time)
internal unsigned g_llm_n_dec, g_llm_n_acts;
enum { TOOL_PEACE = 1, TOOL_WAR = 2, TOOL_TRIBUTE = 4, TOOL_REFUSE = 8, TOOL_CAPIT = 16, TOOL_TREATY = 32, TOOL_ACCEPT_TREATY = 64 };
#define TOOLS 7
internal uint32_t g_llm_tr_t[PLAYER_SLOTS];       // the AI's last treaty proposed by tool (game time)
internal char g_llm_last_err[160];

enum { J_FREE, J_QUEUED, J_RUNNING, J_DONE, J_FAILED };
struct llm_job {
    volatile LONG state;
    int chat;            // 0 a personality line, 1 an answer to the player's chat
    int ai, to;          // the speaker; the player it is said to (-1 everyone / allies)
    LONG gen;
    unsigned seq;        // order of the requests: an AI's lines show in the order it said them
    DWORD t0, ms;        // queued at (GetTickCount); answer time
    char *body;          // the request (JSON, malloc'd)
    char fixed[256];     // the fixed line (lines)
    int to_name;         // a line to the player j->to alone (lines)
    int kind;            // its situation (lines)
    struct say_deed deed;   // what waits for it (say.h A DEED WAITS FOR ITS WORDS; again NULL: nothing)
    char must[6][48];    // what the answer must contain (lines)
    int nmust;
    char speaker[48];    // its name (the worker reads no game state)
    char reply[LLM_MAXLEN + 32];
    int decide;          // 0 words only, 2 his chat with tools, 3 a move of the rules,
                         // 4 his treaty proposal (ai/treaty.c g_tr_llm)
    int prop, third;     // decide 3: P_ALLY ... (diplo.c), the third player (an alliance's enemy)
    int tools, act;      // TOOL_ bits offered / called
    int amt[7];          // send_tribute: food..iron (2..6)
    int tr_give[7], tr_want[7], tr_peace, tr_ally;   // propose_treaty: its tributes, his, peace, an alliance
    int talk;            // AI TALK: the message's number in the exchange (1 the opener), 0 not a talk between AIs
    int dec;             // AI DECIDE: the exchange is about an offer (1 alliance, 2 capitulation), 0 a talk
    int offer;           // AI DECIDE: the listener's offer to the speaker it may accept (0 alliance, 1 capitulation), -1 none
    int confirm;         // AI DECIDE: asked again for its decision (it answered an offer without a tool): words not shown
};
#define SET_STATE(j, s) os_atomic_xchg(&(j)->state, (s))
internal struct llm_job g_llm_jobs[LLM_JOBS];

// AI TALK state: each pair's messages ([lo][hi], who = the speaker; who MEM_EVENT: the event that opened an exchange,
// in the third person), the exchange running, openers waiting
internal int g_llm_ai_talk, g_llm_talk_show = 1, g_llm_talk_gap = 60, g_llm_talk_turns = 4, g_llm_ai_decide, g_llm_equal;

internal uint32_t g_pair_last[PLAYER_SLOTS][PLAYER_SLOTS];   // [lo][hi]: the pair's last request (game time) - events then open no other talk
internal unsigned g_talk_n_acts;
// THE MEMORIES ([llm] llm_memory, default 8; 0 none, no upper limit): the AI's exchange with the local player and each
// pair's talks, the last <memory> entries in order - chat, lines and events together, as they happened. Grown as they
// fill (a long memory costs only where it is used); kept in the saved game's state file (llm_mem_save / persist.c).
#define MEM_LEN (LLM_MAXLEN + 32)
struct mem { int n, cap; uint8_t *kind; char (*text)[MEM_LEN]; };
internal int g_llm_memory = 8;
internal void mem_add(struct mem *m, int kind, const char *text) {
    if (g_llm_memory <= 0 || !*text) return;
    if (m->n >= g_llm_memory) {   // full: the oldest goes
        int drop = m->n - g_llm_memory + 1;
        memmove(m->kind, m->kind + drop, (size_t)(m->n - drop));
        memmove(m->text, m->text + drop, (size_t)(m->n - drop) * MEM_LEN);
        m->n -= drop;
    }
    if (m->n == m->cap) {
        int cap = m->cap ? m->cap * 2 : 8;
        if (cap > g_llm_memory) cap = g_llm_memory;
        uint8_t *k = realloc(m->kind, (size_t)cap);
        char (*t)[MEM_LEN] = k ? realloc(m->text, (size_t)cap * MEM_LEN) : NULL;
        if (k) m->kind = k;
        if (!t) return;
        m->text = t;
        m->cap = cap;
    }
    m->kind[m->n] = (uint8_t)kind;
    os_strcpyn(m->text[m->n++], text, MEM_LEN);
}
// [llm] llm_memory_mode=player: one memory per AI instead - all its exchanges, with the local player and with every AI, and
// its events, in the order they happened; kind = role << MEM_WITH_BITS | the other player (0 they wrote, 1 it said, 2 an
// event between them, 3 the event that opened an AI talk, in the third person). The pair memories stay empty then.
#define MEM_WITH_BITS 5   // a self memory's kind: the other player's number in its low bits, the role above (a byte)
#define MEM_WITH(kind) ((kind) & ((1 << MEM_WITH_BITS) - 1))
_Static_assert(PLAYER_SLOTS <= 1 << MEM_WITH_BITS && 4 << MEM_WITH_BITS <= 256, "a self memory's kind holds every player and role");
#define MEM_EVENT PLAYER_SLOTS   // a pair memory's kind for the event that opened an exchange (a speaker's is its number)
internal int g_llm_mem_player;
internal struct mem g_self_hist[PLAYER_SLOTS];
internal void self_add(int ai, int role, int other, const char *text) {
    if (ai < 1 || ai > PLAYERS_MAX || other < 0 || other > PLAYERS_MAX || !g_players[ai]) return;   // only the AIs remember
    mem_add(&g_self_hist[ai], role << MEM_WITH_BITS | other, text);
}
internal struct mem g_pair_hist[PLAYER_SLOTS][PLAYER_SLOTS];   // [lo][hi]: kind = the speaker, MEM_EVENT the event that opened an exchange
internal struct { int a, b, turn; uint32_t t; } g_talk;   // a 0: none running
internal struct { int a, b; char sit[400], ev[400], fixed[256]; uint32_t t; } g_talk_wait[4];
internal uint32_t g_talk_started;   // game time the last exchange started
internal unsigned g_talk_n_ex, g_talk_n_msg, g_talk_n_fail, g_talk_n_drop;
internal void pair_add(int a, int b, int who, const char *text) {
    if (g_llm_mem_player) {   // in both memories, each from its side
        if (who >= MEM_EVENT) { self_add(a, 3, b, text); self_add(b, 3, a, text); }
        else { int o = who == a ? b : a; self_add(who, 1, o, text); self_add(o, 0, who, text); }
        return;
    }
    int lo = a < b ? a : b, hi = a < b ? b : a;
    if (lo < 0 || hi > PLAYERS_MAX) return;
    mem_add(&g_pair_hist[lo][hi], who, text);
}

// the AI's exchange with the local player: his chat lines (role 0, user), its lines to him (1, assistant) and events
// between them (2: tributes, declarations, its decisions - a user message in brackets)
internal struct mem g_llm_hist[PLAYER_SLOTS];   // kind = the role
internal int g_llm_last_ai;                       // the AI that last said something to the local player
internal uint32_t g_llm_last_t;

internal void llm_hist_add(int ai, int role, const char *text) {
    if (ai < 0 || ai > PLAYERS_MAX) return;
    if (g_llm_mem_player) { self_add(ai, role, pslot(own_player()), text); return; }
    mem_add(&g_llm_hist[ai], role, text);
}
// the memories for the saved game: records {0 = with the local player / 1 = a pair / 2 = an AI's own (memory_mode=player),
// a, b, count (4 bytes)} then each entry {kind, length, text} - malloc'd, *size its length (NULL: nothing to keep).
// The first record is {3, MEM_FORMAT, the saving build's PLAYER_SLOTS, 0}: a save without it is of before 16 players
// (2026-12-18), its self memories' kinds role << 4 | the other, a pair's event 16 (an older build reads the mark as an
// empty pair's record).
#define MEM_FORMAT 2
#define MEM_RECS (PLAYER_SLOTS + PLAYER_SLOTS * PLAYER_SLOTS + PLAYER_SLOTS)
internal struct mem *mem_rec(int i) {   // record i: by player with the local player, then the pairs, then the AIs' own
    const int P = PLAYER_SLOTS;
    return i < P ? &g_llm_hist[i] : i < P + P * P ? &g_pair_hist[(i - P) / P][(i - P) % P] : &g_self_hist[i - P - P * P];
}
internal uint8_t *llm_mem_save(uint32_t *size) {
    const int P = PLAYER_SLOTS;
    uint32_t cap = 7, o = 0;
    for (int i = 0; i < MEM_RECS; i++) {
        const struct mem *m = mem_rec(i);
        cap += 7;
        for (int e = 0; e < m->n; e++) cap += 3 + (uint32_t)strlen(m->text[e]);
    }
    uint8_t *p = malloc(cap);
    if (!p) { *size = 0; return NULL; }
    p[o++] = 3, p[o++] = MEM_FORMAT, p[o++] = PLAYER_SLOTS;
    memset(p + o, 0, 4);
    o += 4;
    for (int i = 0; i < MEM_RECS; i++) {
        const struct mem *m = mem_rec(i);
        if (!m->n) continue;
        p[o++] = i < P ? 0 : i < P + P * P ? 1 : 2;
        p[o++] = (uint8_t)(i < P ? i : i < P + P * P ? (i - P) / P : i - P - P * P);
        p[o++] = (uint8_t)(i < P || i >= P + P * P ? 0 : (i - P) % P);
        memcpy(p + o, &m->n, 4);
        o += 4;
        for (int e = 0; e < m->n; e++) {
            uint32_t len = (uint32_t)strlen(m->text[e]);
            p[o++] = m->kind[e];
            p[o++] = (uint8_t)(len & 255);
            p[o++] = (uint8_t)(len >> 8);
            memcpy(p + o, m->text[e], len);
            o += len;
        }
    }
    *size = o;
    return p;
}
internal void llm_mem_load(const uint8_t *p, uint32_t size) {   // (after llm_new_game emptied them)
    uint32_t o = 0;
    int entries = 0, with_bits = 4, event = 16;   // a save of before 16 players (no mark): its kinds as they were then
    if (size >= 7 && p[0] == 3) {
        if (p[1] != MEM_FORMAT) { if (g_log) fprintf(g_log, "# llm: the save's memories are of another format - none restored\n"); return; }
        with_bits = MEM_WITH_BITS, event = p[2], o = 7;
    }
    while (o + 7 <= size) {
        int what = p[o], n;
        unsigned a = pslot(p[o + 1]), b = pslot(p[o + 2]);
        memcpy(&n, p + o + 3, 4);
        o += 7;
        struct mem *m = what == 2 ? &g_self_hist[a] : what ? &g_pair_hist[a][b] : &g_llm_hist[a];
        for (int e = 0; e < n && o + 3 <= size; e++) {
            int kind = p[o], with = what == 2 ? kind & ((1 << with_bits) - 1) : 0;
            uint32_t len = (uint32_t)(p[o + 1] | p[o + 2] << 8);
            o += 3;
            if (o + len > size || len >= MEM_LEN) return;
            char t[MEM_LEN];
            memcpy(t, p + o, len);
            t[len] = 0;
            o += len;
            if (what == 2) kind = (kind >> with_bits) << MEM_WITH_BITS | with;   // (the other player's bits as this build has them)
            else if (what == 1 && kind >= event) kind = MEM_EVENT;
            if ((what == 2 && with >= PLAYER_SLOTS) || (what == 1 && kind > PLAYERS_MAX && kind != MEM_EVENT)) continue;   // a player this build doesn't have
            mem_add(m, kind, t);   // a smaller memory now: the oldest drop out
            entries++;
        }
    }
    if (g_log) fprintf(g_log, "# llm: memories restored, %d entries (memory %d)\n", entries, g_llm_memory);
}

internal void llm_new_game(void) {
    os_atomic_inc(&g_llm_gen);
    for (int i = 0; i < PLAYER_SLOTS; i++) g_llm_hist[i].n = 0;   // (their room stays for the next game)
    g_llm_last_ai = 0;
    g_llm_last_t = 0;
    g_llm_told = g_llm_told_fail = 0;
    g_llm_off_told = 0;
    memset(g_llm_paid_t, 0, sizeof g_llm_paid_t);
    memset(g_llm_tr_t, 0, sizeof g_llm_tr_t);
    for (int i = 0; i < PLAYER_SLOTS * PLAYER_SLOTS; i++) g_pair_hist[i / PLAYER_SLOTS][i % PLAYER_SLOTS].n = 0;
    for (int i = 0; i < PLAYER_SLOTS; i++) g_self_hist[i].n = 0;
    memset(&g_talk, 0, sizeof g_talk);
    memset(g_talk_wait, 0, sizeof g_talk_wait);
    memset(g_pair_last, 0, sizeof g_pair_last);
    g_talk_started = 0;
}
// an event between AI ai and the local player, for the model's memory of the exchange
internal void llm_happened(int ai, const char *fmt, ...) {
    if (!g_llm_on || ai < 1 || ai > PLAYERS_MAX) return;
    char t[LLM_MAXLEN + 32];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(t, sizeof t, fmt, ap);
    va_end(ap);
    llm_hist_add(ai, 2, t);
}

// ---- JSON out: a growing buffer; strings in the game's code page, written as ASCII (\u escapes) ----
struct sbuf { char *p; size_t n, cap; };
internal void sb_put(struct sbuf *b, const char *s, size_t n) {
    if (b->n + n + 1 > b->cap) {
        size_t c = b->cap ? b->cap * 2 : 4096;
        while (c < b->n + n + 1) c *= 2;
        char *q = realloc(b->p, c);
        if (!q) return;
        b->p = q;
        b->cap = c;
    }
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}
internal void sb_puts(struct sbuf *b, const char *s) { sb_put(b, s, strlen(s)); }
internal PRINTF_LIKE(2, 3) void sb_printf(struct sbuf *b, const char *fmt, ...) {
    char t[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(t, sizeof t, fmt, ap);
    va_end(ap);
    if (n > 0) sb_put(b, t, (size_t)n < sizeof t ? (size_t)n : sizeof t - 1);
}
internal void sb_json(struct sbuf *b, const char *acp) {   // a JSON string literal
#ifdef CP_SYSTEM
    int n = MultiByteToWideChar(CP_ACP, 0, acp, -1, NULL, 0);
#else
    int n = cp_acp_to_w(acp, NULL, 0);   // (persona.c: Windows-1252, the code page of OpenEE64's builds)
#endif
    WCHAR *w = n > 0 ? malloc((size_t)n * sizeof *w) : NULL;
    sb_puts(b, "\"");
#ifdef CP_SYSTEM
    if (w && MultiByteToWideChar(CP_ACP, 0, acp, -1, w, n))
#else
    if (w && cp_acp_to_w(acp, w, n))
#endif
        for (WCHAR *c = w; *c; c++) {
            char t[8];
            if (*c == '"' || *c == '\\') { t[0] = '\\'; t[1] = (char)*c; sb_put(b, t, 2); }
            else if (*c == '\n') sb_puts(b, "\\n");
            else if (*c >= 0x20 && *c < 0x7F) { t[0] = (char)*c; sb_put(b, t, 1); }
            else { snprintf(t, sizeof t, "\\u%04x", (unsigned)*c); sb_puts(b, t); }
        }
    free(w);
    sb_puts(b, "\"");
}
internal void sb_msg(struct sbuf *b, const char *role, const char *text) {
    sb_printf(b, "%s{\"role\":\"%s\",\"content\":", b->p && b->p[b->n - 1] == '}' ? "," : "", role);
    sb_json(b, text);
    sb_puts(b, "}");
}

// ---- JSON in: the first "content" string after "choices" (OpenAI chat answer), as UTF-16 ----
internal int hex4(const char *s) {   // -1: not 4 hex digits (an answer that ends inside one: not read past its end)
    int v = 0;
    for (int i = 0; i < 4; i++) {
        char c = s[i];
        int x = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (x < 0) return -1;
        v = v * 16 + x;
    }
    return v;
}
// the value of "key" in the answer (the first one), past the colon - NULL: not there
internal const char *json_value(const char *resp, const char *key) {
    char k[48];
    snprintf(k, sizeof k, "\"%s\"", key);
    const char *s = strstr(resp, k);
    if (!s) return NULL;
    s += strlen(k);
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (*s++ != ':') return NULL;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    return s;
}
internal int json_content(const char *resp, WCHAR *out, int cap) {
    const char *s = strstr(resp, "\"choices\"");
    s = s ? strstr(s, "\"content\"") : NULL;
    if (!s) return 0;
    s += 9;
    while (*s == ' ' || *s == ':' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (*s != '"') return 0;   // null: nothing said
    s++;
    // collect UTF-8 bytes (escapes as UTF-16 directly), then convert runs
    int o = 0;
    char u8[8];
    int nu8 = 0;
    for (; *s && *s != '"' && o < cap - 2; s++) {
        WCHAR wc = 0;
        int have = 0;
        if (*s == '\\') {
            s++;
            switch (*s) {
            case 'n': case 'r': case 't': wc = ' '; break;
            case 'u': { int v = hex4(s + 1); if (v < 0) return 0; wc = (WCHAR)v; s += 4; break; }
            case 0: return 0;
            default: wc = (WCHAR)(unsigned char)*s;
            }
            have = 1;
        } else if ((unsigned char)*s < 0x80) { wc = (WCHAR)*s; have = 1; }
        else {   // a UTF-8 sequence
            u8[nu8++] = *s;
            int need = (u8[0] & 0xE0) == 0xC0 ? 2 : (u8[0] & 0xF0) == 0xE0 ? 3 : 4;
            if (nu8 == need || nu8 == (int)sizeof u8) {
#ifdef CP_SYSTEM
                o += MultiByteToWideChar(CP_UTF8, 0, u8, nu8, out + o, cap - 2 - o);
#else
                o += cp_utf8_to_w(u8, nu8, out + o, cap - 2 - o, 0);
#endif
                nu8 = 0;
            }
            continue;
        }
        if (have) { nu8 = 0; out[o++] = wc; }
    }
    out[o] = 0;
    return 1;
}

// ---- tool calls: in "tool_calls" (OpenAI), else written into the content ({"name": ..., "arguments": ...}, also
// inside <tool_call> markup - some servers pass a model's call on as text). Names and argument numbers, escaped or not.
internal const char *const k_tool_name[TOOLS] = { "make_peace", "declare_war", "send_tribute", "refuse_offer", "capitulate",
                                                  "propose_treaty", "accept_treaty" };
// where "key": (or \"key\":) has its value, NULL none
internal const char *json_key_value(const char *s, const char *end, const char *key) {
    size_t kl = strlen(key);
    for (const char *p = s; p && p < end; p++) {
        p = strstr(p, key);
        if (!p || p >= end) return NULL;
        const char *q = p + kl;
        if (p > s && (cp_alpha(p[-1]) || p[-1] == '_')) continue;
        while (q < end && (*q == '\\' || *q == '"' || *q == ' ')) q++;
        if (q >= end || *q != ':') continue;
        q++;
        while (q < end && (*q == ' ' || *q == '\\' || *q == '"')) q++;
        return q;
    }
    return NULL;
}
internal int json_num_key(const char *s, const char *end, const char *key) {   // "key": 123, else 0
    const char *v = json_key_value(s, end, key);
    return v ? atoi(v) : 0;
}
internal int json_flag_key(const char *s, const char *end, const char *key) {   // "key": true (or a number but 0), else 0
    const char *v = json_key_value(s, end, key);
    return v && (*v == 't' || (*v >= '1' && *v <= '9'));
}
internal void json_tools(const char *resp, struct llm_job *j) {
    const char *s = strstr(resp, "\"choices\""), *end;
    if (!s) return;
    const char *tc = strstr(s, "\"tool_calls\"");
    if (tc) { s = tc; end = s + strlen(s); }
    else {   // the content string only (not a reasoning text that may name the tools)
        s = strstr(s, "\"content\"");
        if (!s) return;
        s += 9;
        while (*s && *s != '"' && *s != 'n') s++;
        if (*s != '"') return;
        end = ++s;
        while (*end && *end != '"') end += *end == '\\' && end[1] ? 2 : 1;
    }
    for (const char *p = s; p < end;) {
        const char *n = strstr(p, "name");
        if (!n || n >= end) break;
        const char *q = n + 4;
        p = q;
        while (q < end && (*q == '\\' || *q == '"' || *q == ' ')) q++;
        if (q >= end || *q != ':') continue;
        q++;
        while (q < end && (*q == ' ' || *q == '\\' || *q == '"')) q++;
        const char *next = strstr(q, "name");
        if (!next || next > end) next = end;
        for (int t = 0; t < TOOLS; t++) {
            size_t tl = strlen(k_tool_name[t]);
            const char *at = q;
            if (!strncmp(at, "functions.", 10)) at += 10;
            if (strncmp(at, k_tool_name[t], tl) || cp_alpha(at[tl]) || at[tl] == '_') continue;
            j->act |= 1 << t;
            if (t == 2) {
                static const char *const res[5] = { "food", "wood", "stone", "gold", "iron" };
                for (int r = 0; r < 5; r++) j->amt[2 + r] += json_num_key(at + tl, next, res[r]);
            }
            if (t == 5) {
                static const char *const give[5] = { "give_food", "give_wood", "give_stone", "give_gold", "give_iron" };
                static const char *const want[5] = { "want_food", "want_wood", "want_stone", "want_gold", "want_iron" };
                for (int r = 0; r < 5; r++) {
                    j->tr_give[2 + r] += json_num_key(at + tl, next, give[r]);
                    j->tr_want[2 + r] += json_num_key(at + tl, next, want[r]);
                }
                j->tr_peace |= json_flag_key(at + tl, next, "peace");
                j->tr_ally |= json_flag_key(at + tl, next, "alliance");
            }
        }
    }
}

// the answer as a chat line: no reasoning, no *actions*, no quotes or name prefix, one line, at most LLM_MAXLEN
// characters, in the game's code page
#ifndef _WIN32
// the answer's UTF-16 off Windows, where wchar_t (and so wcsstr, wcslen, L"") is 4 bytes: what = ASCII's first
// place in w, NULL none; w's length; w the same as ASCII what, case ignored
internal WCHAR *llm_wfind(const WCHAR *w, const char *what) {
    for (; *w; w++) {
        size_t i = 0;
        while (what[i] && w[i] == (unsigned char)what[i]) i++;
        if (!what[i]) return (WCHAR *)w;
    }
    return NULL;
}
internal size_t llm_wlen(const WCHAR *w) {
    size_t n = 0;
    while (w[n]) n++;
    return n;
}
internal int llm_wis(const WCHAR *w, const char *what) {
    for (; *what; w++, what++)
        if (*w >= 0x80 || x_tolower(*w) != x_tolower((unsigned char)*what)) return 0;
    return !*w;
}
#endif
internal void llm_clean(const WCHAR *in, const char *speaker, char *out, int cap) {
#ifdef _WIN32
    const WCHAR *think = wcsstr(in, L"</think>");
#else
    const WCHAR *think = llm_wfind(in, "</think>");
#endif
    if (think) in = think + 8;
    WCHAR w[1024];
    int o = 0, star = 0;
    for (const WCHAR *c = in; *c && o < 1000; c++) {
        WCHAR ch = *c;
        if (ch == '*') { star = !star; continue; }   // *smiles* - stage directions
        if (star) continue;
        if (ch == 0x2018 || ch == 0x2019 || ch == 0x201A) ch = '\'';
        else if (ch == 0x201C || ch == 0x201D || ch == 0x201E || ch == 0xAB || ch == 0xBB || ch == '"') continue;
        else if (ch == 0x2013 || ch == 0x2014) ch = '-';
        else if (ch == 0x2026) { if (o < 997) { w[o++] = '.'; w[o++] = '.'; } ch = '.'; }
        else if (ch < 0x20 || ch == 0xA0) ch = ' ';
        else if (ch >= 0x2000 || (ch >= 0xD800 && ch <= 0xDFFF)) continue;   // emojis, symbols
        if (ch == ' ' && (!o || w[o - 1] == ' ')) continue;
        w[o++] = ch;
    }
    while (o && w[o - 1] == ' ') o--;
    w[o] = 0;
    char a[4 * sizeof w / sizeof *w];   // a double-byte code page takes 2 bytes a character (1000 of them did not fit 1024)
#ifdef CP_SYSTEM
    int n = WideCharToMultiByte(CP_ACP, 0, w, -1, a, sizeof a, "?", NULL);
#else
    int n = cp_w_to_acp(w, -1, a, sizeof a);
#endif
    if (n <= 0) { out[0] = 0; return; }
    char *s = a;
    char *colon = strchr(s, ':');   // "Khan Temur: ..." - a name prefix
    if (colon && colon - s < 40 && speaker && *speaker) {
        char pre[48];
        os_strcpyn(pre, s, (int)(colon - s) + 1 < (int)sizeof pre ? (int)(colon - s) + 1 : (int)sizeof pre);
        if (strstr(speaker, pre) || strstr(pre, speaker)) { s = colon + 1; while (*s == ' ') s++; }
    }
    int len = os_strlen(s);
    if (len > LLM_MAXLEN) {   // the last sentence end that fits, else the last space
        int cut = 0;
        for (int i = LLM_MAXLEN - 1; i > LLM_MAXLEN / 3 && !cut; i--)
            if ((s[i] == '.' || s[i] == '!' || s[i] == '?') && s[i + 1] == ' ') cut = i + 1;
        for (int i = LLM_MAXLEN - 3; i > LLM_MAXLEN / 3 && !cut; i--)
            if (s[i] == ' ') { s[i] = '.'; s[i + 1] = '.'; s[i + 2] = '.'; cut = i + 3; }
        if (!cut)   // neither: at the last character boundary that fits (a double-byte lead byte not cut off its trail byte)
            for (int step; s[cut] && cut + (step = cp_lead_byte((BYTE)s[cut]) && s[cut + 1] ? 2 : 1) <= LLM_MAXLEN; ) cut += step;
        s[cut] = 0;
    }
    os_strcpyn(out, s, cap);
}

// ---- the worker: one request at a time ----
internal void llm_fail(struct llm_job *j, const char *what, DWORD err, int down) {
    snprintf(g_llm_last_err, sizeof g_llm_last_err, "%s (error %lu)", what, (unsigned long)err);
    if (down) { g_llm_down_until = os_ticks() + 60000; os_atomic_xchg(&g_llm_fail_note, 1); }
    SET_STATE(j, J_FAILED);
}
// fallback=pause: a server that can't be reached or doesn't answer is tried again (llm_post) instead of failing
internal int llm_retry(struct llm_job *j, const char *what, DWORD err) {
    if (!llm_waits() || j->gen != g_llm_gen) return 0;
    snprintf(g_llm_last_err, sizeof g_llm_last_err, "%s (error %lu)", what, (unsigned long)err);
    os_atomic_xchg(&g_llm_unreach, 1);
    return 1;
}
#ifdef _WIN32
internal void llm_post(struct llm_job *j, DWORD wait_ms) {
    DWORD limit = (DWORD)g_llm_timeout * 1000u, t = GetTickCount();
    int retry = 0;
again:
    if (llm_waits()) wait_ms = 0;   // it waits as long as it takes (the game pauses: llm_wait_tick)
    if (wait_ms >= limit - 500) { g_llm_n_late++; snprintf(g_llm_last_err, sizeof g_llm_last_err, "waited too long"); SET_STATE(j, J_FAILED); return; }
    DWORD left = llm_waits() ? 600000u : limit - wait_ms;
    HINTERNET ses = WinHttpOpen(L"eeaimod", WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    HINTERNET con = ses ? WinHttpConnect(ses, g_llm_host, g_llm_port, 0) : NULL;
    HINTERNET req = con ? WinHttpOpenRequest(con, L"POST", g_llm_path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                             g_llm_https ? WINHTTP_FLAG_SECURE : 0) : NULL;
    if (!req) { if (llm_retry(j, "open", GetLastError())) retry = 1; else llm_fail(j, "open", GetLastError(), 1); goto done; }
    WinHttpSetTimeouts(req, 3000, 3000, (int)left, (int)left);
    WCHAR hdr[300] = L"Content-Type: application/json\r\n";
    if (g_llm_key[0]) {
        WCHAR k[160];
        MultiByteToWideChar(CP_ACP, 0, g_llm_key, -1, k, 160);
        lstrcatW(hdr, L"Authorization: Bearer ");
        lstrcatW(hdr, k);
        lstrcatW(hdr, L"\r\n");
    }
    DWORD blen = (DWORD)strlen(j->body);
    if (!WinHttpSendRequest(req, hdr, (DWORD)-1, j->body, blen, blen, 0)) {
        DWORD e = GetLastError();
        if (llm_retry(j, e == ERROR_WINHTTP_TIMEOUT ? "no answer in time" : "cannot connect", e)) retry = 1;
        else llm_fail(j, e == ERROR_WINHTTP_TIMEOUT ? "no answer in time" : "cannot connect", e, e != ERROR_WINHTTP_TIMEOUT);
        goto done;
    }
    if (!WinHttpReceiveResponse(req, NULL)) {
        DWORD e = GetLastError();
        if (e == ERROR_WINHTTP_TIMEOUT) g_llm_n_late++;
        if (llm_retry(j, e == ERROR_WINHTTP_TIMEOUT ? "no answer in time" : "no response", e)) retry = 1;
        else llm_fail(j, e == ERROR_WINHTTP_TIMEOUT ? "no answer in time" : "no response", e, e != ERROR_WINHTTP_TIMEOUT);
        goto done;
    }
    InterlockedExchange(&g_llm_unreach, 0);
    DWORD code = 0, csz = sizeof code;
    WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &code, &csz,
                        WINHTTP_NO_HEADER_INDEX);
    struct sbuf r = { 0 };
    for (;;) {
        DWORD avail = 0, got = 0;
        if (!WinHttpQueryDataAvailable(req, &avail) || !avail || r.n > (1u << 20)) break;
        char tmp[8192];
        if (avail > sizeof tmp) avail = sizeof tmp;
        if (!WinHttpReadData(req, tmp, avail, &got) || !got) break;
        sb_put(&r, tmp, got);
    }
    static WCHAR w[4096];
    char *nt = strstr(j->body, LLM_NO_THINK);
    if ((code == 400 || code == 422) && r.p && strstr(r.p, "reasoning") && nt) {   // the server doesn't know the field
        memmove(nt, nt + strlen(LLM_NO_THINK), strlen(nt + strlen(LLM_NO_THINK)) + 1);
        InterlockedExchange(&g_llm_effort_refused, 1);
        free(r.p);
        WinHttpCloseHandle(req);
        WinHttpCloseHandle(con);
        WinHttpCloseHandle(ses);
        req = con = ses = NULL;
        wait_ms += GetTickCount() - t;
        t = GetTickCount();
        goto again;
    }
    int has = code == 200 && r.p && json_content(r.p, w, 4096);
    if (code == 200 && r.p && j->tools) {
        json_tools(r.p, j);
        if (!has) w[0] = 0;
        WCHAR *mark = wcsstr(w, L"<tool_call>");   // a call written as text: not said
        if (!mark) mark = wcsstr(w, L"{\"name\"");
        if (mark && j->act) *mark = 0;
        // a tool's name in the words ("... make_peace()" - Orion wrote it without calling it): never said
        static const WCHAR *const names[] = { L"make_peace", L"declare_war", L"send_tribute", L"refuse_offer", L"[call",
                                              L"<tool", L"<|" };   // also half-written calls ("... [call")
        for (size_t n = 0; n < sizeof names / sizeof *names; n++)
            if ((mark = wcsstr(w, names[n])) != NULL) *mark = 0;
        size_t wl = wcslen(w);   // "... ohne Bedingungen. call" - the rest of a call
        while (wl && w[wl - 1] == ' ') w[--wl] = 0;
        if (wl >= 5 && !_wcsicmp(w + wl - 4, L"call") && w[wl - 5] == ' ') w[wl - 5] = 0;
        has = 1;
    }
    if (!has) {
        if (r.p) { char *nl; for (nl = r.p; *nl; nl++) if (*nl == '\r' || *nl == '\n') *nl = ' '; }
        snprintf(g_llm_last_err, sizeof g_llm_last_err, "HTTP %lu: %.120s", code, r.p ? r.p : "");
        InterlockedCompareExchange(&g_llm_fail_note, 2, 0);   // this answer only (the server is there)
        SET_STATE(j, J_FAILED);
    } else {
        llm_clean(w, j->speaker, j->reply, sizeof j->reply);
        j->ms = GetTickCount() - t;
        const char *fr = json_value(r.p, "finish_reason"), *rc = json_value(r.p, "reasoning_content");
        int len = fr && !strncmp(fr, "\"length\"", 8);   // cut off at max_tokens
        // a move of the rules (decide 3) is told "call no tool and write nothing" for no: an empty answer that ended by
        // itself is that no, not a failure (LM Studio sends an empty "reasoning_content" with every answer)
        int no = !j->reply[0] && !j->act && j->decide == 3 && !len;
        if (!j->reply[0] && !j->act && !no) {
            int rea = rc && *rc == '"' && rc[1] != '"';   // it did think
            snprintf(g_llm_last_err, sizeof g_llm_last_err, rea ? "the model only thought, no answer%s - [llm] llm_think=0, or "
                     "more max_tokens" : "an empty answer%s", len ? " (max_tokens reached)" : "");
            InterlockedCompareExchange(&g_llm_fail_note, 2, 0);
        }
        SET_STATE(j, j->reply[0] || j->act || no ? J_DONE : J_FAILED);
    }
    free(r.p);
done:
    if (req) WinHttpCloseHandle(req);
    if (con) WinHttpCloseHandle(con);
    if (ses) WinHttpCloseHandle(ses);
    if (retry) {   // fallback=pause: again in 5 s, until it answers (or a new game drops the job)
        retry = 0;
        Sleep(5000);
        t = GetTickCount();
        goto again;
    }
}
#else   // Linux, macOS: no WinHTTP - the request over a socket (llm_http), the answer read as above

// One POST of body to the url's server, plain http (the mod has no TLS of its own: llm_install turns https down
// here): HTTP/1.0, so the server answers in one piece and closes; connecting gets 3 s and sending and each wait for
// the answer `left` ms, as WinHTTP's timeouts above. The status into *code, the body (about 1 MB at most) into r;
// LLM_H_OK, else what failed, *err its errno (getaddrinfo's code for a name it can't find)
enum { LLM_H_OK, LLM_H_CONNECT, LLM_H_SEND_LATE, LLM_H_LATE, LLM_H_NONE };
internal int llm_http(const char *body, DWORD left, int *code, struct sbuf *r, DWORD *err) {
    char port[16];
    snprintf(port, sizeof port, "%d", g_llm_port);
    struct addrinfo hints, *ai = NULL;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    int e = getaddrinfo(g_llm_host, port, &hints, &ai), s = -1;
    if (e) { *err = (DWORD)e; return LLM_H_CONNECT; }
    for (struct addrinfo *a = ai; a && s < 0; a = a->ai_next) {
        if ((s = socket(a->ai_family, a->ai_socktype, a->ai_protocol)) < 0) { e = errno; continue; }
        int fl = fcntl(s, F_GETFL, 0);
        fcntl(s, F_SETFL, fl | O_NONBLOCK);   // a connect that can be given up after 3 s
        int ok = !connect(s, a->ai_addr, a->ai_addrlen);
        e = ok ? 0 : errno;
        if (!ok && e == EINPROGRESS) {
            struct pollfd p = { s, POLLOUT, 0 };
            socklen_t el = sizeof e;
            int ready = poll(&p, 1, 3000);
            e = ETIMEDOUT;
            ok = ready == 1 && !getsockopt(s, SOL_SOCKET, SO_ERROR, &e, &el) && !e;
        }
        fcntl(s, F_SETFL, fl);
        if (!ok) { close(s); s = -1; }
    }
    freeaddrinfo(ai);
    if (s < 0) { *err = (DWORD)e; return LLM_H_CONNECT; }
    struct timeval tv;
    tv.tv_sec = (time_t)(left / 1000u);
    tv.tv_usec = (suseconds_t)(left % 1000u * 1000u);
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
#ifdef SO_NOSIGPIPE   // macOS: a connection the server closed is an error of send, not the signal that ends the game
    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
#ifdef MSG_NOSIGNAL
    int flags = MSG_NOSIGNAL;   // Linux: the same, a send at a time
#else
    int flags = 0;
#endif
    struct sbuf q = { 0 };
    sb_printf(&q, strchr(g_llm_host, ':') ? "POST %s HTTP/1.0\r\nHost: [%s]:%d\r\n"   // an IPv6 address in [ ]
                                          : "POST %s HTTP/1.0\r\nHost: %s:%d\r\n", g_llm_path, g_llm_host, g_llm_port);
    sb_printf(&q, "Content-Type: application/json\r\nContent-Length: %u\r\n", (unsigned)strlen(body));
    if (g_llm_key[0]) sb_printf(&q, "Authorization: Bearer %s\r\n", g_llm_key);
    sb_puts(&q, "Connection: close\r\n\r\n");
    sb_puts(&q, body);
    int got = q.p ? LLM_H_OK : LLM_H_CONNECT;
    *err = 0;
    for (size_t o = 0; q.p && o < q.n; ) {
        ssize_t k = send(s, q.p + o, q.n - o, flags);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) {
            got = errno == EAGAIN || errno == EWOULDBLOCK ? LLM_H_SEND_LATE : LLM_H_CONNECT;
            *err = (DWORD)errno;
            break;
        }
        o += (size_t)k;
    }
    free(q.p);
    size_t head = 0;   // the headers' length: the body after them
    while (got == LLM_H_OK && r->n <= (1u << 20)) {
        char tmp[8192];
        ssize_t k = recv(s, tmp, sizeof tmp, 0);
        if (k == 0) break;   // the server closed: the whole answer
        if (k < 0 && errno == EINTR) continue;
        if (k < 0) {
            if (!head) { got = errno == EAGAIN || errno == EWOULDBLOCK ? LLM_H_LATE : LLM_H_NONE; *err = (DWORD)errno; }
            break;
        }
        sb_put(r, tmp, (size_t)k);
        const char *he = !head && r->p ? strstr(r->p, "\r\n\r\n") : NULL;
        if (he) head = (size_t)(he - r->p) + 4;
    }
    close(s);
    if (got == LLM_H_OK && !head) got = LLM_H_NONE;   // closed before the headers were whole
    if (got != LLM_H_OK) return got;
    const char *sp = strchr(r->p, ' ');
    *code = sp && sp < r->p + head ? atoi(sp + 1) : 0;
    int chunked = 0;   // a server that sends chunks all the same: the pieces put together
    for (const char *l = r->p; l < r->p + head; ) {
        const char *end = strstr(l, "\r\n");
        if (!end) break;
        if (!os_strnicmp(l, "transfer-encoding:", 18))
            for (const char *c = l + 18; c + 7 <= end && !chunked; c++) chunked = !os_strnicmp(c, "chunked", 7);
        l = end + 2;
    }
    char *p = r->p + head, *end = r->p + r->n;
    size_t o = 0;
    if (!chunked) memmove(r->p, p, o = (size_t)(end - p));
    else while (p < end) {   // each: its size in hex and a line end, its bytes, a line end; size 0 the last
        char *x;
        unsigned long n = strtoul(p, &x, 16);
        char *data = strstr(x, "\r\n");
        if (!n || !data || n > (unsigned long)(end - data - 2)) break;
        memmove(r->p + o, data + 2, n);
        o += n;
        p = data + 2 + n + 2;
    }
    r->n = o;
    r->p[o] = 0;
    return LLM_H_OK;
}
internal void llm_post(struct llm_job *j, DWORD wait_ms) {
    DWORD limit = (DWORD)g_llm_timeout * 1000u, t = os_ticks();
    int retry = 0;
again:
    if (llm_waits()) wait_ms = 0;   // it waits as long as it takes (the game pauses: llm_wait_tick)
    if (wait_ms >= limit - 500) {
        g_llm_n_late++;
        snprintf(g_llm_last_err, sizeof g_llm_last_err, "waited too long");
        SET_STATE(j, J_FAILED);
        return;
    }
    DWORD left = llm_waits() ? 600000u : limit - wait_ms, err = 0;
    int code = 0;
    struct sbuf r = { 0 };
    int got = llm_http(j->body, left, &code, &r, &err);
    if (got != LLM_H_OK) {   // as WinHTTP's: a timeout is no answer in time (the server is there), else it is down
        const char *what = got == LLM_H_CONNECT ? "cannot connect" : got == LLM_H_NONE ? "no response"
                         : "no answer in time";
        if (got == LLM_H_LATE) g_llm_n_late++;
        if (llm_retry(j, what, err)) retry = 1;
        else llm_fail(j, what, err, got == LLM_H_CONNECT || got == LLM_H_NONE);
        free(r.p);
        goto done;
    }
    os_atomic_xchg(&g_llm_unreach, 0);
    static WCHAR w[4096];
    char *nt = strstr(j->body, LLM_NO_THINK);
    if ((code == 400 || code == 422) && r.p && strstr(r.p, "reasoning") && nt) {   // the server doesn't know the field
        memmove(nt, nt + strlen(LLM_NO_THINK), strlen(nt + strlen(LLM_NO_THINK)) + 1);
        os_atomic_xchg(&g_llm_effort_refused, 1);
        free(r.p);
        wait_ms += os_ticks() - t;
        t = os_ticks();
        goto again;
    }
    int has = code == 200 && r.p && json_content(r.p, w, 4096);
    if (code == 200 && r.p && j->tools) {
        json_tools(r.p, j);
        if (!has) w[0] = 0;
        WCHAR *mark = llm_wfind(w, "<tool_call>");   // a call written as text: not said
        if (!mark) mark = llm_wfind(w, "{\"name\"");
        if (mark && j->act) *mark = 0;
        // a tool's name in the words ("... make_peace()" - Orion wrote it without calling it): never said
        static const char *const names[] = { "make_peace", "declare_war", "send_tribute", "refuse_offer", "[call",
                                             "<tool", "<|" };   // also half-written calls ("... [call")
        for (size_t n = 0; n < sizeof names / sizeof *names; n++)
            if ((mark = llm_wfind(w, names[n])) != NULL) *mark = 0;
        size_t wl = llm_wlen(w);   // "... ohne Bedingungen. call" - the rest of a call
        while (wl && w[wl - 1] == ' ') w[--wl] = 0;
        if (wl >= 5 && llm_wis(w + wl - 4, "call") && w[wl - 5] == ' ') w[wl - 5] = 0;
        has = 1;
    }
    if (!has) {
        if (r.p) { char *nl; for (nl = r.p; *nl; nl++) if (*nl == '\r' || *nl == '\n') *nl = ' '; }
        snprintf(g_llm_last_err, sizeof g_llm_last_err, "HTTP %d: %.120s", code, r.p ? r.p : "");
        (void)os_atomic_cas(&g_llm_fail_note, 2, 0);   // this answer only (the server is there)
        SET_STATE(j, J_FAILED);
    } else {
        llm_clean(w, j->speaker, j->reply, sizeof j->reply);
        j->ms = os_ticks() - t;
        const char *fr = json_value(r.p, "finish_reason"), *rc = json_value(r.p, "reasoning_content");
        int len = fr && !strncmp(fr, "\"length\"", 8);   // cut off at max_tokens
        // a move of the rules (decide 3) is told "call no tool and write nothing" for no: an empty answer that ended by
        // itself is that no, not a failure (LM Studio sends an empty "reasoning_content" with every answer)
        int no = !j->reply[0] && !j->act && j->decide == 3 && !len;
        if (!j->reply[0] && !j->act && !no) {
            int rea = rc && *rc == '"' && rc[1] != '"';   // it did think
            snprintf(g_llm_last_err, sizeof g_llm_last_err, rea ? "the model only thought, no answer%s - [llm] "
                     "llm_think=0, or more max_tokens" : "an empty answer%s", len ? " (max_tokens reached)" : "");
            (void)os_atomic_cas(&g_llm_fail_note, 2, 0);
        }
        SET_STATE(j, j->reply[0] || j->act || no ? J_DONE : J_FAILED);
    }
    free(r.p);
done:
    if (retry) {   // fallback=pause: again in 5 s, until it answers (or a new game drops the job)
        retry = 0;
        os_sleep(5000);
        t = os_ticks();
        goto again;
    }
}
#endif
// which goes first: what the game waits for - an answer to the local player, a decision, a deed (say.h A DEED WAITS FOR ITS
// WORDS) -, then the other lines he hears, then the talks between AIs
internal int llm_rank(const struct llm_job *j) { return j->talk ? 0 : j->chat || j->decide || j->deed.again ? 2 : 1; }
internal OS_THREAD(llm_worker, arg) {
    (void)arg;
    for (;;) {
        os_event_wait(g_llm_event, 1000);
        for (;;) {
            struct llm_job *j = NULL;
            for (int i = 0; i < LLM_JOBS; i++) {   // the oldest queued one of the highest rank
                struct llm_job *c = &g_llm_jobs[i];
                if (c->state != J_QUEUED) continue;
                if (!j || llm_rank(c) > llm_rank(j) || (llm_rank(c) == llm_rank(j) && (int)(c->seq - j->seq) < 0)) j = c;
            }
            if (!j) break;
            SET_STATE(j, J_RUNNING);
            if (j->gen != g_llm_gen || (LONG)(g_llm_down_until - os_ticks()) > 0) { SET_STATE(j, J_FAILED); continue; }
            llm_post(j, os_ticks() - j->t0);
        }
    }
    return 0;
}

// ---- requests (game thread) ----
internal const char *llm_language(void) {
    static const char *const k[][2] = { { "de", "German" }, { "fr", "French" }, { "es", "Spanish" }, { "it", "Italian" },
        { "pt", "Portuguese" }, { "pl", "Polish" }, { "ru", "Russian" }, { "cs", "Czech" }, { "zh", "Chinese" },
        { "ko", "Korean" }, { "ja", "Japanese" } };
    for (size_t i = 0; i < sizeof k / sizeof *k; i++) if (!os_strnicmp(g_lang, k[i][0], 2)) return k[i][1];
    return "English";
}
// what situation k is, for pl's model (prompt sit_<line key>); in the third person for both sides of a talk between
// AIs (pair_<line key>; in the speaker's words "has betrayed you" the other's model took the betrayal for its own) -
// NULL where there is none; *vars: the names to fill it with (tpl_find)
internal const char *llm_situation(ee_player *pl, int k, const struct xvars **vars) {
    char key[64];
    os_sprintf(key, "sit_%s", k_lines[k].key);
    if (tpl_key(key) >= 0) return tpl_find(pl, key, vars);
    *vars = &g_prompt.vars;
    return k_lines[k].key;
}
internal const char *llm_event3(ee_player *pl, int k, const struct xvars **vars) {
    char key[64];
    os_sprintf(key, "pair_%s", k_lines[k].key);
    return tpl_key(key) >= 0 ? tpl_find(pl, key, vars) : NULL;
}
// append to t (cap bytes, *o used): never past the end, however long the names and lines are
internal PRINTF_LIKE(4, 5) void tcat(char *t, int *o, int cap, const char *fmt, ...) {
    if (*o >= cap - 1) return;
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(t + *o, (size_t)(cap - *o), fmt, ap);
    va_end(ap);
    if (n > 0) *o += n < cap - 1 - *o ? n : cap - 1 - *o;
}
// the system message: who the AI is, how it talks, the rules, and the game as it stands for the listener h
internal int llm_deciding(void);
internal int llm_ai_deciding(void);
// tools: -1 a line (no decision), else the TOOL_ bits offered with this request (decide mode)
internal void llm_system(struct sbuf *b, ee_player *pl, int ai, int h, int tools) {
    int decide = tools >= 0 && (g_players[pslot(h)] ? llm_ai_deciding() : llm_deciding());
    struct persona *p = persona_of(pl);
    char t[4096];
    int o = 0;
    g_xc_pl = pl;   // the expressions in the pieces: this AI towards h
    g_xc_other = player_at(h);
    tput(t, &o, sizeof t, "intro", NULL);
    if (p && p->character[0]) {   // its {words} - what its age calls its army and its weapons - filled as a prompt piece's
        struct xctx c = { 0 };
        char who[1000];
        c.pl = pl;
        c.other = player_at(h);
        c.vars[0] = &p->vars;
        x_fill(who, sizeof who, p->character, &c);
        tcat(t, &o, sizeof t, " %s", who);
    }
    tput(t, &o, sizeof t, "nature", NULL);
    // a few of its own lines, as examples of its voice: worked out as it would say them to h now (its conditions,
    // the names filled) - a situation whose line has nothing to say now is left out. Its own: its file's, else its
    // family's (a base of its own, fuchs.eeai for livia.eeai) - not mod/computer.eeai's neutral ones
    if (p) {
        char ex_text[600] = "", l[XVAL_CAP];
        int shown = 0, eo = 0;
        static const int ex[] = { L_GREETING, L_THEY_DECLARE_WAR, L_REFUSE_PEACE, L_WINNING, L_LOSING, L_UNDER_ATTACK, L_EPOCH_UP };
        for (size_t i = 0; i < sizeof ex / sizeof *ex && shown < 4; i++) {
            struct persona *q = p;
            for (int j = 0; !q->line[ex[i]] && j < p->nlayer && p->layer[j] != &g_computer && p->layer[j] != &g_prompt; j++) q = p->layer[j];
            if (!q->line[ex[i]]) continue;
            struct line_ctx lc;
            line_ctx_init(&lc, pl, player_at(h), NULL);
            if (!line_pick(q, p, ex[i], &lc.c, 0, l, sizeof l) || !l[0]) continue;
            tcat(ex_text, &eo, sizeof ex_text, "%s\"%s\"", shown ? " / " : "", l);
            shown++;
        }
        if (shown) tput(t, &o, sizeof t, "voice", "examples", ex_text, NULL);
    }
    tput(t, &o, sizeof t, "rules", "language_name", llm_language(), NULL);
    if (!decide) tput(t, &o, sizeof t, "rules_words", NULL);
    else {
        tput(t, &o, sizeof t, "rules_decide", NULL);
        if (!tools) tput(t, &o, sizeof t, "no_step", NULL);
    }
    // whose "my" is whose: the other's lines arrive as written, from their side
    if (player_at(h) && h != ai)
        tput(t, &o, sizeof t, "whose", NULL);
    if (g_llm_mem_player && player_at(h) && h != ai) tput(t, &o, sizeof t, "mem_rule", NULL);   // its notes of the others
    // the game as it stands
    void *ph = player_at(h);
    tput(t, &o, sizeof t, "game_state_me", NULL);
    if (ph && h != ai) {
        tput(t, &o, sizeof t, "game_state_other", NULL);   // stance, forces, attacks, fighting ...: mod/prompt.eeai's vars
        char terms[600];
        if (peace_terms(ai, h, terms, sizeof terms) && decide)   // the rules' verdict: advice when it decides itself
            tput(t, &o, sizeof t, "terms_advice", "terms", terms, NULL);
        else if (terms[0])   // what it would really take (the rules decide, not the model)
            tput(t, &o, sizeof t, "terms_real", "terms", terms, NULL);
        else if (TEAMS_LOCKED) tput(t, &o, sizeof t, "teams_fixed", NULL);
    }
    char list[600] = "";
    int lo = 0;
    for (int j = 1; j < nplayers() && lo < (int)sizeof list - 120; j++) {
        void *pj = player_at(j);
        if (!pj || j == ai || j == h || is_out(pj)) continue;
        if (lo) tcat(list, &lo, sizeof list, ", ");
        lo += tsub(list + lo, sizeof list - lo, stance_of(pl, j) ? "other_enemy" : "other_ally", pl, pj, NULL);
    }
    if (lo) tput(t, &o, sizeof t, "others", "list", list, NULL);
    g_xc_pl = g_xc_other = NULL;
    sb_msg(b, "system", t);
}
// memory_mode=player: AI ai's memory for a request to other - their exchange as in the other modes (its words the
// assistant's, theirs and the events user messages), all else in between as notes (mem_heard, mem_said, mem_event)
internal void self_history(struct sbuf *b, int ai, int other) {
    void *pa = player_at(ai), *po = player_at(other);
    const struct mem *m = &g_self_hist[ai];
    for (int i = 0; i < m->n; i++) {
        char u[LLM_MAXLEN + 200];
        int role = m->kind[i] >> MEM_WITH_BITS, with = MEM_WITH(m->kind[i]);
        const char *t = m->text[i];
        if (with == other) {
            if (role == 1) { sb_msg(b, "assistant", t); continue; }
            if (role == 3) {   // the event that opened an AI talk
                char ev[LLM_MAXLEN + 40];
                os_sprintf(ev, "%s.", t);
                tsub(u, sizeof u, "event", pa, po, "text", ev, NULL);
            } else tsub(u, sizeof u, role == 2 ? "event" : "writes", pa, po, "text", t, NULL);
        } else {
            ee_player *pw = player_at(with);
            if (!pw) continue;
            tsub(u, sizeof u, role == 0 ? "mem_heard" : role == 1 ? "mem_said" : "mem_event", pa, pw, "text", t, NULL);
        }
        sb_msg(b, "user", u);
    }
}
internal void llm_history(struct sbuf *b, int ai) {   // his lines framed with his name (whose "my" it is)
    ee_player *pl = player_at(ai), *ph = player_at(own_player());
    if (g_llm_mem_player) { self_history(b, ai, pslot(own_player())); return; }
    for (int i = 0; i < g_llm_hist[ai].n; i++) {
        char u[LLM_MAXLEN + 120];
        if (g_llm_hist[ai].kind[i] == 1) { sb_msg(b, "assistant", g_llm_hist[ai].text[i]); continue; }
        if (g_llm_hist[ai].kind[i] == 2) {
            tsub(u, sizeof u, "event", pl, ph, "text", g_llm_hist[ai].text[i], NULL);
            sb_msg(b, "user", u);
            continue;
        }
        tsub(u, sizeof u, "writes", pl, ph, "text", g_llm_hist[ai].text[i], NULL);
        sb_msg(b, "user", u);
    }
}
// the tools offered (TOOL_ bits), for player h
internal void sb_tool(struct sbuf *b, const char *name, const char *desc, const char *params) {
    sb_printf(b, "%s{\"type\":\"function\",\"function\":{\"name\":\"%s\",\"description\":", b->p[b->n - 1] == '[' ? "" : ",", name);
    sb_json(b, desc);
    sb_printf(b, ",\"parameters\":%s}}", params);
}
// AI DECIDE: h's offer to AI ai stands and ai may take it - 0 an alliance, 1 a capitulation; -1 none
internal int pair_accept(int ai, int h) {
    ee_player *pl = player_at(ai), *ph = player_at(h);
    if (!pl || !ph || is_out(pl) || is_out(ph) || !g_offer_t[h][ai] || (g_offer_kind[h][ai] > 1 && g_offer_kind[h][ai] != 7) || (g_llm_constrained && is_vassal(ai))) return -1;
    g_veto_quiet = 1;
    int veto = block_veto(ai, h, game_time(), NULL);
    g_veto_quiet = 0;
    return veto ? -1 : g_offer_kind[h][ai] == 1;   // (7: an alliance too, against one at peace)
}
// what AI ai's capitulation to player to gives in words: its tribute, and the share of its income (treaty.c NO VASSAL FOR
// NOTHING)
internal void capit_terms(int ai, int to, const int *res, char *out, int cap) {
    int pct = capit_income(ai, to);
    tribute_text(res, out, cap);
    size_t o = strlen(out);
    if (pct) snprintf(out + o, (size_t)cap - o, ", %d%% %s", pct, sys_text("of_income"));
}
internal void sb_tools(struct sbuf *b, int tools, int ai, int h) {
    void *ph = player_at(h), *pl = player_at(ai);
    if (!tools || !ph || !pl) return;
    char d[600], what[120];
    sb_puts(b, ",\"tools\":[");
    int k = (tools & TOOL_PEACE) && g_players[h] ? pair_accept(ai, h) : -1;
    if (tools & TOOL_PEACE) {
        if (k == 1) capit_terms(h, ai, g_promise[h], what, sizeof what);
        tsub(d, sizeof d, k == 1 ? "tool_accept_capitulation" : k == 0 ? "tool_accept_alliance" :
                                   g_players[h] ? "tool_offer_alliance" : "tool_offer_alliance_automated", pl, ph, "tribute", what, NULL);
        sb_tool(b, "make_peace", d, "{\"type\":\"object\",\"properties\":{}}");
    }
    if (tools & TOOL_WAR) {
        tsub(d, sizeof d, "tool_war", pl, ph, NULL);
        sb_tool(b, "declare_war", d, "{\"type\":\"object\",\"properties\":{}}");
    }
    if (tools & TOOL_TRIBUTE) {
        tsub(d, sizeof d, "tool_tribute", pl, ph, NULL);   // what it may give
        sb_tool(b, "send_tribute", d, "{\"type\":\"object\",\"properties\":{\"food\":{\"type\":\"integer\"},\"wood\":{\"type\":"
                "\"integer\"},\"stone\":{\"type\":\"integer\"},\"gold\":{\"type\":\"integer\"},\"iron\":{\"type\":\"integer\"}}}");
    }
    if (tools & TOOL_REFUSE) {
        tsub(d, sizeof d, "tool_refuse", pl, ph, "what", tpl_text(pl, k == 1 ? "what_capitulation" : "what_alliance"), NULL);
        sb_tool(b, "refuse_offer", d, "{\"type\":\"object\",\"properties\":{}}");
    }
    if (tools & TOOL_CAPIT) {   // what it would offer (capitulate: the same share of its stock then)
        int offer[7] = { 0 };
        capit_offer(pl, offer);
        capit_terms(ai, h, offer, what, sizeof what);
        tsub(d, sizeof d, "tool_capitulate", pl, ph, "tribute", what, NULL);
        sb_tool(b, "capitulate", d, "{\"type\":\"object\",\"properties\":{}}");
    }
    if (tools & TOOL_TREATY) {
        tsub(d, sizeof d, "tool_propose_treaty", pl, ph, NULL);
        sb_tool(b, "propose_treaty", d, "{\"type\":\"object\",\"properties\":{\"give_food\":{\"type\":\"integer\"},"
                "\"give_wood\":{\"type\":\"integer\"},\"give_stone\":{\"type\":\"integer\"},\"give_gold\":{\"type\":\"integer\"},"
                "\"give_iron\":{\"type\":\"integer\"},\"want_food\":{\"type\":\"integer\"},\"want_wood\":{\"type\":\"integer\"},"
                "\"want_stone\":{\"type\":\"integer\"},\"want_gold\":{\"type\":\"integer\"},\"want_iron\":{\"type\":\"integer\"},"
                "\"peace\":{\"type\":\"boolean\"},\"alliance\":{\"type\":\"boolean\"}}}");
    }
    if (tools & TOOL_ACCEPT_TREATY) {
        tsub(d, sizeof d, "tool_accept_treaty", pl, ph, NULL);
        sb_tool(b, "accept_treaty", d, "{\"type\":\"object\",\"properties\":{}}");
    }
    sb_puts(b, "],\"tool_choice\":\"auto\"");
}
internal int g_llm_tok_once;   // max_tokens for the next request only (0: the setting)
internal char *llm_finish(struct sbuf *b, int tools, int ai, int h) {
    sb_puts(b, "]");
    sb_tools(b, tools, ai, h);
    if (g_llm_model[0]) { sb_puts(b, ",\"model\":"); sb_json(b, g_llm_model); }
    sb_printf(b, ",\"max_tokens\":%d,\"temperature\":%.2f,\"stream\":false", g_llm_tok_once ? g_llm_tok_once : g_llm_max_tokens,
              g_llm_temp / 100.0);
    if (!g_llm_think && !g_llm_effort_refused) sb_puts(b, LLM_NO_THINK);
    if (g_llm_extra[0]) { sb_puts(b, ","); sb_puts(b, g_llm_extra); }
    sb_puts(b, "}");
    return b->p;
}
internal struct llm_job *llm_slot(void) {
    for (int i = 0; i < LLM_JOBS; i++) if (g_llm_jobs[i].state == J_FREE) return &g_llm_jobs[i];
    return NULL;
}
internal int llm_ready(void) { return g_llm_on && g_llm_thread && (LONG)(g_llm_down_until - os_ticks()) <= 0; }
internal int llm_busy(void) {   // requests queued or running (display.c: stalls)
    int n = 0;
    for (int i = 0; i < LLM_JOBS; i++) n += g_llm_jobs[i].state == J_QUEUED || g_llm_jobs[i].state == J_RUNNING;
    return n;
}
internal void llm_queue(struct llm_job *j, char *body) {
    j->body = body;
    os_strcpyn(j->speaker, g_players[pslot(j->ai)] ? player_name(g_players[pslot(j->ai)]) : "", sizeof j->speaker);
    j->gen = g_llm_gen;
    j->t0 = os_ticks();
    j->seq = ++g_llm_seq;
    SET_STATE(j, J_QUEUED);
    os_event_set(g_llm_event);
}
// a situation for the model: its expressions filled (x_fill, with vars: llm_situation's) - pl speaking to other (none:
// to everyone), third the enemy - and {tribute}, {tribute_total} (as in the lines: line_ctx_init)
internal void llm_subst(char *out, int cap, const char *s, const struct xvars *vars, ee_player *pl, ee_player *other, ee_player *third) {
    char trib[96], tot[16];
    int total = 0;
    tribute_text(g_say_tribute, trib, sizeof trib);
    for (int r = 2; r < 7; r++) total += g_say_tribute[r] > 0 ? g_say_tribute[r] : 0;
    os_sprintf(tot, "%d", total);
    const char *pn[2] = { "tribute", "tribute_total" };
    const char *pv[2] = { trib, tot };
    struct xctx c = { 0 };
    c.pl = pl; c.other = other; c.third = third; c.found = 1;
    c.pn = pn; c.pv = pv; c.np = 2;
    c.vars[0] = vars;
    x_fill(out, cap, s, &c);
}

// say.h A DEED WAITS FOR ITS WORDS
internal int say_waits(int ai, int to) {
    for (int i = 0; i < LLM_JOBS; i++)
        if (g_llm_jobs[i].state != J_FREE && g_llm_jobs[i].deed.again && g_llm_jobs[i].gen == g_llm_gen && g_llm_jobs[i].ai == ai && g_llm_jobs[i].to == to) return 1;
    return 0;
}
internal int say_may_wait(int ai, int to) {
    return !g_mp && to == own_player() && llm_ready() && g_llm_lines && !g_llm_bypass && !g_llm_rules && !spectating() && !say_waits(ai, to);
}
// the words of j's deed are here (say; its fixed line when the model failed): the deed, if it still stands
internal void llm_deed(struct llm_job *j, ee_player *pl, const char *say) {
    struct say_deed d = j->deed;
    j->deed.again = NULL;   // (say_waits: no more)
    g_say_instead = say;
    g_say_kind = j->kind;
    d.again(pl, d.arg, game_time());
    if (g_say_instead && g_log) fprintf(g_log, "# llm: P%d's %s: not any more, nothing said and done\n", j->ai, k_lines[j->kind].key);
    g_say_instead = NULL;
    g_say_kind = -1;
}

// persona_say: a line the local player hears - 1 if the model says it (later), 0: show the fixed line now
internal int llm_line(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third, const char *fixed) {
    if (g_llm_bypass || g_llm_rules || !llm_ready() || !g_llm_lines || !pl || spectating()) return 0;   // (no player to tell its words to)
    int ai = pidx(pl), h = own_player();
    int pending = 0;
    for (int i = 0; i < LLM_JOBS; i++) pending += g_llm_jobs[i].state != J_FREE && g_llm_jobs[i].ai == ai;
    if (pending >= 3) return 0;   // the model can't keep up with this AI: its fixed line
    struct llm_job *j = llm_slot();
    if (!j) return 0;
    memset(j, 0, sizeof *j);
    j->ai = ai;
    j->to = other ? pidx(other) : -1;
    j->to_name = other && k_lines[k].aud == A_NAME;
    j->kind = k;
    os_strcpyn(j->fixed, fixed, sizeof j->fixed);
    for (const char *s = fixed; *s && j->nmust < 5;) {   // every number of the fixed line
        if (*s >= '0' && *s <= '9') {
            int n = 0;
            while (s[n] >= '0' && s[n] <= '9' && n < 40) n++;
            os_strcpyn(j->must[j->nmust++], s, n + 1);
            s += n;
        } else s++;
    }
    if (third && strstr(fixed, player_name(third)) && j->nmust < 6) os_strcpyn(j->must[j->nmust++], player_name(third), 48);
    struct sbuf b = { 0 };
    sb_puts(&b, "{\"messages\":[");
    llm_system(&b, pl, ai, h, -1);
    llm_history(&b, ai);
    char sit[400], u[1200];
    const struct xvars *sv;
    const char *st = llm_situation(pl, k, &sv);
    llm_subst(sit, sizeof sit, st, sv, pl, other, third);
    char keep[160] = "";
    if (j->nmust) snprintf(keep, sizeof keep, " %s", tpl_text(pl, "keep"));   // a prompt text: any length
    tsub(u, sizeof u, "line", pl, other, "situation", sit, "audience", tpl_text(pl, k_lines[k].aud == A_ALL ? "audience_all" :
         k_lines[k].aud == A_ALLIES ? "audience_allies" : "audience_them"), "language_name", llm_language(), "line", fixed, "keep",
         keep, NULL);
    sb_msg(&b, "user", u);
    if (!b.p) return 0;
    j->deed = g_say_deed;
    g_say_deed.again = NULL;
    llm_queue(j, llm_finish(&b, 0, ai, h));
    return 1;
}

// ---- decisions (decide=1) ----
internal int llm_deciding(void) {
    return llm_ready() && g_llm_decide && !g_mp && !scenario_game() && !TEAMS_LOCKED;
}
internal int tool_peace_ok(int ai, int h, uint32_t now) {   // at war with h, and peace is possible
    ee_player *pl = player_at(ai), *ph = player_at(h);
    if (!pl || !ph || is_out(ph) || is_out(pl) || !stance_of(pl, h) || g_offer_t[ai][h]) return 0;
    if (!g_llm_constrained) return 1;
    if (is_vassal(ai)) return 0;
    if (g_war_since[ai][h] && now - g_war_since[ai][h] < (uint32_t)trait(pl, T_PRIDE) * 3000u) return 0;
    g_veto_quiet = 1;
    int veto = block_veto(ai, h, now, NULL);
    g_veto_quiet = 0;
    return !veto;
}
internal int tool_war_ok(int ai, int h, uint32_t now) {   // allied with h for 5+ minutes, h not its lord
    ee_player *pl = player_at(ai), *ph = player_at(h);
    if (!pl || !ph || is_out(ph) || is_out(pl) || stance_of(pl, h) || g_offer_t[ai][h]) return 0;
    if (!g_llm_constrained) return 1;
    if (is_vassal(ai) || g_lord[ai] == h) return 0;
    return !g_ally_since[ai][h] || now - g_ally_since[ai][h] >= 300000;
}
internal int tool_tribute_ok(int ai, uint32_t now) {   // every 3 minutes
    return !g_llm_constrained || !g_llm_paid_t[ai] || now - g_llm_paid_t[ai] >= 180000;
}
internal int tool_treaty_ok(int ai, int h, uint32_t now) {   // one a minute (a newer one takes a waiting one's place)
    return !TEAMS_LOCKED && player_at(h) && (!g_llm_tr_t[ai] || now - g_llm_tr_t[ai] >= 60000);
}
internal int tribute_cap(int have) { return have <= 0 ? 0 : g_llm_constrained ? have / 4 : have; }   // a quarter of each
// a tribute the model chose (send_tribute): amt by resource (stock index 2..6), each capped by tribute_cap, moved from
// pl's stock to ph's; the total paid (noted in the history, what = the amounts' text) or 0
internal int llm_pay(ee_player *pl, void *ph, int ai, int h, const int *amt, uint32_t now, char *what, int wcap, int *paid) {
    ee_player *to = (ee_player *)ph;
    int total = 0;
    memset(paid, 0, 7 * sizeof *paid);   // by resource (stock index 2..6)
    for (int r = 2; r < 7; r++) {
        int n = amt[r], cap = tribute_cap(player_get_stock(pl, r));
        n = n < 0 ? 0 : n > cap ? cap : n;
        player_set_stock(pl, r, player_get_stock(pl, r) - n);
        player_set_stock(to, r, player_get_stock(to, r) + n);
        paid[r] = n;
        total += n;
    }
    if (total > 0) {
        hist_tribute(ai, h, total);
        g_llm_paid_t[ai] = now ? now : 1;
        tribute_text(paid, what, wcap);
    }
    return total;
}
// constrained=0 and the model decides towards the local player: a vassal answers peace offers itself (diplo.c)
internal int llm_unbound(void) { return !g_llm_constrained && llm_deciding() && !g_llm_rules; }
internal int llm_tools_for(int ai, int h, uint32_t now) {
    if (!llm_deciding()) return 0;
    return (tool_peace_ok(ai, h, now) ? TOOL_PEACE : 0) | (tool_war_ok(ai, h, now) ? TOOL_WAR : 0) |
           (tool_tribute_ok(ai, now) ? TOOL_TRIBUTE : 0) | (tool_treaty_ok(ai, h, now) ? TOOL_TREATY : 0);
}
// the local player h proposes AI ai a treaty (ai/treaty.c treaty_to_model; what: its items in words, verdict: the
// rules' as its advisers'): 1 = the model decides (asked now: treaty_llm_done gets its answer), 0 = the rules decide
internal int llm_treaty(int ai, int h, const char *what, const char *verdict) {
    ee_player *pl = player_at(ai), *ph = player_at(h);
    if (g_llm_rules || !pl || !ph || h != own_player() || !llm_deciding()) return 0;
    for (int i = 0; i < LLM_JOBS; i++)   // one at a time: the rules decide another meanwhile
        if (g_llm_jobs[i].state != J_FREE && g_llm_jobs[i].ai == ai && g_llm_jobs[i].decide == 4) return 0;
    struct llm_job *jb = llm_slot();
    if (!jb) return 0;
    memset(jb, 0, sizeof *jb);
    jb->ai = ai;
    jb->to = h;
    jb->decide = 4;
    jb->tools = TOOL_ACCEPT_TREATY;
    struct sbuf b = { 0 };
    sb_puts(&b, "{\"messages\":[");
    llm_system(&b, pl, ai, h, jb->tools);
    llm_history(&b, ai);
    char u[1600];
    tsub(u, sizeof u, "treaty_answer", pl, ph, "treaty", what, "verdict", verdict, "language_name", llm_language(), NULL);
    sb_msg(&b, "user", u);
    if (!b.p) { SET_STATE(jb, J_FREE); return 0; }
    llm_queue(jb, llm_finish(&b, jb->tools, ai, h));
    if (g_llm_log && g_log) fprintf(g_log, "# llm: P%d decides on the treaty of P%d (asked): %s - advice: %s\n", ai, h, what, verdict);
    return 1;
}
// the treaty the model proposes in its answer (propose_treaty): its tributes (bound: tribute_cap's quarter; all it
// can pay with the fee), his, peace while at war, an alliance while not allied - sent as its proposal (ai/treaty.c: it
// waits for his answer); 1 sent, what its items in words
internal int llm_propose_treaty(const struct llm_job *j, int ai, int h, char *what, int cap) {
    ee_player *pl = player_at(ai);
    struct treaty t;
    memset(&t, 0, sizeof t);
    t.from = (uint8_t)ai, t.to = (uint8_t)h, t.op = TR_PROPOSE;
    for (int r = 2; r < 7 && t.n < TREATY_ITEMS; r++) {
        int have = player_get_stock(pl, r), n = j->tr_give[r];
        int most = (int)((float)have / (1.0f + player_get_tribute_fee(pl)));
        if (g_llm_constrained && n > tribute_cap(have)) n = tribute_cap(have);
        if (n > most) n = most;
        if (n > 0) t.item[t.n++] = (struct treaty_item){ TI_TRIBUTE, (uint8_t)ai, (uint8_t)r, 0, n };
    }
    for (int r = 2; r < 7 && t.n < TREATY_ITEMS; r++) {
        int n = j->tr_want[r];
        if (n > 0 && n <= 1000000) t.item[t.n++] = (struct treaty_item){ TI_TRIBUTE, (uint8_t)h, (uint8_t)r, 0, n };
    }
    int war = relation_of(ai, h) == REL_ENEMY || relation_of(h, ai) == REL_ENEMY;
    int allied = relation_of(ai, h) == REL_ALLIED && relation_of(h, ai) == REL_ALLIED;
    if (j->tr_peace && war && !j->tr_ally && t.n < TREATY_ITEMS) t.item[t.n++] = (struct treaty_item){ TI_PEACE, (uint8_t)ai, 0, 0, 0 };
    if (j->tr_ally && !allied && t.n < TREATY_ITEMS) t.item[t.n++] = (struct treaty_item){ TI_ALLIANCE, (uint8_t)ai, 0, 0, 0 };
    treaty_text(&t, what, cap);
    const char *bad = treaty_check(&t);
    if (bad || !treaty_send(&t)) {
        if (g_llm_log && g_log) fprintf(g_log, "# llm: P%d's treaty for P%d not sent (%s): %s\n", ai, h, bad ? bad : "no message", what);
        return 0;
    }
    return 1;
}
// a move of the rules towards the local player (diplo.c P_ALLY ...): the model decides - 1 (asked now, still asking,
// or it declined that move in the last 10 minutes: not now), 0: the rules go ahead (no model deciding, or no room)
internal uint32_t g_prop_no[PLAYER_SLOTS][P_N];   // [ai][move]: when the model last declined it
internal int llm_propose(int ai, int h, int kind, int third, uint32_t now) {
    ee_player *pl = player_at(ai), *ph = player_at(h);
    if (g_llm_rules || g_say_instead || !pl || !ph || h != own_player() || !llm_deciding() || kind < 0 || kind >= P_N) return 0;
    if (g_prop_no[ai][kind] && now - g_prop_no[ai][kind] < 600000) return 1;
    for (int i = 0; i < LLM_JOBS; i++)
        if (g_llm_jobs[i].state != J_FREE && g_llm_jobs[i].ai == ai && g_llm_jobs[i].decide == 3) return 1;
    struct llm_job *jb = llm_slot();
    if (!jb) return 0;
    static const char *const key[P_N] = { "prop_alliance", "prop_betray", "prop_capitulate", "prop_rebel" };
    static const int tool[P_N] = { TOOL_PEACE, TOOL_WAR, TOOL_CAPIT, TOOL_WAR };
    memset(jb, 0, sizeof *jb);
    jb->ai = ai;
    jb->to = h;
    jb->decide = 3;
    jb->prop = kind;
    jb->third = third;
    jb->tools = tool[kind];
    struct sbuf b = { 0 };
    sb_puts(&b, "{\"messages\":[");
    llm_system(&b, pl, ai, h, jb->tools);
    llm_history(&b, ai);
    char move[600], u[1200], what[120] = "";
    int offer[7] = { 0 };
    if (kind == P_CAPIT) { capit_offer(pl, offer); capit_terms(ai, h, offer, what, sizeof what); }
    tsub3(move, sizeof move, key[kind], pl, ph, third ? player_at(third) : NULL, "tribute", what, NULL);
    tsub(u, sizeof u, "proposal", pl, ph, "move", move, "tool", k_tool_name[kind == P_CAPIT ? 4 : kind == P_ALLY ? 0 : 1],
         "language_name", llm_language(), NULL);
    sb_msg(&b, "user", u);
    if (!b.p) { SET_STATE(jb, J_FREE); return 0; }
    llm_queue(jb, llm_finish(&b, jb->tools, ai, h));
    if (g_llm_log && g_log) fprintf(g_log, "# llm: P%d decides on a move towards P%d (asked): %s\n", ai, h, key[kind] + 5);
    return 1;
}
// a decision's answer (game thread, seconds after the question): its tools re-checked and carried out, then its words
// - or, without words, the fixed line for what it did
internal void llm_fixed(ee_player *pl, enum line_kind k, ee_player *other) {
    g_llm_bypass = 1;
    persona_say(pl, k, other, NULL);
    g_llm_bypass = 0;
}
internal void llm_apply(struct llm_job *j, int ok) {
    int ai = j->ai, h = j->to;
    ee_player *pl = player_at(ai), *ph = player_at(h);
    uint32_t now = game_time();
    if (!pl || !ph || h < 1) return;
    char ev[4][700];   // what it did, for its memory - after its words
    int nev = 0;
    if (j->decide == 3) {   // a move of the rules: its yes carries it out with its words, its no leaves it undone
        int yes = ok && (j->act & j->tools) && prop_valid(ai, h, j->prop, j->third);
        if (!ok && prop_valid(ai, h, j->prop, j->third)) {   // no answer: the rules go ahead after all
            if (g_llm_log && g_log) fprintf(g_log, "# llm: P%d no answer on a move (%s) - the rules decide\n", ai, g_llm_last_err);
            g_llm_rules = 1;
            prop_do(ai, h, j->prop, j->third, now);
            g_llm_rules = 0;
            return;
        }
        if (!ok) return;
        g_llm_n_dec++;
        if (yes) {
            g_llm_n_acts++;
            g_say_instead = j->reply[0] ? j->reply : NULL;   // its words instead of the personality's line
            prop_do(ai, h, j->prop, j->third, now);
            g_say_instead = NULL;
            char e[300];
            tsub(e, sizeof e, j->prop == P_ALLY ? "ev_offered_peace" : j->prop == P_CAPIT ? "ev_capitulated" : "ev_declared_war",
                 pl, ph, NULL);
            llm_happened(ai, "%s", e);
        } else g_prop_no[ai][j->prop] = now ? now : 1;   // not now: 10 minutes before the rules propose it again
        if (g_llm_log && g_log) fprintf(g_log, "# llm: P%d decides on a move towards P%d (%.1f s): %s - %s\n", ai, h, j->ms / 1000.0,
                                        yes ? "does it" : j->act & j->tools ? "would, but it isn't possible any more" : "declines",
                                        j->reply[0] ? j->reply : "(no words)");
        return;
    }
    if (j->decide == 4) {   // his treaty: accepted (accept_treaty) or refused, its words its answer; no answer: the rules
        char tw[600], e[900];
        int yes = ok && (j->act & TOOL_ACCEPT_TREATY);
        g_llm_rules = !ok;   // (the rules' answer in its fixed line: the model has just failed)
        int r = treaty_llm_done(ai, ok ? yes : -1, ok && j->reply[0], tw, sizeof tw);
        g_llm_rules = 0;
        if (g_llm_log && g_log) fprintf(g_log, "# llm: P%d decides on the treaty of P%d (%.1f s): %s - %s\n", ai, h, j->ms / 1000.0,
                                        r < 0 ? "none waits" : r == 3 ? "no answer, the rules decide" : r == 2 ? "not possible any more" :
                                        r ? "accepts" : "refuses", ok && j->reply[0] ? j->reply : "(no words)");
        if (!ok || r < 0 || r == 3) return;
        g_llm_n_dec++;
        if (r == 1) g_llm_n_acts++;
        if (j->reply[0]) {
            chat_line(pl, j->reply, g_chat_ms);
            llm_hist_add(ai, 1, j->reply);
            g_llm_last_ai = ai;
            g_llm_last_t = now;
        }
        tsub(e, sizeof e, r == 1 ? "ev_treaty_accepted" : "ev_treaty_refused", pl, ph, "treaty", tw, NULL);
        llm_happened(ai, "%s", e);
        return;
    }
    if (!ok) return;   // no answer: a chat line gets none
    g_llm_n_dec++;
    const char *say = j->reply[0] ? j->reply : NULL;
    int did = 0, fixed = -1;
    char what[120] = "";
    if (j->act & ~j->tools && g_llm_log && g_log)
        fprintf(g_log, "# llm: P%d called a tool it wasn't offered (called %d, offered %d) - ignored\n", ai, j->act, j->tools);
    if ((j->act & j->tools & TOOL_PEACE) && tool_peace_ok(ai, h, now)) {   // its offer: it stands until he accepts (STANDING OFFERS)
        g_offer_t[ai][h] = now ? now : 1;
        g_offer_kind[ai][h] = 0;
        g_offer_vs[ai][h] = 0;
        offer_line(h, pl, sysf("peace_offer", pl, ph, NULL, NULL));
        tsub(ev[nev++], sizeof ev[0], "ev_offered_peace", pl, ph, NULL);
        did |= TOOL_PEACE;
    }
    if ((j->act & j->tools & TOOL_WAR) && tool_war_ok(ai, h, now)) {
        declare_war(ai, h, now);
        tsub(ev[nev++], sizeof ev[0], "ev_declared_war", pl, ph, NULL);
        fixed = L_BETRAY;
        did |= TOOL_WAR;
    }
    if ((j->act & j->tools & TOOL_TRIBUTE) && tool_tribute_ok(ai, now)) {
        int paid[7];
        int total = llm_pay(pl, ph, ai, h, j->amt, now, what, sizeof what, paid);
        if (total > 0) {
            block_line(h, sysf("tribute_sent", pl, ph, NULL, "tribute", what, NULL));
            tsub(ev[nev++], sizeof ev[0], "ev_sent_tribute", pl, ph, "tribute", what, NULL);
            did |= TOOL_TRIBUTE;
        }
    }
    char tw[600] = "";
    if ((j->act & j->tools & TOOL_TREATY) && tool_treaty_ok(ai, h, now) && llm_propose_treaty(j, ai, h, tw, sizeof tw)) {
        g_llm_tr_t[ai] = now ? now : 1;
        tsub(ev[nev++], sizeof ev[0], "ev_treaty_proposed", pl, ph, "treaty", tw, NULL);
        did |= TOOL_TREATY;
    }
    if (did) g_llm_n_acts++;
    if (say) {
        chat_line(pl, say, g_chat_ms);
        llm_hist_add(ai, 1, say);
        g_llm_last_ai = ai;
        g_llm_last_t = now;
    } else if (fixed >= 0 && did) llm_fixed(pl, (enum line_kind)fixed, ph);
    for (int e = 0; e < nev; e++) llm_happened(ai, "%s", ev[e]);
    if (g_llm_log && g_log)
        fprintf(g_log, "# llm: P%d decides (chat, %.1f s): offered%s%s%s%s, called%s%s%s%s, done%s%s%s%s%s%s - %s\n", ai,
                j->ms / 1000.0,
                j->tools & TOOL_PEACE ? " peace" : "", j->tools & TOOL_WAR ? " war" : "", j->tools & TOOL_TRIBUTE ? " tribute" : "",
                j->tools & TOOL_TREATY ? " treaty" : "",
                j->act & TOOL_PEACE ? " peace" : "", j->act & TOOL_WAR ? " war" : "", j->act & TOOL_TRIBUTE ? " tribute" : "",
                j->act & TOOL_TREATY ? " treaty" : "",
                did & TOOL_PEACE ? " peace offered" : "", did & TOOL_WAR ? " war" : "",
                did & TOOL_TRIBUTE ? " tribute " : "", what, did & TOOL_TREATY ? " treaty" : "", did ? "" : " nothing",
                say ? say : "(no words)");
    if (did & TOOL_TREATY && g_llm_log && g_log) fprintf(g_log, "# llm: P%d proposes P%d a treaty: %s\n", ai, h, tw);
}

// a and b (lower case, la / lb letters) differ by at most one letter (changed, added or left out)
internal int one_off(const char *a, int la, const char *b, int lb) {
    if (la - lb > 1 || lb - la > 1) return 0;
    int i = 0, j = 0, d = 0;
    while (i < la && j < lb) {
        if (a[i] == b[j]) { i++; j++; continue; }
        if (++d > 1) return 0;
        if (la > lb) i++; else if (lb > la) j++; else { i++; j++; }
    }
    return d + (la - i) + (lb - j) <= 1;
}
// where text names the player `name`, or -1: a word of the text that is a word of the name (4+ letters), or from 5
// letters on its start ("Kaufher" for Kaufherr), the word with an ending ("Temurs") or one letter wrong ("Gunter")
internal int word_in(const char *text, const char *name) {
    char lt[300], ln[64];
    os_strcpyn(lt, text, sizeof lt);
    os_strcpyn(ln, name, sizeof ln);
    cp_lower(lt);   // the code page's case (umlauts too)
    cp_lower(ln);
    for (const char *t = lt; *t;) {
        while (*t && !cp_alpha(*t)) t++;
        int nt = 0;
        while (t[nt] && cp_alpha(t[nt])) nt++;
        for (const char *s = ln; nt >= 4 && *s;) {
            while (*s && !cp_alpha(*s)) s++;
            int ns = 0;
            while (s[ns] && cp_alpha(s[ns])) ns++;
            int m = nt < ns ? nt : ns;
            // the whole word; a start or an ending only from 5 letters on ("kauf" is a word, "kaufher" a name); one
            // letter wrong only after a right first letter ("bitter" is no "Ritter")
            if (ns >= 4 && ((nt == ns && !strncmp(t, s, ns)) || (m >= 5 && (!strncmp(t, s, m) || (*t == *s && one_off(t, nt, s, ns))))))
                return (int)(t - lt);
            s += ns;
        }
        t += nt;
    }
    return -1;
}
// does AI j get the local player's (pm) chat line? The game's own filter (EEMInGameChat::vf10 0x4B78C7): the
// sender's chat mode player +0x9E0 - 0 everyone, 1 allies (his stance towards j allied), 2 enemies, 3 chosen
// players (a byte per player index at +0xB2C)
internal int chat_reaches(void *pm, void *pj) {
    int j = pslot(player_get_index(pj));
    switch (player_get_chat_to(pm)) {
    case 0: return 1;
    case 1: return !stance_of(pm, j);
    case 2: return stance_of(pm, j) != 0;
    case 3: return player_get_chat_to_player(pm, j) != 0;
    default: return 1;
    }
}
// a system line for the local player about his chat line (single player only: in multiplayer the humans read it)
internal void llm_chat_hint(const char *text) {
    if (g_mp) return;
    if (g_talk_alone) talk_add(g_talk_alone, TALK_SYSTEM, own_player(), text);
    ee_game_data *opt = game_data();
    system_line(text, opt ? game_data_get_line_ms(opt) : 15000);
    if (g_log) fprintf(g_log, "# llm: hint for the player: %s\n", text);
}
// the local player wrote `text` in the chat: one AI that gets it (the chat filter) answers - the only one that gets it
// (written to it: the diplomacy screen's chat sends so), else the one it names first, else the last one he heard
// within 5 minutes. In single player a line nobody will
// answer gets a system line saying why (with the AI voice off: once per game).
internal void llm_player_chat(const char *text) {
    if (!text || !*text || victory_word(text) || g_texts_missing) return;   // no texts: no hints either
    if (!g_llm_on || !g_llm_chat) {
        if (!g_llm_off_told) {
            g_llm_off_told = 1;
            llm_chat_hint(sysf(!g_llm_on ? "chat_unread" : "chat_unanswered", NULL, NULL, NULL, NULL));
        }
        return;
    }
    int h = (int)local_player_index(), to = 0, got = 0, only = 0, at = 1 << 30;
    void *pm = player_at(h);
    uint32_t now = game_time();
    char who[80] = "";
    if (!pm) return;
    for (int i = 1; i < nplayers(); i++) {
        void *pi = player_at(i);
        if (!pi || !mod_ai(i) || is_out(pi) || i == h || !chat_reaches(pm, pi) || !have_met(h, i)) continue;   // (one he has met: ai/contact.c)
        got++;
        only = i;
        size_t l = strlen(who);
        if (l < sizeof who - 6) snprintf(who + l, sizeof who - l, " P%d", i);
        int w = word_in(text, player_name(pi));
        if (w >= 0 && w < at) { at = w; to = i; }
    }
    if (got == 1) to = only;   // whatever it names: a line to one AI alone is to it
    if (!to)   // it names an AI the filter keeps it from: no other one answers in its place
        for (int i = 1; i < nplayers(); i++) {
            void *pi = player_at(i);
            if (!pi || !mod_ai(i) || is_out(pi) || i == h || chat_reaches(pm, pi) || word_in(text, player_name(pi)) < 0 || !have_met(h, i)) continue;
            if (g_llm_log && g_log) fprintf(g_log, "# llm: chat line names P%d, whom the filter keeps it from: %s\n", i, text);
            llm_chat_hint(sysf("chat_filtered", pi, NULL, NULL, NULL));
            return;
        }
    int last = g_llm_last_ai;
    if (!to && last && now - g_llm_last_t < 300000 && mod_ai(last) && !is_out(g_players[last]) && chat_reaches(pm, g_players[last]))
        to = last;
    if (!to && got == 1) to = only;
    if (!to) {
        if (g_llm_log && g_log) fprintf(g_log, "# llm: chat line (mode %d, gets it:%s) meant for no AI - name one: %s\n",
                                        player_get_chat_to(pm), got ? who : " none", text);
        if (!got) llm_chat_hint(sysf("chat_nobody", NULL, NULL, NULL, NULL));
        else {
            char names[200] = "";
            for (int i = 1; i < nplayers(); i++) {
                void *pi = player_at(i);
                if (!pi || !mod_ai(i) || is_out(pi) || i == h || !chat_reaches(pm, pi)) continue;
                if (names[0] && os_strlen(names) < 150) os_strcat(names, ", ");
                if (os_strlen(names) < 150) os_strcat(names, player_name(pi));
            }
            llm_chat_hint(sysf("chat_who", NULL, NULL, NULL, "names", names, NULL));
        }
        return;
    }
    llm_hist_add(to, 0, text);
    if (!llm_ready()) {
        if (g_llm_log && g_log) fprintf(g_log, "# llm: chat line for P%d - the server is down, no answer\n", to);
        llm_chat_hint(sysf("chat_down", NULL, NULL, NULL, "url", g_llm_url, NULL));
        return;
    }
    struct llm_job *j = llm_slot();
    if (!j) {
        llm_chat_hint(sysf("chat_busy", NULL, NULL, NULL, NULL));
        return;
    }
    memset(j, 0, sizeof *j);
    j->chat = 1;
    j->ai = to;
    j->to = h;
    j->tools = llm_tools_for(to, h, now);
    j->decide = llm_deciding() ? 2 : 0;
    struct sbuf b = { 0 };
    sb_puts(&b, "{\"messages\":[");
    llm_system(&b, g_players[to], to, h, j->decide ? j->tools : -1);
    llm_history(&b, to);   // ends with his line
    if (!b.p) return;
    llm_queue(j, llm_finish(&b, j->tools, to, h));
    if (g_llm_log && g_log) fprintf(g_log, "# llm: chat line for P%d (mode %d, gets it:%s) asked: %s\n", to,
                                    player_get_chat_to(pm), who, text);
}

// ---- AI TALK ----
internal void pair_history(struct sbuf *b, int ai, int other) {   // from ai's side: its own messages are the assistant's
    if (g_llm_mem_player) { self_history(b, ai, other); return; }
    int lo = ai < other ? ai : other, hi = ai < other ? other : ai;
    void *pa = player_at(ai), *po = player_at(other);
    for (int i = 0; i < g_pair_hist[lo][hi].n; i++) {
        char u[LLM_MAXLEN + 120];
        int w = g_pair_hist[lo][hi].kind[i];
        if (w == ai) { sb_msg(b, "assistant", g_pair_hist[lo][hi].text[i]); continue; }
        if (w >= MEM_EVENT) {   // the event that opened an exchange
            char ev[LLM_MAXLEN + 40];
            os_sprintf(ev, "%s.", g_pair_hist[lo][hi].text[i]);
            tsub(u, sizeof u, "event", pa, po, "text", ev, NULL);
            sb_msg(b, "user", u);
            continue;
        }
        tsub(u, sizeof u, "writes", pa, po, "text", g_pair_hist[lo][hi].text[i], NULL);
        sb_msg(b, "user", u);
    }
}
internal int llm_ai_deciding(void) {
    return llm_ready() && g_llm_ai_decide && g_ai_diplomacy && !g_mp && !scenario_game() && !TEAMS_LOCKED;
}
// the steps open to AI ai towards AI h in a message
internal int pair_tools(int ai, int h, uint32_t now) {
    ee_player *pl = player_at(ai), *ph = player_at(h);
    if (!llm_ai_deciding() || !pl || !ph || is_out(pl) || is_out(ph)) return 0;
    int t = 0;
    if (pair_accept(ai, h) >= 0) t |= TOOL_PEACE;   // accept its offer
    else if (tool_peace_ok(ai, h, now) && !g_offer_t[h][ai]) t |= TOOL_PEACE;   // offer peace
    if (tool_war_ok(ai, h, now)) t |= TOOL_WAR;
    if (tool_tribute_ok(ai, now)) t |= TOOL_TRIBUTE;
    return t;
}
// a message of speaker to listener: turn 1 opens the exchange on an event (sit, its usual line fixed - or none), later
// turns answer the other's last message; dec: the exchange is about an offer (AI DECIDE)
internal int talk_request(int speaker, int listener, int turn, const char *sit, const char *fixed, int dec) {
    ee_player *pl = player_at(speaker), *po = player_at(listener);
    if (!pl || !po || !g_players[speaker] || is_out(pl) || is_out(po) || !llm_ready()) return 0;
    struct llm_job *j = llm_slot();
    if (!j) return 0;
    memset(j, 0, sizeof *j);
    j->ai = speaker;
    j->to = listener;
    j->talk = turn;
    j->dec = dec;
    uint32_t now = game_time();
    j->tools = turn > 1 ? pair_tools(speaker, listener, now) : 0;
    j->offer = j->tools & TOOL_PEACE ? pair_accept(speaker, listener) : -1;
    if (j->offer >= 0) j->tools |= TOOL_REFUSE;
    j->confirm = !sit && fixed;   // talk_done: asked again (fixed is "" then)
    g_pair_last[speaker < listener ? speaker : listener][speaker < listener ? listener : speaker] = now ? now : 1;
    struct sbuf b = { 0 };
    sb_puts(&b, "{\"messages\":[");
    llm_system(&b, pl, speaker, listener, j->tools ? j->tools : -1);
    pair_history(&b, speaker, listener);
    char u[1200];
    const char *lang = llm_language();
    if (turn == 1) {
        char usual[400] = "";
        if (fixed && *fixed) { usual[0] = ' '; tsub(usual + 1, sizeof usual - 1, "talk_usual", pl, po, "line", fixed, NULL); }
        tsub(u, sizeof u, "talk_open", pl, po, "situation", sit, "language_name", lang, "usual", usual, NULL);
    } else if (j->confirm && j->offer >= 0)
        tsub(u, sizeof u, "talk_confirm", pl, po, "what", tpl_text(pl, j->offer ? "what_capitulation" : "what_alliance"), NULL);
    else if (j->offer == 1) {
        char what[120];
        capit_terms(listener, speaker, g_promise[listener], what, sizeof what);
        tsub(u, sizeof u, "talk_capitulation", pl, po, "language_name", lang, "tribute", what, NULL);
    } else if (j->offer == 0) tsub(u, sizeof u, "talk_alliance", pl, po, "language_name", lang, NULL);
    else tsub(u, sizeof u, turn >= g_llm_talk_turns ? "talk_last" : "talk_answer", pl, po, "language_name", lang, NULL);
    sb_msg(&b, "user", u);
    if (!b.p) { SET_STATE(j, J_FREE); return 0; }
    if (turn == 1 && fixed) os_strcpyn(j->fixed, fixed, sizeof j->fixed);
    if (j->confirm) g_llm_tok_once = g_llm_max_tokens > 1200 ? g_llm_max_tokens : 1200;   // asked again: it thinks first
    llm_queue(j, llm_finish(&b, j->tools, speaker, listener));
    g_llm_tok_once = 0;
    return 1;
}
// AI DECIDE: AI from offers AI to an alliance (kind 0, against third) or capitulates to it (1) - diplo.c sets the
// offer up when this returns 1 (the exchange is queued)
internal int llm_ai_offer(int from, int to, int kind, int third) {
    if (!llm_ai_deciding() || !mod_ai(from) || !mod_ai(to)) return 0;
    if (g_offer_t[from][to] || g_offer_t[to][from]) return 0;   // one offer at a time between them: the rules
    void *pf = player_at(from), *pt = player_at(to), *p3 = third ? player_at(third) : NULL;
    enum line_kind k = kind ? L_CAPITULATE : L_OFFER_ALLIANCE;
    char sit[400], ev[400];
    const struct xvars *sv, *ev3v;
    const char *st = llm_situation(pf, k, &sv), *e3 = llm_event3(pf, k, &ev3v);
    llm_subst(sit, sizeof sit, st, sv, pf, pt, p3);
    llm_subst(ev, sizeof ev, e3, ev3v, pf, pt, p3);
    if (!talk_request(from, to, 1, sit, "", kind + 1)) return 0;
    for (int i = 0; i < 4; i++)   // the offer's line waits as a talk: this exchange is it
        if (g_talk_wait[i].t && ((g_talk_wait[i].a == from && g_talk_wait[i].b == to) || (g_talk_wait[i].a == to && g_talk_wait[i].b == from)))
            g_talk_wait[i].t = 0;
    pair_add(from, to, MEM_EVENT, ev);
    if (g_llm_log && g_log) fprintf(g_log, "# llm: talk P%d -> P%d opened (the model decides): %s\n", from, to, sit);
    return 1;
}
// AI DECIDE: the steps a message called, checked again and carried out; events for the pair's memory
internal int talk_apply(struct llm_job *j) {
    int ai = j->ai, h = j->to, did = 0, act = j->act & j->tools;
    ee_player *pl = player_at(ai), *ph = player_at(h);
    uint32_t now = game_time();
    if (!pl || !ph || is_out(pl) || is_out(ph)) return 0;
    char ev[400], what[120] = "";
    if (j->act & ~j->tools && g_llm_log && g_log)
        fprintf(g_log, "# llm: P%d called a tool it wasn't offered (called %d, offered %d) - ignored\n", ai, j->act, j->tools);
    if (act & TOOL_PEACE) {
        int k = pair_accept(ai, h);
        if (k >= 0) {   // h's offer accepted: allied both ways / tribute and vassal (diplo.c offer_accept)
            offer_accept(h, ai, now);
            tsub(ev, sizeof ev, "ev3_accepted", pl, ph, "what", tpl_text(pl, k == 1 ? "what_capitulation" : "what_alliance"), NULL);
            pair_add(ai, h, MEM_EVENT, ev);
            did |= TOOL_PEACE;
        } else if (stance_of(ph, ai) && tool_peace_ok(ai, h, now) && !g_offer_t[h][ai]) {   // its offer: h decides next
            g_offer_t[ai][h] = now ? now : 1;
            g_offer_kind[ai][h] = 0;
            g_offer_vs[ai][h] = 0;
            g_offer_last[ai][h] = now;
            tsub(ev, sizeof ev, "ev3_offered", pl, ph, NULL);
            pair_add(ai, h, MEM_EVENT, ev);
            did |= TOOL_PEACE;
        }
    }
    if ((act & TOOL_WAR) && tool_war_ok(ai, h, now)) {
        declare_war(ai, h, now);
        tsub(ev, sizeof ev, "ev3_war", pl, ph, NULL);
        pair_add(ai, h, MEM_EVENT, ev);
        did |= TOOL_WAR;
    }
    if ((act & TOOL_TRIBUTE) && tool_tribute_ok(ai, now)) {
        int paid[7];
        int total = llm_pay(pl, ph, ai, h, j->amt, now, what, sizeof what, paid);
        if (total > 0) {
            tsub(ev, sizeof ev, "ev3_tribute", pl, ph, "tribute", what, NULL);
            pair_add(ai, h, MEM_EVENT, ev);
            diplo_tribute(ph, pl, paid);   // its opinion; its thanks wait (the pair is talking)
            did |= TOOL_TRIBUTE;
        }
    }
    if (did) g_talk_n_acts++;
    if (g_llm_log && g_log)
        fprintf(g_log, "# llm: talk P%d -> P%d: offered%s%s%s, called%s%s%s, done%s%s%s%s%s\n", ai, h,
                j->tools & TOOL_PEACE ? " peace" : "", j->tools & TOOL_WAR ? " war" : "", j->tools & TOOL_TRIBUTE ? " tribute" : "",
                j->act & TOOL_PEACE ? " peace" : "", j->act & TOOL_WAR ? " war" : "", j->act & TOOL_TRIBUTE ? " tribute" : "",
                did & TOOL_PEACE ? (j->offer >= 0 || !stance_of(pl, h) ? " accepted" : " peace offered") : "",
                did & TOOL_WAR ? " war" : "", did & TOOL_TRIBUTE ? " tribute " : "", what, did ? "" : " nothing");
    return did;
}
// persona_say: AI pl's line k to AI other, which the local player doesn't hear - an exchange between them (waits)
// 1: it will be shown then (llm_ai_talk_show), in the model's words - or, read along, its fixed line when there is no answer
internal int llm_talk_event(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third, const char *fixed) {
    if (!g_llm_on || !g_llm_ai_talk || g_mp || !pl || !other || k_lines[k].aud != A_NAME) return 0;
    int a = pidx(pl), b = pidx(other), h = own_player();
    if (a == b || b == h || a == h || !mod_ai(a) || !mod_ai(b)) return 0;
    uint32_t pt = g_pair_last[a < b ? a : b][a < b ? b : a];
    if (pt && game_time() - pt < 60000) return 0;   // they are talking (an answer, an offer): its own words are in it
    int w = -1;
    for (int i = 0; i < 4 && w < 0; i++)   // the same pair waiting: the newer event replaces it
        if (g_talk_wait[i].t && ((g_talk_wait[i].a == a && g_talk_wait[i].b == b) || (g_talk_wait[i].a == b && g_talk_wait[i].b == a))) w = i;
    for (int i = 0; i < 4 && w < 0; i++) if (!g_talk_wait[i].t) w = i;
    if (w < 0) {   // all taken: the oldest goes
        w = 0;
        for (int i = 1; i < 4; i++) if (g_talk_wait[i].t < g_talk_wait[w].t) w = i;
        g_talk_n_drop++;
    }
    g_talk_wait[w].a = a;
    g_talk_wait[w].b = b;
    const struct xvars *sv, *ev3v;
    const char *st = llm_situation(pl, k, &sv), *e3 = llm_event3(pl, k, &ev3v);
    llm_subst(g_talk_wait[w].sit, sizeof g_talk_wait[w].sit, st, sv, pl, other, third);
    if (e3) llm_subst(g_talk_wait[w].ev, sizeof g_talk_wait[w].ev, e3, ev3v, pl, other, third);
    else os_strcpyn(g_talk_wait[w].ev, g_talk_wait[w].sit, sizeof g_talk_wait[w].ev);
    os_strcpyn(g_talk_wait[w].fixed, fixed, sizeof g_talk_wait[w].fixed);
    g_talk_wait[w].t = game_time() ? game_time() : 1;
    return g_llm_talk_show && llm_ready();
}
internal void talk_tick(void) {
    uint32_t now = game_time();
    if (!g_llm_ai_talk) return;
    if (now < g_talk_started) { memset(&g_talk, 0, sizeof g_talk); memset(g_talk_wait, 0, sizeof g_talk_wait); g_talk_started = 0; }
    if (g_talk.a && now - g_talk.t > 180000) g_talk.a = 0;   // lost (should not happen): free the channel
    for (int i = 0; i < 4; i++)
        if (g_talk_wait[i].t && now - g_talk_wait[i].t > 90000) { g_talk_wait[i].t = 0; g_talk_n_drop++; }
    if (g_talk.a || (g_talk_started && now - g_talk_started < (uint32_t)g_llm_talk_gap * 1000u)) return;
    int w = -1;
    for (int i = 0; i < 4; i++) if (g_talk_wait[i].t && (w < 0 || g_talk_wait[i].t < g_talk_wait[w].t)) w = i;
    if (w < 0) return;
    g_talk_wait[w].t = 0;
    if (!talk_request(g_talk_wait[w].a, g_talk_wait[w].b, 1, g_talk_wait[w].sit, g_talk_wait[w].fixed, 0)) return;
    g_talk.a = g_talk_wait[w].a;
    g_talk.b = g_talk_wait[w].b;
    g_talk.turn = 1;
    g_talk.t = now ? now : 1;
    g_talk_started = g_talk.t;
    g_talk_n_ex++;
    pair_add(g_talk.a, g_talk.b, MEM_EVENT, g_talk_wait[w].ev);   // after the opener's request: it has it there
    if (g_llm_log && g_log) fprintf(g_log, "# llm: talk P%d -> P%d opened: %s\n", g_talk.a, g_talk.b, g_talk_wait[w].sit);
}
// "[end]" in a message of a talk between AIs (any case): taken out, the spaces around it too - 1 if it was there
internal int talk_end_mark(char *s) {
    int found = 0;
    for (char *p = s; (p = strchr(p, '[')) != NULL;) {
        if (os_strnicmp(p, "[end]", 5)) { p++; continue; }
        memmove(p, p + 5, strlen(p + 5) + 1);
        found = 1;
    }
    int n = (int)strlen(s);
    while (n && s[n - 1] == ' ') s[--n] = 0;
    while (*s == ' ') memmove(s, s + 1, strlen(s));
    return found;
}
internal void talk_done(struct llm_job *j, int ok) {
    if (j->gen != g_llm_gen) return;
    int a = j->ai, b = j->to;
    ee_player *pl = player_at(a), *po = player_at(b);
    if (!ok || (!j->reply[0] && !j->act) || !pl || !po) {
        g_talk_n_fail++;
        if (g_llm_log && g_log) fprintf(g_log, "# llm: talk P%d -> P%d (message %d) no answer (%s)\n", a, b, j->talk, g_llm_last_err);
        if (pl && po && j->fixed[0] && g_llm_talk_show && reads_along()) chat_line_to(pl, po, j->fixed, g_chat_ms);
        if (j->offer >= 0) ai_offer_rules(b, a);   // its decision: the rules
        else if (j->dec && j->talk == 1 && g_offer_t[a][b]) {   // the offer's words failed: the other still answers it
            if (!talk_request(b, a, 2, NULL, NULL, j->dec)) ai_offer_rules(a, b);
            return;
        }
        if (!j->dec) g_talk.a = 0;
        return;
    }
    int did = j->act ? talk_apply(j) : 0;
    int ended = talk_end_mark(j->reply);   // "[end]": nothing more to say (its words before it still count)
    if (j->offer >= 0 && !(j->act & (TOOL_PEACE | TOOL_REFUSE)) && !j->confirm && g_offer_t[b][a]) {
        // words without a decision ("I accept your alliance, but I pay no gold" - and no tool): its words stand, it is
        // asked once more for the tool alone
        if (j->reply[0]) {
            pair_add(a, b, a, j->reply);
            g_talk_n_msg++;
            if (g_llm_log && g_log) fprintf(g_log, "# llm: talk P%d -> P%d (message %d, %.1f s, no decision - asked again): %s\n", a, b,
                                            j->talk, j->ms / 1000.0, j->reply);
            if (g_llm_talk_show) {
                chat_line_to(pl, po, j->reply, g_chat_ms);
            }
        }
        if (talk_request(a, b, j->talk, NULL, "", j->dec)) return;
    }
    if (j->offer >= 0 && !(did & TOOL_PEACE) && g_offer_t[b][a]) {   // it didn't take the offer: refused
        if (j->offer == 0) {   // closed now: the offerer may offer again in its answer (haggling)
            g_offer_t[b][a] = 0;
            g_offer_ignored[b][a]++;
        } else offer_refused(b, a);   // a capitulation: off at the next look, with its line (diplo_tick)
        if (g_llm_log && g_log) fprintf(g_log, "# llm: talk P%d refuses the %s of P%d\n", a, j->offer ? "capitulation" : "alliance offer", b);
    }
    if (j->confirm) {   // only its decision counts, not the words
        if (g_llm_log && g_log) fprintf(g_log, "# llm: talk P%d decided when asked again: %s\n", a, did & TOOL_PEACE ? "accepted" : "refused");
        j->reply[0] = 0;
    }
    if (j->reply[0]) {
        pair_add(a, b, a, j->reply);
        g_talk_n_msg++;
        if (g_llm_log && g_log) fprintf(g_log, "# llm: talk P%d -> P%d (message %d, %.1f s): %s\n", a, b, j->talk, j->ms / 1000.0, j->reply);
        if (g_llm_talk_show) {
            chat_line_to(pl, po, j->reply, g_chat_ms);
        }
    }
    // the end it wrote - unless it took a step or its offer stands: those get the other's answer
    if (ended && !did && !g_offer_t[a][b]) {
        if (g_llm_log && g_log) fprintf(g_log, "# llm: talk P%d -> P%d: ends the exchange after message %d\n", a, b, j->talk);
        if (!j->dec) g_talk.a = 0;
        return;
    }
    // the next message: the other's, up to ai_talk_turns (an offer: 2 at least); whoever acted gets an answer
    int next = j->talk + 1, last = j->dec && g_llm_talk_turns < 2 ? 2 : g_llm_talk_turns;
    if (did && next > last) last = next;
    if (next <= last) {
        if (talk_request(b, a, next, NULL, NULL, j->dec)) { if (!j->dec) g_talk.turn = next; return; }
        if (g_offer_t[a][b] && g_players[b]) ai_offer_rules(a, b);   // its offer stands and nobody asks the other
    }
    if (!j->dec) g_talk.a = 0;
}

// fallback=pause: a request older than the timeout pauses the game until no such request is left (then it runs on -
// unless the player paused or resumed it meanwhile: theirs stands)
internal void llm_wait_tick(void) {
    if (!llm_waits()) return;
    DWORD now = os_ticks(), limit = (DWORD)g_llm_timeout * 1000u;
    int stalled = 0;
    for (int i = 0; i < LLM_JOBS; i++) {
        struct llm_job *j = &g_llm_jobs[i];
        LONG st = os_atomic_cas(&j->state, J_FREE, J_FREE);
        stalled |= (st == J_QUEUED || st == J_RUNNING) && j->gen == g_llm_gen && now - j->t0 > limit;
    }
    int paused = game_paused() != 0;
    if (stalled && !g_llm_paused && !paused) {
        if (!queue_pause_toggle()) return;
        g_llm_paused = 1;
        g_llm_paused_t = now;
        ee_game_data *opt = game_data();
        const char *l = sysf(g_llm_unreach ? "llm_wait_down" : "llm_wait", NULL, NULL, NULL, "url", g_llm_url, NULL);
        system_line(l, opt ? game_data_get_line_ms(opt) * 2 : 20000);
        if (g_log) fprintf(g_log, "# llm: paused at %.1f min - waiting for the model (%s)\n", game_time() / 60000.0,
                           g_llm_unreach ? g_llm_last_err : "slow");
    } else if (stalled && g_llm_paused == 1 && !paused && now - g_llm_paused_t > 3000) {   // the player resumed it
        g_llm_paused = 2;
        if (g_log) fprintf(g_log, "# llm: the player resumed the game - the answers still come, no pause again for them\n");
    } else if (!stalled && g_llm_paused) {
        if (g_llm_paused == 1 && paused) queue_pause_toggle();
        if (g_log) fprintf(g_log, "# llm: answered after %.0f s - %s\n", (now - g_llm_paused_t) / 1000.0,
                           g_llm_paused == 1 && paused ? "the game runs on" : "the game was already running");
        g_llm_paused = 0;
    }
}
// every simulation step: show what is answered
internal void llm_tick(void) {
    if (!g_llm_on) return;
    llm_wait_tick();

    // the server can't be reached: fixed lines for a while (llm_down); one answer failed - the server is there, only
    // that request went by the fixed line or the rules (llm_failed). Each once a game.
    LONG note = os_atomic_xchg(&g_llm_fail_note, 0);
    int *told = note == 1 ? &g_llm_told : &g_llm_told_fail;
    if (note && !*told) {
        *told = 1;
        block_line((int)local_player_index(),   // shown and logged
                   sysf(note == 1 ? "llm_down" : "llm_failed", NULL, NULL, NULL, "url", g_llm_url, "error", g_llm_last_err, NULL));
    }
    talk_tick();
    for (int i = 0; i < LLM_JOBS; i++) {
        struct llm_job *j = &g_llm_jobs[i];
        LONG st = os_atomic_cas(&j->state, J_FREE, J_FREE);   // read with a barrier: the reply is complete
        if (st != J_DONE && st != J_FAILED) continue;
        if (j->talk) {   // between AIs: its own order (one exchange at a time)
            talk_done(j, st == J_DONE);
            free(j->body);
            j->body = NULL;
            SET_STATE(j, J_FREE);
            continue;
        }
        int older = 0;   // an earlier request of the same AI still open: this one waits for it
        for (int o = 0; o < LLM_JOBS; o++)
            older |= o != i && g_llm_jobs[o].state != J_FREE && !g_llm_jobs[o].talk && g_llm_jobs[o].ai == j->ai &&
                     (int)(g_llm_jobs[o].seq - j->seq) < 0;
        if (older) continue;
        ee_player *pl = j->ai > 0 && j->ai < PLAYER_SLOTS ? g_players[j->ai] : NULL;
        int ok = j->state == J_DONE;
        for (int m = 0; ok && m < j->nmust; m++)
            if (!strstr(j->reply, j->must[m])) {
                if (g_llm_log && g_log) fprintf(g_log, "# llm: P%d answer lacks \"%s\" - its fixed line instead (answer: %s)\n", j->ai, j->must[m], j->reply);
                ok = 0;
            }
        if (j->gen == g_llm_gen && pl && j->decide) {
            if (ok) g_llm_n_ok++; else g_llm_n_fail++;
            if (!ok && g_llm_log && g_log) fprintf(g_log, "# llm: P%d no answer (%s)\n", j->ai, g_llm_last_err);
            llm_apply(j, ok);
        } else if (j->gen == g_llm_gen && pl) {
            const char *say = ok ? j->reply : j->chat ? NULL : j->fixed;
            if (ok) g_llm_n_ok++; else if (j->state == J_FAILED) g_llm_n_fail++;
            if (!ok && !j->chat) g_llm_n_fixed++;
            if (j->deed.again) llm_deed(j, pl, say);
            else if (say) {   // every line shown here is one the local player hears
                ee_player *to = j->to_name ? player_at(j->to) : NULL;
                if (to && reads_along()) chat_line_to(pl, to, say, g_chat_ms);
                else chat_line(pl, say, g_chat_ms);
                if (j->to == own_player() || j->chat) llm_hist_add(j->ai, 1, say);
                g_llm_last_ai = j->ai;
                g_llm_last_t = game_time();
            }
            if (g_llm_log && g_log) {
                if (ok) fprintf(g_log, "# llm: P%d %s (%.1f s): %s\n", j->ai, j->chat ? "answers" : "says", j->ms / 1000.0, j->reply);
                else if (j->state == J_FAILED) fprintf(g_log, "# llm: P%d no answer (%s)%s%s\n", j->ai, g_llm_last_err,
                                                       j->chat ? "" : " - the fixed line: ", j->chat ? "" : j->fixed);
            }
        }
        free(j->body);
        j->body = NULL;
        SET_STATE(j, J_FREE);
    }
}

// a line the local player heard with its fixed text (no model): the AI that spoke last; part of the exchange if it
// was said to him
internal void llm_heard(ee_player *pl, ee_player *other, const char *text) {
    if (!g_llm_on || !pl) return;
    if (other && other == player_at(own_player())) llm_hist_add(pidx(pl), 1, text);
    g_llm_last_ai = pidx(pl);
    g_llm_last_t = game_time();
}

// cmd: llm - state; llm say P TEXT: the local player's chat line TEXT meant for AI P (without sending it); llm filter
// M [P...]: the local player's chat mode M (0 everyone, 1 allies, 2 enemies, 3 the players listed) set directly, as the
// chat dialog's choice would (tests)
internal void cmd_llm(char *out, const char *args) {
    int p = 0, n = 0;
    if (sscanf(args, "filter %d %n", &p, &n) == 1) {
        ee_player *pm = player_at((int)local_player_index());
        if (!pm || p < 0 || p > 3) { REPLY("error: no local player or bad mode\n"); return; }
        player_set_chat_to(pm, p);
        for (int i = 0; i < PLAYER_SLOTS; i++) player_set_chat_to_player(pm, i, 0);
        for (const char *s = args + n; p == 3 && *s;) {
            char *e;
            long v = strtol(s, &e, 10);
            if (e == s) break;
            if (v >= 0 && v < PLAYER_SLOTS) player_set_chat_to_player(pm, v, 1);
            s = e;
        }
        REPLY("chat mode %d, chosen:", p);
        for (int i = 0; i < PLAYER_SLOTS; i++) if (player_get_chat_to_player(pm, i)) REPLY(" P%d", i);
        REPLY("\n");
        return;
    }
    int h2 = 0;
    if (sscanf(args, "prompt %d %d", &p, &h2) == 2) {   // the system message and the tools AI p would get towards h2: the log
        ee_player *pl = player_at(p);
        if (!pl || !g_players[p] || !player_at(h2)) { REPLY("error: P%d is no AI or no player %d\n", p, h2); return; }
        struct sbuf b = { 0 };
        llm_system(&b, pl, p, h2, TOOL_PEACE | TOOL_WAR | TOOL_TRIBUTE);
        sb_tools(&b, TOOL_PEACE | TOOL_WAR | TOOL_TRIBUTE | TOOL_REFUSE, p, h2);
        if (g_log && b.p) fprintf(g_log, "# llm prompt P%d -> P%d: %s\n", p, h2, b.p);
        free(b.p);
        int open = g_players[h2] ? pair_tools(p, h2, game_time()) : llm_tools_for(p, h2, game_time());
        REPLY("written to the log; steps open now:%s%s%s%s (constrained %d)\n", open & TOOL_PEACE ? " peace" : "",
              open & TOOL_WAR ? " war" : "", open & TOOL_TRIBUTE ? " tribute" : "", open ? "" : " none", g_llm_constrained);
        return;
    }
    if (sscanf(args, "say %d %n", &p, &n) == 1 && n) {
        ee_player *pl = player_at(p);
        if (!pl || !g_players[p]) { REPLY("error: P%d is no AI\n", p); return; }
        g_llm_last_ai = p;
        g_llm_last_t = game_time();
        llm_player_chat(args + n);
        REPLY("asked\n");
        return;
    }
    int q = 0;
    for (int i = 0; i < LLM_JOBS; i++) q += g_llm_jobs[i].state != J_FREE;
    REPLY("decide %d (%s): decisions %u, with a step taken %u\n", g_llm_decide, llm_deciding() ? "deciding" : "not deciding",
          g_llm_n_dec, g_llm_n_acts);
    REPLY("ai_talk %d (show %d, gap %d s, turns %d), ai_decide %d (%s): exchanges %u, messages %u, steps taken %u, failed %u, "
          "dropped %u%s\n", g_llm_ai_talk, g_llm_talk_show, g_llm_talk_gap, g_llm_talk_turns, g_llm_ai_decide,
          llm_ai_deciding() ? "deciding" : "not deciding", g_talk_n_ex, g_talk_n_msg, g_talk_n_acts, g_talk_n_fail,
          g_talk_n_drop, g_talk.a ? " (one running)" : "");
    REPLY("llm %s, url %s, model '%s', lines %d, chat %d, timeout %d s; %s; answers %u, failed %u (late %u), fixed lines "
          "%u, pending %d, think %d%s%s%s\n", g_llm_on ? "on" : "off", g_llm_url, g_llm_model, g_llm_lines, g_llm_chat, g_llm_timeout,
          (LONG)(g_llm_down_until - os_ticks()) > 0 ? "DOWN" : "up", g_llm_n_ok, g_llm_n_fail, g_llm_n_late,
          g_llm_n_fixed, q, g_llm_think, g_llm_effort_refused ? " (refused by the server)" : "", g_llm_last_err[0] ? "; last error: " : "", g_llm_last_err);
}

internal void llm_install(void) {
    g_llm_on = g_set.llm_enabled;
    g_llm_lines = g_set.llm_lines;
    g_llm_chat = g_set.llm_chat;
    g_llm_timeout = g_set.llm_timeout;
    g_llm_max_tokens = g_set.llm_max_tokens;
    g_llm_temp = setting_pct(g_set.llm_temperature);   // 80% = 0.8
    g_llm_log = g_set.llm_log;
    g_llm_think = g_set.llm_think;
    g_llm_decide = g_set.llm_decide;
    g_llm_ai_talk = g_set.llm_ai_talk;
    g_llm_talk_show = g_set.llm_ai_talk_show;
    g_llm_talk_gap = g_set.llm_ai_talk_gap;
    g_llm_talk_turns = g_set.llm_ai_talk_turns;
    g_llm_ai_decide = g_set.llm_ai_decide;
    g_llm_equal = g_set.llm_equal;
    g_llm_memory = g_set.llm_memory;
    g_llm_constrained = g_set.llm_constrained;
    os_strcpyn(g_llm_url, g_set.llm_url, sizeof g_llm_url);
    os_strcpyn(g_llm_model, g_set.llm_model, sizeof g_llm_model);
    os_strcpyn(g_llm_key, g_set.llm_api_key, sizeof g_llm_key);
    os_strcpyn(g_llm_extra, g_set.llm_extra, sizeof g_llm_extra);
    g_llm_wait = g_set.llm_fallback == 1;           // rules | pause (rows.h)
    g_llm_mem_player = g_set.llm_memory_mode == 1;  // pair | player
    if (g_llm_timeout < 2) g_llm_timeout = 2;
    if (g_llm_timeout > 120) g_llm_timeout = 120;
    if (g_llm_max_tokens < 16) g_llm_max_tokens = 16;
    if (g_llm_max_tokens > 8000) g_llm_max_tokens = 8000;
    if (g_llm_talk_gap < 10) g_llm_talk_gap = 10;
    if (g_llm_talk_turns < 1) g_llm_talk_turns = 1;   // no upper limit: [end] or the turns, whatever comes first
    if (g_texts_missing) g_llm_on = 0;   // no prompt texts (texts.c)
    if (!g_llm_on) { if (g_log) fprintf(g_log, "# llm: off\n"); return; }
#ifdef _WIN32
    WCHAR wurl[256];
    MultiByteToWideChar(CP_ACP, 0, g_llm_url, -1, wurl, 256);
    URL_COMPONENTS uc;
    memset(&uc, 0, sizeof uc);
    uc.dwStructSize = sizeof uc;
    uc.lpszHostName = g_llm_host;
    uc.dwHostNameLength = 128;
    uc.lpszUrlPath = g_llm_path;
    uc.dwUrlPathLength = 256;
    if (!WinHttpCrackUrl(wurl, 0, 0, &uc)) {
        if (g_log) fprintf(g_log, "# llm: bad url '%s' - off\n", g_llm_url);
        g_llm_on = 0;
        return;
    }
    g_llm_port = uc.nPort;
    g_llm_https = uc.nScheme == INTERNET_SCHEME_HTTPS;
#else   // scheme://host[:port][/path], as WinHttpCrackUrl reads it; https wants a TLS the mod has not here
    const char *u = g_llm_url, *host = strstr(u, "://");
    g_llm_https = host && host - u == 5 && !os_strnicmp(u, "https", 5);
    int scheme_ok = host && (g_llm_https || (host - u == 4 && !os_strnicmp(u, "http", 4)));
    host = host ? host + 3 : u;
    const char *path = host + strcspn(host, "/?#"), *colon = NULL;
    const char *h0 = host, *h1 = path;   // the host without [ ] round an IPv6 address
    if (*host == '[') {
        const char *rb = memchr(host, ']', (size_t)(path - host));
        h0 = host + 1, h1 = rb ? rb : path;
        colon = rb && rb[1] == ':' ? rb + 1 : NULL;
    } else colon = memchr(host, ':', (size_t)(path - host));
    if (colon && colon < h1) h1 = colon;
    g_llm_port = colon ? atoi(colon + 1) : g_llm_https ? 443 : 80;
    if (!scheme_ok || h1 <= h0 || h1 - h0 >= (int)sizeof g_llm_host || g_llm_port <= 0 || g_llm_port > 65535 ||
        strlen(path) >= sizeof g_llm_path) {
        if (g_log) fprintf(g_log, "# llm: bad url '%s' - off\n", g_llm_url);
        g_llm_on = 0;
        return;
    }
    if (g_llm_https) {
        if (g_log) fprintf(g_log, "# llm: url '%s' - https needs Windows' WinHTTP, here only http - off\n", g_llm_url);
        g_llm_on = 0;
        return;
    }
    memcpy(g_llm_host, h0, (size_t)(h1 - h0));
    g_llm_host[h1 - h0] = 0;
    snprintf(g_llm_path, sizeof g_llm_path, "%s%s", *path == '/' ? "" : "/", path);
#endif
    g_llm_event = os_event_new(FALSE, FALSE);
    g_llm_thread = os_thread_new(llm_worker, NULL);
    if (g_log) fprintf(g_log, "# llm: on - %s, model '%s', lines %d, chat %d, decide %d, ai_talk %d (show %d, gap %d s, turns %d), "
                       "ai_decide %d, equal %d, timeout %d s, fallback %s, constrained %d, memory %d (%s)\n", g_llm_url, g_llm_model, g_llm_lines,
                       g_llm_chat, g_llm_decide, g_llm_ai_talk, g_llm_talk_show, g_llm_talk_gap, g_llm_talk_turns, g_llm_ai_decide,
                       g_llm_equal, g_llm_timeout, g_llm_wait ? "pause" : "rules", g_llm_constrained, g_llm_memory,
                       g_llm_mem_player ? "per player" : "per pair");

}
