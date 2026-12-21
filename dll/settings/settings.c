// THE SETTINGS, READ IN ONE PLACE: the rows (rows.h) become struct settings g_set and, for [ai_base], struct settings_ai
// g_set_ai[3] (a value per AI difficulty), filled by settings_read when the DLL loads - each row's text from the test
// ini's [autotest] (a test run), else from its section of ageofai.ini (a row of [ai_base]: the difficulty's own section
// first), else its default - and checked by its kind; a mistake is logged (ini.c: file, section, key) and the row
// keeps its default. The parts read g_set / g_set_ai instead of the file: one reading of each key, one rule for the
// test ini's overrides, and the keys of every section of ageofai.ini (rows.h SETTING_SECTIONS) known, so a key that is
// none of them is told. Included by eeaimod.c after base/ini.c, before every part that reads a setting.
#include "settings/rows.h"

#define SET_FIELD_FLAG(name, a) int name;
#define SET_FIELD_INT(name, a) int name;
#define SET_FIELD_NUM(name, a) int name;
#define SET_FIELD_LIMIT(name, a) int name;
#define SET_FIELD_SHARE(name, a) float name;
#define SET_FIELD_CHOICE(name, a) int name;
#define SET_FIELD_STR(name, a) char name[a];
#define SET_FIELD_STR_P(name, a) char name[PLAYER_SLOTS][a];
#define SET_FIELD_FACTOR(name, a) float name;
#define SET_FIELD_COLOR(name, a) int name;   // 0xRRGGBB, -1 none
#define SET_FIELD_REAL(name, a) float name;
#define SETF_INT_B(f) int f;
#define SETF_INT_E(f, names) int f;
#define SET_FIELD_FLAGS(name, a) struct { a(SETF_INT_B, SETF_INT_E) } name;   // a FLAGS row: an int per field
#define SET_FIELD_X(kind, sec, key, def, a, b) SET_FIELD_##kind(key, a)
#define SET_NONE(...)
#define SET_FIELD_D(kind, key, def, a, b) SET_FIELD_##kind(key, a)
struct settings { SETTINGS(SET_FIELD_X, SET_NONE) };
struct settings_ai { SETTINGS(SET_NONE, SET_FIELD_D) };
internal struct settings g_set;
internal struct settings_ai g_set_ai[3];   // 0 easy, 1 medium, 2 hard
internal const char *const k_set_diff[3] = { "easy", "medium", "hard" };   // the difficulties' names
internal const char *const k_set_diff_sec[3] = { "ai_easy", NULL, "ai_hard" };   // their sections (medium: [ai_base])

#define SET_ID_X(kind, sec, key, def, a, b) SETTING_##key,
#define SET_ID_D(kind, key, def, a, b) SETTING_##key,
enum { SETTINGS(SET_ID_X, SET_ID_D) SETTING_N };

enum { SETK_FLAG, SETK_INT, SETK_NUM, SETK_SHARE, SETK_CHOICE, SETK_STR, SETK_STR_P, SETK_FACTOR, SETK_FLAGS, SETK_LIMIT, SETK_COLOR, SETK_REAL };
// name: the field's, and the key that overrides it in the test ini; choices: a CHOICE's names, ',' between them (a name
// may hold a '|': a master's default | file) - a FLAGS row's fields, each name or name=a/b/c and a '|' after it; ai: a row of [ai_base] (its field in struct
// settings_ai, a value per difficulty); a: a FLAGS row's count of fields
struct setting_row { const char *sec, *key, *name; int kind, ai; size_t off; int def; const char *def_s, *choices; int a, b; };
#define SET_ROW_FLAG(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_FLAG, ai, offsetof(st, name), def, NULL, NULL, a, b },
#define SET_ROW_INT(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_INT, ai, offsetof(st, name), def, NULL, NULL, a, b },
#define SET_ROW_LIMIT(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_LIMIT, ai, offsetof(st, name), def, NULL, NULL, a, b },
#define SET_ROW_NUM(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_NUM, ai, offsetof(st, name), def, NULL, NULL, a, b },
#define SET_ROW_SHARE(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_SHARE, ai, offsetof(st, name), def, NULL, NULL, a, b },
#define SET_ROW_CHOICE(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_CHOICE, ai, offsetof(st, name), 0, def, a, 0, b },
#define SET_ROW_STR(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_STR, ai, offsetof(st, name), 0, def, NULL, a, b },
#define SET_ROW_STR_P(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_STR_P, ai, offsetof(st, name), 0, def, NULL, a, b },
#define SET_ROW_FACTOR(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_FACTOR, ai, offsetof(st, name), def, NULL, NULL, a, b },
#define SET_ROW_COLOR(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_COLOR, ai, offsetof(st, name), def, NULL, NULL, a, b },
#define SET_ROW_REAL(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_REAL, ai, offsetof(st, name), def, NULL, NULL, a, b },   // def, a, b: thousandths
#define SETF_STR_B(f) #f "|"
#define SETF_STR_E(f, names) #f "=" names "|"
#define SETF_ONE_B(f) + 1
#define SETF_ONE_E(f, names) + 1
#define SET_ROW_FLAGS(sec, key, name, st, ai, def, a, b) { #sec, #key, #name, SETK_FLAGS, ai, offsetof(st, name), 0, def, \
    a(SETF_STR_B, SETF_STR_E), 0 a(SETF_ONE_B, SETF_ONE_E), b },
#define SET_ROW_X(kind, sec, key, def, a, b) SET_ROW_##kind(sec, key, key, struct settings, 0, def, a, b)
#define SET_ROW_D(kind, key, def, a, b) SET_ROW_##kind(ai_base, key, key, struct settings_ai, 1, def, a, b)
internal const struct setting_row k_settings[SETTING_N] = { SETTINGS(SET_ROW_X, SET_ROW_D) };

#define SET_MEMBER(key, master) { SETTING_##key, SETTING_##master },
internal const struct { int row, master; } k_settings_members[] = { SETTING_MEMBERS(SET_MEMBER) };

#define SET_ALSO(key, sec) { SETTING_##key, #sec },
internal const struct { int row; const char *sec; } k_settings_also[] = { SETTING_ALSO(SET_ALSO) };
#define SETTING_ALSO_N ((int)(sizeof k_settings_also / sizeof *k_settings_also))
#define SET_TARGET(key, build) { SETTING_##key, #build },
internal const struct { int row; const char *build; } k_settings_target[] = { SETTING_TARGET(SET_TARGET) };
#define SETTING_TARGET_N ((int)(sizeof k_settings_target / sizeof *k_settings_target))
#define SET_ADVANCED(key) SETTING_##key,
internal const int k_settings_advanced[] = { SETTING_ADVANCED(SET_ADVANCED) };   // [advanced]: the tool's Advanced box
#define SETTING_ADVANCED_N ((int)(sizeof k_settings_advanced / sizeof *k_settings_advanced))
#define SET_OLD_AI(key) SETTING_##key,
internal const int k_settings_old_ai[] = { SETTING_OLD_AI(SET_OLD_AI) };   // [old_ai]: the game's own computer player's only
#define SETTING_OLD_AI_N ((int)(sizeof k_settings_old_ai / sizeof *k_settings_old_ai))
#define SET_ROOT(key) SETTING_##key,
internal const int k_settings_root[] = { SETTING_ROOT(SET_ROOT) };   // [root]: the tool's tree, at its top
#define SETTING_ROOT_N ((int)(sizeof k_settings_root / sizeof *k_settings_root))
#define SET_UNDER(key, parent) { SETTING_##key, SETTING_##parent },
internal const struct { int row, parent; } k_settings_under[] = { SETTING_UNDER(SET_UNDER) };   // [under("key")]: the tool's tree
#define SETTING_UNDER_N ((int)(sizeof k_settings_under / sizeof *k_settings_under))

#define SET_TITLE(key, title) { SETTING_##key, title },
internal const struct { int row; const char *title; } k_settings_titles[] = { SETTING_TITLES(SET_TITLE) };
#define SETTING_TITLE_N ((int)(sizeof k_settings_titles / sizeof *k_settings_titles))

// A WHOLE NUMBER'S NAMED VALUE ([value_name(v, "name")]: the map's citizens per_player 0): the file writes v as the
// name and takes the name (or v) back, outside the row's range too
#define SET_VALUE_NAME(key, v, name) { SETTING_##key, v, name },
internal const struct { int row, value; const char *name; } k_settings_value_names[] = { SETTING_VALUE_NAMES(SET_VALUE_NAME) { -1, 0, NULL } };
internal const char *setting_value_name(const struct setting_row *r, int *value) {   // row r's named value (*value) -> its name, NULL none
    for (int i = 0; k_settings_value_names[i].name; i++)
        if (&k_settings[k_settings_value_names[i].row] == r) {
            if (value) *value = k_settings_value_names[i].value;
            return k_settings_value_names[i].name;
        }
    return NULL;
}

#define SET_GAME(field, what, game, keep) { SETTING_##field, what, game, keep },
internal const struct { int row; const char *what, *game; int keep; } k_settings_game[] = { SETTING_GAME(SET_GAME) };
#define SETTING_GAME_N ((int)(sizeof k_settings_game / sizeof *k_settings_game))
#define SETTING_MEMBER_N ((int)(sizeof k_settings_members / sizeof *k_settings_members))
internal int setting_master_of(const struct setting_row *r) {   // a member's master row, -1 none
    for (int i = 0; i < SETTING_MEMBER_N; i++) if (&k_settings[k_settings_members[i].row] == r) return k_settings_members[i].master;
    return -1;
}

// a section's rows: SETTING_FIRST_random_map .. SETTING_LAST_random_map
#define SET_SPAN(sec, first, last) SETTING_FIRST_##sec = SETTING_##first, SETTING_LAST_##sec = SETTING_##last,
enum { SETTING_SPANS(SET_SPAN) };
// a group's rows first .. last, its name (snake_case, a word's key: the map options' headings) and title
#define SET_GROUP(first, last, name, title) { SETTING_##first, SETTING_##last, name, title },
internal const struct { int first, last; const char *name, *title; } k_setting_groups[] = { SETTING_GROUPS(SET_GROUP) };
#define SETTING_GROUP_N ((int)(sizeof k_setting_groups / sizeof *k_setting_groups))

#define SET_EASY(key, text) { #key, text },
internal const struct { const char *key, *text; } k_settings_easy[] = { SETTINGS_EASY(SET_EASY) };

enum { SECK_PLAIN, SECK_ALL, SECK_DIFF, SECK_TEST };
struct setting_section { const char *sec; int order, kind; const char *title; };
#define SET_SECTION(sec, order, kind, title) { #sec, order, SECK_##kind, title },
internal const struct setting_section k_setting_sections[] = { SETTING_SECTIONS(SET_SECTION) };
#define SETTING_SECTION_N ((int)(sizeof k_setting_sections / sizeof *k_setting_sections))

#define SET_VANILLA(key, value) { SETTING_##key, value },
internal const struct { int row; const char *value; } k_settings_vanilla[] = { SETTING_VANILLA(SET_VANILLA) };   // [vanilla("value")]
#define SETTING_VANILLA_N ((int)(sizeof k_settings_vanilla / sizeof *k_settings_vanilla))

// where each row's value came from: 0 its default, 1 ageofai.ini, 2 the test ini ([autotest]), 3 the game's own
// ([general] vanilla_compatible: rows.h SETTING_VANILLA); a row of [ai_base]: the furthest of its difficulties
internal uint8_t g_set_from[SETTING_N];
// a FLAGS row as the bit mask a part keeps: its i-th field (the declaration's order) bit i
internal int setting_bits(const int *f, int n) {
    int b = 0;
    for (int i = 0; i < n; i++) if (f[i]) b |= 1 << i;
    return b;
}
#define SETTING_BITS(row) setting_bits((const int *)&(row), (int)(sizeof(row) / sizeof(int)))

// a share setting (a float: 35% is 0.35) as the whole percents a part keeps (35), rounded, -1% too
internal int setting_pct(float share) {
    float x = share * 100.0f;
    return (int)(x < 0 ? x - 0.5f : x + 0.5f);
}

// a row's value in force as a whole number, and set from one: a factor's and a share's in percent (a screen's and a
// message's way to them)
internal int setting_whole(int id) {
    const uint8_t *at = (const uint8_t *)&g_set + k_settings[id].off;
    return k_settings[id].kind == SETK_FACTOR || k_settings[id].kind == SETK_SHARE ? setting_pct(*(const float *)at) : *(const int *)at;
}
internal void setting_whole_set(int id, int v) {
    uint8_t *at = (uint8_t *)&g_set + k_settings[id].off;
    if (k_settings[id].kind == SETK_FACTOR || k_settings[id].kind == SETK_SHARE) *(float *)at = (float)(v / 100.0);
    else *(int *)at = v;
}

internal const char *settings_section(int id) {   // the section a row's value was read from (not for a row of [ai_base])
    return g_set_from[id] == 2 ? "autotest" : k_settings[id].sec;
}

// the index of v among a CHOICE's names, -1: none of them
internal int setting_choice(const char *choices, const char *v) {
    int i = 0;
    for (const char *c = choices; ; i++) {
        const char *e = strchr(c, ',');
        size_t n = e ? (size_t)(e - c) : strlen(c);
        if (strlen(v) == n && !os_strnicmp(c, v, n)) return i;
        if (!e) return -1;
        c = e + 1;
    }
}
internal void setting_choice_name(const char *choices, int i, char *out, int cap) {   // a CHOICE's name i
    const char *c = choices;
    for (; i > 0 && c; i--) { c = strchr(c, ','); if (c) c++; }
    const char *e = c ? strchr(c, ',') : NULL;
    int n = !c ? 0 : e ? (int)(e - c) : (int)strlen(c);
    os_strcpyn(out, c ? c : "", n + 1 < cap ? n + 1 : cap);
}

#ifdef EE_MOD_NATIVE
// OPENEE64: a key's value on the game's Mods page (the mod's config.ini, made by scripts/build/gen_openee64_settings.py:
// the keys of [ai_base], [random_map] and [patches] that a toggle, slider or choice can show), into out; 0 when the page
// has no such key. Set by the wiring (eeaimod.c ageofai_start)
internal int (*g_set_mod)(const char *key, char *out, int cap);
#endif
// row r's text: the test ini's [autotest] name, else key in r's section of ageofai.ini - a row of [ai_base] for difficulty
// d: [ai_easy] / [ai_hard] (the medium AI plays [ai_base] itself), then [ai_base], then (easy) the built-in easy text; a row of section autotest: the test
// ini only. *file, *sec, *at where; 0: not set, the default
internal int setting_raw(const struct setting_row *r, int d, const char *key, const char *name, const char *ini, const char *test_ini,
                         char *out, int cap, const char **file, const char **sec, const char **at, uint8_t *from) {
    *at = key;
    if (test_ini && ini_raw("autotest", name, test_ini, out, cap)) { *file = test_ini; *sec = "autotest"; *at = name; *from = 2; return 1; }
    *file = ini;
    *from = 1;
    if (r->ai && d != 1 && ini_raw(*sec = k_set_diff_sec[d], key, ini, out, cap)) return 1;
#ifdef EE_MOD_NATIVE
    if (g_set_mod && g_set_mod(key, out, cap - 1)) {   // the page's slider of a share or factor is in percent
        if (r->kind == SETK_SHARE || r->kind == SETK_FACTOR) os_strcat(out, "%");
        *file = "the Mods page";
        *sec = r->sec;
        return 1;
    }
#endif
    if (os_strcmp(r->sec, "autotest") && ini_raw(*sec = r->sec, key, ini, out, cap)) return 1;
    *from = 0;
    for (size_t i = 0; r->ai && d == 0 && i < sizeof k_settings_easy / sizeof *k_settings_easy; i++) {
        if (os_strcmp(k_settings_easy[i].key, key)) continue;
        os_strcpyn(out, k_settings_easy[i].text, cap);
        *file = "(built-in)";
        *sec = "ai_easy";
        return 1;
    }
    return 0;
}

// A FLAGS row's field k (its fields r->choices: name or name=a/b/c, '|' after each): its name into name, its values
// (a/b/c) into *vals with their length *nv - 0 for a bool; 0: no field k
internal int setting_field(const struct setting_row *r, int k, char *name, int cap, const char **vals, int *nv) {
    const char *c = r->choices;
    for (; k > 0 && c && *c; k--) { c = strchr(c, '|'); if (c) c++; }
    if (!c || !*c) return 0;
    const char *e = strchr(c, '|'), *eq = memchr(c, '=', e ? (size_t)(e - c) : strlen(c));
    int n = (int)((eq ? eq : e ? e : c + strlen(c)) - c);
    os_strcpyn(name, c, n + 1 < cap ? n + 1 : cap);
    *vals = eq ? eq + 1 : NULL;
    *nv = eq ? (int)((e ? e : eq + strlen(eq)) - eq - 1) : 0;
    return 1;
}
// the index of v among an enum field's values (a/b/c, nv long), -1 none
internal int setting_field_value(const char *vals, int nv, const char *v, size_t len) {
    int i = 0;
    for (const char *c = vals, *end = vals + nv; c < end; i++) {
        const char *e = memchr(c, '/', (size_t)(end - c));
        size_t n = e ? (size_t)(e - c) : (size_t)(end - c);
        if (n == len && !os_strnicmp(c, v, n)) return i;
        if (!e) break;
        c = e + 1;
    }
    return -1;
}
// text v as a FLAGS row's fields into at (an int each, every one 0 first): its words apart by commas, '|' or spaces
// (routes danger, routes, danger, routes | danger), name=value without spaces; NULL, else what is wrong
internal const char *setting_flags(const struct setting_row *r, const char *v, int *at, char *why, int cap) {
    char name[32];
    const char *vals;
    int nv;
    for (int k = 0; k < r->a; k++) at[k] = 0;
    for (const char *p = v; *p; ) {
        while (*p == ',' || *p == '|' || *p == ' ' || *p == '\t') p++;
        const char *e = p;
        while (*e && *e != ',' && *e != '|' && *e != ' ' && *e != '\t') e++;
        const char *end = e;
        if (end == p) continue;
        const char *eq = memchr(p, '=', (size_t)(end - p));
        size_t n = (size_t)((eq ? eq : end) - p);
        const char *val = eq ? eq + 1 : NULL;
        size_t vl = val ? (size_t)(end - val) : 0;
        if (!val && ((n == 3 && !os_strnicmp(p, "all", 3)) || (n == 4 && !os_strnicmp(p, "none", 4)))) {   // every bool on / off
            for (int k = 0; setting_field(r, k, name, sizeof name, &vals, &nv); k++) if (!vals) at[k] = n == 3;
            p = e;
            continue;
        }
        int k = 0;
        while (setting_field(r, k, name, sizeof name, &vals, &nv) && !(strlen(name) == n && !os_strnicmp(name, p, n))) k++;
        if (k >= r->a) {
            size_t o = (size_t)snprintf(why, (size_t)cap, "%.*s: no field - all, none or", (int)n, p);
            for (int j = 0; setting_field(r, j, name, sizeof name, &vals, &nv) && o + 1 < (size_t)cap; j++)
                o += (size_t)snprintf(why + o, (size_t)cap - o, " %s", name);
            return why;
        }
        if (!vals) {   // a bool: its name, or name=0 / name=1
            if (val && !(vl == 1 && (*val == '0' || *val == '1'))) {
                snprintf(why, (size_t)cap, "%s: 0 or 1 expected", name);
                return why;
            }
            at[k] = !val || *val == '1';
        } else {   // an enum: name=one of its values
            int i = val ? setting_field_value(vals, nv, val, vl) : -1;
            if (i < 0) {
                snprintf(why, (size_t)cap, "%s=%.*s expected", name, nv, vals);
                return why;
            }
            at[k] = i;
        }
        p = e;
    }
    return NULL;
}

// A vec2 KEY keeps its text, an expression of the language (aoc * 150%): told when it is read if it is no size, worked
// out by the code when it wants the size (setting_vec2). Its names are its section's (a static readonly vec2 in its class)
// and the code's own, extra (n pairs name, expression) over those
#define SET_NAMED(sec, name, text) { #sec, #name, text },
internal const struct { const char *sec, *name, *text; } k_setting_named[] = { SETTING_NAMED(SET_NAMED) { NULL, NULL, NULL } };
internal int setting_vec2(const char *sec, const char *text, const char *const *extra, int nextra, double out[2], const char **why) {
    const char *names[2 * 16];
    int n = 0;
    for (int i = 0; k_setting_named[i].sec && n < 12; i++)
        if (!os_strcmpi(k_setting_named[i].sec, sec)) names[2 * n] = k_setting_named[i].name, names[2 * n + 1] = k_setting_named[i].text, n++;
    for (int i = 0; i < nextra && n < 16; i++) names[2 * n] = extra[2 * i], names[2 * n + 1] = extra[2 * i + 1], n++;
    *why = "the language isn't there";
    return g_ini_eval_vec2 && g_ini_eval_vec2(text, names, n, out, why);
}

// a colour's text as its value (*out 0xRRGGBB, -1 none), 1 parsed: #RRGGBB (six hex digits of either case, the # may be
// left out) or none, spaces round it counting for nothing (the colour pickers' hex fields: the same but none - base/math.c color_number_parse)
internal int setting_color(const char *t, int *out) {
    while (*t == ' ') t++;
    size_t n = strlen(t);
    while (n && t[n - 1] == ' ') n--;
    if (n == 4 && !os_strnicmp(t, "none", 4)) { *out = -1; return 1; }
    if (n && *t == '#') t++, n--;
    if (n != 6) return 0;
    int v = 0;
    for (size_t i = 0; i < 6; i++) {
        int c = t[i] | 32, x = t[i] >= '0' && t[i] <= '9' ? t[i] - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
        if (x < 0) return 0;
        v = v * 16 + x;
    }
    *out = v;
    return 1;
}

// row r's default into at
internal void setting_default(const struct setting_row *r, void *at) {
    char why[96];
    if (r->kind == SETK_STR || r->kind == SETK_STR_P) os_strcpyn((char *)at, r->def_s, r->a);
    else if (r->kind == SETK_FLAGS) setting_flags(r, r->def_s, (int *)at, why, sizeof why);
    else if (r->kind == SETK_CHOICE) *(int *)at = setting_choice(r->choices, r->def_s);
    else if (r->kind == SETK_SHARE || r->kind == SETK_FACTOR) *(float *)at = (float)(r->def / 100.0);
    else if (r->kind == SETK_REAL) *(float *)at = (float)(r->def / 1000.0);
    else *(int *)at = r->def;
}

// text v as row r's value into at (f, s, k: the file, section and key it was read from, for a mistake's message);
// 0: a mistake - what can't be used at all (no number, no whole number, a FLAG not 0 or 1, no CHOICE's name, a text
// too long; told: ini_error), at keeps the default. A row's range is a sanity bound: a value outside it is a warning
// (ini_warn) and kept - silly, but it runs (the player: let people be dumb if they want, just tell them); a LIMIT's is
// what the code can take at all - outside it a mistake
internal int setting_value(const struct setting_row *r, const char *f, const char *s, const char *k, const char *v, void *at) {
    char why[96];
    setting_default(r, at);
    if (r->kind == SETK_STR || r->kind == SETK_STR_P) {
        if ((int)strlen(v) >= r->a) {
            snprintf(why, sizeof why, "at most %d characters", r->a - 1);
            ini_error(f, s, k, v, why);
            return 0;
        }
        if (r->kind == SETK_STR && r->b && g_ini_eval_vec2) {   // a vec2 key: b 1
            double size[2];
            const char *bad;
            if (!setting_vec2(r->sec, v, NULL, 0, size, &bad)) {
                ini_error(f, s, k, v, bad);
                return 0;
            }
        }
        os_strcpy((char *)at, v);
        return 1;
    }
    if (r->kind == SETK_FLAGS) {
        if (setting_flags(r, v, (int *)at, why, sizeof why)) {
            ini_error(f, s, k, v, why);
            setting_default(r, at);
            return 0;
        }
        return 1;
    }
    if (r->kind == SETK_CHOICE) {
        int i = setting_choice(r->choices, v);
        if (i < 0) {
            char names[256];   // the names with ", " between them
            int n = 0;
            for (const char *c = r->choices; *c && n < (int)sizeof names - 2; c++) {
                names[n++] = *c;
                if (*c == ',') names[n++] = ' ';
            }
            names[n] = 0;
            snprintf(why, sizeof why, "one of %s expected", names);
            ini_error(f, s, k, v, why);
            return 0;
        }
        *(int *)at = i;
        return 1;
    }
    if (r->kind == SETK_COLOR) {
        if (!setting_color(v, (int *)at)) {
            ini_error(f, s, k, v, "#RRGGBB (six hex digits) or none expected");
            setting_default(r, at);
            return 0;
        }
        return 1;
    }
    if (r->kind == SETK_SHARE || r->kind == SETK_FACTOR) {   // a mistake: told, the default
        *(float *)at = (float)ini_share_of(f, s, k, v, r->def / 100.0, r->a / 100.0, r->b / 100.0);
        return 1;
    }
    double x;
    int n;
    if (r->kind == SETK_REAL) {   // any number; outside the range a warning, used
        if (!ini_eval_as(f, s, k, v, &x, 0)) return 0;
        if (x < r->a / 1000.0 || x > r->b / 1000.0) {
            snprintf(why, sizeof why, "%g to %g expected", r->a / 1000.0, r->b / 1000.0);
            ini_warn(f, s, k, v, why);
        }
        *(float *)at = (float)x;
        return 1;
    }
    int flag = r->kind == SETK_FLAG, named;
    const char *name = setting_value_name(r, &named);
    char *end;
    long as_n = name ? strtol(v, &end, 10) : 0;
    if (name && (!lstrcmpiA(v, name) || (end != v && !*end && as_n == named))) { *(int *)at = named; return 1; }
    if (!ini_eval_as(f, s, k, v, &x, flag) || !ini_whole(f, s, k, v, x, &n)) return 0;
    int lo = flag ? 0 : r->a, hi = flag ? 1 : r->b;
    if (r->kind != SETK_NUM && (n < lo || n > hi)) {
        if (flag) os_strcpy(why, "0 or 1 expected");
        else snprintf(why, sizeof why, "%d to %d%s%s expected", lo, hi, name ? " or " : "", name ? name : "");
        if (flag || r->kind == SETK_LIMIT) { ini_error(f, s, k, v, why); setting_default(r, at); return 0; }
        ini_warn(f, s, k, v, why);
    }
    *(int *)at = n;
    return 1;
}

// one key of row r (difficulty d) into at (name: its test ini key); 1: read (not the default)
internal int setting_read(const struct setting_row *r, int d, const char *key, const char *name, void *at, const char *ini,
                          const char *test_ini, uint8_t *from) {
    char v[MAX_PATH + 8];
    const char *f, *s, *k;
    setting_default(r, at);
    if (!setting_raw(r, d, key, name, ini, test_ini, v, sizeof v, &f, &s, &k, from)) return 0;
    setting_value(r, f, s, k, v, at);
    return 1;
}

// key k of section sec is a row's (a row of [ai_base] in [ai_easy] / [ai_hard] too)
internal int setting_known(const char *sec, const char *k) {
    int diff = !os_strcmpi(sec, k_set_diff_sec[0]) || !os_strcmpi(sec, k_set_diff_sec[2]);
    for (int i = 0; i < SETTING_N; i++) {
        const struct setting_row *r = &k_settings[i];
        if (os_strcmpi(r->sec, sec) && !(diff && r->ai)) continue;
        if (r->kind != SETK_STR_P) {
            if (!os_strcmpi(r->key, k)) return 1;
            continue;
        }
        size_t len = strlen(r->key);   // key0 .. key16 (PLAYERS_MAX)
        char *end = NULL;
        long p = !os_strnicmp(k, r->key, len) && k[len] >= '0' && k[len] <= '9' ? strtol(k + len, &end, 10) : -1;
        if (p >= 0 && p < PLAYER_SLOTS && !*end) return 1;
    }
    return 0;
}

// sec is a section of ageofai.ini (not the test ini's own)
internal int setting_section_known(const char *sec) {
    for (int s = 0; s < SETTING_SECTION_N; s++)
        if (k_setting_sections[s].kind != SECK_TEST && !os_strcmpi(k_setting_sections[s].sec, sec)) return 1;
    return 0;
}

// the keys of a whole section that are no row: told
internal void settings_unknown(const char *ini, const char *sec) {
    static char keys[16384];   // the section's key names, each 0-ended, a 0 after the last
    DWORD n = os_ini_get(sec, NULL, "", keys, sizeof keys, ini);
    for (const char *k = keys; k < keys + n && *k; k += strlen(k) + 1)
        if (!setting_known(sec, k)) ini_unknown(ini, sec, k);
}

// A [master] group's members (SETTING_MEMBERS) as their master's word says - read first, in the values at base (g_set,
// or a difficulty's g_set_ai): default each its default, file as read (the file's, else its default), default | file a
// bool on when its default or the file's is (a factor or int as read), default & file a bool on when both are. set: the
// member was in a file - told when the master is default (it doesn't use it then)
enum { MASTER_DEFAULT, MASTER_FILE, MASTER_OR, MASTER_AND };   // the master's words in their order (settings_read.py)
internal int setting_master_word(int master, const uint8_t *base) { return *(const int *)(base + k_settings[master].off); }
internal void setting_member(const struct setting_row *r, int w, int set, uint8_t *base) {
    uint8_t *at = base + r->off;
    if (w == MASTER_FILE) return;
    if (w == MASTER_DEFAULT) {
        if (set) {
            char line[200];
            snprintf(line, sizeof line, "%s is set, but %s=default: ignored", r->key, k_settings[setting_master_of(r)].key);
            ini_tell(line);
        }
        setting_default(r, at);
        return;
    }
    if (r->kind != SETK_FLAG) return;
    int read = *(int *)at;
    setting_default(r, at);
    *(int *)at = w == MASTER_OR ? read || *(int *)at : read && *(int *)at;
}

internal void settings_read(const char *ini, const char *test_ini) {
    static uint8_t set_ai[SETTING_N][3];   // a row of [ai_base] read from a file, per difficulty
    for (int i = 0; i < SETTING_N; i++) {
        const struct setting_row *r = &k_settings[i];
        g_set_from[i] = 0;
        if (r->ai) {
            for (int d = 0; d < 3; d++) {
                uint8_t from = 0;
                setting_read(r, d, r->key, r->name, (uint8_t *)&g_set_ai[d] + r->off, ini, test_ini, &from);
                set_ai[i][d] = from;
                if (from > g_set_from[i]) g_set_from[i] = from;
            }
            continue;
        }
        uint8_t *at = (uint8_t *)&g_set + r->off;
        if (r->kind != SETK_STR_P) {
            setting_read(r, 0, r->key, r->name, at, ini, test_ini, &g_set_from[i]);
            continue;
        }
        for (int p = 0; p < PLAYER_SLOTS; p++) {
            char key[48];
            snprintf(key, sizeof key, "%s%d", r->key, p);
            uint8_t from = 0;
            setting_read(r, 0, key, key, at + p * r->a, ini, test_ini, &from);
            if (from > g_set_from[i]) g_set_from[i] = from;
        }
    }
    for (int m = 0; m < SETTING_MEMBER_N; m++) {   // the masters' members, now that every master is read
        int i = k_settings_members[m].row;
        const struct setting_row *r = &k_settings[i];
        if (!r->ai) { setting_member(r, setting_master_word(k_settings_members[m].master, (uint8_t *)&g_set), g_set_from[i], (uint8_t *)&g_set); continue; }
        for (int d = 0; d < 3; d++)
            setting_member(r, setting_master_word(k_settings_members[m].master, (uint8_t *)&g_set_ai[d]), set_ai[i][d], (uint8_t *)&g_set_ai[d]);
    }
    // vanilla compatible: what changes the game for everyone at the game's own value, over the file and the masters
    for (int v = 0; g_set.vanilla_compatible && v < SETTING_VANILLA_N; v++) {
        int i = k_settings_vanilla[v].row;
        const struct setting_row *r = &k_settings[i];
        for (int d = 0; d < (r->ai ? 3 : 1); d++)   // an [ai_base] row: every difficulty's
            setting_value(r, "(vanilla_compatible)", r->sec, r->key, k_settings_vanilla[v].value, (r->ai ? (uint8_t *)&g_set_ai[d] : (uint8_t *)&g_set) + r->off);
        g_set_from[i] = 3;
    }
    for (int s = 0; s < SETTING_SECTION_N; s++)
        if (k_setting_sections[s].kind != SECK_TEST) settings_unknown(ini, k_setting_sections[s].sec);
    static char names[4096];   // and the sections that are none (an old [medium]: the medium AI plays [ai_base])
#if defined _WIN32 && !defined EE_MOD_NATIVE   // (OpenEE64's builds read the ini by the mod's own rules, Windows too)
    DWORD n = GetPrivateProfileSectionNamesA(names, sizeof names, ini);
#else   // os_ini_get with no section gives the section names, as GetPrivateProfileSectionNamesA does
    DWORD n = os_ini_get(NULL, NULL, "", names, sizeof names, ini);
#endif
    for (const char *sec = names; sec < names + n && *sec; sec += strlen(sec) + 1)
        if (!setting_section_known(sec)) ini_unknown(ini, sec, NULL);
}

// row r's value at at as text (out, cap)
internal void setting_text(const struct setting_row *r, const uint8_t *at, char *out, int cap) {
    switch (r->kind) {
    case SETK_SHARE: case SETK_FACTOR: snprintf(out, cap, "%.4g%%", *(const float *)at * 100.0); break;
    case SETK_REAL: snprintf(out, cap, "%.4g", *(const float *)at); break;
    case SETK_CHOICE: setting_choice_name(r->choices, *(const int *)at, out, cap); break;
    case SETK_COLOR: if (*(const int *)at < 0) os_strcpyn(out, "none", cap); else snprintf(out, cap, "#%06X", *(const int *)at); break;
    case SETK_INT: case SETK_LIMIT: case SETK_NUM: {   // (a named value by its name)
        int named;
        const char *name = setting_value_name(r, &named);
        if (name && *(const int *)at == named) os_strcpyn(out, name, cap);
        else snprintf(out, cap, "%d", *(const int *)at);
        break;
    }
    case SETK_FLAGS: {   // the fields not at their first: name (a bool), name=b (an enum), ", " between them
        char name[32], val[32];
        const char *vals;
        int nv, o = 0;
        out[0] = 0;
        for (int k = 0; setting_field(r, k, name, sizeof name, &vals, &nv) && o + 1 < cap; k++) {
            int x = ((const int *)at)[k];
            if (!x) continue;
            if (!vals) { o += snprintf(out + o, (size_t)(cap - o), "%s%s", o ? ", " : "", name); continue; }
            const char *c = vals, *end = vals + nv;
            for (int i = 0; i < x && c && c < end; i++) { c = memchr(c, '/', (size_t)(end - c)); if (c) c++; }
            const char *e = c ? memchr(c, '/', (size_t)(end - c)) : NULL;
            int n = !c ? 0 : (int)((e ? e : end) - c);
            os_strcpyn(val, c ? c : "", n + 1 < (int)sizeof val ? n + 1 : (int)sizeof val);
            o += snprintf(out + o, (size_t)(cap - o), "%s%s=%s", o ? ", " : "", name, val);
        }
        break;
    }
    case SETK_STR:   // a key for a server stays out of the log
        os_strcpyn(out, !os_strcmp(r->key, "api_key") && *at ? "(set)" : (const char *)at, cap);
        break;
    default: snprintf(out, cap, "%d", *(const int *)at);
    }
}

// the values in force, a line per section, the test ini's own marked *, those vanilla_compatible set ~ (the log opens after settings_read); [ai_base] as
// the medium AI has it, [ai_easy] and [ai_hard] where theirs differ
internal void settings_log(FILE *f) {
    const char *sec = NULL;
    char v[MAX_PATH + 8];
    for (int i = 0; i < SETTING_N; i++) {
        const struct setting_row *r = &k_settings[i];
        const uint8_t *at = r->ai ? (const uint8_t *)&g_set_ai[1] + r->off : (const uint8_t *)&g_set + r->off;
        if (!sec || os_strcmp(sec, r->sec)) {
            fprintf(f, "%s# settings [%s]:", sec ? "\n" : "", r->sec);
            sec = r->sec;
        }
        const char *mark = g_set_from[i] == 3 ? "~" : g_set_from[i] == 2 ? "*" : "";
        if (r->kind != SETK_STR_P) {
            setting_text(r, at, v, sizeof v);
            fprintf(f, " %s%s=%s", mark, r->key, v);
            continue;
        }
        for (int p = 0; p < PLAYER_SLOTS; p++)
            if (at[p * r->a]) fprintf(f, " %s%s%d=%s", mark, r->key, p, (const char *)(at + p * r->a));
    }
    if (sec) fputc('\n', f);
    for (int d = 0; d < 3; d += 2) {
        fprintf(f, "# settings [%s] (where not as the base):", k_set_diff_sec[d]);
        for (int i = 0; i < SETTING_N; i++) {
            const struct setting_row *r = &k_settings[i];
            if (!r->ai) continue;
            const uint8_t *at = (const uint8_t *)&g_set_ai[d] + r->off, *med = (const uint8_t *)&g_set_ai[1] + r->off;
            if (!memcmp(at, med, r->kind == SETK_FLAGS ? (size_t)r->a * sizeof(int) : 4)) continue;   // FLAGS: every field's int
            setting_text(r, at, v, sizeof v);
            fprintf(f, " %s=%s", r->key, v);
        }
        fputc('\n', f);
    }
}
