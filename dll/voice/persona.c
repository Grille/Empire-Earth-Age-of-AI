// AI PERSONALITIES: every AI player gets a personality from <game>\ageofai\personalities\*.eeai - a name, traits (0-100) that
// steer its diplomacy, and the lines it says in situations of the game. Included by eeaimod.c after defence.c,
// before diplo.c (which makes the decisions and raises most of the situations).
//
// File format (UTF-8 or ANSI; the syntax: expr.c THE TEXT FILES):
//   include("pack_base.eeai")          a layer: its lines, names, keys after its own; mod/computer.eeai and
//                                      mod/prompt.eeai are layers of every personality unnamed (FILES below)
//   register_personality()             this file is a personality (else a library, for others to include)
//   personality = {
//       name = "Merchant Benedict"     the player's name in the game (replaces "Computer"; empty = keep)
//       color = ["yellow", "lightyellow"]  favoured colours on random maps
//       aggression = 80%               the traits 0%-100%: aggression loyalty pride greed forgiveness caution talk
//       character => "..."             for the language model (llm.c)
//   }
//   rich = me.stock > 5000             a name outside the records (vars): an expression for its lines, before
//                                      mod/system.eeai's
//   lines = {                          English (other languages: a file of their own, at the release)
//       they_declare_war => ["Variant one", opinion < -50 ? "Variant two {them}"]   any expression: one string, a list ...
//   }
//   decide = {                         its decisions as expressions (persona_decide; mod/computer.eeai's the base)
//       peace_score => opinion + ...   a number; a key it has none of: its includes', else the built-in rule
//   }
//   style = {                          EXPERIMENTAL, only with [general] ai_style=1 (default 0): ageofai.ini keys
//       epoch_min = 45                 (settings.c k_style_keys) on top of the difficulty's settings for this AI
//   }
//   prompt = {                         what its language model is told (texts.c; mod/prompt.eeai has every key)
//       intro => "..."
//   }
// In braces: {them} the player the line is about, {me} the speaker, {enemy} a third player (alliances),
// {epoch} the speaker's age, {tribute} the resources offered / paid (capitulation), or an expression (expr.c). A
// situation without a line (or one that is nothing now) falls back (line_fallback, the layers: mod/computer.eeai) or stays silent
// (the game's own lines for wonders, flares and war remain where the personality has none).
//
// Assignment at the AI's first update: ageofai.ini [general] personality_P<n>=<file name without .ini>, otherwise
// random, every personality once before any repeats (autotest: from the map seed, so runs repeat).
// ageofai.ini [general] ai_lines = 1 (default) lines on, 0 off; ai_names = 1 (default) the personalities' names.
//
// Strings: UWideString takes only char * (the game's ANSI code page), so UTF-8 files are converted on load.
// Randomness: an own generator - the game's rand() is part of the simulation and must not be touched.

internal const char *const k_trait_keys[T_N] = { "aggression", "loyalty", "pride", "greed", "forgiveness", "caution", "talk" };

// situations: key, chance in % at talk=50 (100 = always, scaled by talk otherwise), cooldown s per AI, audience:
// who is meant to hear it - everyone, the AI's allies (plans, worries, calls for help) or only {them}, the player
// it is said to (taunts, diplomacy). The local player sees a line only when they are in its audience - an enemy AI
// doesn't tell them that it attacks someone else. With [general] ai_debug_chat=debug or status (debug) every line shows, marked.
enum audience { A_ALL, A_ALLIES, A_NAME };
internal const struct { const char *key; int chance, cooldown; enum audience aud; } k_lines[L_N] = {
    { "greeting", 60, 0, A_ALL }, { "they_declare_war", 100, 20, A_NAME }, { "they_betray", 100, 20, A_NAME },
    { "accept_peace", 100, 0, A_NAME }, { "refuse_peace", 100, 60, A_NAME }, { "offer_alliance", 100, 0, A_NAME },
    { "they_accept_alliance", 100, 0, A_NAME }, { "they_ignore_offer", 100, 0, A_NAME }, { "betray", 100, 0, A_NAME },
    { "they_send_tribute", 100, 20, A_NAME }, { "they_send_small_tribute", 100, 60, A_NAME },
    { "attack", 40, 300, A_ALLIES }, { "under_attack", 60, 240, A_ALLIES }, { "building_lost", 25, 180, A_ALLIES },
    { "epoch_up", 50, 60, A_ALL }, { "enemy_ahead", 40, 600, A_ALLIES }, { "winning", 40, 600, A_NAME },
    { "losing", 50, 600, A_ALLIES }, { "desperate", 100, 0, A_ALLIES }, { "enemy_defeated", 80, 30, A_ALL },
    { "ally_defeated", 80, 30, A_ALLIES }, { "defeated", 100, 0, A_ALL }, { "wonder_threat", 100, 60, A_ALL },
    { "wonder_help", 100, 60, A_ALLIES }, { "wonder_nohelp", 100, 60, A_ALLIES }, { "help_land", 100, 30, A_ALLIES },
    { "help_air", 100, 30, A_ALLIES }, { "help_naval", 100, 30, A_ALLIES }, { "help_none", 100, 30, A_ALLIES },
    { "surrender", 100, 0, A_ALL }, { "capitulate", 100, 0, A_NAME }, { "they_accept_capitulation", 100, 0, A_NAME },
    { "they_refuse_capitulation", 100, 0, A_NAME }, { "announce_attack", 60, 300, A_NAME },
    { "all_submitted", 100, 0, A_NAME }, { "other_victory", 100, 0, A_ALL },
    { "refuse_peace_their_ally", 100, 60, A_NAME }, { "refuse_peace_my_ally", 100, 60, A_NAME },
    { "grumble_at_lord", 100, 60, A_NAME }, { "refuse_peace_as_vassal", 100, 60, A_NAME },
    { "territory_taken", 60, 180, A_NAME }, { "territory_lost", 60, 180, A_NAME },
    { "territory_held", 50, 300, A_NAME }, { "landing", 70, 300, A_NAME }, { "title", 100, 0, A_ALL },
    { "demand_vassalage", 100, 0, A_NAME }, { "accept_vassalage", 100, 0, A_NAME },
    { "refuse_vassalage", 100, 0, A_NAME }, { "they_accept_vassalage", 100, 0, A_NAME },
    { "break_peace", 100, 0, A_NAME }, { "threaten", 100, 0, A_NAME }, { "give_in_to_threat", 100, 0, A_NAME },
    { "defy_threat", 100, 0, A_NAME }, { "give_ultimatum", 100, 0, A_NAME },
    { "leave_ally_over_enemy", 100, 0, A_NAME }, { "they_keep_spoils", 100, 0, A_NAME },
    { "pass_on_spoils", 100, 0, A_NAME }, { "end_alliance", 100, 0, A_NAME }, { "resent_lord", 100, 900, A_NAME },
    { "complain_to_ally", 100, 900, A_NAME }, { "offer_trade", 100, 0, A_NAME },
    { "they_ally_with_enemy", 100, 0, A_NAME }, { "withdraw_offer", 100, 0, A_NAME }, { "offer_peace", 100, 0, A_NAME },
    { "offer_protection", 100, 0, A_NAME }, { "refuse_deal_low", 100, 15, A_NAME },
    { "refuse_deal_insulted", 100, 15, A_NAME }, { "refuse_deal_tired", 100, 30, A_NAME },
    { "counter_offer", 100, 15, A_NAME }, { "claim_mine", 100, 0, A_NAME }, { "threaten_over_mine", 100, 0, A_NAME },
    { "accept_alliance", 100, 0, A_NAME }, { "refuse_alliance", 100, 60, A_NAME },
    { "ask_freedom", 100, 0, A_NAME }, { "demand_freedom", 100, 0, A_NAME }, { "they_grant_freedom", 100, 0, A_NAME },
    { "they_refuse_freedom", 100, 0, A_NAME }, { "grant_freedom", 100, 0, A_NAME }, { "refuse_freedom", 100, 0, A_NAME },
    { "war_as_vassal", 100, 0, A_NAME }, { "war_on_ally_as_vassal", 100, 0, A_NAME }, { "peace_as_vassal", 100, 0, A_NAME },
    { "warn_off_vassal", 100, 0, A_NAME }, { "fight_over_vassal", 100, 0, A_NAME }, { "give_up_vassal", 100, 0, A_NAME },
    { "accept_mediation", 100, 0, A_NAME }, { "refuse_mediation", 100, 15, A_NAME },
    { "ask_peace_for_friend", 100, 0, A_NAME }, { "sell_peace", 100, 0, A_NAME }, { "arrange_peace", 100, 0, A_NAME },
    { "warn_trespass", 100, 0, A_NAME }, { "threaten_over_trespass", 100, 0, A_NAME },
    { "protest_friendly_fire", 100, 0, A_NAME }, { "protest_killed_citizens", 100, 0, A_NAME },
    { "protest_destroyed_building", 100, 0, A_NAME }, { "excuse_buildup", 100, 0, A_NAME },
    { "warn_of_buildup", 100, 0, A_NAME }, { "ask_supplies", 100, 0, A_NAME }, { "they_refuse_supplies", 100, 0, A_NAME },
    { "send_supplies", 100, 0, A_NAME }, { "refuse_supplies", 100, 0, A_NAME },
    { "ask_mine", 100, 0, A_NAME }, { "they_grant_mine", 100, 0, A_NAME }, { "they_refuse_mine", 100, 0, A_NAME },
    { "grant_mine", 100, 0, A_NAME }, { "refuse_mine", 100, 0, A_NAME }, { "leave_mine", 100, 0, A_NAME },
};
// THE KEYS' OLD NAMES (until 2026-12-20; the player: "some of the keys are a bit ambiguous, is the ai asking? is it
// answering?"): a key says what the AI does, one with they_ what the other player did. A file with an old name is told the
// new one; a save from before holds its personalities' lines and handlers under the old ones (persona_set.c). The one
// said both ways is two now: they_accept_alliance first, the one its prompt text described.
internal const char *const k_line_old[][2] = {
    { "war_declared", "they_declare_war" }, { "betrayed", "they_betray" }, { "peace_accept", "accept_peace" },
    { "peace_refuse", "refuse_peace" }, { "alliance_offer", "offer_alliance" },
    { "offer_accepted", "they_accept_alliance" }, { "offer_accepted", "accept_alliance" },
    { "offer_withdrawn", "they_ignore_offer" }, { "tribute_thanks", "they_send_tribute" },
    { "tribute_small", "they_send_small_tribute" }, { "capitulate_accepted", "they_accept_capitulation" },
    { "capitulate_refused", "they_refuse_capitulation" }, { "attack_threat", "announce_attack" },
    { "block_refuse", "refuse_peace_their_ally" }, { "block_refuse_own", "refuse_peace_my_ally" },
    { "vassal_grumble", "grumble_at_lord" }, { "ask_lord", "refuse_peace_as_vassal" },
    { "demand_vassal", "demand_vassalage" }, { "demand_submit", "accept_vassalage" },
    { "demand_defy", "refuse_vassalage" }, { "demand_accepted", "they_accept_vassalage" },
    { "threat_yield", "give_in_to_threat" }, { "threat_defy", "defy_threat" }, { "ally_ultimatum", "give_ultimatum" },
    { "ally_left", "leave_ally_over_enemy" }, { "spoils_denied", "they_keep_spoils" },
    { "spoils_shared", "pass_on_spoils" }, { "alliance_ended", "end_alliance" }, { "vassal_resents", "resent_lord" },
    { "ally_idle", "complain_to_ally" }, { "trade_offer", "offer_trade" }, { "offer_spurned", "they_ally_with_enemy" },
    { "offer_settled", "withdraw_offer" }, { "offer_low", "refuse_deal_low" },
    { "offer_insult", "refuse_deal_insulted" }, { "offer_tired", "refuse_deal_tired" },
    { "offer_counter", "counter_offer" }, { "land_claim", "claim_mine" }, { "land_demand", "threaten_over_mine" },
};
#define N_LINE_OLD (int)(sizeof k_line_old / sizeof *k_line_old)
internal const char *line_new_name(const char *key, size_t n) {   // the (first) new name of an old key of n characters, NULL: it is none
    for (int i = 0; i < N_LINE_OLD; i++) if (strlen(k_line_old[i][0]) == n && !strncmp(key, k_line_old[i][0], n)) return k_line_old[i][1];
    return NULL;
}
internal void line_unknown(struct tlex *l, const char *key, size_t n, const char *on) {   // told: an unknown situation - on_ a handler's
    char why[160];
    const char *now = line_new_name(key, n);
    if (now && !strncmp(key, "offer_accepted", n)) snprintf(why, sizeof why, "%soffer_accepted is two now: %sthey_accept_alliance (they take the AI's offer), %saccept_alliance (the AI takes theirs)", on, on, on);
    else if (now) snprintf(why, sizeof why, "%s%.*s is called %s%s now", on, (int)n, key, on, now);
    else snprintf(why, sizeof why, "%s", *on ? "on_<situation>: an unknown situation (the README's lines)" : "an unknown situation");
    tl_error(l, why);
}
// Who raises them: diplo.c the diplomacy, the war state and the epochs; ai/news.c the force's pushes (attack,
// announce_attack, landing) and the territories (territory_taken, territory_lost, territory_held); THE SHOWN NAME below
// a new title (title). The game's computer
// player alone raises the calls for help and wonder_nohelp (hook_native_chat) - with it off ([ai_base] aoai_enabled = 1,
// the default) they are never said: the mod sends an ally no help yet. wonder_threat, wonder_help: ai/wonders.c.
// GAME AI ONLY: wonder_nohelp help_land help_air help_naval help_none

// DECISIONS (decide): what an AI wants, worked out by diplo.c with me = the AI, them = the other player, enemy = the
// AI's strongest enemy (none: a missing player, to be checked) - a number each, from the personality or the first of
// its layers that has the key (mod/computer.eeai the last); a mistake (or no number) passes it to the next layer, and
// with none left the answer is no (told once). The rules around them (who may be asked, timers, the offers) stay
// diplo.c's.
internal const char *const k_decide_keys[D_N] = { "peace_score" };
internal int decide_key(const char *key) { int k = 0; while (k < D_N && strcmp(key, k_decide_keys[k])) k++; return k; }

#define MAX_PERSONAS 32
#define MAX_VARIANTS 12
#define INCLUDES_MAX 8
#define LAYERS_MAX 8
struct includes { int n; char name[INCLUDES_MAX][64]; };
#define PFIELDS 24
// the records a class may override whole (persona's stop) - merge (or neither, where no base has it) takes the base's
// entries it doesn't write (expr.c CLASSES)
enum { ST_PERSONALITY = 1, ST_STYLE = 2, ST_PRIORITIES = 4, ST_DECIDE = 8, ST_LINES = 16, ST_PROMPT = 32 };
internal const char *const k_st_rec[] = { "personality", "style", "priorities", "decide", "lines", "prompt" };
struct persona {
    char file[40];
    char *name;   // name=: an expression - a string, or a list in order of preference (persona_name); NULL: none
    char *title, *civ;   // title=, civilization=: expressions of the game, worked out as it goes on (THE SHOWN NAME); NULL none
    char character[600];   // character =>: a few words about it for the language model (llm.c), a text with {placeholders}
    int trait[T_N];
    char *color;   // color=: the favoured player colours, an expression - a list in order of preference (persona_colors)
    char *style_key[16], *style_val[16];   // style: ageofai.ini settings for this personality (ai_style=1) - expressions
    int nstyle;
    char *prio_key[16], *prio_val[16];     // priorities: its priority list (ai_style=1; ai/priority.c) - expressions
    int nprio;
    char *line[L_N];   // a situation's line: an expression (expr.c) - a string, a list of them, conditions
    struct xvars vars;   // its names outside the records (vars), its includes' after them
    char *decide[D_N];   // decide: a decision's expression (its own, else its includes'); NULL: the built-in rule
    char **prompt;   // prompt: the language model's texts by k_tpl index, its own only (texts.c tpl_find); NULL: none
    struct includes inc;   // its class's base (expr.c CLASSES: the scan's) - one
    struct persona *layer[LAYERS_MAX];   // its bases, up the chain (persona_layers)
    int nlayer, registered, resolving;   // registered: a class not abstract that reaches computer - a personality
    unsigned stop;   // the records it overrides (ST_*): its bases' are left out of them - from it on down the chain
    int prio_merge;  // merge priorities = { ... }: its rows first, its bases' others after them
    char ovr_rec[8][40];   // its own records it overrides (override colors = { ... }): its bases' members left out
    int novr;
    unsigned trait_set;   // the traits it sets itself (bit per trait): the others from its layers, else 50%
    int gender;           // gender=: 1 gender.female, 2 gender.male - 0 none written (its layers', else none: X.gender 0, "")
    int lean[LN_N];       // its leanings (ai/settings.c THE LEANINGS) 0 to 100, as the traits
    unsigned lean_set;
    int nfield;   // its fields, name: type at its top (PERSONALITY STATE): each AI's own, starting as field_src
    char field_name[PFIELDS][40], field_type[PFIELDS][12];   // type: as written or its value's ("" a dict: its value's)
    int field_line[PFIELDS];
    char *field_src[PFIELDS];
};
internal struct persona g_personas[MAX_PERSONAS];
internal int g_npersonas;
internal uint32_t g_persona_hash;   // the files they were read from (persona_files_hash): a save's says whether they changed
internal int g_persona_of[PLAYER_SLOTS] = { [0 ... PLAYER_SLOTS - 1] = -1 };
internal int g_persona_assigned[PLAYER_SLOTS];
// THE SHOWN NAME (persona_show), by player: its personality's name as chosen (with its number, without its title),
// its title and civilization as shown, when they were last worked out
internal char g_pname[PLAYER_SLOTS][48], g_ptitle[PLAYER_SLOTS][41], g_pciv[PLAYER_SLOTS][48];
internal uint32_t g_pshow_t[PLAYER_SLOTS];
// Only a skirmish (a random map) gives its computer players personalities by itself - a scenario's and a campaign's
// keep their own names and say nothing of their own unless a script gives one (persona(2, "fuchs") in setup.eeai's
// on_scenario(); the player 2026-11-16: "on default the personalities should only auto enable for skimishes, for
// scenarios there are eeai scripts to enable it" - a campaign's opening cinematic had the AIs greeting each other).
// A saved game knows from its state file (block persona_pick): who had which, and whether the game gave them; a save
// without it (made before) as a skirmish's.
internal int g_persona_auto;      // AIs without one get one at random (persona_assign)
internal int g_persona_given[PLAYER_SLOTS]; // by player: the personality a script or the save gave before its first update (-1 none)
internal int g_ai_talk = 1, g_ai_names = 1;
internal int g_ai_style;   // [general] ai_style: 1 = the personalities' style settings apply (default 0: off)
internal char g_persona_force[PLAYER_SLOTS][40];
internal uint32_t g_talk_last[PLAYER_SLOTS][L_N], g_talk_any[PLAYER_SLOTS];
internal uint32_t g_talk_said[PLAYER_SLOTS][L_N];   // the last line's hash (not the same twice when there is a choice)
internal unsigned g_talk_lines[PLAYER_SLOTS];
internal uint32_t g_attack_sent[PLAYER_SLOTS][PLAYER_SLOTS];   // [ai][target]: game time its last attack wave set out (the AI voice)
internal uint8_t g_attack_news[PLAYER_SLOTS];   // [ai]: an attack launched, not told yet (persona_attack)
internal uint32_t g_rnd = 0x9E3779B9u;

internal uint32_t rnd32(void) { g_rnd ^= g_rnd << 13; g_rnd ^= g_rnd >> 17; g_rnd ^= g_rnd << 5; return g_rnd; }
internal unsigned g_rnd_draws;   // how many draws so far (texts bench)
internal int rnd(int n) { g_rnd_draws++; return n > 0 ? (int)(rnd32() % (unsigned)n) : 0; }

// THE GAME'S CODE PAGE, a character's class and case (here and in llm.c): in the retail DLL the ANSI code page's,
// Windows' own calls; in OpenEE64 (EE_MOD_NATIVE) Windows-1252 on every OS, Windows too, the ANSI page of the
// languages the game ships in Latin letters, and its conversions to and from UTF-16 and UTF-8 below (base/os.h has
// none yet) - the .eeai files' texts are compared, hashed and named in decisions every PC makes alike, so their bytes
// must not depend on a Windows PC's system code page (CP_SYSTEM: the retail DLL's)
#if defined _WIN32 && !defined EE_MOD_NATIVE
#define CP_SYSTEM 1
#define cp_alpha(c) IsCharAlphaA(c)
#define cp_lower(s) CharLowerA(s)
#define cp_lead_byte(c) IsDBCSLeadByte(c)
#else
// 0x80 .. 0x9F (the rest of the page is Unicode's first 256)
internal const uint16_t k_cp1252_80[32] = {
    0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D,
    0x017D, 0x008F, 0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A,
    0x0153, 0x009D, 0x017E, 0x0178 };
internal WCHAR cp_wide(char c) {
    unsigned char u = (unsigned char)c;
    return u >= 0x80 && u < 0xA0 ? k_cp1252_80[u - 0x80] : u;
}
internal char cp_narrow(unsigned w) {   // '?' for what the page has not
    if (w < 0x80 || (w >= 0xA0 && w < 0x100)) return (char)w;
    for (int i = 0; i < 32; i++) if (k_cp1252_80[i] == w) return (char)(0x80 + i);
    return '?';
}
internal int cp_alpha(char c) {
    unsigned char u = (unsigned char)c;
    return (unsigned)((u | 32) - 'a') < 26u || u == 0x83 || u == 0x8A || u == 0x8C || u == 0x8E || u == 0x9A ||
           u == 0x9C || u == 0x9E || u == 0x9F || u == 0xAA || u == 0xB5 || u == 0xBA || (u >= 0xC0 && u != 0xD7 && u != 0xF7);
}
internal char *cp_lower(char *s) {
    for (unsigned char *p = (unsigned char *)s; *p; p++) {
        if ((*p >= 'A' && *p <= 'Z') || (*p >= 0xC0 && *p <= 0xDE && *p != 0xD7)) *p += 32;
        else if (*p == 0x8A || *p == 0x8C || *p == 0x8E) *p += 16;
        else if (*p == 0x9F) *p = 0xFF;
    }
    return s;
}
#define cp_lead_byte(c) ((void)(c), 0)   // a page of one byte a character
// the code page's text (with its ending 0) as UTF-16, as MultiByteToWideChar(CP_ACP, 0, s, -1, out, cap): the count
// written, 0 out too small; cap 0: the count needed
internal int cp_acp_to_w(const char *s, WCHAR *out, int cap) {
    int n = (int)strlen(s) + 1;
    if (!cap) return n;
    if (n > cap) return 0;
    for (int i = 0; i < n; i++) out[i] = cp_wide(s[i]);
    return n;
}
// n bytes of UTF-8 (-1: up to and with the ending 0) as UTF-16, as MultiByteToWideChar(CP_UTF8, ...): the count
// written, 0 out too small; cap 0: the count needed; strict (MB_ERR_INVALID_CHARS): 0 for a byte that is no UTF-8,
// else U+FFFD in its place
internal int cp_utf8_to_w(const char *s, int n, WCHAR *out, int cap, int strict) {
    const unsigned char *p = (const unsigned char *)s, *end = p + (n < 0 ? strlen(s) + 1 : (size_t)n);
    int o = 0;
    while (p < end) {
        unsigned c = *p++, need = 0, lo = 0;
        if (c >= 0xF0 && c < 0xF5) need = 3, c &= 7, lo = 0x10000;
        else if (c >= 0xE0 && c < 0xF0) need = 2, c &= 15, lo = 0x800;
        else if (c >= 0xC2 && c < 0xE0) need = 1, c &= 31, lo = 0x80;
        else if (c >= 0x80) need = 9;   // a byte no sequence starts with
        for (; need && need < 9 && p < end && (*p & 0xC0) == 0x80; need--) c = c << 6 | (*p++ & 63);
        if (need || c < lo || (c >= 0xD800 && c < 0xE000) || c > 0x10FFFF) {
            if (strict) return 0;
            c = 0xFFFD;
        }
        int k = c >= 0x10000 ? 2 : 1;
        if (cap && o + k > cap) return 0;
        if (cap && k == 2) out[o] = (WCHAR)(0xD800 + ((c - 0x10000) >> 10)), out[o + 1] = (WCHAR)(0xDC00 + (c & 0x3FF));
        else if (cap) out[o] = (WCHAR)c;
        o += k;
    }
    return o;
}
// n UTF-16 characters (-1: up to and with the ending 0) in the code page, as WideCharToMultiByte(CP_ACP, 0, ...)
// with '?' for what it has not: the bytes written, 0 out too small; cap 0: the count needed
internal int cp_w_to_acp(const WCHAR *w, int n, char *out, int cap) {
    if (n < 0) for (n = 0; w[n++]; ) {}
    int o = 0;
    for (int i = 0; i < n; i++, o++) {
        unsigned c = w[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && w[i + 1] >= 0xDC00 && w[i + 1] < 0xE000) i++;   // a pair: one '?'
        if (cap && o >= cap) return 0;
        if (cap) out[o] = cp_narrow(c);
    }
    return o;
}
#endif


// whole file as text in the ANSI code page (UTF-8 converted), malloc'd, or NULL
internal char *read_text_acp(const char *path) {
    size_t en = 0;
#ifdef EE_MOD_NATIVE
    // OpenEE64: a game's synced file first (base/os.h MOUNTED FOLDERS, eeaimod.c game_synced_personalities), before an
    // editor's unsaved text: the synced bytes are what every PC of the game plays, an editor's this PC's alone. A
    // mounted folder's name that is none of the game's files is no file - neither the editor's nor the disk's
    const char *mounted;
    int in = os_mount_file(path, &mounted, &en);
    if (!in) return NULL;
    char *raw = in > 0 ? malloc(en + 1) : edit_text_of(path, &en);   // an editor's unsaved text (base/edits.c)
    if (in > 0 && !raw) return NULL;
    if (in > 0) memcpy(raw, mounted, en);
#else
    char *raw = edit_text_of(path, &en);   // an editor's unsaved text (base/edits.c)
#endif
    DWORD size = (DWORD)en;
    if (!raw) {
#ifdef _WIN32
        HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        if (h == INVALID_HANDLE_VALUE) return NULL;
        DWORD got = 0;
        size = GetFileSize(h, NULL);
        raw = size < (1u << 20) ? malloc(size + 1) : NULL;
        if (raw && (!ReadFile(h, raw, size, &got, NULL) || got != size)) { free(raw); raw = NULL; }
        CloseHandle(h);
#else
        FILE *f = os_fopen(path, "rb");
        if (!f) return NULL;
        long n = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
        rewind(f);
        size = n > 0 ? (DWORD)n : 0;
        raw = n >= 0 && size < (1u << 20) ? malloc(size + 1) : NULL;
        if (raw && fread(raw, 1, size, f) != size) { free(raw); raw = NULL; }
        fclose(f);
#endif
    }
    if (!raw) return NULL;
    raw[size] = 0;
    char *src = raw;
    if (size >= 3 && (uint8_t)raw[0] == 0xEF && (uint8_t)raw[1] == 0xBB && (uint8_t)raw[2] == 0xBF) src += 3;
#ifdef CP_SYSTEM
    int wn = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, src, -1, NULL, 0);
    if (wn <= 0) return raw;   // not UTF-8: already ANSI
    wchar_t *w = malloc((size_t)wn * sizeof *w);
    int an = w ? (MultiByteToWideChar(CP_UTF8, 0, src, -1, w, wn), WideCharToMultiByte(CP_ACP, 0, w, -1, NULL, 0, NULL, NULL)) : 0;
    char *a = an > 0 ? malloc((size_t)an) : NULL;
    if (a) WideCharToMultiByte(CP_ACP, 0, w, -1, a, an, NULL, NULL);
#else
    int wn = cp_utf8_to_w(src, -1, NULL, 0, 1);
    if (wn <= 0) return raw;   // not UTF-8: already the code page's
    WCHAR *w = malloc((size_t)wn * sizeof *w);
    int an = w ? (cp_utf8_to_w(src, -1, w, wn, 0), cp_w_to_acp(w, -1, NULL, 0)) : 0;
    char *a = an > 0 ? malloc((size_t)an) : NULL;
    if (a) cp_w_to_acp(w, -1, a, an);
#endif
    free(w);
    if (!a) return raw;
    free(raw);
    return a;
}

// The game's language, for the built-in German system lines (texts.c) and the colours' names: ageofai.ini [general]
// language (a code such as de, or a name such as german), else from the game's text - the first age's name (string
// 30145 in Language.dll; its resources are all marked 0x409 whatever the language, so the language id says nothing).
internal char g_lang[16];
internal const char *const k_lang_alias[][4] = {
    { "de", "german", "deutsch", "" }, { "en", "english", "", "" }, { "fr", "french", "francais", "" },
    { "es", "spanish", "espanol", "" }, { "it", "italian", "italiano", "" }, { "pl", "polish", "polski", "" },
    { "pt-br", "pt", "portuguese", "portugues" }, { "ru", "russian", "", "" }, { "ko", "korean", "", "" },
    { "zh-cn", "zh", "chinese", "" }, { "zh-tw", "", "", "" },
};
internal int lang_matches(const char *tag) {
    if (!g_lang[0]) return 0;
    if (!os_strcmpi(tag, g_lang)) return 1;
    for (size_t r = 0; r < sizeof k_lang_alias / sizeof *k_lang_alias; r++) {
        int row = 0;
        for (int k = 0; k < 4 && k_lang_alias[r][k][0]; k++) row |= !os_strcmpi(g_lang, k_lang_alias[r][k]);
        for (int k = 0; k < 4 && row && k_lang_alias[r][k][0]; k++) if (!os_strcmpi(tag, k_lang_alias[r][k])) return 1;
    }
    return 0;
}
// The strings of all 12 languages from the community's translation sources (github.com/EE-modders/localized-text,
// Game/<lang>/EE/Language.rc; de and en also checked in the retail German and the Steam English Language.dll):
// the first age's name identifies each language exactly; "Hostile" (29514) only as a fallback where no other
// language shares it (en/fr "Hostile" and es/pt-BR "Hostil" do).
#ifdef _WIN32
internal void lang_detect(void) {
    static const struct { const wchar_t *first_age, *hostile; const char *code; } k_known[] = {
        { L"Vorzeit", L"Feindselig", "de" },
        { L"Prehistoric Age", NULL, "en" },
        { L"I - Pr\u00e9histoire", NULL, "fr" },
        { L"Edad Prehist\u00f3rica", NULL, "es" },
        { L"I - Preistoria", L"Ostile", "it" },
        { L"Prehistoria", L"Wrogi", "pl" },
        { L"Pr\u00e9-Hist\u00f3ria", NULL, "pt-br" },
        { L"\u0414\u043e\u0438\u0441\u0442\u043e\u0440\u0438\u0447\u0435\u0441\u043a\u0430\u044f \u044d\u043f\u043e\u0445\u0430 (I)",
          L"\u0412\u0440\u0430\u0433", "ru" },
        { L"\uc120\uc0ac \uc2dc\ub300", L"\uc801\ub300", "ko" },
        { L"\u53f2\u524d\u65f6\u4ee3", L"\u654c\u5bf9", "zh-cn" },
        { L"\u53f2\u524d\u6642\u4ee3", L"\u6575\u610f", "zh-tw" },
    };
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, sizeof path);
    char *bs = strrchr(path, '\\');
    if (bs) lstrcpyA(bs + 1, "Language.dll");
    HMODULE h = LoadLibraryExA(path, NULL, LOAD_LIBRARY_AS_DATAFILE);
    wchar_t age[64] = L"", hostile[64] = L"";
    if (h) { LoadStringW(h, 30145, age, 64); LoadStringW(h, 29514, hostile, 64); FreeLibrary(h); }
    for (size_t i = 0; i < sizeof k_known / sizeof *k_known && !g_lang[0]; i++)
        if (!wcscmp(age, k_known[i].first_age)) lstrcpyA(g_lang, k_known[i].code);
    for (size_t i = 0; i < sizeof k_known / sizeof *k_known && !g_lang[0]; i++)
        if (k_known[i].hostile && !wcscmp(hostile, k_known[i].hostile)) lstrcpyA(g_lang, k_known[i].code);
    if (g_log) fprintf(g_log, "# persona: Language.dll %s: first age \"%ls\", hostile \"%ls\" -> language '%s'\n",
                       h ? "read" : "NOT FOUND", age, hostile, g_lang);
}
#else   // Linux and macOS have no Language.dll to read a resource of: [general] language alone says it
internal void lang_detect(void) {
    if (g_log) fprintf(g_log, "# persona: no Language.dll off Windows - language '%s' ([general] language)\n", g_lang);
}
#endif

// FILES: every .eeai of the folder (not its subfolders) is read the same way (the format: expr.c): personality = {
// name, civilization, character (strings), color (an expression: a list of colours, worked out at the game start -
// persona_colors), the traits (shares 0%-100%) }, style = { numbers }, decide = { ... }, lines = { each situation a
// string or a list of them, conditions }, prompt = { the language model's texts (texts.c) } - and its names outside
// them (vars). A file that declares register_personality() is a personality (an AI may get it); any other is a
// library, read when a file includes it (_template.eeai, the one to copy, too).
// INCLUDES: include("pack_base.eeai", ...) - a plain file name of this folder, so a pack of files dropped into the folder
// brings its own without touching anyone else's - or one of the mod's own, "mod/computer.eeai", "mod/prompt.eeai", "mod/units.eeai". The
// files a file includes are its LAYERS, in order, each one's own includes right after it (4 deep, no circles): their
// names, decide keys, personality and style keys count where the file has none of its own; their lines and prompt
// texts come after the file's - a situation's line from the first layer whose chain (the situation, then its
// fallbacks: line_fallback) has something to say now, worked out with that layer's names first (line_source).
// THE MOD'S OWN (mod\ in the folder): computer.eeai and prompt.eeai are the last layers of every personality, unnamed -
// unless it names them itself (or a layer does), which puts them where it names them; prompt.eeai is computer.eeai's
// last layer too; units.eeai (the groups the texts count with: units, army, buildings ...) a layer of both.
// computer.eeai: the neutral lines for what must not go unsaid (war, peace, offers, capitulation,
// victory: k_must); an AI without a personality speaks with it alone (autotest personas=0). A personality without a
// line for one of k_must (its own or a layer's, the situation's or a fallback's) is a mistake. prompt.eeai: what the
// language model is told (texts.c). system.eeai (texts.c): the system lines, no layer of anyone. The mod has no texts
// of its own: without these files it says nothing (g_texts_missing).
internal int line_fallback(int k);
internal struct persona g_computer, g_prompt;
internal int g_has_computer;
internal int g_personas_only_computer;   // autotest personas=0: only computer.eeai (AIs without a personality)
internal const enum line_kind k_must[] = {
    L_THEY_DECLARE_WAR, L_THEY_BETRAY, L_ACCEPT_PEACE, L_REFUSE_PEACE, L_OFFER_ALLIANCE, L_THEY_ACCEPT_ALLIANCE,
    L_THEY_IGNORE_OFFER, L_BETRAY, L_CAPITULATE, L_THEY_ACCEPT_CAPITULATION, L_THEY_REFUSE_CAPITULATION,
    L_REFUSE_PEACE_THEIR_ALLY, L_REFUSE_PEACE_MY_ALLY, L_REFUSE_PEACE_AS_VASSAL, L_ALL_SUBMITTED, L_OTHER_VICTORY,
    L_SURRENDER, L_DEFEATED, L_DEMAND_VASSALAGE, L_ACCEPT_VASSALAGE, L_REFUSE_VASSALAGE, L_THEY_ACCEPT_VASSALAGE,
    L_BREAK_PEACE, L_THREATEN, L_GIVE_IN_TO_THREAT, L_DEFY_THREAT, L_GIVE_ULTIMATUM, L_LEAVE_ALLY_OVER_ENEMY,
    L_THEY_KEEP_SPOILS, L_PASS_ON_SPOILS, L_END_ALLIANCE, L_RESENT_LORD, L_COMPLAIN_TO_ALLY, L_OFFER_TRADE,
    L_THEY_ALLY_WITH_ENEMY, L_WITHDRAW_OFFER, L_OFFER_PEACE, L_OFFER_PROTECTION, L_REFUSE_DEAL_LOW,
    L_REFUSE_DEAL_INSULTED, L_REFUSE_DEAL_TIRED, L_COUNTER_OFFER, L_CLAIM_MINE, L_THREATEN_OVER_MINE, L_ACCEPT_ALLIANCE,
    L_REFUSE_ALLIANCE, L_ASK_FREEDOM, L_DEMAND_FREEDOM, L_THEY_GRANT_FREEDOM, L_THEY_REFUSE_FREEDOM, L_GRANT_FREEDOM,
    L_REFUSE_FREEDOM, L_WAR_AS_VASSAL, L_WAR_ON_ALLY_AS_VASSAL, L_PEACE_AS_VASSAL,
    L_WARN_OFF_VASSAL, L_FIGHT_OVER_VASSAL, L_GIVE_UP_VASSAL, L_ACCEPT_MEDIATION, L_REFUSE_MEDIATION, L_ASK_PEACE_FOR_FRIEND, L_SELL_PEACE,
    L_ARRANGE_PEACE, L_WARN_TRESPASS, L_THREATEN_OVER_TRESPASS, L_PROTEST_FRIENDLY_FIRE,
    L_PROTEST_KILLED_CITIZENS, L_PROTEST_DESTROYED_BUILDING, L_EXCUSE_BUILDUP, L_WARN_OF_BUILDUP,
    L_ASK_SUPPLIES, L_THEY_REFUSE_SUPPLIES, L_SEND_SUPPLIES, L_REFUSE_SUPPLIES,
    L_ASK_MINE, L_THEY_GRANT_MINE, L_THEY_REFUSE_MINE, L_GRANT_MINE, L_REFUSE_MINE, L_LEAVE_MINE,
};
internal int tpl_key(const char *key);   // texts.c: a prompt key's index, -1 none
internal void persona_prompt_key(struct persona *p, const char *key, struct tval *v, struct tlex *l);
// the records the code reads (the host's code_record): sec's first part one of them - every other record is the
// file's own, its members names (colors.dark)
internal int x_code_record(const char *sec) {
    static const char *const k[] = { "personality", "style", "priorities", "decide", "lines", "prompt", "system" };
    size_t n = strcspn(sec, ".");
    for (size_t i = 0; i < sizeof k / sizeof *k; i++) if (strlen(k[i]) == n && !strncmp(sec, k[i], n)) return 1;
    return 0;
}
// A RECORD'S ENTRY, = or => (host.h entry_arrow; the player 2026-11-22: "shouldnt title use =>" - the two must never
// look alike, as outside the records): what the code reads once is a value, key = ... - a personality's name, colour,
// traits, its style (when the AI takes it), language.eeai's words; what it works out each time it uses
// it is key => ... - a line each time it is said, a decision at each, a character each time the model is told of it, the
// priorities and a title and civilization every 10 s, the system's and the prompts' texts each time they are filled. By the key, not the value: title => "Sir"
// too. Every other record is the file's own (-1).
internal int x_code_arrow(const char *file, const char *sec, const char *key) {
    static const char *const again[] = { "priorities", "decide", "lines", "prompt", "system" };
    size_t n = strcspn(sec, ".");
    if (file && !os_strcmpi(file, "language.eeai")) return 0;
    for (size_t i = 0; i < sizeof again / sizeof *again; i++) if (strlen(again[i]) == n && !strncmp(sec, again[i], n)) return 1;
    if (n == 11 && !strncmp(sec, "personality", n)) return !strcmp(key, "title") || !strcmp(key, "civilization") || !strcmp(key, "character");
    if (n == 5 && !strncmp(sec, "style", n)) return 0;
    return -1;
}
// the record a key of the files belongs in (a situation: lines, a trait: personality ...); NULL: none - a name
internal const char *record_of_key(const char *key) {
    for (int k = 0; k < L_N; k++) if (!strcmp(key, k_lines[k].key)) return "lines";
    for (int t = 0; t < T_N; t++) if (!strcmp(key, k_trait_keys[t])) return "personality";
    for (int t = 0; t < LN_N; t++) if (!strcmp(key, k_lean_keys[t])) return "personality";
    if (!strcmp(key, "name") || !strcmp(key, "title") || !strcmp(key, "civilization") || !strcmp(key, "character") || !strcmp(key, "color")
        || !strcmp(key, "gender")) return "personality";
    if (decide_key(key) < D_N) return "decide";
    if (style_key(key) >= 0) return "style";
    if (tpl_key(key) >= 0) return "prompt";
    return NULL;
}
// color = as written: a colour is one of the game's (color.red) or one of its own (rgb(), vec()) - a text or a bare
// number where one belongs is a mistake ("red" is color.red, 2 is color.red too but says nothing); a list's items and
// a condition's two sides each so, the rest (a name of the file's) worked out at the game start
internal void color_check(struct tlex *l, int line, const struct xnode *n) {
    if (!n) return;
    if (n->k == XN_LIST) { for (int i = 0; i < n->n_items; i++) color_check(l, line, n->items[i]); return; }
    if (n->k == XN_COND) { color_check(l, line, n->a); color_check(l, line, n->b); return; }
    if (n->k == XN_STR) {
        char k[48];
        os_strcpyn(k, n->s ? n->s : "", sizeof k);
        for (char *s = k; *s; s++) if (*s >= 'A' && *s <= 'Z') *s = (char)(*s - 'A' + 'a');
        int c = color_index(k);
        x_error("%s:%d: color = \"%s\" is a text - a colour is %s%s or rgb(r, g, b)", l->file, line, n->s ? n->s : "",
                c >= 0 ? "color." : "color.<name>", c >= 0 ? k_color_names[c][0] : "");
    } else if (n->k == XN_NUM) x_error("%s:%d: color = %g is a number - a colour is color.<name> or rgb(r, g, b)", l->file, line, n->n);
}
struct name_read { struct tlex *l; int n; };
internal void name_check(const char *name, void *arg) {   // a name as written: one the game can hold (the rest when given)
    struct name_read *r = arg;
    if (strlen(name) > 40) { char why[96]; snprintf(why, sizeof why, "a name of at most 40 characters: \"%.30s...\"", name); tl_error(r->l, why); }
}
internal void persona_key(void *arg, const char *sec, const char *key, struct tval *v, struct tlex *l) {
    struct persona *p = arg;
    if (!*sec) {   // a name outside the records (vars) - not one of a record's keys, written where it is no key
        const char *rec = record_of_key(key);
        if (rec) { char why[120]; snprintf(why, sizeof why, "%s belongs in %s = { ... }", key, rec); tl_error(l, why); return; }
        for (int i = 0; i < p->nfield; i++)
            if (xkey_is(key, p->field_name[i])) { tl_error(l, "a name of a field (name: type) too - one of them"); return; }
        if (!strncmp(key, "on_", 3)) {   // on_<situation>() { ... }: its handler - a situation's, no parameters, statements
            size_t n = strcspn(key + 3, "(");
            int k = 0, second = n == 6 && !strncmp(key + 3, "second", 6);   // (on_second(): persona_second)
            while (k < L_N && (strlen(k_lines[k].key) != n || strncmp(key + 3, k_lines[k].key, n))) k++;
            if (k == L_N && !second) { line_unknown(l, key + 3, n, "on_"); return; }
            if (strcmp(key + 3 + n, "()") || v->src[0] != X_BODY) {
                char why[120];
                snprintf(why, sizeof why, "a handler takes nothing and runs statements: on_%s() { ... }", second ? "second" : k_lines[k].key);
                tl_error(l, why);
                return;
            }
        }
        xvars_set(&p->vars, key, v->src);
        return;
    }
    if (!strcmp(sec, "field")) {   // name: type (= value): a field (key "name:type", a dict's "name")
        char name[40];
        os_strcpyn(name, key, (int)(strcspn(key, ":") < 39 ? strcspn(key, ":") : 39) + 1);
        if (xvars_find(&p->vars, name) >= 0) { tl_error(l, "a field (name: type) of a name the file has - one of them"); return; }
        for (int i = 0; i < p->nfield; i++) if (!strcmp(p->field_name[i], name)) { tl_error(l, "a field twice"); return; }
        if (p->nfield == PFIELDS) { tl_error(l, "more than 24 fields"); return; }
        int t = key[strlen(name)] == ':' ? x_type_named(key + strlen(name) + 1) : -1;
        const struct x_kind *kd = t > 0 && X_TBASE(t) < XT_INT ? g_x_host.kind(X_TBASE(t)) : NULL;
        if (kd && strcmp(kd->name, "player")) { tl_error(l, "of the game's objects a field keeps a player only (player?: kept by its number)"); return; }
        os_strcpy(p->field_name[p->nfield], name);
        os_strcpyn(p->field_type[p->nfield], key[strlen(name)] == ':' ? key + strlen(name) + 1 : "", sizeof p->field_type[0]);
        p->field_line[p->nfield] = v->line;
        p->field_src[p->nfield++] = os_strdup(v->src);
        return;
    }
    if (!strcmp(sec, "personality")) {
        if (!strcmp(key, "name")) {   // an expression like color =: a list in order of preference (persona_name)
            struct name_read nr = { l, 0 };
            x_plain_strings(v->src, name_check, &nr);
            free(p->name);
            p->name = os_strdup(v->src);
            return;
        }
        if (!strcmp(key, "title") || !strcmp(key, "civilization")) {   // expressions of the game (THE SHOWN NAME)
            struct name_read nr = { l, 0 };
            x_plain_strings(v->src, name_check, &nr);
            char **at = key[0] == 't' || key[0] == 'T' ? &p->title : &p->civ;
            free(*at);
            *at = os_strdup(v->src);
            return;
        }
        if (!strcmp(key, "gender")) {   // for the lines' and the language model's words (X.gender) - and the translations'
            int g = v->kind != TV_STRING ? !strcmp(v->src, "gender.female") ? 1 : !strcmp(v->src, "gender.male") ? 2 : 0 : 0;
            if (!g) { tl_error(l, "gender = gender.female or gender.male (left out: none)"); return; }
            p->gender = g;
            return;
        }
        if (!strcmp(key, "character")) {
            if (v->kind != TV_STRING) { tl_error(l, "a string expected (\"...\")"); return; }
            if (strlen(v->text) >= sizeof p->character) { tl_error(l, "a character of at most 599 characters"); return; }
            os_strcpyn(p->character, v->text, sizeof p->character);
            return;
        }
        if (!strcmp(key, "color") || !strcmp(key, "colour") || !strcmp(key, "farbe")) {
            const struct xunit *u = x_compiled(v->src);
            if (u->ok) color_check(l, v->line, u->root);
            free(p->color);
            p->color = os_strdup(v->src);
            return;
        }
        for (int t = 0; t < T_N; t++)
            if (!strcmp(key, k_trait_keys[t])) {
                // a share, 0% to 100%: aggression = 60% (a bare 60 is a mistake - not guessed to be 60%)
                char *e;
                double n = strtod(v->src, &e);
                while (*e == ' ' || *e == '\t') e++;
                if (e == v->src || *e != '%' || e[1]) { tl_error(l, "a share 0% to 100% expected (aggression = 60%)"); return; }
                p->trait[t] = n < 0 ? 0 : n > 100 ? 100 : (int)(n + 0.5);
                p->trait_set |= 1u << t;
                return;
            }
        for (int t = 0; t < LN_N; t++)
            if (!strcmp(key, k_lean_keys[t])) {   // a leaning: a share as a trait, 0% to 100% (outside: a mistake)
                char *e;
                double n = strtod(v->src, &e);
                while (*e == ' ' || *e == '\t') e++;
                if (e == v->src || *e != '%' || e[1] || !(n >= 0 && n <= 100)) { tl_error(l, "a share 0% to 100% expected (air_force = 70%)"); return; }
                p->lean[t] = (int)(n + 0.5);
                p->lean_set |= 1u << t;
                return;
            }
        tl_error(l, "an unknown key in personality");
    } else if (!strcmp(sec, "style")) {
        if (style_key(key) < 0) { tl_error(l, "an unknown style key"); return; }
        if (p->nstyle < 16) { p->style_key[p->nstyle] = os_strdup(key); p->style_val[p->nstyle++] = os_strdup(v->src); }
    } else if (!strcmp(sec, "priorities")) {
        if (prio_row(key) < 0) {   // a building: its identifier, known once the game has read its data
            if (strncmp(key, "b_", 2)) { tl_error(l, "neither a row of the priority list nor a building's identifier (b_stable => 2)"); return; }
            if (unit_type_named(key, (int)strlen(key)) < 0) {
                if (g_unit_types_n) { tl_error(l, "an unknown building"); return; }
                unit_name_later(key, l->file, l->line);
            }
        }
        if (p->nprio < 16) { p->prio_key[p->nprio] = os_strdup(key); p->prio_val[p->nprio++] = os_strdup(v->src); }
    } else if (!strcmp(sec, "decide")) {
        int k = decide_key(key);
        if (k == D_N) { tl_error(l, "an unknown decision (peace_score; seek_ally and ally_score are mod/computer.eeai's on_second rules now)"); return; }
        free(p->decide[k]);
        p->decide[k] = os_strdup(v->src);
    } else if (!strcmp(sec, "lines")) {
        int k = 0;
        while (k < L_N && strcmp(key, k_lines[k].key)) k++;
        if (k == L_N) { line_unknown(l, key, strlen(key), ""); return; }
        if (v->kind == TV_NUMBER) { tl_error(l, "a string or a list of them expected"); return; }
        free(p->line[k]);
        p->line[k] = os_strdup(v->src);
    } else if (!strcmp(sec, "prompt")) persona_prompt_key(p, key, v, l);
    else if (!x_code_record(sec)) {   // a record of the file's own (colors = { ... }): its members are names, colors.dark
        char k[200];
        snprintf(k, sizeof k, "%s.%s", sec, key);
        xvars_set(&p->vars, k, v->src);
    } else tl_error(l, "a record in a record the code reads (personality, style, priorities, decide, lines, prompt take values only)");
}
// THE FOLDER'S LINKS (base/paths.c FOLDER LINKS): the personality folder and its mod\ each the folder its folder.link
// names, if it has one - resolved once a load (personas_load forgets them: the files may have changed since), a
// mistake told once. Every file of the folder is opened through ai_folder / ai_file.
#define AI_FOLDERS 4
internal struct { char sub[16], dir[MAX_PATH]; int ok; } g_ai_folders[AI_FOLDERS];
internal int g_ai_nfolders;
internal char g_ai_link_why[MAX_PATH + 160];   // the first link mistake (texts_missing_box says it)
#ifdef EE_MOD_NATIVE
internal char g_ai_sync_dir[MAX_PATH];   // OpenEE64: the game's synced personalities' folder (mounted), "" none yet
internal int g_handler_fails;   // OpenEE64: handlers' mistakes logged this game (persona_on)
#define PFIELD_TEXT 4096   // OpenEE64: a text field's characters at most (persona_field_set)
#define PFIELD_TEXT_S "4096"
#endif
// sub ("" or "mod\\") of the personality folder -> out (MAX_PATH), through the links; 0: a mistake (told), out the
// folder as named
internal int ai_folder(const char *sub, char *out) {
#ifdef EE_MOD_NATIVE
    // OpenEE64: the game's synced personalities (persona_reload) are the mod's own folder's, as the engine read them -
    // never ai_dir nor a folder.link, which are this PC's: they must not change what a game plays, nor point its reads
    // anywhere else
    if (g_ai_sync_dir[0]) { snprintf(out, MAX_PATH, "%s%s", g_ai_sync_dir, sub); return 1; }
#endif
    for (int i = 0; i < g_ai_nfolders; i++)
        if (!os_strcmpi(g_ai_folders[i].sub, sub)) { os_strcpy(out, g_ai_folders[i].dir); return g_ai_folders[i].ok; }
    char why[MAX_PATH + 160] = "", named[MAX_PATH];
    snprintf(named, sizeof named, "%s%s", g_ai_dir, sub);
    int ok = link_folder(g_ai_dir, sub, out, why, sizeof why);
    if (!ok) {
        x_error("%s", why);
        if (!g_ai_link_why[0]) os_strcpy(g_ai_link_why, why);
        os_strcpy(out, named);
    } else if (os_strcmpi(out, named) && g_log) fprintf(g_log, "# texts: %s is %s (%s)\n", named, out, LINK_FILE);
    if (g_ai_nfolders < AI_FOLDERS && strlen(sub) < sizeof g_ai_folders[0].sub) {
        os_strcpy(g_ai_folders[g_ai_nfolders].sub, sub);
        os_strcpy(g_ai_folders[g_ai_nfolders].dir, out);
        g_ai_folders[g_ai_nfolders++].ok = ok;
    }
    return ok;
}
// a file of the personality folder by its name there ("pack_base.eeai", "mod/computer.eeai") -> its path (MAX_PATH)
internal void ai_file(const char *file, char *path) {
    char sub[MAX_PATH] = "";
    const char *slash = strrchr(file, '/'), *bs = strrchr(file, '\\');
    if (bs > slash) slash = bs;
    if (slash && slash - file < (int)sizeof sub - 1) { memcpy(sub, file, (size_t)(slash - file)); os_strcpy(sub + (slash - file), OS_SEP); }
    ai_folder(sub, path);
    snprintf(path + strlen(path), MAX_PATH - strlen(path), "%s", slash ? slash + 1 : file);
}
internal void persona_view(const char *file);
// read file (in the personality folder) into p - its own keys only (persona_layers adds its includes'); 0: no such file
internal int persona_parse(const char *file, struct persona *p) {
    char path[MAX_PATH];
    ai_file(file, path);
    char *text = read_text_acp(path);
    if (!text) return 0;
    memset(p, 0, sizeof *p);
    os_strcpyn(p->file, file, sizeof p->file);
    char *dot = strrchr(p->file, '.');
    if (dot) *dot = 0;
    for (int t = 0; t < T_N; t++) p->trait[t] = 50;
    for (int t = 0; t < LN_N; t++) p->lean[t] = 50;
    p->vars.ns = x_nsref_of(file);   // its namespace and usings: its names are worked out with them (expr.c NAMESPACES)
    persona_view(file);
    tfile_parse_at(path, file, text, persona_key, p);
    x_view_end();
    char base[MAX_PATH];   // its class's base: its one layer, the base's own after it (expr.c CLASSES)
    if (x_scan_base_file(file, base) && strlen(base) < sizeof p->inc.name[0]) { os_strcpy(p->inc.name[0], base); p->inc.n = 1; }
    p->registered = x_scan_is_personality(file, "mod/computer.eeai");
    for (int r = 0; r < (int)(sizeof k_st_rec / sizeof *k_st_rec); r++) {
        char m = x_class_rec_mod(file, k_st_rec[r]);
        if (m == 'o') p->stop |= 1u << r;
        if (m == 'm' && r == 2) p->prio_merge = 1;
    }
    x_class_own_overrides(file, p->ovr_rec, 8, &p->novr);
    free(text);
    return 1;
}
// THE LIBRARIES: the included files, each read once (mod/computer.eeai into g_computer, mod/prompt.eeai into g_prompt)
#define MAX_LIBS 16
internal struct persona *g_libs[MAX_LIBS];
internal int g_nlibs;
internal void persona_layers(struct persona *p, int depth);
internal void prompt_check(const struct persona *p);   // texts.c
internal struct persona *lib_get(const char *file, const char *by, int depth) {
    for (int i = 0; i < g_nlibs; i++)
        if (!os_strcmpi(g_libs[i]->file, file) || (!os_strnicmp(g_libs[i]->file, file, strlen(g_libs[i]->file)) && !os_strcmpi(file + strlen(g_libs[i]->file), ".eeai"))) {
            if (g_libs[i]->resolving) { x_error("%s: include \"%s\": a circle", by, file); return NULL; }
            return g_libs[i];
        }
    if (depth > 4) { x_error("%s: include \"%s\": more than 4 deep", by, file); return NULL; }
    if (g_nlibs == MAX_LIBS) { x_error("%s: include \"%s\": more than %d included files", by, file, MAX_LIBS); return NULL; }
    struct persona *p = !os_strcmpi(file, "mod/computer.eeai") ? &g_computer : !os_strcmpi(file, "mod/prompt.eeai") ? &g_prompt :
                        malloc(sizeof *p);
    if (!persona_parse(file, p)) {
        x_error("%s: include \"%s\": no such file in the personality folder", by, file);
        if (p != &g_computer && p != &g_prompt) free(p);
        return NULL;
    }
    if (p == &g_computer) g_has_computer = 1;
    if (p == &g_prompt) prompt_check(p);
    g_libs[g_nlibs++] = p;
    persona_layers(p, depth);
    return p;
}
internal int field_type_of(const struct persona *p, int i) {   // a field's type: as written or its value's, a dict's its value's
    if (p->field_type[i][0]) return x_type_named(p->field_type[i]);
    const struct xunit *u = x_compiled(p->field_src[i]);
    return u->ok && u->root && u->root->k == XN_DICT ? (int)u->root->n : -1;
}
// p's layers - its includes, each one's own right after it - and what it takes from them where it has none of its own
internal void persona_layers(struct persona *p, int depth) {
    p->resolving = 1;
    for (int i = 0; i < p->inc.n; i++) {
        struct persona *lib = lib_get(p->inc.name[i], p->file, depth + 1);
        if (!lib) continue;
        for (int j = -1; j < lib->nlayer; j++) {
            struct persona *add = j < 0 ? lib : lib->layer[j];
            int seen = add == p;
            for (int k = 0; k < p->nlayer && !seen; k++) seen = p->layer[k] == add;
            if (!seen && p->nlayer < LAYERS_MAX) p->layer[p->nlayer++] = add;
        }
    }
    p->resolving = 0;
    for (int i = 0; i < p->nfield; i++)   // override name = value: a base's field started otherwise - of its very type
        for (int k = 0; k < p->nlayer; k++) {
            const struct persona *q = p->layer[k];
            int j = 0;
            while (j < q->nfield && strcmp(q->field_name[j], p->field_name[i])) j++;
            if (j == q->nfield) continue;
            int a = field_type_of(p, i), b = field_type_of(q, j);
            if (a != b && !(b == XT_FLOAT && a == XT_INT)) {
                char ta[48], tb[48];
                x_error("%s:%d: override %s: %s - %s's field %s is a %s", p->file, p->field_line[i], p->field_name[i],
                        xty_name(a, ta, sizeof ta), q->file, q->field_name[j], xty_name(b, tb, sizeof tb));
            }
            break;
        }
    unsigned stop = p->stop;   // the records overridden so far down the chain: the layers below leave them out (CLASSES)
    char ovr[LAYERS_MAX * 8 + 8][40];   // the own records overridden so far: their members from below left out
    int novr = 0;
    for (int k = 0; k < p->novr; k++) os_strcpy(ovr[novr++], p->ovr_rec[k]);
    for (int i = 0; i < p->nlayer; i++) {
        const struct persona *q = p->layer[i];
        for (int k = 0; k < q->vars.n; k++) {   // its names where p has no such name (a function too: p's own wins)
            if (xvars_find(&p->vars, q->vars.key[k]) >= 0) continue;
            size_t rn = strcspn(q->vars.key[k], ".(");
            int left = 0;   // a member of a record overridden above (override colors = { ... })
            for (int r = 0; r < novr && !left && q->vars.key[k][rn] == '.'; r++) left = strlen(ovr[r]) == rn && !strncmp(ovr[r], q->vars.key[k], rn);
            if (left) continue;
            if (p->vars.n == XVARS_MAX) { x_error("%s: more than %d names (vars) with its bases", p->file, XVARS_MAX); break; }
            xvars_set_own(&p->vars, q->vars.key[k], q->vars.val[k], xvars_ns_at(&q->vars, k));   // (with its file's usings)
        }
        if (!(stop & ST_DECIDE)) for (int k = 0; k < D_N; k++) if (!p->decide[k] && q->decide[k]) p->decide[k] = os_strdup(q->decide[k]);
        if (!(stop & ST_PERSONALITY)) {
            for (int t = 0; t < T_N; t++) if (!(p->trait_set >> t & 1) && (q->trait_set >> t & 1)) { p->trait[t] = q->trait[t]; p->trait_set |= 1u << t; }
            for (int t = 0; t < LN_N; t++) if (!(p->lean_set >> t & 1) && (q->lean_set >> t & 1)) { p->lean[t] = q->lean[t]; p->lean_set |= 1u << t; }
            if (!p->name && q->name) p->name = os_strdup(q->name);
            if (!p->title && q->title) p->title = os_strdup(q->title);
            if (!p->civ && q->civ) p->civ = os_strdup(q->civ);
            if (!p->character[0]) os_strcpy(p->character, q->character);
            if (!p->gender) p->gender = q->gender;
            if (!p->color && q->color) p->color = os_strdup(q->color);
        }
        if (!(stop & ST_STYLE))
            for (int k = 0; k < q->nstyle; k++) {
                int have = 0;
                for (int m = 0; m < p->nstyle && !have; m++) have = !strcmp(p->style_key[m], q->style_key[k]);
                if (!have && p->nstyle < 16) { p->style_key[p->nstyle] = os_strdup(q->style_key[k]); p->style_val[p->nstyle++] = os_strdup(q->style_val[k]); }
            }
        if (!(stop & ST_PRIORITIES)) {
            if (!p->nprio)   // none of its own: its base's list as a whole
                for (int k = 0; k < q->nprio && k < 16; k++) { p->prio_key[k] = os_strdup(q->prio_key[k]); p->prio_val[k] = os_strdup(q->prio_val[k]); p->nprio = k + 1; }
            else if (p->prio_merge)   // merge priorities = { ... }: its rows first, the base's others after them
                for (int k = 0; k < q->nprio && p->nprio < 16; k++) {
                    int have = 0;
                    for (int m = 0; m < p->nprio && !have; m++) have = !strcmp(p->prio_key[m], q->prio_key[k]);
                    if (!have) { p->prio_key[p->nprio] = os_strdup(q->prio_key[k]); p->prio_val[p->nprio++] = os_strdup(q->prio_val[k]); }
                }
        }
        stop |= q->stop;
        for (int k = 0; k < q->novr && novr < (int)(sizeof ovr / sizeof *ovr); k++) os_strcpy(ovr[novr++], q->ovr_rec[k]);
    }
}
// THE CHAIN of p for the records worked out by situation (lines, decide, prompt): p, then its layers - up to the first
// that overrides the record (st: ST_*), its own the last that counts (CLASSES)
internal int layer_counts(const struct persona *p, int i, unsigned st) {
    for (int k = -1; k < i; k++) if ((k < 0 ? p : p->layer[k])->stop & st) return 0;
    return 1;
}
internal int layer_has(const struct persona *p, int k) {   // a line for situation k (or a fallback) in p or its layers
    for (int i = -1; p && i < p->nlayer && layer_counts(p, i, ST_LINES); i++)
        for (int t = k; t >= 0; t = line_fallback(t)) if ((i < 0 ? p : p->layer[i])->line[t]) return 1;
    return 0;
}
internal void persona_must_check(const struct persona *p) {   // every situation of k_must has a line somewhere
    char miss[400] = "";
    for (size_t i = 0; i < sizeof k_must / sizeof *k_must; i++)
        if (!layer_has(p, k_must[i]) && strlen(miss) < sizeof miss - 30) { os_strcat(miss, " "); os_strcat(miss, k_lines[k_must[i]].key); }
    if (miss[0]) x_error("%s.eeai: no line for%s - a personality must have one (its own or a layer's: mod/computer.eeai)", p->file, miss);
}
internal void personas_load(void) {
    char dir[MAX_PATH], pat[MAX_PATH];
    g_xfn_scanned = 0;   // the files may have changed since: scanned again when a function is first met
    g_nlibs = 0;
    g_has_computer = 0;
    g_ai_nfolders = 0;
    g_ai_link_why[0] = 0;
    // the mod's own files first (prompt.eeai is computer.eeai's layer too, units.eeai both's): without them it says
    // nothing (texts.c)
    if (!lib_get("mod/units.eeai", "eeaimod", 0) || !lib_get("mod/prompt.eeai", "eeaimod", 0) ||
        !lib_get("mod/computer.eeai", "eeaimod", 0)) {
        g_texts_missing = 1;
        g_has_computer = 0;
        return;
    }
    persona_must_check(&g_computer);   // the AIs without a personality speak with it
    ai_folder("", dir);
    snprintf(pat, sizeof pat, "%s*.eeai", dir);
    // g_personas[] in os_find's order, which persona_random indexes with the decisions' generator: OpenEE64's builds
    // list a folder sorted by one rule on every OS and file system (base/os.h, chars.h fold_order), so every PC holds
    // its personalities at the same places
    os_find_data fd;
    os_find h = os_find_first(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    static struct persona p;
    do {
        if (g_personas_only_computer || g_npersonas >= MAX_PERSONAS || !persona_parse(fd.cFileName, &p)) continue;
        if (!p.registered) {   // abstract, no class (a namespace's names), or no personality (told)
            if (x_scan_is_class(fd.cFileName) == 1 && !x_scan_base_unknown(fd.cFileName))
                x_error("%s: an AI may get its class (it isn't abstract), but its bases don't reach computer (mod/computer.eeai) - class %.*s : computer, or abstract class",
                        fd.cFileName, (int)(strlen(fd.cFileName) - 5), fd.cFileName);
            continue;
        }
        g_personas[g_npersonas] = p;
        persona_layers(&g_personas[g_npersonas], 0);
        persona_must_check(&g_personas[g_npersonas]);
        g_npersonas++;
    } while (os_find_next(h, &fd));
    os_find_close(h);
}

// expr.c x_scan_file: the names, functions, fields and includes of every file in the folder and in mod\ (by their
// names there: "fuchs.eeai", "mod/computer.eeai"), before any file is checked
internal void x_fn_scan_folder(const char *dir, const char *sub) {
    char pat[MAX_PATH], path[MAX_PATH], id[64];
    snprintf(pat, sizeof pat, "%s*.eeai", dir);
    os_find_data fd;
    os_find h = os_find_first(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        snprintf(path, sizeof path, "%s%s", dir, fd.cFileName);
        snprintf(id, sizeof id, "%s%s", sub, fd.cFileName);
        char *text = read_text_acp(path);
        if (text) { x_scan_file(id, text); free(text); }
    } while (os_find_next(h, &fd));
    os_find_close(h);
}
// the personalities' files - the folder's *.eeai and mod\'s, names and bytes - as one hash (FNV-1a): every AI runs on
// every PC of a multiplayer game, so theirs must be alike (engine/mp_settings.c)
internal uint32_t persona_folder_hash(uint32_t h, const char *dir) {
    char pat[MAX_PATH], path[MAX_PATH];
    snprintf(pat, sizeof pat, "%s*.eeai", dir);
    os_find_data fd;
    os_find f = os_find_first(pat, &fd);
    if (f == INVALID_HANDLE_VALUE) return h;
    do {
        snprintf(path, sizeof path, "%s%s", dir, fd.cFileName);
        for (const char *c = fd.cFileName; *c; c++) h = (h ^ (uint8_t)*c) * 16777619u;
        char *text = read_text_acp(path);
        for (const char *c = text; c && *c; c++) h = (h ^ (uint8_t)*c) * 16777619u;
        free(text);
    } while (os_find_next(f, &fd));
    os_find_close(f);
    return h;
}
internal uint32_t persona_files_hash(void) {
    char dir[MAX_PATH];
    ai_folder("", dir);
    uint32_t h = persona_folder_hash(2166136261u, dir);
    ai_folder("mod" OS_SEP, dir);
    return persona_folder_hash(h, dir);
}
internal char g_words_path[MAX_PATH];   // language.eeai as read (texts.c words_read_file): scanned with the rest
internal void x_fn_scan_dir(void) {
    char dir[MAX_PATH];
    x_scan_reset();
    if (g_words_path[0]) {   // language.eeai (the folder above these, texts.c words_read_file): namespace aoai.word
        char *text = read_text_acp(g_words_path);
        if (text) { x_scan_file("language.eeai", text); free(text); }
    }
    ai_folder("", dir);   // <game>\ageofai\personalities\, [general] ai_dir or [autotest] ai_dir - through its links
    x_fn_scan_folder(dir, "");
    ai_folder("mod" OS_SEP, dir);
    x_fn_scan_folder(dir, "mod/");
}
// WHAT A FILE OF THE FOLDER SEES while it is checked (expr.c x_view_begin, NAMESPACES, CLASSES): its own names, its
// class's bases' (up the chain: a personality's computer.eeai and prompt.eeai), its namespace's other files and its
// usings' (x_view_file) and mod/system.eeai's names: what its lines find when they are worked out (persona_layers'
// names, g_vars_sys) - no other file's. The words by their namespace: aoai.word.vassal (using aoai: word.vassal)
internal void persona_view(const char *file) {
    x_view_begin();
    x_view_file(file);   // (its class's bases: computer.eeai's prompt.eeai ...)
    x_view_add("mod/system.eeai");
}

internal struct persona *persona_of(ee_player *pl) {
    if (!pl) return NULL;
    int i = g_persona_of[pslot(player_get_index(pl))];
    return i >= 0 ? &g_personas[i] : NULL;
}
internal int trait(ee_player *pl, enum trait t) { struct persona *p = persona_of(pl); return p ? p->trait[t] : 50; }
// resources one point of pl's opinion is worth (tributes, peace terms): 20 for the greediest, 100 without greed
internal float tribute_worth(ee_player *pl) { return 20.0f + 0.8f * (float)(100 - trait(pl, T_GREED)); }
// the share of each resource pl offers in a capitulation, by its caution and greed
internal float capit_share(ee_player *pl) { return 0.2f + (float)trait(pl, T_CAUTION) / 400.0f + (float)(100 - trait(pl, T_GREED)) / 400.0f; }
// A situation without a line falls back to a more general one; then the next layer (line_source).
internal int line_fallback(int k) {
    switch (k) {
    case L_THEY_BETRAY: return L_THEY_DECLARE_WAR;
    case L_REFUSE_PEACE_AS_VASSAL: return L_REFUSE_PEACE;
    case L_WAR_ON_ALLY_AS_VASSAL: return L_WAR_AS_VASSAL;
    case L_REFUSE_PEACE_MY_ALLY: return L_REFUSE_PEACE_THEIR_ALLY;
    case L_REFUSE_PEACE_THEIR_ALLY: return L_REFUSE_PEACE;
    case L_REFUSE_ALLIANCE: return L_REFUSE_PEACE;
    case L_SURRENDER: return L_DEFEATED;
    default: return -1;
    }
}
// A line's context for its {expressions} and conditions (expr.c): the speaker, them, enemy, the placeholder,
// the vars of the line's personality, the speaker's own, mod/system.eeai's
struct line_ctx { struct xctx c; const char *pn[2], *pv[2]; char trib[96], trib_total[16]; };   // {me} {them} {enemy} {epoch}: the game values (diplo.c x_builtin)
internal void epoch_text(ee_player *pl, char *out, int cap);
internal void epoch_text_n(int e, char *out, int cap);
internal const char *player_name(ee_player *pl);
internal void tribute_text(const int *amount, char *buf, int cap);
internal void texts_load(void);   // texts.c: mod/system.eeai's vars
internal void line_ctx_init(struct line_ctx *l, ee_player *pl, ee_player *other, ee_player *third) {
    memset(&l->c, 0, sizeof l->c);
    texts_load();
    if (!other && spectating()) {   // nobody plays at this PC: its stand-in is meant, its own lines mean the first other player in
        other = player_at(g_ho_ai);
        for (int j = 1; (!other || other == pl || is_out(other)) && j < nplayers(); j++) other = player_at(j);
        if (other == pl) other = NULL;
    } else if (!other) {   // a line to everyone (greeting, epoch_up ...): them is the player at this PC
        void *hp = local_player();
        if (hp != pl) other = hp;
    }
    l->c.pl = pl; l->c.other = other; l->c.third = third; l->c.found = 1;
    tribute_text(g_say_tribute, l->trib, sizeof l->trib);
    int total = 0;
    for (int r = 2; r < 7; r++) total += g_say_tribute[r] > 0 ? g_say_tribute[r] : 0;
    os_sprintf(l->trib_total, "%d", total);
    l->pn[0] = "tribute";   // what a capitulation offers / a tribute brought, by resource ("200 gold, 800 iron")
    l->pv[0] = l->trib;
    l->pn[1] = "tribute_total";   // the same in all, a number
    l->pv[1] = l->trib_total;
    l->c.pn = l->pn; l->c.pv = l->pv; l->c.np = 2;
    l->c.vars[1] = &(persona_of(pl) ? persona_of(pl) : &g_computer)->vars;
    l->c.vars[2] = &g_vars_sys;
}
// decision k of AI pl about them (enemy: its strongest enemy, or NULL): the number of its personality's decide
// expression, worked out with that file's names - or, when it fails now (a mistake, told once; no number), of the
// next layer's (one a layer took over from the file before it is that one again: skipped); none left: no
// this AI's priorities = { ... }, worked out now (ai_style=1; every 10 s, ai/priority.c): a row on or off, a building's count.
// A value that is no number or condition: told, that key as if it weren't written
internal void persona_priorities(ee_player *pl, unsigned idx) {
    const struct persona *p = g_ai_style ? persona_of(pl) : NULL;
    for (int k = 0; p && k < p->nprio; k++) {
        struct xctx c;
        memset(&c, 0, sizeof c);
        texts_load();
        c.pl = pl; c.found = 1; c.game = 1;
        c.vars[0] = &p->vars;
        c.vars[2] = &g_vars_sys;
        struct xval x;
        if (!x_eval(p->prio_val[k], &c, &x)) { if (!c.failed) x_log_bad("a priority that is no expression", p->prio_val[k]); continue; }
        if (!x.w || !x.has_n || x.obj) { x_error("priorities %s of %s: not a number or a condition", p->prio_key[k], p->file); continue; }
        int row = prio_row(p->prio_key[k]);
        if (row >= 0) prio_row_set(idx, row, x.n != 0);
        else {   // a count beyond an int, or NaN: x86's conversion gives INT32_MIN (dropped) - so on every target
            double w = x.n + 0.5;
            int n = w > -2147483649.0 && w < 2147483648.0 ? (int)w : INT32_MIN;
            prio_want_add(idx, unit_type_named(p->prio_key[k], (int)strlen(p->prio_key[k])), n);
        }
    }
}
internal double persona_decide(ee_player *pl, int k, ee_player *them, ee_player *enemy) {
    static const double no[D_N] = { -100 };   // peace refused
    const struct persona *p = persona_of(pl);
    if (!p && g_has_computer) p = &g_computer;
    const char *tried[LAYERS_MAX + 1];
    int nt = 0;
    texts_load();
    for (int i = -1; p && i < p->nlayer && layer_counts(p, i, ST_DECIDE); i++) {
        const struct persona *q = i < 0 ? p : p->layer[i];
        int seen = !q->decide[k];
        for (int t = 0; t < nt && !seen; t++) seen = !strcmp(tried[t], q->decide[k]);
        if (seen) continue;
        tried[nt++] = q->decide[k];
        struct xctx c;
        memset(&c, 0, sizeof c);
        c.pl = pl; c.other = them; c.third = enemy; c.found = 1;
        c.vars[0] = &p->vars;   // its names, a child's overrides too, with q's namespace and usings (line_pick)
        c.nsr = q->vars.ns;
        c.vars[2] = &g_vars_sys;
        c.game = 1;
        struct xval x;
        if (!x_eval(q->decide[k], &c, &x)) {
            if (!c.failed) x_log_bad("a decision that is no expression", q->decide[k]);
            continue;
        }
        if (!x.w || !x.has_n || x.obj) {   // nothing, a text, a player: no number to decide by
            x_error("decide %s of %s: not a number - the next layer's instead", k_decide_keys[k], q->file);
            continue;
        }
        return x.n * 100;   // a score: the language's shares, the code's points (opinion -100..100)
    }
    return no[k];
}
internal int persona_value(ee_player *pl, ee_player *them, const char *expr, double *num, char *text, int cap) {
    const struct persona *p = persona_of(pl);
    if (!p && g_has_computer) p = &g_computer;
    if (!p) return 0;
    texts_load();
    struct xctx c;
    memset(&c, 0, sizeof c);
    c.pl = pl; c.other = them; c.found = 1;
    c.vars[0] = &p->vars;
    c.vars[2] = &g_vars_sys;
    c.game = 1;
    struct xval x;
    if (!x_eval(expr, &c, &x)) return 0;
    if (num) {
        if (!x.w || !x.has_n || x.obj) { x_error("%s of %s: not a number", expr, p->file); return 0; }
        *num = x.n;
        return 1;
    }
    if (!x.w || !x.has_s || x.has_n || x.obj) { x_error("%s of %s: not a text", expr, p->file); return 0; }
    os_strcpyn(text, x.s, cap);
    return 2;
}
internal int persona_number(ee_player *pl, const char *expr, double *out) { return persona_value(pl, NULL, expr, out, NULL, 0); }
internal int persona_knows(ee_player *pl, const char *name) {
    const struct persona *p = persona_of(pl);
    if (!p && g_has_computer) p = &g_computer;
    return p && xvars_find(&p->vars, name) >= 0;
}
internal uint32_t text_hash(const char *s) { uint32_t h = 2166136261u; while (*s) h = (h ^ (uint8_t)*s++) * 16777619u; return h | 1; }
// p's line for situation k, worked out now (out, cap bytes): its value - one of a list's items, what holds of its
// conditions; not the text said last time (`last`, a hash) when it can be another (up to 3 tries). Returns how many
// it was chosen from, 0 when nothing is left (or the line is no expression: logged). who: the personality that
// speaks, p itself or one built on it - its names, so that a base's line sees what a child overrides (CLASSES:
// "override name => ..." everywhere; a family's words, fuchs.eeai's dear), worked out with p's own namespace and usings
internal int line_pick(struct persona *p, const struct persona *who, int k, struct xctx *c, uint32_t last, char *out, int cap) {
    struct xval x;
    c->vars[0] = &who->vars;
    const struct xnsref *ns = c->nsr;
    c->nsr = p->vars.ns;
    int f0 = c->failed, ok = x_eval(p->line[k], c, &x);
    c->nsr = ns;
    if (!ok) {   // a mistake while working it out (told): nothing to say - the fallback
        if (c->failed == f0) x_log_bad("a line that is no expression", p->line[k]);
        return 0;
    }
    if (!x.w) return 0;
    for (int tries = 0; tries < 3; tries++) {   // the line said: one of a list's items (another than the last if it can)
        struct xval one = x;
        x_pick(c, &one);
        xto_text(&one, out, cap);
        if (x.ln < 2 || text_hash(out) != last) break;
    }
    return x.ln ? x.ln : 1;
}
// where situation k's line comes from for this AI: its personality (mod/computer.eeai without one), then its layers (its
// includes) - the first whose chain (k, then its fallbacks) has something to say now (*kk the situation, *n how many
// it was chosen from)
internal struct persona *line_source(ee_player *pl, int k, int *kk, struct xctx *c, uint32_t last, char *out, int cap, int *n) {
    struct persona *p = persona_of(pl);
    if (!p && g_has_computer) p = &g_computer;
    for (int i = -1; p && i < p->nlayer && layer_counts(p, i, ST_LINES); i++) {
        struct persona *q = i < 0 ? p : p->layer[i];
        for (int t = k; t >= 0; t = line_fallback(t))
            if (q->line[t] && (*n = line_pick(q, p, t, c, t == k ? last : 0, out, cap)) > 0) { *kk = t; return q; }
    }
    return NULL;
}
internal int persona_has(ee_player *pl, enum line_kind k) {   // a line for it somewhere (whether it has something to say now or not)
    if (!pl || !g_ai_talk) return 0;
    struct persona *p = persona_of(pl);
    return layer_has(p ? p : g_has_computer ? &g_computer : NULL, k);
}

// Personalities in use this game (each once before any repeats)
internal int g_persona_used[MAX_PERSONAS];
internal const char *player_name(ee_player *pl);
internal const char *player_civ(ee_player *pl);   // its civilization as the game shows it
// a player colour: the table's (idx 0..16), one of a personality's own (idx -1: rgb, 0..1 - color = [rgb(128, 64, 0)])
// or none (idx -2)
struct pcolor { int idx; float rgb[3]; };
internal const float *pc_rgb(const struct pcolor *c) { return c->idx >= 0 ? color_rgb(c->idx) : c->idx == -1 ? c->rgb : NULL; }
// a script's game.setup (game_script/relations.c SETUP) - by player number, before persona_new_game plans: its
// personality (-1 none) and colour (idx -2 none) for this game
internal int g_setup_persona[PLAYER_SLOTS];
internal struct pcolor g_setup_color[PLAYER_SLOTS];
internal void persona_setup_clear(void) { for (int i = 0; i < PLAYER_SLOTS; i++) { g_setup_persona[i] = -1; g_setup_color[i].idx = -2; } }
internal int persona_find(const char *file) {   // a personality by its file's name (fuchs), -1 none
    for (int i = 0; i < g_npersonas; i++) if (!os_strcmpi(g_personas[i].file, file)) return i;
    return -1;
}
internal const char *persona_file_of(const char *file) { int i = persona_find(file); return i < 0 ? NULL : g_personas[i].file; }
internal int g_plan_persona[PLAYERS_MAX];   // by setup slot, planned at the game start (-1 none)
internal struct pcolor g_plan_color[PLAYERS_MAX];
internal int g_color_human[COLOR_OWN_END], g_ai_color_n, g_ai_color_k;   // for hook_player_color (a human's own colour too)
internal struct pcolor g_ai_colors[PLAYERS_MAX];
internal int persona_forced(int player) {
    if (player >= 0 && player < PLAYER_SLOTS && g_setup_persona[player] >= 0) return g_setup_persona[player];   // a script's setup's
    for (int i = 0; i < g_npersonas && player >= 0 && player < PLAYER_SLOTS && g_persona_force[player][0]; i++)
        if (!os_strcmpi(g_personas[i].file, g_persona_force[player])) return i;
    return -1;
}
// p's family: the class its chain starts with under computer (fuchs.eeai, livia's and lucius's) - itself where it is
// that class
internal const char *persona_family(const struct persona *p) {
    for (int i = 1; i < p->nlayer; i++) if (p->layer[i] == &g_computer) return p->layer[i - 1]->file;   // (computer has a base too)
    return p->file;
}
// A personality for an AI without one: each once before any repeats, and of those the families least in this game
// first - a family's children speak its lines, so two of them meet only when every family has one (the player
// 2026-12-21: 4 AIs could be Temur, Tomyris and Arslan)
internal int persona_random(void) {
    int minuse = 1 << 30, minfam = 1 << 30, n = 0, pick = -1, fam[MAX_PERSONAS];
    for (int i = 0; i < g_npersonas; i++) if (g_persona_used[i] < minuse) minuse = g_persona_used[i];
    for (int i = 0; i < g_npersonas; i++) {   // its family's AIs so far
        const char *f = persona_family(&g_personas[i]);
        fam[i] = 0;
        for (int j = 0; j < g_npersonas; j++) if (!os_strcmpi(f, persona_family(&g_personas[j]))) fam[i] += g_persona_used[j];
        if (g_persona_used[i] == minuse && fam[i] < minfam) minfam = fam[i];
    }
    for (int i = 0; i < g_npersonas; i++) n += g_persona_used[i] == minuse && fam[i] == minfam;
    int r = rnd_game(n);
    for (int i = 0; i < g_npersonas && pick < 0; i++) if (g_persona_used[i] == minuse && fam[i] == minfam && r-- == 0) pick = i;
    return pick;
}

// p's favoured colours, in order (out, at most cap): its color= worked out now - before the game, so with no players
// and no game values (xctx nogame) - each item a colour's name or number (color.red) or a vector of 3 numbers 0..1
// (rgb(128, 64, 0), vec(0.5, 0.25, 0): its own colour - the table's when it is one of them); returns how many
internal int persona_colors(struct persona *p, struct pcolor *out, int cap) {
    if (!p->color) return 0;
    struct xctx c = { 0 };
    c.found = 1;
    c.nogame = 1;
    c.vars[0] = &p->vars;
    c.vars[1] = &g_vars_sys;
    struct xval v;
    if (!x_eval(p->color, &c, &v)) { if (!c.failed) x_log_bad("a colour that is no expression", p->color); return 0; }
    int n = 0;
    for (int i = 0; i < xl_n(&v) && n < cap; i++) {
        const struct xval *it = xl_at(&v, i);
        struct pcolor pc = { -2, { 0, 0, 0 } };
        if (it->kind == XV_VEC) {
            int ok = it->vn == 3;
            for (int k = 0; k < it->vn && ok; k++) ok = it->vc[k] >= 0 && it->vc[k] <= 1;
            if (ok) {
                pc.idx = -1;
                for (int k = 0; k < 3; k++) pc.rgb[k] = (float)it->vc[k];
                for (int ti = 0; ti < 17 && pc.idx < 0; ti++) {   // one of the table's: that colour (taken like it)
                    const float *t = color_rgb(ti);
                    if (t && t[0] == pc.rgb[0] && t[1] == pc.rgb[1] && t[2] == pc.rgb[2]) pc.idx = ti;
                }
            } else {
                char t[XVAL_CAP];
                xto_text(it, t, sizeof t);
                x_error("%s: a colour is 3 numbers 0 to 1 - rgb(128, 64, 0) or vec(0.5, 0.25, 0) - not %s in color = %.100s", p->file, t, p->color);
                continue;
            }
        } else {
            int k = -1;   // color.red: its number 1..17 (a text is none - checked when the file was read, here one of a name's)
            if (it->has_n && it->n >= 1 && it->n <= 17 && it->n == (int)it->n) k = (int)it->n - 1;
            pc.idx = k >= 0 ? k : -2;
        }
        if (pc.idx != -2) out[n++] = pc;
        else { char t[XVAL_CAP]; xto_text(it, t, sizeof t); x_error("%s: unknown colour \"%s\" in color = %.100s", p->file, t, p->color); }
    }
    return n;
}

// A new game (the game start hook, before the game creates the players from the setup): forget the last game;
// on a random map from the menu (setup +0x3D8 mode 0) pick every computer slot's personality now and give the
// slot (+0x24) the personality's favoured colour - the first one that looks like no human's and no other AI's - otherwise
// the table's furthest from them all. Slots: 16 x 0x38 bytes, +0 type (1 human, 0 computer, 4 closed).
// Scenarios and saved games keep their colours (a saved game finds its personalities again by name).
// How far a colour is from every human's (an own one of the setup's too: game/players.c OWN COLOURS) and every AI's
// planned so far: under COLOR_CLOSE it is taken - by its look, whether of the table or a personality's own
internal float g_plan_human[PLAYERS_MAX][3];
internal int g_plan_humans;
internal float pc_apart(const float *rgb) {
    float d = 1e9f;
    if (!rgb) return 0;
    for (int h = 0; h < g_plan_humans; h++) d = fminf(d, color_apart(rgb, g_plan_human[h]));
    for (int s = 0; s < PLAYERS_MAX; s++) {
        const float *o = g_plan_color[s].idx == -2 ? NULL : pc_rgb(&g_plan_color[s]);
        if (o) d = fminf(d, color_apart(rgb, o));
    }
    return d;
}
internal void persona_state_reset(void);
internal void persona_new_game(ee_setup *setup) {
    persona_state_reset();   // the last game's fields, and the dicts its code made
    for (int i = 0; i < PLAYER_SLOTS; i++) { g_persona_of[i] = g_persona_given[i] = -1; g_persona_assigned[i] = 0; }
    for (int s = 0; s < PLAYERS_MAX; s++) { g_plan_persona[s] = -1; g_plan_color[s].idx = -2; }
    memset(g_pname, 0, sizeof g_pname); memset(g_ptitle, 0, sizeof g_ptitle); memset(g_pciv, 0, sizeof g_pciv); memset(g_pshow_t, 0, sizeof g_pshow_t);
    g_persona_auto = setup_get_mode(setup) == 0 || setup_get_mode(setup) == 2;   // a skirmish; a saved game till its state file says
    memset(g_persona_used, 0, sizeof g_persona_used);
    g_ai_color_n = g_ai_color_k = 0;
    memset(g_talk_last, 0, sizeof g_talk_last);
    memset(g_talk_any, 0, sizeof g_talk_any);
    memset(g_talk_lines, 0, sizeof g_talk_lines);
    memset(g_attack_sent, 0, sizeof g_attack_sent);
    memset(g_talk_said, 0, sizeof g_talk_said);
    memset(g_attack_news, 0, sizeof g_attack_news);   // an attack of the last game not yet told
    memset(g_say_tribute, 0, sizeof g_say_tribute);
    memset(g_cfg_pl_on, 0, sizeof g_cfg_pl_on);
    memset(g_lean_on, 0, sizeof g_lean_on);   // a player without a personality leans nowhere
    int humans = 0;
    for (int s = 0; s < PLAYERS_MAX; s++) humans += setup_slot_get_type(setup_slot_at(setup, s)) == 1;
    g_mp = humans > 1; g_mp_seeded = 0;
#ifdef EE_MOD_NATIVE
    // OpenEE64: the decisions' generator from the seed the game's start message brought every PC (game_start_seed,
    // gUserInterface->mRandomSeed - set before the game state is made, a skirmish's, a scenario's and a saved game's
    // start alike), in single player as in multiplayer: never the clock, so the AIs decide alike on every PC and OS
    // and again from the same seed; marked seeded, so game/random.c's first draw does not seed it again
    g_rnd_game = (game_start_seed() * 2654435761u ^ 0x2545F491u) | 1;
    g_mp_seeded = 1;
#endif
    // multiplayer: no planning here (each PC would pick on its own, and the colours are the lobby's) - the
    // personalities are picked at the AIs' first updates from the game generator, the same on every PC
    if (!g_npersonas || setup_get_mode(setup) != 0 || g_mp || g_set.vanilla_compatible) return;   // (vanilla_compatible: the game's names and colours)
    int player = 0, player_of[PLAYERS_MAX] = { 0 };
    g_plan_humans = 0;
    for (int s = 0; s < PLAYERS_MAX; s++) {
        ee_setup_slot *slot = setup_slot_at(setup, s);
        int type = setup_slot_get_type(slot), c = setup_slot_get_color(slot);
        if (type != 0 && type != 1) continue;
        player_of[s] = ++player;
        if (type == 1) {
            if (color_rgb(c)) memcpy(g_plan_human[g_plan_humans++], color_rgb(c), sizeof g_plan_human[0]);
            continue;
        }
        if (is_vanilla_idx(player)) continue;   // a vanilla player: the game's name and colour
        int pick = persona_forced(player);
        if (pick < 0) pick = persona_random();
        if (pick < 0) continue;
        g_persona_used[pick]++;
        g_plan_persona[s] = pick;
    }
    static struct pcolor fav[PLAYERS_MAX][17];   // each AI's favoured colours, worked out once (chance() in them: one draw)
    static int nfav[PLAYERS_MAX];
    for (int s = 0; s < PLAYERS_MAX; s++) nfav[s] = g_plan_persona[s] >= 0 ? persona_colors(&g_personas[g_plan_persona[s]], fav[s], 17) : 0;
    // a script's setup's colours first, then each AI's first favourite, its others, then of the table the one furthest
    // from all the others, the greys last: nobody's second choice takes another's first
    for (int pass = 0; pass < 4; pass++)
        for (int s = 0; s < PLAYERS_MAX; s++) {
            if (g_plan_persona[s] < 0 || g_plan_color[s].idx != -2) continue;
            struct persona *p = &g_personas[g_plan_persona[s]];
            struct pcolor c = { -2, { 0, 0, 0 } };
            int own = setup_slot_get_color(setup_slot_at(setup, s));
            if (pass == 0) c = g_setup_color[pslot(player_of[s])];
            for (int k = 0; k < nfav[s] && c.idx == -2 && pass && (pass > 1 || !k); k++) if (pc_apart(pc_rgb(&fav[s][k])) >= COLOR_CLOSE) c = fav[s][k];
            float most = -1;
            for (int k = 0; k < COLOR_STEPS && pass == 3 && (c.idx == -2 || most >= 0); k++) {
                const float *t = color_rgb(k);
                float d = pc_apart(t);
                if (t && t[0] == t[1] && t[1] == t[2]) d *= 0.01f;   // (a grey only when every other is taken: dull)
                if (d > most) most = d, c.idx = k;
            }
            if (c.idx == -2) continue;
            g_plan_color[s] = c;
            if (c.idx >= 0) {
                setup_slot_set_color(setup_slot_at(setup, s), c.idx);
                if (g_log) fprintf(g_log, "# persona: setup slot %d -> %s, colour %d (%s, was %d)\n", s, p->file, c.idx, k_color_names[c.idx][0], own);
            } else if (g_log)   // its own: the slot keeps its index (the game start ignores a computer's), the hook gives the rgb
                fprintf(g_log, "# persona: setup slot %d -> %s, colour rgb(%.0f, %.0f, %.0f) (was %d)\n", s, p->file,
                        c.rgb[0] * 255, c.rgb[1] * 255, c.rgb[2] * 255, own);
        }
    for (int c = 0; c < COLOR_OWN_END; c++) g_color_human[c] = 0;
    g_ai_color_n = g_ai_color_k = 0;
    for (int s = 0; s < PLAYERS_MAX; s++) {
        ee_setup_slot *slot = setup_slot_at(setup, s);
        int type = setup_slot_get_type(slot), c = setup_slot_get_color(slot);
        if (type == 1 && c >= 0 && c < COLOR_OWN_END) g_color_human[c] = 1;
        if (type == 0) g_ai_colors[g_ai_color_n++] = g_plan_color[s];
    }
}

// The game ignores a computer slot's colour: the game start (0x52599B, random map / test play) gives humans their
// slot's colour and every other player the next colour not taken by a human, in slot order (0x5262E4: the colour
// table lookup 0x526B85(index) cdecl -> rgb, then 0x526B3A sets player +0x438). Here an AI's lookup returns its
// planned colour instead - a personality's own the rgb it holds, which the game copies into the player (0x526B3A); a
// human's index may be an own colour's (game/players.c OWN COLOURS), past 16. In
// the game everything shows the player's rgb (3D view, diplomacy screen, chat, minimap), no index is kept: an rgb of
// no table entry plays and is saved like any other (checked 2026-10-22).
internal void *__cdecl hook_player_color(unsigned idx) {
    if (!(idx < COLOR_OWN_END && g_color_human[idx]) && g_ai_color_k < g_ai_color_n) {
        struct pcolor *c = &g_ai_colors[g_ai_color_k++];
        if (c->idx == -1) return c->rgb;
        if (c->idx >= 0) idx = (unsigned)c->idx;
    }
    return game_color_rgb(idx);
}

// THE PLAYER'S NAME from a personality's name =: worked out when the AI becomes it (persona_apply) - constants,
// chance(), rnd(), pick(), language and vars, its draws from the game's generator (every PC alike, like the style
// values); a list its order of preference: the first item no other player is called (case ignored). All taken: the
// first with a number, "Khan Temur II", "III" ... - several AIs of one personality (more AIs than personalities)
internal const char *const k_name_nums[] = { "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII", "XIII", "XIV", "XV", "XVI" };
#define N_NAME_NUMS (int)(sizeof k_name_nums / sizeof *k_name_nums)
_Static_assert(N_NAME_NUMS + 1 >= PLAYERS_MAX, "every player of a full game can be named after one personality");
internal int name_taken(const char *name, const ee_player *self) {   // another player of the game is called so
    ee_player **pls = game_players();
    unsigned n = game_player_count();
    for (unsigned i = 0; pls && i < n && i < PLAYER_SLOTS; i++)   // an AI with a personality by its name, not its title
        if (pls[i] && pls[i] != self && !os_strcmpi(g_pname[i][0] && g_persona_of[i] >= 0 ? g_pname[i] : player_name(pls[i]), name)) return 1;
    return 0;
}
internal int persona_name(struct persona *p, const ee_player *pl, char *out, int cap) {   // 0: none (no name =, a mistake)
    if (!p->name) return 0;
    struct xctx c = { 0 };
    c.found = 1;
    c.nogame = 1;
    c.game = 1;
    c.vars[0] = &p->vars;
    c.vars[1] = &g_vars_sys;
    struct xval v;
    if (!x_eval(p->name, &c, &v)) { if (!c.failed) x_log_bad("a name that is no expression", p->name); return 0; }
    const char *first = NULL;
    for (int i = 0; i < xl_n(&v); i++) {
        const struct xval *it = xl_at(&v, i);
        if (it->has_s && !it->has_n && !it->s[0]) continue;   // "": the game's own name (the template's name = "")
        if (!it->has_s || it->has_n) {
            char t[XVAL_CAP];
            xto_text(it, t, sizeof t);
            x_error("%s: a name is a text - not %s in name = %.100s", p->file, t, p->name);
            continue;
        }
        if (!first) first = it->s;
        if (!name_taken(it->s, pl)) { os_strcpyn(out, it->s, cap); return 1; }
    }
    if (!first) return 0;
    for (int k = 0; k < N_NAME_NUMS; k++) {
        snprintf(out, (size_t)cap, "%s %s", first, k_name_nums[k]);
        if (!name_taken(out, pl)) return 1;
    }
    return 1;   // (PLAYERS_MAX players at most: never all taken)
}
// a loaded game finds an AI's personality by the player's name: one of the texts its name = holds anywhere (a list's,
// a pick()'s, a choice's), or one of them with its number - after a title or not ("King Brann II": "Brann")
struct name_find { const char *name; int hit; };
internal void name_find_one(const char *t, struct name_find *f) {
    size_t n = strlen(t);
    for (const char *s = f->name; *s && !f->hit; s++) {
        if (s != f->name && s[-1] != ' ') continue;   // the name's start, or a word's after the title
        if (!os_strcmpi(s, t)) f->hit = 1;
        for (int k = 0; k < N_NAME_NUMS && !f->hit; k++)
            if (!os_strnicmp(s, t, n) && s[n] == ' ' && !os_strcmpi(s + n + 1, k_name_nums[k])) f->hit = 1;
    }
}
internal int persona_has_name(const struct persona *p, const char *name) {
    struct name_find f = { name, 0 };
    char t[XVAL_CAP];
    for (const char *s = p->name; s && *s && !f.hit; ) {
        const char *e, *why;
        if (x_comment(s)) { while (*s && *s != '\n') s++; continue; }
        if (!x_string_at(s)) { s++; continue; }
        if (x_string(s, t, sizeof t, &e, &why) < 0) break;
        name_find_one(t, &f);
        s = e;
    }
    return f.hit;
}

// once per AI (its first update): pick and apply the personality - pinned by ageofai.ini, planned at the game start
// (found by the player's colour, +0x438 = the colour table's rgb), given by a script or the saved game's state file,
// the one with the player's name (a loaded game without that block), or - in a skirmish only - a random one
internal void persona_apply(ee_player *pl, unsigned idx, int pick);
internal void persona_assign(ee_player *pl) {
    unsigned idx = pslot(player_get_index(pl));
    if (g_persona_assigned[idx]) return;
    g_persona_assigned[idx] = 1;
    if (!g_npersonas) return;
    int pick = persona_forced((int)idx);
    const float *rgb = (const float *)player_color_at(pl);
    for (int s = 0; s < PLAYERS_MAX && pick < 0; s++) {
        const float *c = g_plan_persona[s] >= 0 ? pc_rgb(&g_plan_color[s]) : NULL;
        if (c && c[0] == rgb[0] && c[1] == rgb[1] && c[2] == rgb[2]) { pick = g_plan_persona[s]; g_plan_persona[s] = -1; }
    }
    if (pick < 0) pick = g_persona_given[idx];
    for (int i = 0; i < g_npersonas && pick < 0 && g_persona_auto; i++)
        if (persona_has_name(&g_personas[i], player_name(pl))) pick = i;
    if (pick < 0 && g_persona_auto) { pick = persona_random(); if (pick >= 0) g_persona_used[pick]++; }
    if (pick >= 0) persona_apply(pl, idx, pick);
}
// THE SHOWN NAME: name = is chosen once (persona_apply) - the AI's identity: a loaded game finds its personality by
// it, the numbers tell two AIs of one personality apart, a chat names it by it. title => (before the name: "King
// Brann") and civilization => are worked out then and again every PT_EVERY, expressions of the game - me.epoch,
// me.territories, the personality's fields (Livia's books) - with no them (it speaks to nobody), so the same on every
// PC. Their draws (pick(), chance(), a list's item) come from a generator of their own, seeded by the AI's name each
// time: the same pick every time (a title does not flicker), the decisions' generator untouched (the AI plays as it
// would without them; the game's rand never asked). A title that changes is the situation title, to everyone - not
// the first one. Nothing or "": no title, the civilization's name as it shows. Title and name together at most 40
// characters, as a name (else the name alone, told).
#define PT_EVERY 10000
internal int persona_show_text(const struct persona *p, int civ, ee_player *pl, unsigned idx, char *out, int cap) {   // 0: a mistake (told)
    const char *src = civ ? p->civ : p->title;
    struct xctx c;
    memset(&c, 0, sizeof c);
    texts_load();
    c.pl = pl; c.found = 1; c.game = 1;
    c.vars[0] = &p->vars;
    c.vars[2] = &g_vars_sys;
    uint32_t keep = g_rnd_game;
    int seeded = g_mp_seeded;
    g_rnd_game = (text_hash(g_pname[idx]) * 2654435761u ^ (idx + 1) * 0x9E3779B9u ^ (uint32_t)civ * 0x85EBCA6Bu) | 1;
    g_mp_seeded = 1;
    struct xval v;
    int ok = x_eval(src, &c, &v);
    if (ok) x_pick(&c, &v);
    g_rnd_game = keep;
    g_mp_seeded = seeded;
    out[0] = 0;
    if (!ok) { if (!c.failed) x_log_bad(civ ? "a civilization that is no expression" : "a title that is no expression", src); return 0; }
    if (!v.w) return 1;
    if (!v.has_s || v.obj) {
        char t[XVAL_CAP];
        xto_text(&v, t, sizeof t);
        x_error("%s: a %s is a text - not %s in %.100s", p->file, civ ? "civilization" : "title", t, src);
        return 0;
    }
    os_strcpyn(out, v.s, cap);
    return 1;
}
internal void persona_show(ee_player *pl, unsigned idx, int say) {
    const struct persona *p = g_ai_names && g_persona_of[idx] >= 0 ? &g_personas[g_persona_of[idx]] : NULL;
    char t[48];
    if (!p) return;
    if (p->title && g_pname[idx][0] && persona_show_text(p, 0, pl, idx, t, sizeof t)) {
        if (t[0] && strlen(t) + 1 + strlen(g_pname[idx]) > 40) {
            x_error("%s: title \"%.40s\" and name \"%s\" are more than the 40 characters of a name - the name alone", p->file, t, g_pname[idx]);
            t[0] = 0;
        }
        if (strcmp(t, g_ptitle[idx])) {
            char full[96];
            os_strcpy(g_ptitle[idx], t);
            if (t[0]) snprintf(full, sizeof full, "%s %s", t, g_pname[idx]);
            else os_strcpy(full, g_pname[idx]);
            wstring_set(player_name_at(pl), full);
            if (g_log) log_locked("# persona: P%u is called %s\n", idx, full);
            if (say) persona_say(pl, L_TITLE, NULL, NULL);
        }
    }
    // its civilization's name as the game shows it: the UString at +0x488 (the text at +0x48C) - the database's own
    // name at +0x7AC stays (X.civilization_en)
    if (p->civ && player_civ(pl) && persona_show_text(p, 1, pl, idx, t, sizeof t) && t[0] && strcmp(t, g_pciv[idx])) {
        os_strcpy(g_pciv[idx], t);
        wstring_set(player_civ_name_at(pl), t);
        if (g_log && say) log_locked("# persona: P%u's civilization is called %s\n", idx, t);
    }
}
internal struct pinst *pinst_of(ee_player *pl);
internal void persona_tick(ee_player *pl, unsigned idx, uint32_t now) {   // every step of an AI with one (eeaimod.c rm_tick)
    idx = pslot((int)idx);
    pinst_of(pl);   // its fields made at its first step, alike on every PC - not when a line shown here reads one
    if (g_persona_of[idx] < 0 || (g_pshow_t[idx] && now >= g_pshow_t[idx] && now - g_pshow_t[idx] < PT_EVERY)) return;
    g_pshow_t[idx] = now ? now : 1;
    persona_show(pl, idx, 1);
}
// player p's name without its title ("Temur" of "Khan Temur"): its personality's name - a player without one (a
// human, an AI of the game's): its name as it is. For where room is short (the diplomacy screen's buttons)
internal const char *persona_bare_name(int p) {
    if (p > 0 && p < PLAYER_SLOTS && g_persona_of[p] >= 0 && g_pname[p][0]) return g_pname[p];
    ee_player *pl = p >= 0 ? player_at(p) : NULL;
    return pl ? player_name(pl) : "?";
}
internal int persona_gender(int p) {   // X.gender: its personality's, 1 female, 2 male - 0 without one (a human, the game's own AI)
    return p > 0 && p < PLAYER_SLOTS && g_persona_of[p] >= 0 ? g_personas[g_persona_of[p]].gender : 0;
}
internal const char *persona_title(int p) { return p > 0 && p < PLAYER_SLOTS && g_persona_of[p] >= 0 && g_ptitle[p][0] ? g_ptitle[p] : NULL; }   // X.title

// AI pl (player idx) is personality pick from now on: its name, civilization, style (persona_assign, cmd_persona)
internal void persona_play(ee_player *pl, unsigned idx);
internal void persona_apply(ee_player *pl, unsigned idx, int pick) {
    g_persona_of[idx] = pick;
    struct persona *p = &g_personas[pick];
    g_pname[idx][0] = g_ptitle[idx][0] = g_pciv[idx][0] = 0;
    if (g_ai_names && persona_name(p, pl, g_pname[idx], sizeof g_pname[idx]))
        wstring_set(player_name_at(pl), g_pname[idx]);
    persona_show(pl, idx, 0);   // its title and civilization as they are now - nothing said
    g_pshow_t[idx] = 0;
    if (g_log) {
        fprintf(g_log, "# persona: P%u is %s (%s):", idx, p->file, player_name(pl));
        for (int t = 0; t < T_N; t++) fprintf(g_log, " %s %d", k_trait_keys[t], p->trait[t]);
        fprintf(g_log, " | leanings");
        for (int t = 0; t < LN_N; t++) fprintf(g_log, " %s %d", k_lean_keys[t], p->lean[t]);
        fprintf(g_log, "\n");
    }
    persona_play(pl, idx);
}
// how it plays: its personality's leanings and style (again when its file is read again: persona_set.c persona_reload_files)
internal void persona_play(ee_player *pl, unsigned idx) {
    struct persona *p = &g_personas[g_persona_of[idx]];
    g_cfg_pl_on[idx] = 0;   // the last one's style (cmd_persona)
    for (int t = 0; t < LN_N; t++) g_lean[idx][t] = (float)p->lean[t] / 100.0f;   // the strategy plans' (ai/plans.c)
    g_lean_on[idx] = 1;
    // PLAY STYLE (experimental, ai_style=1): the personality's style keys on top of the difficulty's settings,
    // from now on what cfg_of() returns for this player; settings_apply runs right after (hook_rm_update).
    // Each value an expression worked out now, before the game's values count (xctx nogame, like color =): constants,
    // chance(), rnd(), language and vars - its draws from the game's generator (game: every PC alike). A mistake or a
    // value out of its range: that key keeps the difficulty's value (told).
    if (g_ai_style && p->nstyle) {
        struct ai_cfg c = *cfg_of(pl);
        char used[600] = "";
        for (int k = 0; k < p->nstyle; k++) {
            int sk = style_key(p->style_key[k]);
            struct xctx xc = { 0 };
            xc.found = 1; xc.nogame = 1; xc.game = 1;
            xc.vars[0] = &p->vars;
            xc.vars[1] = &g_vars_sys;
            struct xval v;
            const char *why = "a number expected";
            if (sk < 0) continue;
            if (!x_eval(p->style_val[k], &xc, &v)) { if (!xc.failed) x_log_bad("a style value that is no expression", p->style_val[k]); continue; }
            if (!v.w || !v.has_n || v.obj || !cfg_style_set(&c, sk, v.n, &why)) {
                x_error("%s: style %s = %.60s: %s - the difficulty's value instead", p->file, p->style_key[k], p->style_val[k], why);
                continue;
            }
            size_t n = strlen(used);   // as set
            void *at = (uint8_t *)&c + k_style_keys[sk].off;
            if (k_style_keys[sk].kind == SK_SHARE) snprintf(used + n, sizeof used - n, " %s=%.2f", p->style_key[k], *(float *)at);
            else snprintf(used + n, sizeof used - n, " %s=%d", p->style_key[k], *(int *)at);
        }
        cfg_style_fix(&c);
        g_cfg_pl[idx] = c;
        g_cfg_pl_on[idx] = 1;
        if (g_log) fprintf(g_log, "# persona: P%u plays with %s's style:%s\n", idx, p->file, used);
    }
}

internal const char *player_name(ee_player *pl) {
    const char *s = pl ? player_get_name(pl) : NULL;
    return s ? s : "?";
}
// the player's civilization as the game shows it, in its language (civ_name: "Karthago" - or a personality's
// civilization=); en: the database's name (civ_name_en: "Carthage") - NULL: none chosen
internal const char *player_civ_of(ee_player *pl, int en) {
    const char *s = pl ? (en ? player_get_civ_name_en(pl) : wstring_text(player_civ_name_at(pl))) : NULL;
    return s && mem_readable(s, 1) && *s ? s : NULL;
}
internal const char *player_civ(ee_player *pl) { return player_civ_of(pl, 0); }
// the player's colour: its index 0..16 in the colour table (+0x438 holds the table entry's rgb) - -1: another one
internal int player_color(ee_player *pl) {
    const float *rgb = (const float *)player_color_at(pl);
    for (int c = 0; c < 17; c++) {
        const float *t = color_rgb(c);
        if (t && t[0] == rgb[0] && t[1] == rgb[1] && t[2] == rgb[2]) return c;
    }
    return -1;
}
internal const char *color_name(int c) {   // in the game's language: the German names in a German game, else English
    if (lang_matches("de")) return k_color_names[c][2][0] ? k_color_names[c][2] : k_color_names[c][1];
    return k_color_names[c][0];
}

// the speaker's age, localized (strings 30145 + epoch: Vorzeit, Steinzeit, ...)
internal void epoch_text_n(int e, char *out, int cap) {   // epoch e (0 Prehistoric) by name
    static char known[15][96];   // the game's names, each asked for once (its resource strings stay; a text's p.epoch asks every time)
    void *res = string_resources();
    os_strcpyn(out, epoch_name(e), cap);
    if (!res || e < 0 || e > 14) return;
    if (known[e][0]) { os_strcpyn(out, known[e], cap); return; }
    __attribute__((aligned(8))) uint8_t s[GAME_STRING_ROOM];
    wstring_init(s);
    resource_string(res, 30145 + e, s);
    if (string_text(s)) { os_strcpyn(out, string_text(s), cap); os_strcpyn(known[e], string_text(s), sizeof known[e]); }
    wstring_free(s);
}
internal void epoch_text(ee_player *pl, char *out, int cap) { epoch_text_n(current_epoch(pl), out, cap); }

// is the local player (0x918E84) in the audience of AI pl's line k said to `other`? Allies: both stances allied (not neutral).
internal int line_heard(ee_player *pl, enum line_kind k, ee_player *other) {
    if (spectating()) return k_lines[k].aud == A_ALL;   // (the rest it reads along: persona_say_line)
    ee_player *me = local_player();
    if (!me || me == pl) return 1;
    if (!have_met(pslot(player_get_index(pl)), pslot(player_get_index(me)))) return 0;   // FIRST CONTACT (ai/contact.c): nothing is heard of one never met
    if (k_lines[k].aud == A_ALL) return 1;
    if (k_lines[k].aud == A_NAME) return other == me;
    return is_ally(pl, me) && is_ally(me, pl);
}

// say a line of situation k (other = them, third = enemy); returns 1 if said (heard or not: the situation is
// answered, callers don't fall back to another line)
// {tribute}: the amounts by resource in the game's language, e.g. "200 Gold, 800 Eisen" (only what is paid)
internal const char *sys_text(const char *key);   // texts.c: a system text in the game's language
internal void words_read(void);                    // texts.c: language.eeai
internal void tribute_text(const int *amount, char *buf, int cap) {
    static const char *const key[7] = { "", "", "food", "wood", "stone", "gold", "iron" };
    int o = 0;
    buf[0] = 0;
    for (int r = 2; r < 7; r++) {
        if (amount[r] <= 0 || o > cap - 48) continue;
        o += os_sprintf(buf + o, "%s%d %.24s", o ? ", " : "", amount[r], sys_text(key[r]));
    }
    if (!o) os_strcpyn(buf, sys_text("nothing"), cap);
}
internal int llm_line(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third, const char *fixed);   // llm.c
internal void llm_heard(ee_player *pl, ee_player *other, const char *text);
internal int llm_talk_event(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third, const char *fixed);   // llm.c: AI TALK
// a situation's line shown: with both names while the one at this PC reads along (godmode, godview) and it is said to one player
internal void line_show(ee_player *pl, enum line_kind k, ee_player *other, const char *text) {
    if ((reads_along() || spectating()) && other && k_lines[k].aud == A_NAME) chat_line_to(pl, other, text, g_chat_ms);
    else chat_line(pl, text, g_chat_ms);
}
// the language model's words for the next line, instead of one of the personality's (a move it decided, llm.c
// llm_apply - its line is already written): said as it is, whatever the line's chance or cooldown
internal const char *g_say_instead;
internal int g_say_kind = -1;   // the situation g_say_instead was written for (-1: whichever comes)
internal struct say_deed { say_again_fn again; int arg[3]; } g_say_deed;   // say_first's, for the request llm_line makes (it takes it)

// PERSONALITY STATE: a personality is a class, each AI that plays it an instance - its fields (name: type at the
// top of its file and of its layers', its own first) made at the AI's first step in a game (persona_tick), from the
// values written there (data: every PC makes the same), and dropped with the game (persona_new_game). Read in any line
// or name (field_get), set only in statements of a decision - a function's { } body or an on_<situation>() handler run
// by the AI, never by a line being shown, which differs from PC to PC (field_set) - each
// to a value of its type: a number field an int (whole), a float or a bool, a text field a text, a player field
// (player?, starting as null) a player or null; a dict field keeps its table (its entries are set: name[key] = value).
// Its dicts are its own (g_xdict_keep), not the language's list.
struct pfield { char name[40]; int type; double n; char *text; struct xdict *dict; };   // type: XT_INT ... XT_TEXT,
                                                                                       // 0 a dict, < XT_INT a player (n its obj, 0 none)
struct pinst { int made; const struct persona *p; int n; struct pfield f[PFIELDS * 2]; };
internal struct pinst g_pinst[PLAYER_SLOTS];
internal void pinst_clear(struct pinst *in) {
    for (int i = 0; i < in->n; i++) { free(in->f[i].text); x_dict_free(in->f[i].dict); }
    memset(in, 0, sizeof *in);
}
internal void pinst_add(struct pinst *in, ee_player *pl, const struct persona *q, int i) {   // q's field i, unless there
    for (int j = 0; j < in->n; j++) if (!strcmp(in->f[j].name, q->field_name[i])) return;   // (an own one of its name)
    if (in->n == (int)(sizeof in->f / sizeof *in->f)) return;
    struct pfield *f = &in->f[in->n];
    struct line_ctx l;
    struct xval v;
    // a decision's value with nobody as them, its draws from a generator of its own seeded by the field, the AI and
    // the file (as persona_show_text): the same on every PC whenever a line or a handler first needs it, and the
    // decisions' generator untouched
    line_ctx_init(&l, pl, NULL, NULL);
    l.c.other = NULL;
    l.c.game = 1;
    l.c.vars[0] = &q->vars;
    uint32_t keep = g_rnd_game;
    int seeded = g_mp_seeded;
    unsigned idx = pslot(player_get_index(pl));
    g_rnd_game = (text_hash(q->field_name[i]) * 2654435761u ^ (idx + 1) * 0x9E3779B9u
                  ^ text_hash(q->file) * 0x85EBCA6Bu) | 1;
    g_mp_seeded = 1;
    g_xdict_keep = 1;
    int ok = x_eval(q->field_src[i], &l.c, &v);
    g_xdict_keep = 0;
    g_rnd_game = keep;
    g_mp_seeded = seeded;
    // its type is the file's (expr.c tl_field: written or its value's, "" a dict) - never read from the source's tree: a
    // loaded game's may be one this mod can't read any more (persona_set.c)
    int ty = q->field_type[i][0] ? x_type_named(q->field_type[i]) : 0;
    if (ty > 0 && X_TBASE(ty) < XT_INT) {   // name: player?
        memset(f, 0, sizeof *f);
        os_strcpy(f->name, q->field_name[i]);
        f->type = X_TBASE(ty);
        in->n++;
        return;
    }
    if (!ok || !v.w || ty < 0 || (ty ? (v.kind || (ty == XT_TEXT ? !v.has_s : !v.has_n)) : v.kind != XV_DICT)) { x_error("%s: the field %s: no value here - the field left out", q->file, q->field_name[i]); return; }
    memset(f, 0, sizeof *f);
    os_strcpy(f->name, q->field_name[i]);
    if (!ty) f->dict = v.dict;
#ifdef EE_MOD_NATIVE
    else if (ty == XT_TEXT && strlen(v.s) > PFIELD_TEXT) {
        x_error("%s: the field %s: a text field of more than %d characters - the field left out", q->file, q->field_name[i],
                PFIELD_TEXT);
        return;
    }
#endif
    else if (ty == XT_TEXT) { f->type = XT_TEXT; f->text = os_strdup(v.s); }
    else { f->type = ty; f->n = v.n; }
    in->n++;
}
internal void pinst_restore(struct pinst *in, unsigned idx);
internal struct { uint8_t *b; uint32_t n; } g_pinst_saved[PLAYER_SLOTS];   // a loaded game's fields, per AI until made (SAVED below)
internal struct pinst *pinst_of(ee_player *pl) {   // AI pl's fields (made now if not yet in this game)
    const struct persona *p = pl ? persona_of(pl) : NULL;
    if (pl && !p && g_has_computer) p = &g_computer;
    if (!p) return NULL;
    struct pinst *in = &g_pinst[pslot(player_get_index(pl))];
    if (in->made && in->p == p) return in;
    pinst_clear(in);
    in->made = 1;
    in->p = p;
    for (int k = -1; k < p->nlayer; k++) {
        const struct persona *q = k < 0 ? p : p->layer[k];
        for (int i = 0; i < q->nfield; i++) pinst_add(in, pl, q, i);
    }
    unsigned idx = pslot(player_get_index(pl));
    if (g_pinst_saved[idx].b) pinst_restore(in, idx);   // a loaded game: the fields as they were saved
    return in;
}
// SAVED: the fields go into the .ageofai file (persist.c block persona_state): per AI {u8 index, u32 length, its
// record} - the record: its file's name, the fields' count, each {name, u8 type, its value}; a number (a player: its
// obj, the game's index + 1, 0 none - the same after a load) as a double, a
// text as u16 length + bytes, a dict as u8 key and value type, u32 entries {key, value} (its default is its file's).
// Read back by name when the AI's fields are made after the load (the players don't exist yet when the file is read):
// a field the file no longer has is dropped, a new one starts as written, another type or another personality start
// afresh - each told in the log. A record not yet applied when the game is saved again is saved as it was.
// (the bytes' writer and reader: script/expr.c SAVED STATE - pbuf, pread)
internal void pinst_record(struct pbuf *o, const struct pinst *in) {
    uint16_t nf = (uint16_t)in->n;
    pb_str(o, in->p->file);
    pb_put(o, &nf, 2);
    for (int i = 0; i < in->n; i++) {
        const struct pfield *f = &in->f[i];
        uint8_t t = (uint8_t)f->type;
        pb_str(o, f->name);
        pb_put(o, &t, 1);
        if (f->dict) {
            const struct xdict *d = f->dict;
            uint8_t kt = (uint8_t)d->kt, vt = (uint8_t)d->vt;
            uint32_t n = (uint32_t)d->n;
            pb_put(o, &kt, 1);
            pb_put(o, &vt, 1);
            pb_put(o, &n, 4);
            for (int j = 0; j < d->n; j++) {
                const struct xdent *x = &d->e[j];
                if (d->kt < XT_INT) { uint32_t k = (uint32_t)x->kobj; pb_put(o, &k, 4); }
                else if (d->kt == XT_TEXT) pb_str(o, x->ks ? x->ks : "");
                else pb_num(o, x->kn);
                if (d->vt == XT_TEXT) pb_str(o, x->vs ? x->vs : ""); else pb_num(o, x->vn);
            }
        } else if (f->type == XT_TEXT) pb_str(o, f->text ? f->text : "");
        else pb_num(o, f->n);
    }
}
internal uint8_t *persona_state_save(uint32_t *size) {
    struct pbuf o = { 0 };
    uint32_t format = 1;
    pb_put(&o, &format, 4);
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        struct pbuf r = { 0 };
        if (g_pinst[i].made && g_pinst[i].n) pinst_record(&r, &g_pinst[i]);
        else if (g_pinst_saved[i].b) pb_put(&r, g_pinst_saved[i].b, g_pinst_saved[i].n);
        if (r.n && !r.bad) { uint8_t ix = (uint8_t)i; pb_put(&o, &ix, 1); pb_put(&o, &r.n, 4); pb_put(&o, r.b, r.n); }
        free(r.b);
    }
    if (o.bad || o.n <= 4) { free(o.b); *size = 0; return NULL; }
    *size = o.n;
    return o.b;
}
internal void persona_state_load(const uint8_t *b, uint32_t size) {   // (after persona_state_reset): kept until applied
    uint32_t format, o = 4, n;
    if (size < 4 || (memcpy(&format, b, 4), format != 1)) { if (g_log) fprintf(g_log, "# persist: persona_state of another format - fields start afresh\n"); return; }
    while (o + 5 <= size) {
        uint8_t ix = b[o];
        memcpy(&n, b + o + 1, 4);
        o += 5;
        if (n > size - o || ix > PLAYERS_MAX) { if (g_log) fprintf(g_log, "# persist: persona_state broken - the rest left out\n"); return; }
        free(g_pinst_saved[ix].b);
        g_pinst_saved[ix].b = malloc(n);
        if (g_pinst_saved[ix].b) { memcpy(g_pinst_saved[ix].b, b + o, n); g_pinst_saved[ix].n = n; }
        o += n;
    }
}
// the saved game's personalities (block persona_pick): format 1, whether the game gives them by itself (a byte), then for
// each AI that has one its player (a byte), its file's name's length (a byte) and the name - found again by the file on
// load, before the AIs' first updates (persona_assign)
internal uint8_t *persona_pick_save(uint32_t *size) {
    struct pbuf o = { 0 };
    uint32_t format = 1;
    uint8_t aut = (uint8_t)(g_persona_auto != 0);
    pb_put(&o, &format, 4);
    pb_put(&o, &aut, 1);
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        int k = g_persona_of[i];
        if (k < 0 || k >= g_npersonas) continue;
        uint8_t ix = (uint8_t)i, n = (uint8_t)strnlen(g_personas[k].file, 255);
        pb_put(&o, &ix, 1);
        pb_put(&o, &n, 1);
        pb_put(&o, g_personas[k].file, n);
    }
    if (o.bad) { free(o.b); *size = 0; return NULL; }
    *size = o.n;
    return o.b;
}
internal void persona_pick_load(const uint8_t *b, uint32_t size) {
    uint32_t format;
    if (size < 5 || (memcpy(&format, b, 4), format != 1)) { if (g_log) fprintf(g_log, "# persist: persona_pick of another format - the personalities found by name\n"); return; }
    g_persona_auto = b[4] != 0;
    for (uint32_t o = 5; o + 2 <= size; ) {
        uint8_t ix = b[o], n = b[o + 1];
        o += 2;
        if (ix > PLAYERS_MAX || n > size - o) { if (g_log) fprintf(g_log, "# persist: persona_pick broken - the rest left out\n"); return; }
        char file[256];
        memcpy(file, b + o, n);
        file[n] = 0;
        o += n;
        g_persona_given[ix] = persona_find(file);
        if (g_persona_given[ix] < 0 && g_log) fprintf(g_log, "# persist: P%u's personality %s is no more - none\n", ix, file);
    }
}
internal void pinst_restore(struct pinst *in, unsigned idx) {   // the saved record of AI idx, by the fields' names
    struct pread r = { g_pinst_saved[idx].b, g_pinst_saved[idx].n, 0, 0 };
    char *file = pr_str(&r);
    uint16_t nf = 0;
    int got = 0, left = 0;
    pr_get(&r, &nf, 2);
    if (!r.bad && file && os_strcmpi(file, in->p->file)) {
        if (g_log) fprintf(g_log, "# persona: P%u's saved fields are %s's, it plays %s now - they start afresh\n", idx, file, in->p->file);
        nf = 0;
    }
    for (int i = 0; i < nf && !r.bad; i++) {
        char *name = pr_str(&r);
        uint8_t t = 0, kt = 0, vt = 0;
        uint32_t ne = 0;
        pr_get(&r, &t, 1);
        struct pfield *f = NULL;
        for (int j = 0; name && j < in->n && !f; j++) if (!strcmp(in->f[j].name, name)) f = &in->f[j];
        int fits = f && (f->dict ? t == 0 : f->type == t);
        if (t == 0) {   // a dict: its entries
            pr_get(&r, &kt, 1);
            pr_get(&r, &vt, 1);
            pr_get(&r, &ne, 4);
            fits = fits && f->dict->kt == kt && f->dict->vt == vt;
            if (fits) {   // the saved entries instead of the start's
                for (int j = 0; j < f->dict->n; j++) { free(f->dict->e[j].ks); free(f->dict->e[j].vs); }
                f->dict->n = 0;
            }
            for (uint32_t j = 0; j < ne && !r.bad; j++) {
                struct xdent x;
                memset(&x, 0, sizeof x);
                if (kt < XT_INT) { uint32_t k = 0; pr_get(&r, &k, 4); x.kobj = (int)k; }
                else if (kt == XT_TEXT) x.ks = pr_str(&r);
                else x.kn = pr_num(&r);
                if (vt == XT_TEXT) { x.vs = pr_str(&r); x.vhas_s = 1; } else x.vn = pr_num(&r);
                if (fits && !r.bad) xdict_put(f->dict, &x);
                else { free(x.ks); free(x.vs); }
            }
        } else if (t == XT_TEXT) {
            char *s = pr_str(&r);
            if (fits && s) { free(f->text); f->text = s; } else free(s);
        } else {
            double x = pr_num(&r);
            if (fits) f->n = x;
        }
        if (fits && !r.bad) got++;
        else if (!r.bad) {
            left++;
            if (g_log) fprintf(g_log, "# persona: P%u's saved field %s left out (%s)\n", idx, name ? name : "?", f ? "another type" : "the file has none of that name");
        }
        free(name);
    }
    if (r.bad && g_log) fprintf(g_log, "# persona: P%u's saved fields broken - the rest start afresh\n", idx);
    if (g_log) fprintf(g_log, "# persona: P%u's fields restored from the save: %d (%d left out)\n", idx, got, left);
    free(file);
    free(g_pinst_saved[idx].b);
    g_pinst_saved[idx].b = NULL;
    g_pinst_saved[idx].n = 0;
}
internal void persona_state_reset(void) {
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        pinst_clear(&g_pinst[i]);
        free(g_pinst_saved[i].b);
        g_pinst_saved[i].b = NULL;
        g_pinst_saved[i].n = 0;
    }
    x_dicts_free();
}
// THE CORPUS'S INSTANCE (texts.c texts_corpus): there every AI speaks every personality's lines, and a line reads the
// fields of the personality it is written in - an instance of that one made for it, its fields as they start, not
// the speaker's own (an AI that plays another has none of those names: Livia's books were "an unknown name").
internal struct pinst g_pinst_corpus;
internal int g_pinst_corpus_on;
internal void persona_corpus_as(const struct persona *p, ee_player *pl) {   // p's fields for the lines worked out next (NULL: the speakers' own again)
    pinst_clear(&g_pinst_corpus);
    g_pinst_corpus_on = p != NULL;
    if (!p) return;
    g_pinst_corpus.made = 1; g_pinst_corpus.p = p;
    for (int k = -1; k < p->nlayer; k++) {
        const struct persona *q = k < 0 ? p : p->layer[k];
        for (int i = 0; i < q->nfield; i++) pinst_add(&g_pinst_corpus, pl, q, i);
    }
}
// its field of that name, NULL none - by the personality that is played, not by the files scanned (a loaded game's may
// differ from them: persona_set.c)
internal struct pfield *pinst_field(struct xctx *c, const char *name) {
    const struct persona *p = !c->pl ? NULL : g_pinst_corpus_on ? g_pinst_corpus.p : persona_of(c->pl);
    if (c->pl && !p && g_has_computer) p = &g_computer;
    int has = 0;
    for (int k = -1; p && k < p->nlayer && !has; k++) {
        const struct persona *q = k < 0 ? p : p->layer[k];
        for (int i = 0; i < q->nfield && !has; i++) has = x_name_eq(q->field_name[i], name);
    }
    if (!has) return NULL;
    struct pinst *in = g_pinst_corpus_on ? &g_pinst_corpus : pinst_of(c->pl);
    for (int i = 0; in && i < in->n; i++) if (x_name_eq(in->f[i].name, name)) return &in->f[i];
    return NULL;
}
internal int persona_field_get(struct xctx *c, const char *name, struct xval *v) {   // host.h field_get
    const struct pfield *f = pinst_field(c, name);
    if (!f) return 0;
    if (f->dict) { xnothing(v); v->w = 1; v->kind = XV_DICT; v->dict = f->dict; v->s = "a dict"; }
    else if (f->type < XT_INT) { if (!f->n || !g_x_host.object((int)f->n - 1, v)) xnothing(v); }   // (gone: null)
    else if (f->type == XT_TEXT) xstr(v, f->text);
    else xnum(v, f->n);
    return 1;
}
internal int persona_field_set(struct xctx *c, const char *name, const struct xval *v, const char **why) {   // field_set
    struct pfield *f = pinst_field(c, name);
    if (!f) return 0;
    // a line runs on the PCs that show it only (its chance, its pauses): a field it set would differ between PCs
    if (!c->game) { *why = "a line can't set a field - only a handler or a decision"; return 1; }
    int plain = v->w && !v->obj && !v->kind && !v->ln;
    if (f->dict) *why = "a dict field keeps its table - set its entries: name[key] = value";
    else if (f->type < XT_INT) {
        if (!v->w) f->n = 0;
        else if (v->obj && v->okind == f->type && !v->ln) f->n = v->obj;
        else *why = "a player field takes a player or null";
    } else if (f->type == XT_TEXT) {
        if (!plain || !v->has_s) *why = "a text field takes a text";
#ifdef EE_MOD_NATIVE
        // (OpenEE64: a host's file runs on every PC - what a field keeps for the game is bounded)
        else if (strlen(v->s) > PFIELD_TEXT) *why = "a text field of more than " PFIELD_TEXT_S " characters";
#endif
        else { free(f->text); f->text = os_strdup(v->s); }
    } else if (!plain || !v->has_n) *why = "a number field takes a number";
    else if (f->type == XT_INT && v->n != floor(v->n)) *why = "an int field takes a whole number - round(...), int(...)";
    else f->n = f->type == XT_BOOL ? v->n != 0 : v->n;
    return 1;
}
// a situation's handler, on_<situation>() { ... }: run every time the situation happens - said or not (no line, its
// chance, the talk off, the model's words) - and after its line, so the line saw the state before it; the first of the
// AI's own file and its layers that has one, with that file's names. A decision's context, not a line's: its fields
// are what the AI's decide expressions read, so them is only the given other (not this PC's player or a spectator's
// stand-in) and chance(), a list's item draw from the decisions' generator - every PC runs it and must get the same.
// Its callers raise it on every PC alike (the situation from game state, not from who plays at this PC).
internal int persona_handler(ee_player *pl, const char *on, ee_player *other, ee_player *third, double second);
internal void persona_on(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third) {
    char name[48];
    snprintf(name, sizeof name, "on_%s", k_lines[k].key);
    persona_handler(pl, name, other, third, 0);
}
// ON_SECOND() (the player 2026-12-20; ai/deeds.c): what the AI does of its own accord, run once a second - a handler
// like the others, but of no situation: no them in it (expr.c: a mistake when the file is read), enemy its strongest
// enemy or nobody, as in its decide expressions. seconds: since it last ran, for chance(p, time)
internal void persona_second(ee_player *pl, ee_player *enemy, double seconds) {
    static uint8_t told[PLAYER_SLOTS];
    int i = pslot(player_get_index(pl));
    if (persona_handler(pl, "on_second", NULL, enemy, seconds)) told[i] = 0;
    else if (!told[i]) {   // each second the same mistake: in the log once (x_error has told what it is)
        told[i] = 1;
        if (g_log) fprintf(g_log, "# persona: P%d %s: on_second() stops at a mistake - each second until it is mended\n", i, persona_of(pl) ? persona_of(pl)->file : "computer");
    }
}
// handler `on` of pl's personality run; 0: a mistake in it (none there: 1)
internal int persona_handler(ee_player *pl, const char *on, ee_player *other, ee_player *third, double second) {
    const struct persona *p = pl ? persona_of(pl) : NULL;
    if (pl && !p && g_has_computer) p = &g_computer;
    if (!p) return 1;
    char name[48];
    os_strcpyn(name, on, sizeof name - 2);
    for (int i = -1; i < p->nlayer; i++) {
        const struct persona *q = i < 0 ? p : p->layer[i];
        const char *par;
        if (!xvars_fn(&q->vars, name, &par)) continue;
        struct line_ctx l;
        struct xval v;
        line_ctx_init(&l, pl, other, third);
        l.c.other = other;
        l.c.game = 1;
        l.c.second = second;
        l.c.vars[0] = &q->vars;
        os_strcat(name, "()");
        if (second) return x_eval(name, &l.c, &v);
#ifdef EE_MOD_NATIVE
        // (OpenEE64: a host's file whose handlers always fail must not fill the log: the first 100 of a game)
        if (!x_eval(name, &l.c, &v) && g_log && g_handler_fails++ < 100)
#else
        if (!x_eval(name, &l.c, &v) && g_log)
#endif
            fprintf(g_log, "# persona: P%d %s.%s: a mistake (told above)\n", (int)pslot(player_get_index(pl)), q->file, name);
        return 1;
    }
    return 1;
}
internal int persona_say_line(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third);
internal int persona_say(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third) {
    int said = persona_say_line(pl, k, other, third);
    persona_on(pl, k, other, third);
    return said;
}
internal int persona_say_line(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third) {
    struct persona *own = persona_of(pl);
    if (!pl || !g_ai_talk || (player_get_out(pl) && k != L_DEFEATED && k != L_SURRENDER)) return 0;
    unsigned idx = pslot(player_get_index(pl));
    uint32_t now = game_time();
    if (g_say_instead && (g_say_kind < 0 || g_say_kind == (int)k)) {
        const char *t = g_say_instead;
        g_say_instead = NULL;
        line_show(pl, k, other, t);
        llm_heard(pl, other, t);
        g_talk_last[idx][k] = g_talk_any[idx] = now ? now : 1;
        if (g_log) fprintf(g_log, "# talk: P%u at %.1f min (%s, %s): %s\n", idx, now / 60000.0, k_lines[k].key,
                           g_say_kind < 0 ? "the model's words" : "its words written", t);
        return 1;
    }
    if (g_talk_any[idx] && now - g_talk_any[idx] < 3000 && k_lines[k].chance < 100) return 0;
    if (g_talk_last[idx][k] && now - g_talk_last[idx][k] < (uint32_t)k_lines[k].cooldown * 1000u) return 0;
    if (k_lines[k].chance < 100 && rnd(100) >= k_lines[k].chance * (own ? own->trait[T_TALK] : 50) / 50) return 0;
    struct line_ctx l;
    line_ctx_init(&l, pl, other, third);
    int kk = k, n;
    char buf[256];
    struct persona *p = line_source(pl, k, &kk, &l.c, g_talk_said[idx][k], buf, sizeof buf, &n);
    if (!p) return 0;
    g_talk_said[idx][k] = text_hash(buf);
    int heard = line_heard(pl, k, other), along = 0;
    g_talk_last[idx][k] = now ? now : 1;
    if (heard) {
        g_talk_any[idx] = now ? now : 1;
        if (!llm_line(pl, k, other, third, buf)) {   // the language model says it in its own words (later), else now
            line_show(pl, k, other, buf);
            llm_heard(pl, other, buf);
        }
        g_talk_lines[idx]++;
    } else if (!llm_talk_event(pl, k, other, third, buf) && (spectating() || (reads_along() && other && k_lines[k].aud == A_NAME))) {
        // to another AI: they may talk it over (llm.c AI TALK), else read along. A line like any for the gap between
        // two: the allies' news of the same attack (attack after announce_attack) stays out
        along = 1;
        line_show(pl, k, other, buf);
        g_talk_any[idx] = now ? now : 1;
    }
    if (!heard && g_chat) {   // debug: every line, with its audience
        char dbg[300];
        snprintf(dbg, sizeof dbg, "[%s] %s", k_lines[k].aud == A_ALLIES ? "allies" : player_name(other), buf);
        chat_line(pl, dbg, g_chat_ms);
    }
    if (g_log) fprintf(g_log, "# talk: P%u at %.1f min (%s%s%s%s%s): %s\n", idx, now / 60000.0, k_lines[k].key,
                       kk != (int)k ? " as " : "", kk != (int)k ? k_lines[kk].key : "", p == &g_computer ? ", mod/computer.eeai" : "",
                       heard ? "" : along ? ", read along" : ", not for the player", buf);
    return 1;
}

// say.h A DEED WAITS FOR ITS WORDS
internal int say_written(enum line_kind k) { return g_say_instead && g_say_kind == (int)k; }
internal int say_first(ee_player *pl, enum line_kind k, ee_player *other, ee_player *third, say_again_fn again, int a, int b, int c) {
    int ai = pslot(player_get_index(pl)), to = other ? pslot(player_get_index(other)) : -1;
    if (g_say_instead || to < 0 || !say_may_wait(ai, to)) {
        if (!g_say_instead && to >= 0 && say_waits(ai, to)) return 1;   // (one at a time; its rules ask again)
        persona_say(pl, k, other, third);
        return 0;
    }
    g_say_deed = (struct say_deed){ again, { a, b, c } };
    persona_say_line(pl, k, other, third);
    int waits = !g_say_deed.again;
    g_say_deed.again = NULL;
    if (!waits) persona_on(pl, k, other, third);   // (its handler: with the deed)
    return waits;
}

// an attack sets out against target: the threat to them (announce_attack, heard by them only) and the news for the AI's
// allies (attack, heard by them only) - both raised whoever plays at this PC, so a personality's handlers
// (on_announce_attack, on_attack) run alike on every PC. Until 2026-11-22 only one of them was: the threat when the
// target played at this PC, else the news - a handler's state then differed from PC to PC.
internal void persona_attack_on(ee_player *pl, ee_player *target) {
    if (!pl || !target) return;
    unsigned ai = pslot(player_get_index(pl));
    g_attack_sent[ai][pslot(player_get_index(target))] = game_time() ? game_time() : 1;
    persona_say(pl, L_ANNOUNCE_ATTACK, target, NULL);
    persona_say(pl, L_ATTACK, target, NULL);
}
// the game's attack group sets out against target's base (the route hook, attack.c; its computer player on). Once per
// attack wave: the route hook runs for every leg of every subgroup, so the line waits for a launch (the next-attack
// time +0xED8 redrawn, econ_tick) and goes with the first route after it. The mod's own pushes: ai/news.c.
internal void persona_attack_launched(unsigned ai) { g_attack_news[pslot((int)ai)] = 1; }
internal void persona_attack(ee_player *pl, ee_player *target) {
    unsigned ai = pslot(player_get_index(pl));
    if (!g_attack_news[ai]) return;
    g_attack_news[ai] = 0;
    persona_attack_on(pl, target);
}

// The game's own AI lines (EECPPlayerInteractionManager 0x484EB3 thiscall(pim, base id, ms), pim +0x20 = player),
// called at 0x470040 (12500 war), 0x4715F8/0x47166E/0x47280E/0x472B9D (wonders, flares): the personality's line
// where it has one. 12500: diplo.c says the war line itself (with the declaring player's name), so it is dropped
// here when the personality has one.
internal char __thiscall hook_native_chat(ee_native_chat *pim, int base, int ms) {
    ee_player *pl = pim ? native_chat_get_player(pim) : NULL;
    int k = base == 12000 ? L_WONDER_THREAT : base == 12100 ? L_WONDER_HELP : base == 12200 ? L_WONDER_NOHELP :
            base == 12300 ? L_HELP_LAND : base == 12330 ? L_HELP_AIR : base == 12360 ? L_HELP_NAVAL :
            base == 12400 ? L_HELP_NONE : base == 12500 ? L_THEY_DECLARE_WAR : -1;
    if (k >= 0 && !is_vanilla(pl) && persona_has(pl, (enum line_kind)k)) {
        // the line only, no on_<situation>(): the game raises these on the PC whose player is the one asked alone
        // (EECPCombatManager: its current player the target), so a handler there would draw and write on one PC
        if (k != L_THEY_DECLARE_WAR) persona_say_line(pl, (enum line_kind)k, NULL, NULL);
        return 1;
    }
    return native_chat_say(pim, base, ms);
}

// cmd: persona [P name]: who is who; with arguments AI P gets personality <name> (file name) from now on
internal void persona_reload_files(char *out);    // persona_set.c: persona reload
internal void persona_set_roundtrip(char *out);   // ... persona set_roundtrip
internal const char *persona_set_from(void);      // ... where the personalities in play come from
internal void cmd_persona(char *out, const char *args) {
    int p = -1;
    char name[40] = "";
    if (!strcmp(args, "state_roundtrip")) {   // persona state_roundtrip: the fields saved, dropped and read back as a load does (tests)
        uint32_t n = 0;
        uint8_t *b = persona_state_save(&n);
        for (int i = 0; i < PLAYER_SLOTS; i++) pinst_clear(&g_pinst[i]);
        if (b) persona_state_load(b, n);
        free(b);
        REPLY("%u bytes saved and read back - the fields come back when next needed\n", n);
        return;
    }
    if (!strcmp(args, "reload")) { persona_reload_files(out); return; }   // persona_set.c
    if (!strcmp(args, "set_roundtrip")) { persona_set_roundtrip(out); return; }
    sscanf(args, "%d %39s", &p, name);
    if (p >= 0 && p < PLAYER_SLOTS && name[0]) {
        for (int i = 0; i < g_npersonas; i++)
            if (!os_strcmpi(g_personas[i].file, name)) {
                if (g_players[p]) { g_persona_assigned[p] = 1; persona_apply(g_players[p], (unsigned)p, i); }   // name, civilization, style as at the start
                else g_persona_given[p] = i;   // its first update applies it (persona_assign)
                REPLY("P%d is now %s\n", p, name);
                return;
            }
        REPLY("error: no personality '%s'\n", name);
        return;
    }
    REPLY("%d personalities loaded (%s), language '%s', talk %d, names %d, style %d\n", g_npersonas, persona_set_from(), g_lang, g_ai_talk, g_ai_names, g_ai_style);
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        struct persona *q = g_persona_of[i] >= 0 ? &g_personas[g_persona_of[i]] : NULL;
        if (!q) continue;
        REPLY("P%d %-12s %-24s", i, q->file, g_players[i] ? player_name(g_players[i]) : "-");
        for (int t = 0; t < T_N; t++) REPLY(" %c%d", k_trait_keys[t][0], q->trait[t]);
        REPLY("  lines %u%s\n", g_talk_lines[i], g_cfg_pl_on[i] ? "  (own style)" : "");
    }
}

// the mod's files aren't there (g_texts_missing): told once, at startup - not only in the log nobody reads
internal OS_THREAD(texts_missing_box, arg) {
    (void)arg;
    char text[1100];
    os_sprintf(text, "Age of AI's text files are missing: %smod\\ needs computer.eeai, prompt.eeai, units.eeai and system.eeai.\n\n"
              "The computer players play on, but without personalities, AI voice and diplomacy. Copy the mod's personality "
              "folder (config\\personalities) into the folder ageofai next to Empire Earth.exe again (or set ai_dir in ageofai.ini).%s%s",
              g_ai_dir, g_ai_link_why[0] ? "\n\nA folder link is wrong: " : "", g_ai_link_why);
#ifdef _WIN32
    MessageBoxA(NULL, text, "Empire Earth: Age of AI", MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND);
#else   // no message box of the mod's own off Windows: the terminal the game was started from
    fprintf(stderr, "Empire Earth: Age of AI: %s\n", text);
#endif
    return 0;
}
// strict parsing: the mistakes in the files, at startup
internal OS_THREAD(x_errors_box, arg) {
    (void)arg;
    char text[2400];
    int o = os_sprintf(text, "%d mistake%s in the personality files (strict_parsing=1 in ageofai.ini) - the keys are skipped:\n\n",
                      g_x_total, g_x_total == 1 ? "" : "s");
    os_lock_enter(&g_x_lock);
    for (int i = 0; i < g_x_queued && o < (int)sizeof text - 260; i++) o += os_sprintf(text + o, "%s\n", g_x_queue[i]);
    if (g_x_dropped) os_sprintf(text + o, "... and %d more (ageofai_log.csv, # texts:)\n", g_x_dropped);
    g_x_queued = g_x_dropped = 0;   // said: not again in the game
    os_lock_leave(&g_x_lock);
#ifdef _WIN32
    MessageBoxA(NULL, text, "Empire Earth: Age of AI", MB_OK | MB_ICONWARNING | MB_TOPMOST | MB_SETFOREGROUND);
#else   // no message box of the mod's own off Windows: the terminal the game was started from
    fprintf(stderr, "Empire Earth: Age of AI: %s\n", text);
#endif
    return 0;
}
// strict parsing: the mistakes found while the game runs, as system lines (from the AIs' updates: the game's thread)
internal void x_errors_show(void) {
    if (!g_strict || !g_x_queued) return;
    char line[300];
    os_lock_enter(&g_x_lock);
    for (int i = 0; i < g_x_queued; i++) {
        snprintf(line, sizeof line, "Age of AI texts: %s", g_x_queue[i]);
        system_line(line, 30000);
    }
    if (g_x_dropped) { snprintf(line, sizeof line, "Age of AI texts: ... and %d more (ageofai_log.csv, # texts:)", g_x_dropped); system_line(line, 30000); }
    if (g_log) fprintf(g_log, "# texts: strict parsing: %d mistake(s) shown in the game\n", g_x_queued + g_x_dropped);
    g_x_queued = g_x_dropped = 0;
    os_lock_leave(&g_x_lock);
}
internal void persona_install(const char *test_ini) {
    g_ai_talk = g_set.ai_lines;
    g_ai_names = g_set.ai_names;
    g_ai_style = g_set.ai_style;
    g_prio_refresh = persona_priorities;
    g_strict = g_set.strict_parsing;
    os_lock_init(&g_x_lock);
    for (int i = 0; i < PLAYER_SLOTS; i++) os_strcpyn(g_persona_force[i], g_set.personality_P[i], sizeof g_persona_force[i]);
    if (test_ini) g_personas_only_computer = !ini_int("autotest", "personas", 1, test_ini);
    g_rnd ^= test_ini ? 0x5EED : os_ticks();   // the display generator: the clock (what is only shown)
#ifndef EE_MOD_NATIVE   // (OpenEE64: seeded at every game start from the game's seed - persona_new_game)
    g_rnd_game ^= test_ini ? 0x5EED : os_ticks() * 2654435761u;
    // a test's dice_seed: the decisions' generator starts alike in every test - which personality plays where and
    // every roll of the diplomacy the same in each game_seed; with it each run has its own (and again the same)
    if (test_ini) g_rnd_game ^= (uint32_t)ini_int("autotest", "dice_seed", 0, test_ini) * 2654435761u;
    if (!g_rnd_game) g_rnd_game = 1;
#endif
    if (!g_rnd) g_rnd = 1;
    os_strcpyn(g_lang, g_set.language, sizeof g_lang);
    if (!g_lang[0]) lang_detect();
    words_read();   // first: word.x are names of the files read next
    personas_load();
    texts_load();   // mod/system.eeai now: its mistakes come up with the personalities'
    g_persona_hash = persona_files_hash();
    if (g_texts_missing) {   // nobody speaks: diplo_install and llm_install switch off what needs the texts
        g_npersonas = 0;
        g_has_computer = 0;
        if (g_log) fprintf(g_log, "# texts: the mod's files are missing in %smod\\ - no personalities, no AI voice, no AI diplomacy\n", g_ai_dir);
        os_thread t = test_ini ? 0 : os_thread_new(texts_missing_box, NULL);
        if (t) os_thread_close(t);
    }
    if (g_strict && g_x_total && !test_ini) {   // at startup: a message box (its own thread - this runs in DllMain)
        os_thread t = os_thread_new(x_errors_box, NULL);
        if (t) os_thread_close(t);
    }
    int van = g_set.vanilla_compatible;   // (the game's colours and lines: no personality plays)
    int okc = !van && patch_player_color(hook_player_color), ok = van ? 0 : patch_native_chat(hook_native_chat, NULL);
    if (g_log) fprintf(g_log, "# persona: %d personalities, mod/computer.eeai %d, language '%s', talk %d, names %d, native line hooks %d/5, colour hook %d\n", g_npersonas, g_has_computer, g_lang, g_ai_talk, g_ai_names, ok, okc);
}

internal void prompt_free(struct persona *p);   // texts.c: a file's prompt texts
internal void persona_free(struct persona *p) {   // what a file's reading made of it
    free(p->name);
    free(p->title);
    free(p->civ);
    free(p->color);
    for (int i = 0; i < p->nstyle; i++) { free(p->style_key[i]); free(p->style_val[i]); }
    for (int i = 0; i < p->nprio; i++) { free(p->prio_key[i]); free(p->prio_val[i]); }
    for (int k = 0; k < L_N; k++) free(p->line[k]);
    for (int k = 0; k < D_N; k++) free(p->decide[k]);
    for (int i = 0; i < p->nfield; i++) free(p->field_src[i]);
    prompt_free(p);
    xvars_free(&p->vars);
    memset(p, 0, sizeof *p);
}

#ifdef EE_MOD_NATIVE
// OPENEE64: THE GAME'S PERSONALITIES READ AGAIN - from the game's synced files, mounted in dir (eeaimod.c
// game_synced_personalities: the host's in a multiplayer game), at every game's start, with the texts' cache emptied
// before (expr.c x_compiled_drop). Every AI runs on every PC, so every PC must hold after this what a program holds
// that read these files at a game's start, whatever it read before - its own folder at its start, other games' files:
// everything made of the files goes first, then
// they are read as persona_install reads them. Made of them: the personalities and the included files (freed: no AI
// plays one now - the instances are dropped, persona_new_game plans anew), mod/system.eeai's texts and names, the
// words' choices (language.eeai is this PC's, read again: its names are in the namespaces' tables), the files' scan,
// the namespaces' tables, g_texts_missing. Their mistakes go to the log and, with strict parsing, to the game's lines
// (x_errors_show) - no box at a game's start.
internal void texts_forget(void);               // texts.c
internal void persona_reload(const char *dir) {
    os_strcpyn(g_ai_sync_dir, dir, sizeof g_ai_sync_dir);   // (ai_folder: the mounted folder from now on)
    g_handler_fails = 0;
    for (int i = 0; i < PLAYER_SLOTS; i++) { pinst_clear(&g_pinst[i]); g_persona_of[i] = -1; }   // (they point into the old)
    pinst_clear(&g_pinst_corpus);
    g_pinst_corpus_on = 0;
    for (int i = 0; i < g_npersonas; i++) persona_free(&g_personas[i]);
    g_npersonas = 0;
    for (int i = 0; i < g_nlibs; i++)
        if (g_libs[i] != &g_computer && g_libs[i] != &g_prompt) { persona_free(g_libs[i]); free(g_libs[i]); }
    g_nlibs = 0;
    persona_free(&g_computer);   // (also when its file was missing: what it held before is no layer now)
    persona_free(&g_prompt);
    g_has_computer = 0;
    g_texts_missing = 0;
    texts_forget();
    x_ns_reset();
    g_xfn_scanned = 0;   // the words' file is checked with the game's files scanned, as at the start
    words_read();
    personas_load();
    texts_load();
    if (g_texts_missing) {   // as persona_install: nobody speaks - emptied on every PC alike, each holds the host's set
        for (int i = 0; i < g_npersonas; i++) persona_free(&g_personas[i]);
        g_npersonas = 0;
        g_has_computer = 0;   // (g_computer is freed when they are read again)
        notice("the game's synced files lack the mod's",
               "%smod" OS_SEP " - the host's mod folder lacks them, or the engine left them out over its limits "
               "(Mods" OS_SEP "mods.log): no personalities this game", dir);
    }
    if (g_log)
        fprintf(g_log, "# persona: read again from the game's synced files: %d personalities, mod/computer.eeai %d\n",
                g_npersonas, g_has_computer);
}
#endif
