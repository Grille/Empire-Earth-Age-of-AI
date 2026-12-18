// AIMOD_CONFIG.EXE: the mod's settings (ageofai.ini) in a window - for players who'd rather not edit the file. One tree:
// the sections (rows.h SETTING_SECTIONS: General, Display ... the AI), their groups (SETTING_GROUPS), the settings
// (value, default; an AI setting [ai_base]'s, the medium AI's, and where easy or hard plays another), a master's children
// under it; for the one selected its help - the comment above its key in the shipped config/ageofai.ini, built in
// (ageofai_config.rc), so it is the text of this version - and an editor: on / off, a choice, or a text field. A value
// is checked as it is typed, by the DLL's own code (settings/settings.c setting_value, the language's x_const_eval:
// 35%, 2 * 60, min(...)), and its mistake told as the game would log it. Saving writes only the keys changed, each
// through WritePrivateProfileString, so the file's comments and order stay; an empty value removes the key (the
// default, or for a difficulty [ai_base]'s value). Keys in the file that are no setting of this version are listed
// and can be removed. The Help button (F1) opens a window on the colours and the use. Its own translation unit (build.sh), from base/, script/ and settings/ only (layers.py).
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <math.h>
#include <ctype.h>
#include <stdlib.h>
#include <imagehlp.h>   // CheckSumMappedFile: the exe header's checksum

#include "base/lang.h"
#include "base/players.h"   // PLAYERS_MAX: personality_P1 .. P16
#include "base/os.h"
#include "base/log.c"
#include "base/math.c"
#include "base/mistakes.c"
#include "base/ini.c"
#include "script/expr.c"
#include "settings/settings.c"
#include "game/api/builds.h"   // the exe builds the mod knows, and how a file is known as one
#include "tool/engine_import.c"   // the game's settings in a file: ageofai.dll an import of the engine
#include "ui/theme.c"   // the game's look, else plain dark: g_pal, the colours drawn with
#include "ui/color_picker.c"   // a colour setting's picker (pick_color)

#define TITLE "Empire Earth: Age of AI - settings"
enum { ID_FILTER = 100, ID_LIST, ID_HELP, ID_FILE, ID_SAVE, ID_CLOSE, ID_UNKNOWN, ID_REMOVE, ID_GAME, ID_GAME_TEXT,
       ID_GAME_APPLY, ID_GAME_RESTORE, ID_HELP_OPEN, ID_GAME_SETTINGS, ID_ADVANCED };

// THE PAGES: a section each (rows.h SETTING_SECTIONS by their order, the test ini's left out) - the tree's sections and
// the AI's difficulty columns; diff >= 0: a difficulty's own section, its rows those of [ai_base]
struct page { const char *title, *sec; int section, diff; };   // section: of k_setting_sections, -1 none
internal struct page g_page_of[SETTING_SECTION_N];
internal int g_npages;

internal void make_pages(void) {
    g_npages = 0;
    for (int s = 0; s < SETTING_SECTION_N; s++) {
        const struct setting_section *t = &k_setting_sections[s];
        if (t->kind == SECK_TEST) continue;
        int at = g_npages++;   // sorted in by order
        while (at > 0 && k_setting_sections[g_page_of[at - 1].section].order > t->order) {
            g_page_of[at] = g_page_of[at - 1];
            at--;
        }
        struct page *pg = &g_page_of[at];
        pg->title = t->title;
        pg->sec = t->sec;
        pg->section = s;
        pg->diff = -1;
        for (int d = 0; d < 3 && t->kind == SECK_DIFF; d++) if (k_set_diff_sec[d] && !lstrcmpA(k_set_diff_sec[d], t->sec)) pg->diff = d;
    }
}
#define TEXT_CAP (MAX_PATH + 8)

// THE ENTRIES: a key of a page - a row (a text row per player slot: slot) - with what the file says (has, text) and
// what it said when read (the changes since)
struct entry { int page, row, slot, has, had; char text[TEXT_CAP], was[TEXT_CAP]; };
// as many as the rows can make: a row of [ai_base] is on its page and the two difficulties' (read_file), a STR_P row
// once per slot - counted from the rows, so that new settings can't run past it (1024 had about 80 left, 2026-11-20)
#define ENTRY_SLOTS(kind) (SETK_##kind == SETK_STR_P ? PLAYERS_MAX : 1)   // personality_P1 .. P16: the players (P0 is nature)
#define ENTRY_CAP_X(kind, sec, key, def, a, b) + ENTRY_SLOTS(kind)
#define ENTRY_CAP_D(kind, key, def, a, b) + 3 * ENTRY_SLOTS(kind)
#define ENTRY_CAP (0 SETTINGS(ENTRY_CAP_X, ENTRY_CAP_D))
internal struct entry g_e[ENTRY_CAP];
internal int g_ne;
internal int g_all_of[SETTING_N];   // a row's entry on the [ai_base] page (what a difficulty's page falls back to)
internal int g_diff_of[SETTING_N][3];   // a row of [ai_base]: its entries on the difficulties' pages

internal char g_ini_path[MAX_PATH];
internal char *g_shipped;   // the shipped config/ageofai.ini (the resource), 0-ended
internal char g_unknown[4096];   // "[sec] key" of the keys that are no setting, ", " between them
internal struct { char sec[16], key[64]; } g_unk[64];
internal int g_nunk, g_remove_unknown;

internal HWND g_wnd, g_filter, g_advanced, g_list, g_help, g_file_label, g_save, g_close, g_unk_label, g_remove, g_game,
              g_game_text, g_game_apply, g_game_restore, g_game_settings;
internal HFONT g_font, g_bold, g_mono;   // g_mono: the game page's report, aligned for a fixed-width font
internal HFONT g_strike[2];   // g_font, g_bold struck through: a master's member whose value doesn't play
internal int g_sel = -1, g_filling;   // g_sel: the selected setting's entry; g_filling: the controls set by the program
internal float g_dpi = 1;
internal HWND g_help_open, g_help_wnd;   // the Help button, the help's window while it is open

internal int dpi_px(int n) { return (int)(n * g_dpi + 0.5f); }   // n pixels at 96 dpi on this screen
internal const struct setting_row *row_of(const struct entry *e) { return &k_settings[e->row]; }
internal int page_kind(int p) {   // SECK_*
    return g_page_of[p].section < 0 ? -1 : k_setting_sections[g_page_of[p].section].kind;
}
internal const char *sec_of(const struct entry *e) { return g_page_of[e->page].sec; }
internal int on_diff_page(const struct entry *e) { return g_page_of[e->page].diff >= 0; }

// MASTERS AND MEMBERS: a [master] group's keys (SETTING_MEMBERS) come to what their master's word says (settings.c
// setting_member) - the file's value with file, a bool's in a combination with its default; the master's entry shows them under it when opened (g_open)
internal int g_open[SETTING_N];
internal int under_of(int row) { return setting_master_of(&k_settings[row]); }   // the master a row is shown under, -1 none
internal int is_member(const struct entry *e) { return under_of(e->row) >= 0; }
internal int is_master(int row) {
    for (int i = 0; i < SETTING_N; i++) if (under_of(i) == row) return 1;
    return 0;
}
// the line a row is shown under: its master, or the key it is [under] (rows.h SETTING_UNDER: only where it is shown) -
// -1 none; a parent: a row others are shown under (a node with its triangle)
internal int shown_under(int row) {
    for (int i = 0; i < SETTING_UNDER_N; i++) if (k_settings_under[i].row == row) return k_settings_under[i].parent;
    return under_of(row);
}
internal int is_parent(int row) {
    for (int i = 0; i < SETTING_N; i++) if (shown_under(i) == row) return 1;
    return 0;
}
// an entry without a value of its own takes another's: [ai_base]'s on a difficulty's page
internal int inherits(const struct entry *e) { return on_diff_page(e); }

// the member's master on its page: MASTER_DEFAULT, _FILE, _OR, _AND (its text, else its default); *name: the word
internal int master_word(const struct entry *e, char *name, int cap) {
    int mr = under_of(e->row);
    const struct setting_row *m = &k_settings[mr];
    const char *text = m->def_s;
    for (int i = 0; i < g_ne; i++)
        if (g_e[i].page == e->page && g_e[i].row == mr && g_e[i].text[0]) text = g_e[i].text;
    int w = setting_choice(m->choices, text);
    if (w < 0) w = 0;   // a mistake: the DLL keeps the master's default
    setting_choice_name(m->choices, w, name, cap);
    return w;
}

// what a member comes to while its master overrules its own value (as settings.c setting_member), as the list shows it;
// *word the master's; 0: the member's own value counts - file; a combination's factor or int; a combination's bool its
// value decides (default | file: its default off; default & file: its default on)
internal void setting_text(const struct setting_row *r, const uint8_t *at, char *out, int cap);
internal int member_overruled(const struct entry *e, char *out, int cap, char *word, int wcap) {
    int w = master_word(e, word, wcap);
    const struct setting_row *r = row_of(e);
    if (w == MASTER_FILE || (w != MASTER_DEFAULT && (r->kind != SETK_FLAG || r->def == (w == MASTER_AND)))) return 0;
    float f = (float)(r->def / 100.0);
    int d = r->def;
    if (r->kind == SETK_FACTOR) setting_text(r, (const uint8_t *)&f, out, cap);
    else if (r->kind == SETK_INT) setting_text(r, (const uint8_t *)&d, out, cap);
    else lstrcpynA(out, r->def ? "on" : "off", cap);   // default: its default; default | file on, default & file off - its default too
    return 1;
}

internal void key_of(const struct entry *e, char *out, int cap) {
    if (e->slot >= 0) snprintf(out, cap, "%s%d", row_of(e)->key, e->slot);
    else lstrcpynA(out, row_of(e)->key, cap);
}

// what the list calls an entry: its row's title (SETTING_TITLES; a slot's number after it), else its key; an AI
// setting's easy or hard line its difficulty
internal void label_of(const struct entry *e, char *out, int cap) {
    if (on_diff_page(e)) { lstrcpynA(out, k_set_diff[g_page_of[e->page].diff], cap); return; }
    for (int i = 0; i < SETTING_TITLE_N; i++)
        if (k_settings_titles[i].row == e->row) {
            if (e->slot >= 0) snprintf(out, cap, "%s %d", k_settings_titles[i].title, e->slot);
            else lstrcpynA(out, k_settings_titles[i].title, cap);
            return;
        }
    key_of(e, out, cap);
}

// the row's default as the file would write it
internal void default_text(const struct setting_row *r, char *out, int cap) {
    switch (r->kind) {
    case SETK_SHARE: case SETK_FACTOR: snprintf(out, cap, "%d%%", r->def); break;   // both keep whole percents
    case SETK_CHOICE: case SETK_STR: case SETK_STR_P: case SETK_FLAGS: lstrcpynA(out, r->def_s, cap); break;
    case SETK_COLOR: setting_text(r, (const uint8_t *)&r->def, out, cap); break;   // none, #RRGGBB
    case SETK_REAL: snprintf(out, cap, "%g", r->def / 1000.0); break;   // kept in thousandths
    case SETK_INT: case SETK_LIMIT: case SETK_NUM: setting_text(r, (const uint8_t *)&r->def, out, cap); break;   // (a named value by its name)
    default: snprintf(out, cap, "%d", r->def);
    }
}

// text checked as row r's value: 0 a mistake (why: the game uses the default), CHECK_WARN outside the row's range (why:
// the game uses it anyway), else CHECK_OK; but for a mistake what it comes to (shown: 35%, on, rush)
enum { CHECK_MISTAKE, CHECK_OK, CHECK_WARN };
internal int check(const struct setting_row *r, const char *sec, const char *key, const char *text, char *why, char *shown, int cap) {
    static uint8_t val[TEXT_CAP];
    why[0] = shown[0] = 0;
    g_ini_why = why;
    g_ini_told = 0;
    setting_value(r, g_ini_path, sec, key, text, val);
    g_ini_why = NULL;
    if (g_ini_told == 2) return CHECK_MISTAKE;
    if (r->kind == SETK_FLAG) lstrcpynA(shown, *(int *)val ? "on" : "off", cap);
    else if (r->kind == SETK_STR_P) lstrcpynA(shown, (char *)val, cap);
    else setting_text(r, val, shown, cap);
    return g_ini_told == 1 ? CHECK_WARN : CHECK_OK;
}

// what the entry's own text comes to: CHECK_OK (none too), CHECK_WARN or CHECK_MISTAKE; an AI row: the worst of it and
// its difficulties'
internal int entry_level(const struct entry *e);

// the easy AI's own default of the entry's row (an entry of the easy page), NULL none
internal const char *easy_default(const struct entry *e) {
    if (g_page_of[e->page].diff != 0) return NULL;
    for (size_t i = 0; i < sizeof k_settings_easy / sizeof *k_settings_easy; i++)
        if (!lstrcmpA(k_settings_easy[i].key, row_of(e)->key)) return k_settings_easy[i].text;
    return NULL;
}

// what the entry comes to as shown in the list (*grey: not in the file - the default, [ai_base]'s or easy's own); a
// master's member its own value whatever the master's word (member_effect colours it where that doesn't play)
internal void shown_value(const struct entry *e, char *out, int cap, int *grey) {
    char why[MAX_PATH], key[64];
    key_of(e, key, sizeof key);
    *grey = !e->text[0];
    if (e->text[0]) {
        int c = check(row_of(e), sec_of(e), key, e->text, why, out, cap);
        if (c == CHECK_MISTAKE) lstrcpynA(out, e->text, cap);   // as written: the cell's tint marks it, the help panel says why
        return;
    }
    if (on_diff_page(e)) {
        const struct entry *a = &g_e[g_all_of[e->row]];
        char v[TEXT_CAP];
        int g;
        const char *easy = easy_default(e);
        if (!a->text[0] && easy) {   // neither [ai_easy] nor [ai_base]: the easy AI's own (SETTINGS_EASY)
            check(row_of(e), sec_of(e), key, easy, why, v, sizeof v);
            lstrcpynA(out, v, cap);
            return;
        }
        shown_value(a, v, sizeof v, &g);
        lstrcpynA(out, v, cap);
        return;
    }
    char def[TEXT_CAP];
    default_text(row_of(e), def, sizeof def);
    if (!check(row_of(e), sec_of(e), key, def, why, out, cap)) lstrcpynA(out, "(the game's own)", cap);   // a default that leaves it: -1
}

// a master's member whose shown value isn't what the game plays, its master's word overruling it: MEMBER_OVERRULED
// (purple) the value doesn't count - a flag on that plays off, a number that plays its default; MEMBER_FORCED (teal) a
// flag off that plays on. Switching the master changes no value, only these colours: the value stays the file's to set
enum { MEMBER_PLAYS, MEMBER_OVERRULED, MEMBER_FORCED };
internal int member_effect(const struct entry *e) {
    char plays[TEXT_CAP], shown[TEXT_CAP], word[32];
    int grey;
    if (!is_member(e) || !member_overruled(e, plays, sizeof plays, word, sizeof word)) return MEMBER_PLAYS;
    shown_value(e, shown, sizeof shown, &grey);
    if (!strcmp(shown, plays)) return MEMBER_PLAYS;
    return row_of(e)->kind == SETK_FLAG && !strcmp(plays, "on") ? MEMBER_FORCED : MEMBER_OVERRULED;
}

// changed from the default: shown bold (a difficulty's page: any value of its own)
internal int is_changed(const struct entry *e) {
    if (!e->text[0]) return 0;
    if (on_diff_page(e)) return 1;
    char def[TEXT_CAP], a[TEXT_CAP], b[TEXT_CAP], why[MAX_PATH], key[64];
    key_of(e, key, sizeof key);
    default_text(row_of(e), def, sizeof def);
    if (!check(row_of(e), sec_of(e), key, e->text, why, a, sizeof a)) return 1;
    check(row_of(e), sec_of(e), key, def, why, b, sizeof b);
    return strcmp(a, b) != 0;
}

internal int unsaved(void) {
    for (int i = 0; i < g_ne; i++) if (g_e[i].has != g_e[i].had || strcmp(g_e[i].text, g_e[i].was)) return 1;
    return g_remove_unknown && g_nunk;
}
internal void update_title(void) { SetWindowTextA(g_wnd, unsaved() ? TITLE " *" : TITLE); }

// THE FILE
internal void read_file(void) {
    g_ne = 0;
    memset(g_diff_of, 0xFF, sizeof g_diff_of);   // -1: no section (medium plays [ai_base])
    for (int p = 0; p < g_npages; p++)
        for (int i = 0; i < SETTING_N; i++) {
            const struct setting_row *r = &k_settings[i];
            if (g_page_of[p].diff >= 0 ? !r->ai : lstrcmpA(r->sec, g_page_of[p].sec)) continue;
            for (int s = r->kind == SETK_STR_P ? 1 : -1; s <= (r->kind == SETK_STR_P ? PLAYERS_MAX : -1); s++) {
                if (g_ne == ENTRY_CAP) continue;   // only if a page took rows ENTRY_CAP doesn't count: those keys left out
                struct entry *e = &g_e[g_ne++];
                e->page = p; e->row = i; e->slot = s;
                char key[64];
                key_of(e, key, sizeof key);
                e->has = e->had = ini_raw(g_page_of[p].sec, key, g_ini_path, e->text, sizeof e->text);
                if (!e->has) e->text[0] = 0;
                lstrcpyA(e->was, e->text);
                if (page_kind(p) == SECK_ALL) g_all_of[i] = g_ne - 1;
                if (page_kind(p) == SECK_DIFF) g_diff_of[i][g_page_of[p].diff] = g_ne - 1;
            }
        }
    g_nunk = 0;
    g_unknown[0] = 0;
    g_remove_unknown = 0;
    for (int p = 0; p < g_npages; p++) {
        if (g_page_of[p].section < 0) continue;
        const char *sec = g_page_of[p].sec;
        static char keys[16384];
        DWORD n = GetPrivateProfileStringA(sec, NULL, "", keys, sizeof keys, g_ini_path);
        for (const char *k = keys; k < keys + n && *k; k += strlen(k) + 1) {
            if (setting_known(sec, k) || g_nunk >= 64) continue;
            lstrcpynA(g_unk[g_nunk].sec, sec, sizeof g_unk[0].sec);
            lstrcpynA(g_unk[g_nunk].key, k, sizeof g_unk[0].key);
            size_t o = strlen(g_unknown);
            snprintf(g_unknown + o, sizeof g_unknown - o, "%s[%s] %s", g_nunk ? ", " : "", sec, k);
            g_nunk++;
        }
    }
    static char names[4096];   // and the sections that are none (an old [medium]: the medium AI plays [ai_base]), whole
    DWORD n = GetPrivateProfileSectionNamesA(names, sizeof names, g_ini_path);
    for (const char *sec = names; sec < names + n && *sec && g_nunk < 64; sec += strlen(sec) + 1) {
        if (setting_section_known(sec)) continue;
        lstrcpynA(g_unk[g_nunk].sec, sec, sizeof g_unk[0].sec);
        g_unk[g_nunk].key[0] = 0;
        size_t o = strlen(g_unknown);
        snprintf(g_unknown + o, sizeof g_unknown - o, "%s[%s] (the whole section)", g_nunk ? ", " : "", sec);
        g_nunk++;
    }
}

internal int save_file(void) {
    int bad = 0;
    for (int i = 0; i < g_ne; i++) {
        struct entry *e = &g_e[i];
        int plain = e->text[0] && !on_diff_page(e) && !is_changed(e);   // the default written: left out, so that a new default counts
        if (!plain && e->has == e->had && !strcmp(e->text, e->was)) continue;
        char key[64];
        key_of(e, key, sizeof key);
        if (!WritePrivateProfileStringA(sec_of(e), key, e->text[0] && !plain ? e->text : NULL, g_ini_path)) bad++;
    }
    for (int i = 0; g_remove_unknown && i < g_nunk; i++)
        if (!WritePrivateProfileStringA(g_unk[i].sec, g_unk[i].key[0] ? g_unk[i].key : NULL, NULL, g_ini_path)) bad++;   // a section: all of it
    WritePrivateProfileStringA(NULL, NULL, NULL, g_ini_path);   // flushed
    if (bad) {
        char msg[MAX_PATH + 96];
        snprintf(msg, sizeof msg, "%d setting(s) could not be written to\n%s\n(is the file read-only?)", bad, g_ini_path);
        MessageBoxA(g_wnd, msg, TITLE, MB_OK | MB_ICONERROR);
        return 0;
    }
    return 1;
}

// a line that sets a key, or shows one commented out (;key=...): its key's length, 0 none
internal int key_line(const char *l) {
    if (*l == ';') l++;
    int n = 0;
    while (isalnum((uint8_t)l[n]) || l[n] == '_') n++;
    return n && l[n] == '=' ? n : 0;
}

// THE HELP: the comment lines above key in section sec of the shipped file - above the key's line (key= or the example
// ;key=; slots: key0 .. key15), past the keys right above it that share the comment (ai_debug_chat=, ai_debug_chat_seconds=)
internal void help_of(const char *sec, const char *key, int slots, char *out, int cap) {
    out[0] = 0;
    if (!g_shipped) return;
    static const char *lines[4096];
    int n = 0, in = 0, at = -1;
    size_t kl = strlen(key), sl = strlen(sec);
    for (const char *s = g_shipped; *s && n < 4096; ) {
        const char *l = lines[n] = s;
        const char *e = strchr(s, '\n');
        s = e ? e + 1 : s + strlen(s);
        if (l[0] == '[') in = !_strnicmp(l + 1, sec, sl) && l[1 + sl] == ']';
        else if (in && at < 0 && key_line(l)) {
            const char *k = l[0] == ';' ? l + 1 : l;
            size_t d = kl;
            while (slots && isdigit((uint8_t)k[d])) d++;
            if (!_strnicmp(k, key, kl) && k[d] == '=' && (!slots || d > kl)) at = n;
        }
        n++;
    }
    if (at < 0) return;
    int first = at, top;
    while (first > 0 && key_line(lines[first - 1])) first--;   // the keys right above that share the comment
    for (top = first; top > 0; top--) {
        const char *l = lines[top - 1];
        if (l[0] != ';' || l[1] == '-' || l[1] == '=' || key_line(l)) break;   // a banner, a key, not a comment
    }
    // the lines joined into paragraphs that wrap to the panel's width (the file wraps them for its own); a line of its
    // own for a row of a choice's table ("   classic     = the original game ..." - its deeper lines joined to it)
    // and for the first line after a table
    size_t o = 0;
    int in_table = 0;
    for (int i = top; i < first && o < (size_t)cap - 1; i++) {
        const char *l = lines[i] + 1;
        int indent = 0;
        while (l[indent] == ' ') indent++;
        const char *t = l + indent;
        int len = (int)strcspn(t, "\r\n"), name = 0;
        if (!len) continue;
        while (name < len && t[name] != ' ') {   // a name of words joined by " | " or " & ": default | file
            name++;
            if (name + 2 < len && t[name] == ' ' && (t[name + 1] == '|' || t[name + 1] == '&') && t[name + 2] == ' ') name += 3;
        }
        int eq = name;
        while (eq < len && t[eq] == ' ') eq++;
        int row = indent >= 2 && eq < len && t[eq] == '=';
        if (o) o += snprintf(out + o, cap - o, row || (in_table && indent < 2) ? "\r\n" : " ");
        if (row) o += snprintf(out + o, cap - o, "- %.*s %.*s", name, t, len - eq, t + eq);
        else o += snprintf(out + o, cap - o, "%.*s", len, t);
        in_table = indent >= 2;
    }
    if (o >= (size_t)cap) o = cap - 1;   // cut short (snprintf counts what didn't fit)
    out[o] = 0;
    // a sentence a line: the file's comments run them on (". " in the middle of a line), a wall of text in the panel;
    // not after an abbreviation with a dot inside it (e.g. 35, i.e. the)
    for (char *d = strstr(out, ". "); d; d = strstr(d, ". ")) {
        if (d - out >= 2 && d[-2] == '.') { d += 2; continue; }
        size_t rest = strlen(d + 2);
        if ((size_t)(d - out) + 4 + rest >= (size_t)cap) break;
        memmove(d + 3, d + 2, rest + 1);
        d[1] = '\r';
        d[2] = '\n';
        d += 3;
    }
    if (!out[0]) lstrcpynA(out, "(no description in config/ageofai.ini)", cap);
}

// THE GAME PAGE: the exe next to the program (Empire Earth.exe, else The Art of Conquest's EE-AOC.exe) - which build
// (by builds.h's hash of its code, as the DLL tells it), and its 4 GB flag (Large Address Aware, bit 0x20 of the PE
// header's characteristics): Windows gives a 32-bit program 2 GB of memory unless its exe says it can use more, and
// reads that from the file when the program starts - no DLL can set it later, so this is the one change to the exe the
// mod asks for (everything else it patches in memory while the game runs). Set only on a build the mod knows, the game
// closed, the exe copied first to <exe>.original (kept: Restore puts it back); the header's checksum made anew. The
// code hash leaves the header out, so the mod knows the build afterwards as before.
internal char g_exe[MAX_PATH], g_exe_backup[MAX_PATH + 16];
internal const char *g_exe_name;

internal void game_dir(char *dir) {   // this program's folder (the game's), with its '\'
    GetModuleFileNameA(NULL, dir, MAX_PATH);
    char *s = strrchr(dir, '\\');
    if (s) s[1] = 0; else dir[0] = 0;
}
internal void exe_find(void) {
    static const char *const names[2] = { "Empire Earth.exe", "EE-AOC.exe" };
    char dir[MAX_PATH];
    GetModuleFileNameA(NULL, dir, sizeof dir);   // the game folder (ageofai.ini is in its ageofai\)
    char *s = strrchr(dir, '\\');
    if (s) s[1] = 0; else dir[0] = 0;
    g_exe_name = NULL;
    for (int i = 0; i < 2 && !g_exe_name; i++) {
        snprintf(g_exe, sizeof g_exe, "%s%s", dir, names[i]);
        if (GetFileAttributesA(g_exe) != INVALID_FILE_ATTRIBUTES) g_exe_name = names[i];
    }
    snprintf(g_exe_backup, sizeof g_exe_backup, "%s.original", g_exe);
}

// the 4 GB flag of the exe at path: 1 set, 0 not, -1 not a readable PE file
internal int exe_laa(const char *path) {
    uint8_t b[4096];
    DWORD got = 0;
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return -1;
    ReadFile(f, b, sizeof b, &got, NULL);
    CloseHandle(f);
    uint32_t o = got >= 0x40 ? *(uint32_t *)(b + 0x3C) : 0;
    if (!o || o > got - sizeof(IMAGE_NT_HEADERS32) || *(uint32_t *)(b + o) != IMAGE_NT_SIGNATURE) return -1;
    return (((IMAGE_NT_HEADERS32 *)(b + o))->FileHeader.Characteristics & IMAGE_FILE_LARGE_ADDRESS_AWARE) != 0;
}

internal uint32_t exe_build_hash(const char *path) {   // builds.h's hash of the file, 0: not a readable PE file
    uint32_t size = 0;
    uint8_t *b = exe_file_read(path, &size);
    uint32_t h = exe_hash(b, size);
    free(b);
    return h;
}

internal int exe_build_of(uint32_t hash) {   // its index in k_exe_builds, -1 none
    for (int i = 0; i < EXE_BUILDS; i++) if (k_exe_builds[i].hash == hash) return i;
    return -1;
}

internal void game_show(void) {
    char t[4096];
    exe_find();
    if (!g_exe_name) {
        snprintf(t, sizeof t, "No Empire Earth.exe (or EE-AOC.exe) next to this program (%s).\r\n\r\n"
                 "ageofai_config.exe belongs in the game folder, next to the game.", g_ini_path);
        SetWindowTextA(g_game_text, t);
        EnableWindow(g_game_apply, FALSE);
        EnableWindow(g_game_restore, FALSE);
        return;
    }
    uint32_t hash = exe_build_hash(g_exe);
    g_exe_build = exe_build_of(hash);
    int laa = exe_laa(g_exe), backup = GetFileAttributesA(g_exe_backup) != INVALID_FILE_ATTRIBUTES;
    const char *build = g_exe_build < 0 ? NULL : g_exe_build == 0
                        ? "the 2017 update (1.04: GOG, Steam, empireearth.eu) - the one the mod is made for"
                        : g_exe_build == 2 ? "NeoEE's - the 2017 update's code in another layout; the mod plays it"
                        : k_exe_builds[g_exe_build].col == 1 ? "The Art of Conquest - the mod plays it in test runs only, so far"
                        : k_exe_builds[g_exe_build].what;
    char ver[160];
    if (build) lstrcpynA(ver, build, sizeof ver);
    else snprintf(ver, sizeof ver, "a file the mod doesn't know (code hash %08X): it plays when its code is 1.04's (the log's # spec: line); this page leaves it alone", (unsigned)hash);
    snprintf(t, sizeof t,
             "%s\r\n%s\r\n\r\n"
             "Version:  %s\r\n\r\n"
             "Memory:   %s\r\n"
             "          A 32-bit game gets 2 GB of memory unless its exe says it can use more; with this flag\r\n"
             "          (Large Address Aware) 64-bit Windows gives it 4 GB. Big armies, big maps and the mod's higher\r\n"
             "          draw limits need it - without it a long game can run out of memory and crash. Windows reads\r\n"
             "          the flag from the file when the game starts, so the mod can't set it while running: setting\r\n"
             "          it changes one bit in the exe's header (and the header's checksum); the game's code stays as\r\n"
             "          it is, and the mod still knows the build.\r\n\r\n"
             "Backup:   %s\r\n",
             g_exe_name, g_exe, ver,
             laa < 0 ? "the file can't be read" : laa ? "4 GB - the flag is set" : "2 GB - the flag is not set",
             backup ? "the exe as it was before this page changed it is kept as " : "none (made before a change)");
    if (backup) {
        size_t o = strlen(t) - 2;
        snprintf(t + o, sizeof t - o, "%s - Restore puts it back\r\n", strrchr(g_exe_backup, '\\') + 1);
    }
    char dir[MAX_PATH], lle[MAX_PATH + 32];
    game_dir(dir);
    snprintf(lle, sizeof lle, "%s" LLE_FILE, dir);
    int st = lle_state(lle);
    size_t o = strlen(t);
    snprintf(t + o, sizeof t - o,
             "\r\nSettings: %s\r\n"
             "          The game keeps its own settings (resolution, sound, keys ...) in the registry and reads them\r\n"
             "          before the mod is loaded. In a file instead - ageofai\\eesettings.ini, beside ageofai.ini: they\r\n"
             "          go with the folder, every copy of the game has its own - the mod must be loaded first: this\r\n"
             "          adds ageofai.dll to the imports of Low-Level Engine.dll (a copy of it kept as\r\n"
             "          Low-Level Engine.dll.original; the engine's code stays as it is). The first start copies the\r\n"
             "          registry's settings into the file. With it the game needs ageofai.dll - remove the mod with\r\n"
             "          the button (back to the registry) or the game's \"verify files\", not by deleting the DLL.\r\n",
             st < 0 ? "Low-Level Engine.dll isn't there or can't be read"
                    : st ? "in ageofai\\eesettings.ini - ageofai.dll is loaded with the engine"
                         : "in the registry (the game's own way)");
    // the picture: a wrapper's ddraw.dll in the folder is no longer what draws (render.c THE GAME FOLDER'S ddraw.dll
    // KEPT OUT) - said here, as a player who set one up would expect it to
    char dd[MAX_PATH + 16];
    snprintf(dd, sizeof dd, "%sddraw.dll", dir);
    int wrapper = GetFileAttributesA(dd) != INVALID_FILE_ATTRIBUTES;
    o = strlen(t);
    snprintf(t + o, sizeof t - o,
             "\r\nPicture:  %s\r\n"
             "          In windowed and borderless mode the mod draws the picture itself on Direct3D 11 (Display:\r\n"
             "          renderer = own, the default) - its shadows, water and smooth units need it. Fullscreen\r\n"
             "          (display_mode = native) always draws through the game's DirectDraw.\r\n",
             wrapper ? "a ddraw.dll is in the game folder (a DirectDraw wrapper: GOG and NeoEE ship dgVoodoo).\r\n"
                       "          With renderer = own it is not loaded - nothing to remove; renderer = wrapper draws with it."
                     : "no ddraw.dll in the game folder - the mod's own renderer draws.");
    SetWindowTextA(g_game_text, t);
    EnableWindow(g_game_apply, laa == 0 && g_exe_build >= 0);
    EnableWindow(g_game_restore, backup);
    SetWindowTextA(g_game_settings, st > 0 ? "Settings back to the registry" : "Settings in a file");
    EnableWindow(g_game_settings, st >= 0 && g_exe_build >= 0);
}

// the settings in eesettings.ini, or back in the registry (the Game page's button)
internal void game_message(const char *what, UINT icon);
internal void game_settings(void) {
    char dir[MAX_PATH], lle[MAX_PATH + 32];
    game_dir(dir);
    snprintf(lle, sizeof lle, "%s" LLE_FILE, dir);
    int on = lle_state(lle) > 0;
    const char *why = on ? lle_unpatch(dir) : lle_patch(dir);
    if (why) game_message(why, MB_ICONWARNING);
    else if (on) game_message("Done: the game keeps its settings in the registry again from its next start (the values it had "
                              "there before - ageofai\\eesettings.ini stays, unused).", MB_ICONINFORMATION);
    else game_message(old_dinput_remove(dir)
                      ? "Done: the game keeps its settings in ageofai\\eesettings.ini from its next start. The mod's old "
                        "dinput.dll did that before - it is removed, the import does it now."
                      : "Done: the game keeps its settings in ageofai\\eesettings.ini from its next start (the first one copies "
                        "the registry's settings into it).", MB_ICONINFORMATION);
    game_show();
}

internal void game_message(const char *what, UINT icon) { MessageBoxA(g_wnd, what, TITLE, MB_OK | icon); }

// the 4 GB flag set: the exe copied first, the file opened alone (the game closed), the bit and the checksum written
internal void game_apply(void) {
    uint32_t hash = exe_build_hash(g_exe);
    if (exe_build_of(hash) < 0) return;
    // the file alone (the game closed) and writable - checked first, then the backup made (CopyFile opens it itself),
    // then opened alone again for the change
    HANDLE f = CreateFileA(g_exe, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    else {
        game_message(GetLastError() == ERROR_SHARING_VIOLATION ? "The game is running - close Empire Earth first."
                     : "The exe can't be written (a folder that needs administrator rights?).", MB_ICONWARNING);
        return;
    }
    // the backup made afresh from an exe without the flag (the button's condition, checked again: a flagged exe isn't
    // the original) - one kept from before may be of an exe replaced since, and game_restore would put that back
    if (exe_laa(g_exe) != 0) { game_show(); return; }
    if (!CopyFileA(g_exe, g_exe_backup, FALSE)) {
        game_message("The backup of the exe couldn't be made - nothing changed.", MB_ICONERROR);
        return;
    }
    f = CreateFileA(g_exe, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    DWORD size = f != INVALID_HANDLE_VALUE ? GetFileSize(f, NULL) : 0, got = 0;
    uint8_t *b = size != INVALID_FILE_SIZE && size > 0x1000 && size < (64u << 20) ? malloc(size) : NULL;
    int ok = b && ReadFile(f, b, size, &got, NULL) && got == size;
    if (!ok) {
        if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
        free(b);
        game_message("The exe couldn't be read - nothing changed.", MB_ICONERROR);
        return;
    }
    DWORD header_sum, sum;
    IMAGE_NT_HEADERS32 *nt = (IMAGE_NT_HEADERS32 *)(b + *(uint32_t *)(b + 0x3C));
    nt->FileHeader.Characteristics |= IMAGE_FILE_LARGE_ADDRESS_AWARE;
    if (CheckSumMappedFile(b, size, &header_sum, &sum)) nt->OptionalHeader.CheckSum = sum;
    DWORD put = 0;
    ok = SetFilePointer(f, 0, NULL, FILE_BEGIN) == 0 && WriteFile(f, b, size, &put, NULL) && put == size;
    CloseHandle(f);
    free(b);
    if (!ok || exe_laa(g_exe) != 1 || exe_build_hash(g_exe) != hash) {
        char msg[MAX_PATH * 2 + 160];
        if (CopyFileA(g_exe_backup, g_exe, FALSE)) snprintf(msg, sizeof msg, "Writing the exe failed - the backup was put back.");
        else snprintf(msg, sizeof msg, "Writing the exe failed, and so did putting the backup back: copy\r\n%s\r\nover\r\n%s\r\n"
                      "by hand, or use the game's \"verify files\" (Steam, GOG).", g_exe_backup, g_exe);
        game_message(msg, MB_ICONERROR);
    } else game_message("Done: the game gets 4 GB of memory from its next start.", MB_ICONINFORMATION);
    game_show();
}

internal void game_restore(void) {
    char q[MAX_PATH * 2 + 96];
    snprintf(q, sizeof q, "Put the original exe back?\r\n\r\n%s\r\nreplaces\r\n%s", g_exe_backup, g_exe);
    if (MessageBoxA(g_wnd, q, TITLE, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    if (!CopyFileA(g_exe_backup, g_exe, FALSE)) {
        game_message(GetLastError() == ERROR_SHARING_VIOLATION ? "The game is running - close Empire Earth first."
                     : "The exe can't be written - nothing changed.", MB_ICONWARNING);
        return;
    }
    DeleteFileA(g_exe_backup);
    game_show();
}

// THE TREE: the sections (by their order; the difficulties' own are no sections here but part of the AI's value), in
// them the groups (rows.h SETTING_GROUPS), in those the settings, under a master its children - each a line of the
// list, a node that opens with its triangle. A line's lParam: an entry (>= 0), a section's page (-1 - page) or a group
// (-1000 - group).
enum { NODE_SECTION, NODE_GROUP, NODE_ENTRY };
#define COLS 3   // the columns: setting, value (an AI row: [ai_base]'s, then where easy or hard plays another), default
internal int g_group_of[SETTING_N];   // a row's group, -1 none
internal int g_sec_open[SETTING_SECTION_N + 1], g_grp_open[SETTING_GROUP_N + 1];
internal struct { int kind, id, level; } g_vis[2048];   // the lines shown, as in the list
internal int g_nvis, g_node = -1, g_game_mode;   // g_node: the selected line's lParam

internal LPARAM node_param(int kind, int id) { return kind == NODE_ENTRY ? id : kind == NODE_SECTION ? -1 - id : -1000 - id; }
internal int node_kind(LPARAM p) { return p >= 0 ? NODE_ENTRY : p > -1000 ? NODE_SECTION : NODE_GROUP; }
internal int node_id(LPARAM p) { return p >= 0 ? (int)p : p > -1000 ? (int)(-1 - p) : (int)(-1000 - p); }
internal int is_section_page(int p) { return g_page_of[p].section >= 0 && page_kind(p) != SECK_DIFF; }

// a row of one build only (rows.h SETTING_TARGET) next to the other build's exe: greyed out, the status says so; its
// build's name ("aoc", "ee"), NULL where it counts (no target, or no exe found: nothing to tell)
internal void exe_find(void);
internal const char *g_exe_name;
internal const char *other_build(int row) {
    static int found;
    if (!found) { exe_find(); found = 1; }
    if (!g_exe_name) return NULL;
    const char *here = lstrcmpiA(g_exe_name, "EE-AOC.exe") ? "ee" : "aoc";
    for (int i = 0; i < SETTING_TARGET_N; i++)
        if (k_settings_target[i].row == row && lstrcmpA(k_settings_target[i].build, here)) return k_settings_target[i].build;
    return NULL;
}

// a row vanilla_compatible sets to the game's own (rows.h SETTING_VANILLA) while that is ticked: its value there, else
// NULL - greyed out as the other build's are, the status says so
internal int flag_on(const struct entry *e);
internal const char *vanilla_over(int row) {
    int on = 0;
    for (int i = 0; i < g_ne && !on; i++) if (g_e[i].row == SETTING_vanilla_compatible) on = flag_on(&g_e[i]);
    for (int i = 0; on && i < SETTING_VANILLA_N; i++) if (k_settings_vanilla[i].row == row) return k_settings_vanilla[i].value;
    return NULL;
}

// a row of the old AI (rows.h SETTING_OLD_AI): 0 another row; 1 the old AI plays somewhere - with aoai_enabled=0
// everywhere, else in scenarios (game_ai_scenarios=1): the status says only it reads the key; 2 it plays nowhere - greyed
// out as the other build's are ([ai_base]'s values: the difficulties' sections are not looked at)
internal int old_ai_of(int row) {
    int old = 0;
    for (int i = 0; i < SETTING_OLD_AI_N && !old; i++) old = k_settings_old_ai[i] == row;
    if (!old) return 0;
    return flag_on(&g_e[g_all_of[SETTING_aoai_enabled]]) && !flag_on(&g_e[g_all_of[SETTING_game_ai_scenarios]]) ? 2 : 1;
}

internal int also_on(int row, int p) {   // row is listed on page p too (SETTING_ALSO)
    for (int i = 0; i < SETTING_ALSO_N; i++) if (k_settings_also[i].row == row && !lstrcmpA(k_settings_also[i].sec, g_page_of[p].sec)) return 1;
    return 0;
}

// ADVANCED: the rows marked [advanced] (rows.h SETTING_ADVANCED: a feature's numbers, technical fixes, diagnostics,
// experiments) are listed only with the Advanced box beside the search ticked - or while the file sets one away from
// its default (an AI row: any difficulty of it), so that nothing the file changes is out of sight
internal int g_show_advanced;
internal int is_advanced(int row) {
    for (int i = 0; i < SETTING_ADVANCED_N; i++) if (k_settings_advanced[i] == row) return 1;
    return 0;
}

// ROOT: the rows of a [root] group (rows.h SETTING_ROOT: [general]'s The mod, the mod's basic switches) are the tree's
// first lines, before the sections, without their group's line - in the file they stay in their section
internal int is_root(int row) {
    for (int i = 0; i < SETTING_ROOT_N; i++) if (k_settings_root[i] == row) return 1;
    return 0;
}

internal void make_groups(void) {   // each row in its group (its class's keys), else none: in its section itself
    for (int i = 0; i < SETTING_N; i++) g_group_of[i] = -1;
    for (int g = 0; g < SETTING_GROUP_N; g++)
        for (int i = k_setting_groups[g].first; i <= k_setting_groups[g].last; i++) g_group_of[i] = g;
}

internal const struct entry *diff_entry(const struct entry *e, int d) {   // an AI row's difficulty d (easy, hard), NULL none
    return row_of(e)->ai && page_kind(e->page) == SECK_ALL && g_diff_of[e->row][d] >= 0 ? &g_e[g_diff_of[e->row][d]] : NULL;
}
internal int entry_level(const struct entry *e) {
    char why[MAX_PATH], shown[TEXT_CAP], key[64];
    int worst = CHECK_OK;
    for (int d = -1; d < 3; d++) {
        const struct entry *x = d < 0 ? e : diff_entry(e, d);
        if (!x || !x->text[0]) continue;
        key_of(x, key, sizeof key);
        int c = check(row_of(x), sec_of(x), key, x->text, why, shown, sizeof shown);
        if (c == CHECK_MISTAKE) return CHECK_MISTAKE;
        if (c == CHECK_WARN) worst = CHECK_WARN;
    }
    return worst;
}
internal int game_of(int row) {   // its k_settings_game (rows.h SETTING_GAME: sets one of the game's own values), -1 none
    for (int i = 0; i < SETTING_GAME_N; i++) if (k_settings_game[i].row == row) return i;
    return -1;
}
// the value the entry comes to (its text, else the default; a share in percent) leaves the game's own (rows.h
// SETTING_GAME's keep)
internal int game_keeps(const struct entry *e, int game) {
    static uint8_t val[TEXT_CAP];
    char why[MAX_PATH], key[64];
    const struct setting_row *r = row_of(e);
    setting_default(r, val);
    if (e->text[0]) {   // a mistake leaves the default in val
        key_of(e, key, sizeof key);
        g_ini_why = why;
        setting_value(r, g_ini_path, sec_of(e), key, e->text, val);
        g_ini_why = NULL;
    }
    double x = r->kind == SETK_SHARE ? *(float *)val * 100.0 : r->kind == SETK_REAL ? *(float *)val : (double)*(int *)val;
    return x <= k_settings_game[game].keep;
}
internal int diff_set(const struct entry *e) {   // an AI row whose easy or hard has a value of its own in the file
    for (int d = 0; d < 3; d++) if (diff_entry(e, d) && diff_entry(e, d)->text[0]) return 1;
    return 0;
}

// an entry's looks in the list (draw_cell), worked out with its line's text: a paint - each line's cells again on
// every resize and scroll - only reads them
internal struct { uint8_t bold, grey, game, own, level, other, on, reset, member; } g_look[sizeof g_e / sizeof *g_e];
internal int g_box_pad, g_def_pad;   // the spaces a flag's value starts with (room for its check box: draw_cell's post
                                     // paint), and every default (room for the selected line's "<" button)
internal int g_color_pad;            // a colour's value (its button: the list's own text not beside it)
internal int is_color(const struct entry *e);
internal int color_field_left(const RECT *cell);

internal int is_flag(const struct entry *e) { return row_of(e)->kind == SETK_FLAG; }

// a flag as its box shows it: what the game plays - a mistake the default, an easy or hard line without a value
// [ai_base]'s (or easy's own); a member its own value (member_effect: its colour says when the master's word overrules it)
internal int flag_on(const struct entry *e) {
    char why[MAX_PATH], shown[TEXT_CAP], key[64];
    key_of(e, key, sizeof key);
    if (e->text[0] && check(row_of(e), sec_of(e), key, e->text, why, shown, sizeof shown) != CHECK_MISTAKE) return !strcmp(shown, "on");
    if (on_diff_page(e)) {
        const char *easy = easy_default(e);
        if (!g_e[g_all_of[e->row]].text[0] && easy) { check(row_of(e), sec_of(e), key, easy, why, shown, sizeof shown); return !strcmp(shown, "on"); }
        return flag_on(&g_e[g_all_of[e->row]]);
    }
    return row_of(e)->def != 0;
}

internal void fill_item(int item, LPARAM p) {
    char v[TEXT_CAP] = "", def[TEXT_CAP] = "", why[MAX_PATH], key[64];
    for (int c = 1; c < COLS; c++) ListView_SetItemText(g_list, item, c, "");
    if (node_kind(p) != NODE_ENTRY) return;
    const struct entry *e = &g_e[p];
    g_look[p].bold = is_changed(e) || diff_set(e);
    g_look[p].grey = !g_look[p].bold;   // whether the file has the key is the file's business: the value is the default
    g_look[p].game = game_of(e->row) >= 0;   // the key sets one of the game's values directly
    g_look[p].own = g_look[p].game && game_keeps(e, game_of(e->row)) && entry_level(e) != CHECK_MISTAKE;
    g_look[p].level = (uint8_t)entry_level(e);
    g_look[p].other = other_build(e->row) != NULL || vanilla_over(e->row) || old_ai_of(e->row) == 2;   // the other build's, vanilla_compatible's, the old AI's where it never plays: key and value grey
    g_look[p].on = is_flag(e) && flag_on(e);
    g_look[p].member = (uint8_t)member_effect(e);
    g_look[p].reset = e->text[0] && (on_diff_page(e) || is_changed(e));   // the Default button: something to put back
    int grey;
    key_of(e, key, sizeof key);
    shown_value(e, v, sizeof v, &grey);
    {
        char d[TEXT_CAP];
        default_text(row_of(e), d, sizeof d);
        if (!check(row_of(e), sec_of(e), key, d, why, def, sizeof def)) lstrcpyA(def, "(the game's own)");
    }
    char base[TEXT_CAP];   // the difficulties that play another value than [ai_base]: 40% (easy: 30%, hard: 55%)
    lstrcpyA(base, v);
    int game = game_of(e->row);
    if (game >= 0) {   // and the game's own; a value that leaves the field alone is the game's
        const struct entry dflt = { .page = e->page, .row = e->row, .slot = e->slot };
        if (game_keeps(&dflt, game)) snprintf(def, sizeof def, "the game's (%s)", k_settings_game[game].game);
        else if (strlen(def) + strlen(k_settings_game[game].game) + 12 < sizeof def) {
            lstrcatA(def, "  (game: ");
            lstrcatA(def, k_settings_game[game].game);
            lstrcatA(def, ")");
        }
        if (game_keeps(e, game) && (!e->text[0] || entry_level(e) != CHECK_MISTAKE)) snprintf(v, sizeof v, "the game's (%s)", k_settings_game[game].game);
    }
    size_t o = strlen(v);
    int n = 0;
    for (int d = 0; d < 3; d++) {
        const struct entry *de = diff_entry(e, d);
        char dv[TEXT_CAP];
        if (!de) continue;
        shown_value(de, dv, sizeof dv, &grey);
        if (!strcmp(dv, base) || o + 8 >= sizeof v) continue;
        o += (size_t)snprintf(v + o, sizeof v - o, "%s%s: %s", n++ ? ", " : " (", k_set_diff[d], dv);
        if (o >= sizeof v) o = sizeof v - 1;
    }
    if (n && o + 1 < sizeof v) lstrcpyA(v + o, ")");
    if (on_diff_page(e)) {   // what an easy or hard line without a value plays
        const char *easy = easy_default(e);
        if (easy && !g_e[g_all_of[e->row]].text[0]) { check(row_of(e), sec_of(e), key, easy, why, def, sizeof def); lstrcpyA(def + strlen(def), "  (the easy AI's own)"); }
        else lstrcpyA(def, "as [ai_base]");
    }
    if (is_flag(e) || is_color(e)) {   // room for the box, the colour's button (the list's text from under the field on)
        char t[TEXT_CAP];
        snprintf(t, sizeof t, "%*s%s", is_flag(e) ? g_box_pad : g_color_pad, "", v);
        lstrcpyA(v, t);
    }
    {   // room for the "<" button
        char t[TEXT_CAP];
        snprintf(t, sizeof t, "%*s%s", g_def_pad, "", def);
        lstrcpyA(def, t);
    }
    ListView_SetItemText(g_list, item, 1, v);
    ListView_SetItemText(g_list, item, COLS - 1, def);
}

internal void refill_items(void) {   // every line's values again (a value shows in others: [ai_base] in its difficulties, a master in its children)
    int n = (int)SendMessageA(g_list, LVM_GETITEMCOUNT, 0, 0);
    for (int i = 0; i < n; i++) {
        LVITEMA it = { 0 };
        it.mask = LVIF_PARAM;
        it.iItem = i;
        SendMessageA(g_list, LVM_GETITEMA, 0, (LPARAM)&it);
        fill_item(i, it.lParam);
    }
    InvalidateRect(g_list, NULL, FALSE);
}

internal int matches(const struct entry *e, const char *filter) {
    if (!filter[0]) return 1;
    char key[64], label[96], help[4096], low[4096];
    key_of(e, key, sizeof key);
    label_of(e, label, sizeof label);
    help_of(sec_of(e), row_of(e)->key, row_of(e)->kind == SETK_STR_P, help, sizeof help);
    snprintf(low, sizeof low, "%s %s %s", key, label, help);
    CharLowerA(low);
    return strstr(low, filter) != NULL;
}

internal int item_of(LPARAM p) {
    LVFINDINFOA f = { 0 };
    f.flags = LVFI_PARAM;
    f.lParam = p;
    return (int)SendMessageA(g_list, LVM_FINDITEMA, (WPARAM)-1, (LPARAM)&f);
}

internal void show_editors(void);
internal void layout(void);
internal void repaint(void);

internal void add_line(int kind, int id, int level) {
    if (g_nvis < (int)(sizeof g_vis / sizeof *g_vis)) { g_vis[g_nvis].kind = kind; g_vis[g_nvis].id = id; g_vis[g_nvis].level = level; g_nvis++; }
}

internal int has_diffs(const struct entry *e) {   // an AI setting with easy and hard lines
    for (int d = 0; d < 3; d++) if (diff_entry(e, d)) return 1;
    return 0;
}

// an entry's line, and an opened AI setting's easy and hard lines under it (a search leaves them closed)
internal void add_entry(int i, int level) {
    add_line(NODE_ENTRY, i, level);
    if (!has_diffs(&g_e[i]) || !g_open[g_e[i].row]) return;
    for (int d = 0; d < 3; d++) if (diff_entry(&g_e[i], d)) add_line(NODE_ENTRY, g_diff_of[g_e[i].row][d], level + 1);
}

// the lines: a closed node's lines left out; with a search, every setting it finds and the nodes above them (open).
// keep: the line selected again; stay: the list scrolled as it was (a node opened or closed), else from its start
internal int advanced_listed(const struct entry *e) {   // not left out as advanced
    return g_show_advanced || !is_advanced(e->row) || is_changed(e) || diff_set(e);
}
internal void fill_list(LPARAM keep, int stay) {
    char filter[64];
    static uint8_t found[ENTRY_CAP];
    GetWindowTextA(g_filter, filter, sizeof filter);
    CharLowerA(filter);
    for (int i = 0; i < g_ne; i++)
        found[i] = is_section_page(g_e[i].page) && advanced_listed(&g_e[i]) && matches(&g_e[i], filter);
    g_nvis = 0;
    for (int i = 0; i < g_ne; i++)   // the [root] rows first, at the tree's top
        if (found[i] && is_root(g_e[i].row)) { add_entry(i, 0); found[i] = 2; }
    for (int p = 0; p < g_npages; p++) {
        if (!is_section_page(p)) continue;
        int any = 0;
        for (int i = 0; i < g_ne; i++) if (found[i] == 1 && (g_e[i].page == p || also_on(g_e[i].row, p))) any = 1;
        if (!any) continue;
        add_line(NODE_SECTION, p, 0);
        if (!filter[0] && !g_sec_open[p]) continue;
        int group = -1;
        for (int i = 0; i < g_ne; i++) {
            if (g_e[i].page != p || found[i] != 1) continue;
            int gr = g_group_of[g_e[i].row];
            if (gr != group) { group = gr; if (gr >= 0) add_line(NODE_GROUP, gr, 1); }
            if (gr >= 0 && !filter[0] && !g_grp_open[gr]) continue;
            int master = shown_under(g_e[i].row), shown = 0;   // shown: its master is a line too (a search may leave it out)
            if (master >= 0 && !filter[0] && !g_open[master]) continue;
            for (int j = 0; master >= 0 && j < g_ne; j++) if (g_e[j].page == p && g_e[j].row == master) shown = found[j] == 1;
            add_entry(i, (gr >= 0) + 1 + shown);
        }
        for (int i = 0; i < g_ne; i++)   // the rows SETTING_ALSO shows here too: the entry of their own page, after this page's
            if (found[i] == 1 && g_e[i].page != p && also_on(g_e[i].row, p)) add_entry(i, 1);
    }
    int top = stay ? ListView_GetTopIndex(g_list) : 0;
    SendMessageA(g_list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(g_list);
    for (int n = 0; n < g_nvis; n++) {
        wchar_t text[128];
        char name[96];
        int o = 0, kind = g_vis[n].kind, id = g_vis[n].id, open = -1;   // open: a node's state, -1 none
        for (int k = 0; k < g_vis[n].level * 4; k++) text[o++] = ' ';
        if (kind == NODE_SECTION) { lstrcpynA(name, g_page_of[id].title, sizeof name); open = g_sec_open[id] || filter[0]; }
        else if (kind == NODE_GROUP) { lstrcpynA(name, k_setting_groups[id].title, sizeof name); open = g_grp_open[id] || filter[0]; }
        else {
            label_of(&g_e[id], name, sizeof name);
            if (is_parent(g_e[id].row) && !on_diff_page(&g_e[id])) open = g_open[g_e[id].row] || filter[0];
            else if (has_diffs(&g_e[id])) open = g_open[g_e[id].row];
        }
        if (open >= 0) { text[o++] = open ? 0x25BE : 0x25B8; text[o++] = ' '; }   // a triangle down / right
        else if (kind == NODE_ENTRY) { text[o++] = ' '; text[o++] = ' '; text[o++] = ' '; }
        MultiByteToWideChar(CP_ACP, 0, name, -1, text + o, 128 - o);
        LVITEMW it = { 0 };
        it.mask = LVIF_TEXT | LVIF_PARAM;
        it.iItem = n;
        it.pszText = text;
        it.lParam = node_param(kind, id);
        SendMessageW(g_list, LVM_INSERTITEMW, 0, (LPARAM)&it);
        fill_item(n, it.lParam);
    }
    SendMessageA(g_list, WM_SETREDRAW, TRUE, 0);
    if (top > 0 && g_nvis) {   // the scroll is in pixels in a report view: a line's height each
        RECT line;
        ListView_GetItemRect(g_list, 0, &line, LVIR_BOUNDS);
        ListView_Scroll(g_list, 0, top * (line.bottom - line.top));
    }
    int item = item_of(keep);
    if (item < 0) item = 0;
    g_node = g_nvis ? (int)node_param(g_vis[item].kind, g_vis[item].id) : 0;
    g_sel = -1;
    if (g_nvis) {
        ListView_SetItemState(g_list, item, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ListView_EnsureVisible(g_list, item, FALSE);
    } else show_editors();
}

// a node opened or closed (a section, a group, a master, an AI setting)
internal int is_node(LPARAM p) { return node_kind(p) != NODE_ENTRY || (!on_diff_page(&g_e[p]) && (is_parent(g_e[p].row) || has_diffs(&g_e[p]))); }
internal int *open_of(LPARAM p) {
    return node_kind(p) == NODE_SECTION ? &g_sec_open[node_id(p)] : node_kind(p) == NODE_GROUP ? &g_grp_open[node_id(p)] : &g_open[g_e[p].row];
}
internal void toggle(LPARAM p) {
    if (!is_node(p)) return;
    *open_of(p) ^= 1;
    fill_list(p, 1);
}

// the line above p that holds it (the left arrow key), -1 none
internal int parent_item(int item) {
    if (item < 0 || item >= g_nvis) return -1;
    for (int i = item - 1; i >= 0; i--) if (g_vis[i].level < g_vis[item].level) return i;
    return -1;
}

// THE EDITOR: a value is changed in its Value cell - a flag's check box (a click on it, or Space), a choice's dropdown,
// a text field, each drawn in the cell of every line (draw_cell_after): the selected line has the real dropdown or
// field over the drawing, a click on another's selects it and hands the click on (Enter or F2 takes the keyboard
// there; Enter, Esc or the up and down keys back to the list, Esc undoing the field's typing), and the "<" button at
// the start of the selected line's Default cell (or Delete) puts the default back - an easy or hard line's [ai_base]. What a value has
// to say (a warning, a mistake, a value that doesn't count) leads the help panel.
enum { ED_COMBO = 200, ED_EDIT };   // the controls' ids
enum { ED_NONE, ED_LIST, ED_FIELD };
internal HWND g_combo, g_edit;
internal int g_ed_kind, g_btn_item = -1, g_placing, g_row_h;   // g_btn_item: the line whose Default button was drawn
internal char g_edit_was[TEXT_CAP];   // the field's text when it took the keyboard (Esc puts it back)
internal char g_prefill[TEXT_CAP];    // the field's text for a key the file hasn't: what it plays (editor_fill), not written while unchanged
struct note { int entry, level; char text[MAX_PATH + 96]; };
internal struct note g_note[3];   // the selected line's, an AI setting's easy's and hard's
internal int g_nnote;
internal char g_help_text[4096];   // the selected line's help, under the notes
internal POINT g_edit_at[2];   // where the field's text starts from its window's corner, in the font and the bold one (draw_field's face: there too)

internal void cell_look(LPARAM p, int sub, int *bold, COLORREF *text, COLORREF *bk);
internal HFONT cell_font(LPARAM p, int sub, int bold);

// the dropdown and the field in their line's look (theme_field_look): its value cell's colour, tint and boldness, as
// the face drawn on the other lines (draw_field) - the face and the real one the same
internal int editor_look(HWND c, COLORREF *text, COLORREF *bk) {
    if ((c != g_combo && c != g_edit) || g_sel < 0) return 0;
    int bold;
    cell_look(g_sel, 1, &bold, text, bk);
    return 1;
}

internal void editor_style(void) {   // again after the line's look changes (a value set)
    if (g_sel < 0) return;
    int bold;
    COLORREF text, bk;
    cell_look(g_sel, 1, &bold, &text, &bk);
    HWND both[2] = { g_combo, g_edit };
    for (int i = 0; i < 2; i++) {
        HFONT f = cell_font(g_sel, 1, bold);
        if ((HFONT)SendMessageA(both[i], WM_GETFONT, 0, 0) != f) SendMessageA(both[i], WM_SETFONT, (WPARAM)f, FALSE);
        InvalidateRect(both[i], NULL, TRUE);
    }
}

// g_edit_at: the field's first character measured in both fonts, at a line's height (a line of its own put in the
// empty list for it) - Windows' edit puts its text after margins of its own, by the edit's height
internal void edit_measure(void) {
    LVITEMA it = { 0 };
    RECT line = { LVIR_BOUNDS, 0, 0, 0 };
    SendMessageA(g_list, LVM_INSERTITEMA, 0, (LPARAM)&it);
    SendMessageA(g_list, LVM_GETITEMRECT, 0, (LPARAM)&line);
    SendMessageA(g_list, LVM_DELETEALLITEMS, 0, 0);
    g_filling = 1;
    SetWindowPos(g_edit, NULL, 0, 0, dpi_px(200), line.bottom - line.top, SWP_NOZORDER | SWP_NOACTIVATE);
    SetWindowTextA(g_edit, "0");
    for (int b = 0; b < 2; b++) {
        SendMessageA(g_edit, WM_SETFONT, (WPARAM)(b ? g_bold : g_font), FALSE);
        RECT w;
        POINT o = { 0, 0 };
        GetWindowRect(g_edit, &w);
        ClientToScreen(g_edit, &o);
        LRESULT at = SendMessageA(g_edit, EM_POSFROMCHAR, 0, 0);
        RECT form;   // its formatting rectangle: the text's top (EM_POSFROMCHAR says 0, a pixel above it)
        SendMessageA(g_edit, EM_GETRECT, 0, (LPARAM)&form);
        g_edit_at[b].x = o.x - w.left + (short)LOWORD(at);
        g_edit_at[b].y = o.y - w.top + form.top;
    }
    SendMessageA(g_edit, WM_SETFONT, (WPARAM)g_font, FALSE);
    SetWindowTextA(g_edit, "");
    g_filling = 0;
}

internal void note_of(struct note *n) {
    const struct entry *e = &g_e[n->entry];
    char why[MAX_PATH], shown[TEXT_CAP], *msg = n->text, key[64], word[32];
    size_t cap = sizeof n->text;
    key_of(e, key, sizeof key);
    n->level = CHECK_WARN;
    msg[0] = 0;
    const char *other = other_build(e->row), *vanilla = vanilla_over(e->row);
    int old = old_ai_of(e->row);
    if (vanilla) {
        snprintf(msg, cap, "vanilla_compatible=1 sets it to %s, the game's own - the value set here doesn't count.", vanilla);
    } else if (other) {
        snprintf(msg, cap, "Only for %s - this game is %s: the key does nothing here.",
                 !lstrcmpA(other, "aoc") ? "The Art of Conquest" : "Empire Earth (the 2017 update)",
                 !lstrcmpA(other, "aoc") ? "Empire Earth" : "The Art of Conquest");
    } else if (is_member(e) && member_overruled(e, shown, sizeof shown, word, sizeof word)) {
        snprintf(msg, cap, "%s=%s: %s%s.", k_settings[under_of(e->row)].key, word, shown,
                 member_effect(e) != MEMBER_PLAYS ? " - the value set here doesn't count" : "");
    } else if (e->text[0]) {
        int c = check(row_of(e), sec_of(e), key, e->text, why, shown, sizeof shown);
        n->level = c;
        if (c == CHECK_WARN) snprintf(msg, cap, "Warning: %s - the game uses it anyway.", why);
        else if (c == CHECK_MISTAKE) snprintf(msg, cap, "Mistake: %s - the game uses the default instead.", why);
    }
    if (!msg[0] && old == 2)   // a mistake in its value told first; then that it is the old AI's
        snprintf(msg, cap, "Old AI only: the game's own computer player reads it, and that plays nowhere here "
                 "(aoai_enabled=1, game_ai_scenarios=0) - the key does nothing.");
    else if (!msg[0] && old && !flag_on(&g_e[g_all_of[SETTING_aoai_enabled]]))
        snprintf(msg, cap, "Old AI only: the game's own computer player reads it - it plays every game here (aoai_enabled=0).");
    else if (!msg[0] && old)
        snprintf(msg, cap, "Old AI only: the game's own computer player reads it - here only in scenarios and campaigns "
                 "(game_ai_scenarios=1); Age of AI's own AI never does.");
}

internal void notes_of(void) {
    g_nnote = 0;
    if (g_sel < 0) return;
    g_note[g_nnote++].entry = g_sel;
    for (int d = 0; d < 3; d++) if (diff_entry(&g_e[g_sel], d)) g_note[g_nnote++].entry = g_diff_of[g_e[g_sel].row][d];
    for (int k = 0; k < g_nnote; k++) note_of(&g_note[k]);
}

// the help panel: the notes (an AI setting's each with its line's name) over the help, red when one is a mistake
internal void show_help(void) {
    char text[sizeof g_help_text + 3 * (sizeof g_note[0].text + 32)];
    size_t o = 0;
    int mistake = 0;
    for (int k = 0; k < g_nnote; k++) {
        if (!g_note[k].text[0]) continue;
        const struct entry *e = &g_e[g_note[k].entry];
        const char *name = g_nnote < 2 ? "" : on_diff_page(e) ? k_set_diff[g_page_of[e->page].diff] : "[ai_base]";
        o += (size_t)snprintf(text + o, sizeof text - o, "%s%s%s%s", o ? "\r\n" : "", name, name[0] ? ": " : "", g_note[k].text);
        mistake |= g_note[k].level == CHECK_MISTAKE;
    }
    size_t lead = o;
    snprintf(text + o, sizeof text - o, "%s%s", o && g_help_text[0] ? "\r\n\r\n" : "", g_help_text);
    char now[sizeof text];
    GetWindowTextA(g_help, now, sizeof now);
    if (!strcmp(now, text)) return;   // typing in a field: the panel keeps its place while its text stays
    SendMessageA(g_help, PANEL_LEAD, mistake ? g_pal.text_mistake : g_pal.text_warn, (LPARAM)lead);
    SetWindowTextA(g_help, text);
}

// the dropdown or the field over the selected line's Value cell (a colour's after its button) - hidden while the cell is
// scrolled out of the list (under its header, past its bottom) or the line has none; again after whatever moves the
// list's lines (list_proc)
internal void editor_place(void) {
    if (g_placing || !g_list) return;
    g_placing = 1;
    HWND c = g_ed_kind == ED_LIST ? g_combo : g_ed_kind == ED_FIELD ? g_edit : NULL;
    int item = c && !g_game_mode ? (int)SendMessageA(g_list, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED) : -1;
    RECT cell = { LVIR_BOUNDS, 1, 0, 0 }, head, rc;
    if (item >= 0) {
        SendMessageA(g_list, LVM_GETSUBITEMRECT, item, (LPARAM)&cell);
        GetClientRect(g_list, &rc);
        GetWindowRect(ListView_GetHeader(g_list), &head);
        MapWindowPoints(NULL, g_list, (POINT *)&head, 2);
        if (cell.right > rc.right) cell.right = rc.right;
        if (g_sel >= 0 && is_color(&g_e[g_sel])) cell.left = color_field_left(&cell);
        if (cell.top < head.bottom || cell.bottom > rc.bottom || cell.right - cell.left < dpi_px(40)) item = -1;
    }
    HWND both[2] = { g_combo, g_edit };
    for (int i = 0; i < 2; i++) if (both[i] != c || item < 0) { if (IsWindowVisible(both[i])) ShowWindow(both[i], SW_HIDE); }
    if (item >= 0) {
        MapWindowPoints(g_list, g_wnd, (POINT *)&cell, 2);
        RECT now;
        GetWindowRect(c, &now);
        MapWindowPoints(NULL, g_wnd, (POINT *)&now, 2);
        int h = c == g_combo ? now.bottom - now.top : cell.bottom - cell.top, y = cell.top + (cell.bottom - cell.top - h) / 2;
        if (now.left != cell.left || now.top != y || now.right != cell.right || !IsWindowVisible(c))   // a dropdown's height its list's too
            SetWindowPos(c, HWND_TOP, cell.left, y, cell.right - cell.left, c == g_combo ? dpi_px(300) : h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
    g_placing = 0;
}

// the controls for the selected line: a choice's names in the dropdown ("as [ai_base]" first on an easy or hard
// line), a field's text - empty, it shows grey what it comes to then
internal void editor_fill(void) {
    g_filling = 1;
    struct entry *e = g_sel >= 0 ? &g_e[g_sel] : NULL;
    const struct setting_row *r = e ? row_of(e) : NULL;
    g_ed_kind = !e || r->kind == SETK_FLAG ? ED_NONE : r->kind == SETK_CHOICE ? ED_LIST : ED_FIELD;
    if (g_ed_kind == ED_LIST) {
        char def[TEXT_CAP], bad[MAX_PATH], shown[TEXT_CAP], key[64], name[64];
        default_text(r, def, sizeof def);
        key_of(e, key, sizeof key);
        const char *v = e->text[0] && check(r, sec_of(e), key, e->text, bad, shown, sizeof shown) != CHECK_MISTAKE ? e->text : def;
        SendMessageA(g_combo, CB_RESETCONTENT, 0, 0);
        int base = inherits(e), sel = base && !e->text[0] ? 0 : -1;
        if (base) SendMessageA(g_combo, CB_ADDSTRING, 0, (LPARAM)"as [ai_base]");
        for (int i = 0; ; i++) {
            setting_choice_name(r->choices, i, name, sizeof name);
            if (!name[0]) break;
            SendMessageA(g_combo, CB_ADDSTRING, 0, (LPARAM)name);
            if (sel < 0 && !lstrcmpiA(name, v)) sel = base + i;
        }
        SendMessageA(g_combo, CB_SETCURSEL, sel < 0 ? 0 : sel, 0);
    } else if (g_ed_kind == ED_FIELD) {
        // a key the file hasn't: the field holds what it plays as its text (the player, 2026-11-12: an empty field or a
        // colour's none "is a bit useless" - prefilled with the default as if it were set), to change rather than type
        // anew; the key stays out of the file until the text is another (editor_changed: g_prefill)
        struct entry empty = *e;
        char shown[TEXT_CAP];
        int grey;
        empty.text[0] = 0;
        shown_value(&empty, shown, sizeof shown, &grey);
        int value = e->text[0] || strcmp(shown, "(the game's own)");   // a default the game leaves: no value to write
        lstrcpynA(g_prefill, e->text[0] || !value ? "" : shown, sizeof g_prefill);
        wchar_t cue[TEXT_CAP];
        MultiByteToWideChar(CP_ACP, 0, value ? "" : shown, -1, cue, TEXT_CAP);
        SendMessageW(g_edit, EM_SETCUEBANNER, TRUE, (LPARAM)cue);
        SetWindowTextA(g_edit, e->text[0] ? e->text : g_prefill);
    }
    g_filling = 0;
    editor_style();
    editor_place();
}

// the selected line's help, notes and controls (a section or a group: nothing yet - no help of its own)
internal void show_editors(void) {
    g_help_text[0] = 0;
    if (g_nvis && node_kind(g_node) == NODE_ENTRY && g_sel >= 0) {
        const struct entry *e = &g_e[g_sel], *h = on_diff_page(e) ? &g_e[g_all_of[e->row]] : e;   // easy's, hard's: the setting's
        help_of(sec_of(h), row_of(h)->key, row_of(h)->kind == SETK_STR_P, g_help_text, sizeof g_help_text);
    }
    notes_of();
    show_help();
    editor_fill();
}

// an entry's new text: the list's values, the notes, the title after it
internal void entry_set(struct entry *e, const char *text) {
    if (e->text != text) lstrcpynA(e->text, text, sizeof e->text);
    e->has = e->text[0] != 0;
    refill_items();
    notes_of();   // a master's value can overrule its members' notes, [ai_base]'s shows in easy's and hard's
    show_help();
    editor_style();
    update_title();
}

internal void flag_toggle(int entry) { entry_set(&g_e[entry], flag_on(&g_e[entry]) ? "0" : "1"); }

// the player changed the dropdown or the field (part: ED_COMBO, ED_EDIT): the selected entry's text from it
internal void editor_changed(int part) {
    if (g_filling || g_sel < 0) return;
    struct entry *e = &g_e[g_sel];
    char text[TEXT_CAP] = "";
    if (part == ED_COMBO) {
        int i = (int)SendMessageA(g_combo, CB_GETCURSEL, 0, 0) - inherits(e);
        if (i >= 0) setting_choice_name(row_of(e)->choices, i, text, sizeof text);
    } else GetWindowTextA(g_edit, text, sizeof text);
    if (part == ED_EDIT && g_prefill[0] && !strcmp(text, g_prefill)) text[0] = 0;   // what it plays without the key (Esc too): not written
    entry_set(e, text);
}

internal void set_default(int entry) {
    struct entry *e = &g_e[entry];
    char def[TEXT_CAP] = "";
    if (!inherits(e) && e->had) default_text(row_of(e), def, sizeof def);   // a key the file has keeps its line, with the default
    entry_set(e, def);
    if (entry == g_sel) editor_fill();
}

// Enter or F2 on the selected line: a flag switched, the dropdown opened, the field takes the keyboard; a node opened
internal void editor_start(void) {
    if (g_sel < 0) { if (g_nvis && is_node(g_node)) toggle(g_node); return; }
    if (is_flag(&g_e[g_sel])) flag_toggle(g_sel);
    else if (g_ed_kind == ED_LIST && IsWindowVisible(g_combo)) { SetFocus(g_combo); SendMessageA(g_combo, CB_SHOWDROPDOWN, TRUE, 0); }
    else if (g_ed_kind == ED_FIELD && IsWindowVisible(g_edit)) { SetFocus(g_edit); SendMessageA(g_edit, EM_SETSEL, 0, -1); }
}

// A COLOUR (rows.h COLOR): its Value cell begins with a button in the colour, raised as the game's colour buttons (its
// player colours' in the game setup), the field after it (#RRGGBB or none); the button - a click, or Space on the line -
// opens the colour picker (ui/color_picker.c), whose OK writes the colour into the field
internal int is_color(const struct entry *e) { return row_of(e)->kind == SETK_COLOR; }
internal void color_rect(const RECT *cell, RECT *b) {   // the button in a Value cell
    int m = dpi_px(2), side = cell->bottom - cell->top - 2 * m;
    SetRect(b, cell->left + m, cell->top + m, cell->left + m + side, cell->top + m + side);
}
internal int color_field_left(const RECT *cell) { RECT b; color_rect(cell, &b); return b.right + dpi_px(4); }
internal int color_value(const struct entry *e) {   // the colour it plays: 0xRRGGBB, -1 none (a mistake: the default)
    char def[TEXT_CAP];
    int v;
    if (e->text[0] && setting_color(e->text, &v)) return v;
    default_text(row_of(e), def, sizeof def);
    return setting_color(def, &v) ? v : -1;
}
internal void color_button(HDC dc, const struct entry *e, const RECT *cell) {
    RECT b;
    color_rect(cell, &b);
    int v = color_value(e);
    if (v >= 0) {
        HBRUSH c = CreateSolidBrush(RGB(v >> 16 & 255, v >> 8 & 255, v & 255));
        FillRect(dc, &b, c);
        DeleteObject(c);
    } else {   // none: the field's colour, struck through red
        FillRect(dc, &b, g_pal.b_field);
        HPEN pen = CreatePen(PS_SOLID, dpi_px(2), RGB(200, 40, 40)), old = (HPEN)SelectObject(dc, pen);
        MoveToEx(dc, b.left + dpi_px(3), b.bottom - dpi_px(3), NULL);
        LineTo(dc, b.right - dpi_px(3), b.top + dpi_px(3));
        DeleteObject(SelectObject(dc, old));
    }
    if (g_gl.on) theme_bevel(dc, &b, 0);
    else {
        HBRUSH fr = CreateSolidBrush(g_pal.grey);
        FrameRect(dc, &b, fr);
        DeleteObject(fr);
    }
}
internal void pick_color(int entry) {
    struct entry *e = &g_e[entry];
    int v = color_value(e);
    uint8_t c[3] = { 128, 128, 128 };   // none: a grey to start from
    if (v >= 0) c[0] = (uint8_t)(v >> 16), c[1] = (uint8_t)(v >> 8), c[2] = (uint8_t)v;
    static const struct cpk_words words = { L"Colour", L"OK", L"Cancel", L" Recent:" };
    if (!cpk_dialog(g_wnd, c, &words, 9)) return;
    char text[16];
    snprintf(text, sizeof text, "#%02X%02X%02X", c[0], c[1], c[2]);
    entry_set(e, text);
    if (entry == g_sel) editor_fill();
}

// the selected line's "<" button (the default over to the value): a square at the start of its Default cell, the
// column's text after it on every line (g_def_pad)
internal void reset_rect(int item, RECT *b) {
    RECT r = { LVIR_BOUNDS, COLS - 1, 0, 0 };
    SendMessageA(g_list, LVM_GETSUBITEMRECT, item, (LPARAM)&r);
    int m = dpi_px(3), side = r.bottom - r.top - 2 * m;
    SetRect(b, r.left + m, r.top + m, r.left + m + side, r.bottom - m);
}

// the keys the dialog code would take (Enter: Save, Esc: Close) kept for the list and the controls; Enter, F2, Space
// and Delete on the list's selected line; the field's Enter, Esc and up / down back to the list
internal int dlg_key(LPARAM lp, int esc) {
    const MSG *m = (const MSG *)lp;
    return m && m->message == WM_KEYDOWN && (m->wParam == VK_RETURN || (esc && m->wParam == VK_ESCAPE));
}
internal LRESULT CALLBACK list_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    if (msg == WM_GETDLGCODE && dlg_key(lp, 0)) return DefSubclassProc(w, msg, wp, lp) | DLGC_WANTMESSAGE;
    if (msg == WM_CHAR && (wp == ' ' || wp == '\r')) return 0;   // no search for a line starting so (the indent), no beep
    if (msg == WM_KEYDOWN) {
        if (wp == VK_RETURN || wp == VK_F2) { editor_start(); return 0; }
        if (wp == VK_SPACE) {
            if (g_sel >= 0 && is_flag(&g_e[g_sel])) flag_toggle(g_sel);
            else if (g_sel >= 0 && is_color(&g_e[g_sel])) pick_color(g_sel);
            return 0;
        }
        if (wp == VK_DELETE) { if (g_sel >= 0 && g_look[g_sel].reset) set_default(g_sel); return 0; }
    }
    LRESULT res = DefSubclassProc(w, msg, wp, lp);
    switch (msg) {   // what moves the lines (a smooth scroll by timer, a column's width through the header's WM_NOTIFY)
    case WM_VSCROLL: case WM_HSCROLL: case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL: case WM_KEYDOWN: case WM_SIZE: case WM_TIMER:
    case WM_NOTIFY: case WM_SETREDRAW: case WM_WINDOWPOSCHANGED: case LVM_SCROLL: case LVM_ENSUREVISIBLE: case LVM_SETCOLUMNWIDTH:
        editor_place();
    }
    return res;
}
internal LRESULT CALLBACK edit_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    if (msg == WM_GETDLGCODE && dlg_key(lp, 1)) return DefSubclassProc(w, msg, wp, lp) | DLGC_WANTMESSAGE;
    if (msg == WM_CHAR && (wp == '\r' || wp == 27)) return 0;
    if (msg == WM_SETFOCUS) GetWindowTextA(w, g_edit_was, sizeof g_edit_was);
    if (msg == WM_KEYDOWN) {
        if (wp == VK_ESCAPE) SetWindowTextA(w, g_edit_was);   // EN_CHANGE: the entry too
        if (wp == VK_RETURN || wp == VK_ESCAPE) { SetFocus(g_list); return 0; }
        if (wp == VK_UP || wp == VK_DOWN || wp == VK_PRIOR || wp == VK_NEXT) { SetFocus(g_list); SendMessageA(g_list, msg, wp, lp); return 0; }
    }
    return DefSubclassProc(w, msg, wp, lp);
}
internal LRESULT CALLBACK combo_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    int open = (msg == WM_GETDLGCODE || msg == WM_KEYDOWN) && DefSubclassProc(w, CB_GETDROPPEDSTATE, 0, 0);   // past this subclass: not again
    if (msg == WM_GETDLGCODE && !open && dlg_key(lp, 1)) return DefSubclassProc(w, msg, wp, lp) | DLGC_WANTMESSAGE;
    if (msg == WM_KEYDOWN && !open && (wp == VK_RETURN || wp == VK_ESCAPE)) { SetFocus(g_list); return 0; }
    return DefSubclassProc(w, msg, wp, lp);
}

internal void show_unknown(void) {
    char msg[sizeof g_unknown + 96];
    if (!g_nunk) msg[0] = 0;
    else if (g_remove_unknown) snprintf(msg, sizeof msg, "Removed when saved: %s", g_unknown);
    else snprintf(msg, sizeof msg, "In your file but no setting of this version (no longer used, or misspelt): %s", g_unknown);
    SetWindowTextA(g_unk_label, msg);
    ShowWindow(g_unk_label, g_nunk ? SW_SHOW : SW_HIDE);
    ShowWindow(g_remove, g_nunk && !g_remove_unknown ? SW_SHOW : SW_HIDE);
}

// the whole window painted again, the controls too: the window doesn't paint under its controls (WS_CLIPCHILDREN, no
// flicker), so where one moved away from or was hidden (a resize, the editor switching from a checkbox to a text
// field) nothing else would paint it - the old picture stayed
internal void repaint(void) { RedrawWindow(g_wnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN); }

// THE SPLIT between the list and the panel: the gap between them, dragged with the mouse (the panel's share of the
// width; not kept when the program closes)
internal float g_split = 0.40f;
internal int g_split_x, g_split_y0, g_split_y1, g_dragging;   // the gap's left edge, its top and bottom (layout)
internal int on_split(int x, int y) { return !g_game_mode && x >= g_split_x && x < g_split_x + dpi_px(8) && y >= g_split_y0 && y < g_split_y1; }

// a control to its place in the window - with the others, at once (layout: g_defer), and only when it moves: every
// control moved is laid out and painted again, which made a resize lag
internal HDWP g_defer;
internal void put_control(HWND c, int x, int y, int w, int h) {
    RECT r;
    GetWindowRect(c, &r);
    MapWindowPoints(NULL, g_wnd, (POINT *)&r, 2);
    if (r.left == x && r.top == y && r.right - r.left == w && r.bottom - r.top == h) return;
    g_defer = DeferWindowPos(g_defer, c, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
}

internal void layout(void) {
    RECT rc;
    GetClientRect(g_wnd, &rc);
    int w = rc.right, h = rc.bottom, m = dpi_px(8), x = m, rw = w - 2 * m;
    int unk = g_nunk ? dpi_px(40) : 0, bottom = dpi_px(32) + unk;
    // the list on the left under the search, the selected line's panel on the right - its name, its editors, and its
    // help in the height left over; between them the split (g_split: the panel's share, dragged), each side kept wide
    // enough for its columns or its editors
    int pw = (int)(rw * g_split), lo = dpi_px(380), hi = rw - m - dpi_px(360);
    if (pw > hi) pw = hi;
    if (pw < lo) pw = lo;
    int lw = rw - pw - m, px = x + lw + m;
    g_split_x = x + lw;
    int list_h = h - m - dpi_px(32) - bottom - m, list_end = m + dpi_px(32) + list_h;
    g_split_y0 = m;
    g_split_y1 = list_end;
    SendMessageA(g_list, WM_SETREDRAW, FALSE, 0);   // the list moved and its columns set, then painted once
    g_defer = BeginDeferWindowPos(32);
    int aw = dpi_px(100);   // the Advanced box right of the search
    put_control(g_filter, x, m, lw - aw - m, dpi_px(24));
    put_control(g_advanced, x + lw - aw, m + dpi_px(2), aw, dpi_px(20));
    put_control(g_list, x, m + dpi_px(32), lw, list_h);
    put_control(g_help, px, m, pw, list_end - m);
    int by = h - dpi_px(32) - m / 2;
    if (unk) {
        put_control(g_unk_label, m, by - unk, w - 3 * m - dpi_px(110), unk - dpi_px(4));
        put_control(g_remove, w - m - dpi_px(110), by - unk, dpi_px(110), dpi_px(26));
    }
    put_control(g_game, m, by, dpi_px(150), dpi_px(28));
    put_control(g_help_open, m + dpi_px(156), by, dpi_px(94), dpi_px(28));
    int fx = m + dpi_px(260);
    put_control(g_file_label, fx, by + dpi_px(5), w - m - dpi_px(206) - fx, dpi_px(20));
    put_control(g_save, w - m - dpi_px(196), by, dpi_px(94), dpi_px(28));
    put_control(g_close, w - m - dpi_px(96), by, dpi_px(94), dpi_px(28));
    int gh = h - 2 * m - bottom - dpi_px(40);   // the game page: its text, the buttons under it
    put_control(g_game_text, x, m, rw, gh);
    put_control(g_game_apply, x, m + gh + dpi_px(8), dpi_px(140), dpi_px(28));
    put_control(g_game_restore, x + dpi_px(150), m + gh + dpi_px(8), dpi_px(200), dpi_px(28));
    put_control(g_game_settings, x + dpi_px(360), m + gh + dpi_px(8), dpi_px(220), dpi_px(28));
    EndDeferWindowPos(g_defer);
    int sw = lw * 40 / 100 < dpi_px(280) ? lw * 40 / 100 : dpi_px(280), cw = lw - dpi_px(24) - sw;   // the setting's
    int cols[COLS] = { sw, cw * 65 / 100, cw * 35 / 100 };   // column, then the values' share the rest
    for (int c = 0; c < COLS; c++)   // only a width that changes: each change has the list lay itself out again
        if (ListView_GetColumnWidth(g_list, c) != cols[c]) ListView_SetColumnWidth(g_list, c, cols[c]);
    SendMessageA(g_list, WM_SETREDRAW, TRUE, 0);
    editor_place();
    repaint();
}

internal HWND make_child(const char *cls, const char *text, DWORD style, int id) {
    HWND c = CreateWindowExA(!strcmp(cls, WC_EDITA) || !strcmp(cls, WC_LISTBOXA) ? WS_EX_CLIENTEDGE : 0, cls, text,
                             WS_CHILD | WS_VISIBLE | style, 0, 0, 10, 10, g_wnd, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
    SendMessageA(c, WM_SETFONT, (WPARAM)g_font, TRUE);
    theme_control(c, cls);
    return c;
}

internal void create_controls(void) {
    g_filter = make_child(WC_EDITA, "", ES_AUTOHSCROLL | WS_TABSTOP, ID_FILTER);
    SendMessageW(g_filter, EM_SETCUEBANNER, TRUE, (LPARAM)L"Search every setting");
    g_advanced = make_child(WC_BUTTONA, "Advanced", BS_AUTOCHECKBOX | WS_TABSTOP, ID_ADVANCED);
    g_list = CreateWindowExA(WS_EX_CLIENTEDGE, WC_LISTVIEWA, "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT |
                             LVS_SINGLESEL | LVS_SHOWSELALWAYS, 0, 0, 10, 10, g_wnd, (HMENU)ID_LIST, GetModuleHandleA(NULL), NULL);
    SendMessageA(g_list, WM_SETFONT, (WPARAM)g_font, TRUE);
    ListView_SetExtendedListViewStyle(g_list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    theme_control(g_list, WC_LISTVIEWA);
    const char *cols[COLS] = { "Setting", "Value", "Default" };
    for (int i = 0; i < COLS; i++) {
        LVCOLUMNA c = { 0 };
        c.mask = LVCF_TEXT | LVCF_WIDTH;
        c.pszText = (char *)cols[i];
        c.cx = dpi_px(120);
        SendMessageA(g_list, LVM_INSERTCOLUMNA, i, (LPARAM)&c);
    }
    g_help = make_child(theme_text_class(), "", ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL, ID_HELP);   // the game's look: a panel
    SendMessageA(g_help, WM_SETFONT, (WPARAM)g_font, TRUE);
    // the editor's controls over the list (siblings it doesn't draw over), its lines high enough for them (a small
    // image list's height sets a report view's line height)
    SetWindowLongA(g_list, GWL_STYLE, GetWindowLongA(g_list, GWL_STYLE) | WS_CLIPSIBLINGS);
    g_row_h = dpi_px(22);
    ListView_SetImageList(g_list, ImageList_Create(1, g_row_h, ILC_COLOR, 1, 0), LVSIL_SMALL);
    SetWindowSubclass(g_list, list_proc, 2, 0);
    g_combo = make_child(WC_COMBOBOXA, "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ED_COMBO);
    g_edit = make_child(WC_EDITA, "", ES_AUTOHSCROLL | WS_TABSTOP, ED_EDIT);
    SetWindowSubclass(g_combo, combo_proc, 2, 0);
    SetWindowSubclass(g_edit, edit_proc, 2, 0);
    theme_field_look = editor_look;
    edit_measure();
    for (int i = 0; i < 2 && !g_gl.on; i++) {   // Windows' dropdown the line's height (the game's look: its knot's)
        RECT r;
        GetWindowRect(g_combo, &r);
        int item = (int)SendMessageA(g_combo, CB_GETITEMHEIGHT, (WPARAM)-1, 0) + g_row_h - 2 - (r.bottom - r.top);
        SendMessageA(g_combo, CB_SETITEMHEIGHT, (WPARAM)-1, item > 1 ? item : 1);
    }
    ShowWindow(g_combo, SW_HIDE);
    ShowWindow(g_edit, SW_HIDE);
    HDC dc = GetDC(g_list);
    HFONT old = (HFONT)SelectObject(dc, g_font);
    SIZE sp;
    GetTextExtentPoint32A(dc, " ", 1, &sp);
    SelectObject(dc, old);
    ReleaseDC(g_list, dc);
    g_box_pad = sp.cx > 0 ? (dpi_px(18) + sp.cx - 1) / sp.cx : 5;   // the box at the cell's start (as the fields), the text after it (past the list's own 6 px)
    RECT cell = { 0, 0, 0, g_row_h };
    g_color_pad = sp.cx > 0 ? (color_field_left(&cell) + sp.cx - 1) / sp.cx : 6;   // a colour's button: its field's text under the field's face
    g_def_pad = sp.cx > 0 ? (g_row_h + sp.cx - 1) / sp.cx : 6;
    g_game = make_child(WC_BUTTONA, "Game exe...", BS_PUSHBUTTON | WS_TABSTOP, ID_GAME);
    g_help_open = make_child(WC_BUTTONA, "Help (F1)", BS_PUSHBUTTON | WS_TABSTOP, ID_HELP_OPEN);
    g_file_label = make_child(WC_STATICA, "", SS_LEFT | SS_NOPREFIX | SS_PATHELLIPSIS, ID_FILE);
    g_save = make_child(WC_BUTTONA, "Save", BS_DEFPUSHBUTTON | WS_TABSTOP, ID_SAVE);
    g_close = make_child(WC_BUTTONA, "Close", BS_PUSHBUTTON | WS_TABSTOP, ID_CLOSE);
    g_unk_label = make_child(WC_STATICA, "", SS_LEFT | SS_NOPREFIX, ID_UNKNOWN);
    g_remove = make_child(WC_BUTTONA, "Remove them", BS_PUSHBUTTON | WS_TABSTOP, ID_REMOVE);
    g_game_text = make_child(theme_text_class(), "", ES_MULTILINE | ES_READONLY | WS_VSCROLL, ID_GAME_TEXT);
    SendMessageA(g_game_text, WM_SETFONT, (WPARAM)g_mono, TRUE);
    g_game_apply = make_child(WC_BUTTONA, "Allow 4 GB", BS_PUSHBUTTON | WS_TABSTOP, ID_GAME_APPLY);
    g_game_restore = make_child(WC_BUTTONA, "Restore the original exe", BS_PUSHBUTTON | WS_TABSTOP, ID_GAME_RESTORE);
    g_game_settings = make_child(WC_BUTTONA, "Settings in a file", BS_PUSHBUTTON | WS_TABSTOP, ID_GAME_SETTINGS);
    ShowWindow(g_game_text, SW_HIDE);
    ShowWindow(g_game_apply, SW_HIDE);
    ShowWindow(g_game_restore, SW_HIDE);
    ShowWindow(g_game_settings, SW_HIDE);
    char f[MAX_PATH + 16];
    snprintf(f, sizeof f, "File: %s", g_ini_path);
    SetWindowTextA(g_file_label, f);
}

// 1: may close (saved, discarded or nothing to save)
internal int ask_close(void) {
    if (!unsaved()) return 1;
    int a = MessageBoxA(g_wnd, "Save the changes to ageofai.ini?", TITLE, MB_YESNOCANCEL | MB_ICONQUESTION);
    return a == IDNO || (a == IDYES && save_file());
}

// the settings, or the game page in their place (the Game exe button)
internal void show_mode(void) {
    int game = g_game_mode;
    HWND side[] = { g_filter, g_advanced, g_list, g_help };
    for (size_t i = 0; i < sizeof side / sizeof *side; i++) ShowWindow(side[i], game ? SW_HIDE : SW_SHOW);
    ShowWindow(g_game_text, game ? SW_SHOW : SW_HIDE);
    ShowWindow(g_game_apply, game ? SW_SHOW : SW_HIDE);
    ShowWindow(g_game_restore, game ? SW_SHOW : SW_HIDE);
    ShowWindow(g_game_settings, game ? SW_SHOW : SW_HIDE);
    SetWindowTextA(g_game, game ? "Back to the settings" : "Game exe...");
    if (game) game_show();
    else fill_list(g_node, 1);
    editor_place();
    repaint();
}

// THE COLOURS (g_pal, theme.c): the value cell tinted by its check - a warning (outside its usual range, the game uses
// it) yellow, a mistake (the game uses the default) red; blue (game) a key that sets one of the game's own values, a
// value that is the game's own - pale (game_grey) when it is the default too; a master's member whose value its
// master's word overrules (member_effect) purple (overruled) or teal (forced), struck through; the help (help_open)
// says what each is

// a custom-drawn cell: changed bold (an AI row: easy or hard set too; a section or group line bold), the value grey
// while it is the default, blue while it is the game's own; the key never grey, blue when it sets a game's value; the value tinted by its check
internal void cell_look(LPARAM p, int sub, int *bold, COLORREF *text, COLORREF *bk) {   // line p's cell sub (column)
    int grey = 0, game = 0;
    *bold = 0;
    *bk = g_pal.field;
    if (node_kind(p) != NODE_ENTRY) *bold = 1;
    else if (sub < COLS - 1) {
        *bold = g_look[p].bold;   // worked out by fill_item
        grey = (sub == 1 && g_look[p].grey) || (sub < 2 && g_look[p].other);   // the key: never pale - but in the other build's
        game = sub == 0 ? g_look[p].game : sub == 1 && g_look[p].own;
        int level = sub == 1 ? g_look[p].level : CHECK_OK;
        if (level == CHECK_WARN) *bk = g_pal.tint_warn;
        else if (level == CHECK_MISTAKE) *bk = g_pal.tint_mistake;
    }
    *text = game ? (grey ? g_pal.game_grey : g_pal.game) : grey ? g_pal.grey : g_pal.text;
    if (node_kind(p) == NODE_ENTRY && sub == 1 && g_look[p].member)
        *text = g_look[p].member == MEMBER_FORCED ? g_pal.forced : g_pal.overruled;
}

// the font of line p's cell sub (column) in cell_look's boldness: struck through where a member's value doesn't play
internal HFONT cell_font(LPARAM p, int sub, int bold) {
    if (node_kind(p) == NODE_ENTRY && sub == 1 && g_look[p].member) return g_strike[bold];
    return bold ? g_bold : g_font;
}

internal LRESULT draw_cell(NMLVCUSTOMDRAW *cd) {
    LPARAM p = cd->nmcd.lItemlParam;
    int bold;
    cell_look(p, cd->iSubItem, &bold, &cd->clrText, &cd->clrTextBk);
    // the line's background (the player 2026-11-28): a section in the column titles' colour, every other line a shade
    // lighter - where its check hasn't tinted it
    if (cd->clrTextBk == g_pal.field) {
        if (node_kind(p) == NODE_SECTION) cd->clrTextBk = g_pal.head;
        else if (cd->nmcd.dwItemSpec & 1) cd->clrTextBk = g_pal.field_alt;
    }
    SelectObject(cd->nmcd.hdc, cell_font(p, cd->iSubItem, bold));
    LRESULT res = CDRF_NEWFONT;
    if (node_kind(p) == NODE_ENTRY && (cd->iSubItem == 1 || (cd->iSubItem == COLS - 1 && g_look[p].reset &&
        (int)cd->nmcd.dwItemSpec == (int)SendMessageA(g_list, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED)))) res |= CDRF_NOTIFYPOSTPAINT;
    return res;
}

// a choice's dropdown or a value's field drawn in its Value cell, as the real one placed there when the line is
// selected (editor_place): the field the cell's height, the dropdown its own and the knot beside it; the value in it in
// its look, the field tinted by its check
internal void draw_field(HDC dc, LPARAM p, int item, RECT r) {
    int choice = row_of(&g_e[p])->kind == SETK_CHOICE, bold;
    COLORREF color, bk;
    cell_look(p, 1, &bold, &color, &bk);
    RECT f = r;
    if (is_color(&g_e[p])) {   // its button, the field after it
        color_button(dc, &g_e[p], &r);
        f.left = color_field_left(&r);
    }
    if (choice) {
        RECT now;
        GetWindowRect(g_combo, &now);
        int h = now.bottom - now.top;
        f.top = r.top + (r.bottom - r.top - h) / 2;
        f.bottom = f.top + h;
        f.right -= h;
        if (g_gl.on) theme_cell(dc, f.right, f.top, h, GL_CELL_KNOT_DOWN);
        else {   // a knot of its own: the arrow in a framed square
            RECT k = { f.right, f.top, r.right, f.bottom };
            HBRUSH fr = CreateSolidBrush(g_pal.grey);
            FillRect(dc, &k, g_pal.b_back);
            FrameRect(dc, &k, fr);
            DeleteObject(fr);
            int cx = (k.left + k.right) / 2, cy = (k.top + k.bottom) / 2, a = dpi_px(4);
            POINT tri[3] = { { cx - a, cy - a / 2 }, { cx + a, cy - a / 2 }, { cx, cy + a / 2 + 1 } };
            HBRUSH t = CreateSolidBrush(g_pal.text);
            HPEN none = (HPEN)SelectObject(dc, GetStockObject(NULL_PEN));
            HBRUSH ob = (HBRUSH)SelectObject(dc, t);
            Polygon(dc, tri, 3);
            SelectObject(dc, ob);
            SelectObject(dc, none);
            DeleteObject(t);
        }
    }
    HBRUSH b = CreateSolidBrush(bk);
    FillRect(dc, &f, b);
    DeleteObject(b);
    if (g_gl.on) theme_bevel(dc, &f, 1);
    else {
        HBRUSH fr = CreateSolidBrush(g_pal.grey);
        FrameRect(dc, &f, fr);
        DeleteObject(fr);
    }
    char text[TEXT_CAP];
    ListView_GetItemText(g_list, item, 1, text, sizeof text);
    // the text where the real one has it: the game's dropdown (theme_paint_combo) centres it after 4 pixels, the field
    // has it where it was measured (edit_measure); Windows' dropdown roughly so
    RECT t = { f.left + dpi_px(6), f.top, f.right - dpi_px(3), f.bottom };
    UINT how = DT_VCENTER;
    if (choice && g_gl.on) t = (RECT){ f.left + 4, f.top + 2, f.right - 2, f.bottom - 2 };
    else if (!choice) { t.left = f.left + g_edit_at[bold].x; t.top = f.top + g_edit_at[bold].y; how = DT_TOP; }
    HFONT old = (HFONT)SelectObject(dc, cell_font(p, 1, bold));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    const char *shown = text;
    while (is_color(&g_e[p]) && *shown == ' ') shown++;   // its room for the button (fill_item)
    DrawTextA(dc, shown, -1, &t, DT_LEFT | how | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, old);
}

// over a drawn cell: a flag's check box (the game's, else a square with a tick), any other value's field or dropdown,
// the selected line's "<" button
internal void draw_cell_after(NMLVCUSTOMDRAW *cd) {
    LPARAM p = cd->nmcd.lItemlParam;
    int item = (int)cd->nmcd.dwItemSpec;
    HDC dc = cd->nmcd.hdc;
    if (cd->iSubItem == 1) {
        RECT r = { LVIR_BOUNDS, 1, 0, 0 };
        SendMessageA(g_list, LVM_GETSUBITEMRECT, item, (LPARAM)&r);
        if (!is_flag(&g_e[p])) { draw_field(dc, p, item, r); return; }
        int size = dpi_px(GL_CELL), x = r.left, y = r.top + (r.bottom - r.top - size) / 2, on = g_look[p].on;
        if (g_gl.on) {
            if (on) theme_cell(dc, x, y, size, GL_CELL_CHECKED);
            else theme_cell(dc, x, y, size, GL_CELL_EMPTY);
            return;
        }
        int b = dpi_px(13);
        RECT box = { x + (size - b) / 2, y + (size - b) / 2, x + (size - b) / 2 + b, y + (size - b) / 2 + b };
        HBRUSH fr = CreateSolidBrush(g_look[p].grey ? g_pal.grey : g_pal.text);
        FrameRect(dc, &box, fr);
        DeleteObject(fr);
        if (on) {
            HPEN pen = CreatePen(PS_SOLID, dpi_px(2), g_look[p].grey ? g_pal.grey : g_pal.text), old = (HPEN)SelectObject(dc, pen);
            POINT tick[3] = { { box.left + b / 5, box.top + b / 2 }, { box.left + b * 2 / 5, box.bottom - b / 4 }, { box.right - b / 5, box.top + b / 4 } };
            Polyline(dc, tick, 3);
            DeleteObject(SelectObject(dc, old));
        }
        return;
    }
    RECT b;
    reset_rect(item, &b);
    g_btn_item = item;   // as the game's arrow buttons that move a list's lines over: black, a light frame, the arrow white
    HBRUSH fill = CreateSolidBrush(g_gl.on ? RGB(0, 0, 0) : g_pal.back), fr = CreateSolidBrush(g_gl.on ? RGB(176, 194, 193) : g_pal.grey);
    FillRect(dc, &b, fill);
    FrameRect(dc, &b, fr);
    DeleteObject(fill);
    DeleteObject(fr);
    HFONT old = (HFONT)SelectObject(dc, g_bold);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, g_gl.on ? RGB(255, 255, 255) : g_pal.text);
    DrawTextA(dc, "<", -1, &b, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, old);
}

// THE HELP (the Help button, F1): what a line's looks mean and how the program is used, in a window of its own over
// the main one - which waits meanwhile (disabled), as under a message box. A line: a heading, a paragraph, or a sample
// in one of the looks with what it means beside it.
enum { HL_HEAD, HL_TEXT, HL_BOLD, HL_GREY, HL_GAME, HL_WARN, HL_MISTAKE, HL_OVERRULED, HL_FORCED };
internal const struct { int look; const char *sample, *text; } k_help[] = {
    { HL_HEAD, NULL, "The list" },
    { HL_TEXT, NULL, "Every setting in one tree: the sections, their topics, the settings. A triangle opens or closes a "
                     "line - click it, double-click the line, or press the right and left arrow keys (left on a closed "
                     "line goes up to the line that holds it)." },
    { HL_TEXT, NULL, "The search looks through every key and its help text, and opens every line with a match." },
    { HL_TEXT, NULL, "Drag the gap between the list and the panel on its right to share the width between them." },
    { HL_TEXT, NULL, "Value is what the game plays, Default the mod's own. An AI setting shows its base value, and in "
                     "brackets only where easy or hard plays another: off (hard: on)." },
    { HL_HEAD, NULL, "The looks of a value" },
    { HL_BOLD, "changed", "Not the default: your file sets a value of its own, or easy or hard plays another." },
    { HL_GREY, "the default", "The value is the mod's default (whether your file has the key or not)." },
    { HL_GAME, "attack_on_contact", "The key only sets one of the game's own values directly, no code of the mod "
                                    "around it. The Default column names the game's own (game: 71%)." },
    { HL_GAME, "the game's (71%)", "The value is the game's own: the key only sets one of the game's values, and this "
                                   "one leaves it as the unmodded game has it; pale while it is the default too." },
    { HL_WARN, "outside its range", "Outside its usual range: the game uses it anyway. Allowed, but likely not what "
                                    "you meant - the panel on the right says why." },
    { HL_MISTAKE, "a mistake", "A value that can't be used (no number, a name the list doesn't have ...): the game "
                               "plays the default instead, and its log says so." },
    { HL_OVERRULED, "on", "A master's child whose value its master overrules: set on, but it plays off - or a number "
                          "that plays its default. The value stays yours to set; the master's word decides whether it counts." },
    { HL_FORCED, "off", "A master's child set off that its master turns on (default | file, a child on by default)." },
    { HL_HEAD, NULL, "Changing a setting" },
    { HL_TEXT, NULL, "A value is changed in its Value cell: a check box (click it, or press Space), a list, or a text "
                     "field (click it, or press Enter or F2 on the selected line; Enter, Esc or the arrow keys go back "
                     "to the list, Esc undoing the typing). On the right the setting's help, the comment over "
                     "its key in the mod's ageofai.ini, under what a value of it has to say." },
    { HL_TEXT, NULL, "An AI setting opens to an easy and a hard line: empty, they play its [ai_base] value (the medium AI "
                     "always does)." },
    { HL_TEXT, NULL, "A text field takes arithmetic, as the file does: 35%, 2 * 60, min(10, 4 * 3). It is checked as "
                     "you type." },
    { HL_TEXT, NULL, "A colour has a button in its colour before its field: click it (or press Space on the line) for the "
                     "colour picker. The field takes the colour as #RRGGBB, or none (struck through on the button)." },
    { HL_TEXT, NULL, "The < button at the start of the selected line's Default cell (or Delete) puts the mod's default back - "
                     "on an easy or hard line, the [ai_base] value." },
    { HL_TEXT, NULL, "A master setting opens to its children (Movement: improved_unit_movement). default plays each "
                     "child's own default, file each as your file sets it; default | file turns a child on when its "
                     "default or your file has it on, default & file only when both do. A child keeps the value you set "
                     "whichever word: purple or teal (above) marks where the master's word overrules it." },
    { HL_HEAD, NULL, "Saving" },
    { HL_TEXT, NULL, "Save writes only the keys you changed - your file's comments and order stay; a key set to its "
                     "default is taken out, so that it follows the mod's default when an update changes it. The game reads "
                     "ageofai.ini when it starts: a change counts from its next start." },
    { HL_TEXT, NULL, "Keys in your file this version doesn't know (no longer used, or misspelt) are listed at the "
                     "bottom, with a button that removes them." },
    { HL_TEXT, NULL, "Game exe... shows the game's exe: the 4 GB patch, and the way back to the original." },
};

// the help's lines drawn on dc, or only measured (draw 0), w wide: the height they take
internal int help_lines(HDC dc, int w, int draw) {
    int m = dpi_px(16), col = dpi_px(150), y = m;
    SetBkMode(dc, TRANSPARENT);
    for (size_t i = 0; i < sizeof k_help / sizeof *k_help; i++) {
        int look = k_help[i].look, x = m, sh = 0;
        if (look == HL_HEAD && i) y += dpi_px(10);
        if (look >= HL_BOLD) {   // the sample in its look, a tinted cell for a warning and a mistake as in the list
            RECT s = { m, y, m + col - dpi_px(10), y + dpi_px(20) };
            sh = dpi_px(20);
            if (draw && (look == HL_WARN || look == HL_MISTAKE)) {
                HBRUSH b = CreateSolidBrush(look == HL_WARN ? g_pal.tint_warn : g_pal.tint_mistake);
                FillRect(dc, &s, b);
                DeleteObject(b);
            }
            s.left += dpi_px(4);
            SelectObject(dc, look == HL_BOLD ? g_bold : look >= HL_OVERRULED ? g_strike[0] : g_font);
            SetTextColor(dc, look == HL_GAME ? g_pal.game : look == HL_GREY ? g_pal.grey : look == HL_OVERRULED ? g_pal.overruled
                         : look == HL_FORCED ? g_pal.forced : g_pal.text);
            if (draw) DrawTextA(dc, k_help[i].sample, -1, &s, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
            x = m + col;
        }
        SelectObject(dc, look == HL_HEAD ? g_bold : g_font);
        SetTextColor(dc, g_pal.text);
        RECT r = { x, y + (sh ? dpi_px(2) : 0), w - m, y };
        DrawTextA(dc, k_help[i].text, -1, &r, DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
        int th = r.bottom - r.top + (sh ? dpi_px(2) : 0);
        r.right = w - m;
        if (draw) DrawTextA(dc, k_help[i].text, -1, &r, DT_WORDBREAK | DT_NOPREFIX);
        y += (th > sh ? th : sh) + dpi_px(6);
    }
    return y + m - dpi_px(6);
}

internal void help_close(void) {
    if (!g_help_wnd) return;
    EnableWindow(g_wnd, TRUE);   // before the help goes, so the main window is the one activated
    DestroyWindow(g_help_wnd);
}

internal LRESULT CALLBACK help_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        RECT rc;
        HDC dc = BeginPaint(w, &ps);
        GetClientRect(w, &rc);
        HFONT old = (HFONT)SelectObject(dc, g_font);
        help_lines(dc, rc.right, 1);
        SelectObject(dc, old);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_COMMAND: if (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL) help_close(); return 0;
    case WM_CLOSE: help_close(); return 0;
    case WM_DESTROY: g_help_wnd = NULL; return 0;
    }
    return DefWindowProcA(w, msg, wp, lp);
}

internal void help_open(void) {
    if (g_help_wnd) { SetForegroundWindow(g_help_wnd); return; }
    static int registered;
    if (!registered) {
        WNDCLASSA wc = { 0 };
        wc.lpfnWndProc = help_proc;
        wc.hInstance = GetModuleHandleA(NULL);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = g_pal.b_field;
        wc.lpszClassName = "AimodConfigHelp";
        RegisterClassA(&wc);
        registered = 1;
    }
    int w = dpi_px(640), bh = dpi_px(28), m = dpi_px(16);
    HDC dc = GetDC(NULL);
    HFONT old = (HFONT)SelectObject(dc, g_font);
    int h = help_lines(dc, w, 0) + bh + m;
    SelectObject(dc, old);
    ReleaseDC(NULL, dc);
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    RECT r = { 0, 0, w, h }, main;
    AdjustWindowRect(&r, style, FALSE);
    GetWindowRect(g_wnd, &main);   // centred over the main window
    int ww = r.right - r.left, wh = r.bottom - r.top;
    g_help_wnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "AimodConfigHelp", "Help - " TITLE, style,
                                 (main.left + main.right - ww) / 2, (main.top + main.bottom - wh) / 2, ww, wh, g_wnd,
                                 NULL, GetModuleHandleA(NULL), NULL);
    HWND ok = CreateWindowExA(0, WC_BUTTONA, "Close", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                              w - m - dpi_px(94), h - m - bh, dpi_px(94), bh, g_help_wnd, (HMENU)IDOK,
                              GetModuleHandleA(NULL), NULL);
    SendMessageA(ok, WM_SETFONT, (WPARAM)g_font, TRUE);
    theme_control(ok, WC_BUTTONA);
    theme_window(g_help_wnd);
    EnableWindow(g_wnd, FALSE);
    ShowWindow(g_help_wnd, SW_SHOW);
    SetFocus(ok);
}

internal LRESULT CALLBACK wnd_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE: theme_size(w); if (g_list) layout(); return 0;
    case WM_ERASEBKGND: if (theme_erase(w, (HDC)wp)) return 1; break;
    case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX: case WM_CTLCOLORBTN: {
        LRESULT b = theme_ctlcolor(msg, wp, lp);   // 0: Windows' own
        if (b) return b;
        break;
    }
    case WM_SETCURSOR: {   // the split's arrows over the gap
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(w, &pt);
        if ((HWND)wp == w && LOWORD(lp) == HTCLIENT && on_split(pt.x, pt.y)) { SetCursor(LoadCursor(NULL, IDC_SIZEWE)); return TRUE; }
        break;
    }
    case WM_LBUTTONDOWN:
        if (on_split((short)LOWORD(lp), (short)HIWORD(lp))) { g_dragging = 1; SetCapture(w); }
        return 0;
    case WM_MOUSEMOVE:
        if (g_dragging) {   // the panel from the mouse to the window's right margin
            RECT rc;
            GetClientRect(w, &rc);
            int rw = rc.right - dpi_px(16), pw = rc.right - dpi_px(8) - (short)LOWORD(lp) - dpi_px(4);
            if (rw > 0) g_split = (float)pw / rw;
            layout();
            UpdateWindow(w);
        }
        return 0;
    case WM_LBUTTONUP: if (g_dragging) ReleaseCapture(); return 0;
    case WM_CAPTURECHANGED: g_dragging = 0; return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO *)lp)->ptMinTrackSize.x = dpi_px(900); ((MINMAXINFO *)lp)->ptMinTrackSize.y = dpi_px(600); return 0;
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        if ((id == ED_COMBO && code == CBN_SELCHANGE) || (id == ED_EDIT && code == EN_CHANGE)) editor_changed(id);
        else if (id == ED_COMBO && code == CBN_CLOSEUP) SetFocus(g_list);   // the keys go on with the lines
        else if (id == ID_FILTER && code == EN_CHANGE) fill_list(g_node, 0);
        else if (id == ID_ADVANCED && code == BN_CLICKED) {
            g_show_advanced = SendMessageA(g_advanced, BM_GETCHECK, 0, 0) == BST_CHECKED;
            fill_list(g_node, 1);
        }
        else if (id == ID_GAME) { g_game_mode ^= 1; show_mode(); }
        else if (id == ID_HELP_OPEN) help_open();
        else if (id == ID_GAME_APPLY) game_apply();
        else if (id == ID_GAME_RESTORE) game_restore();
        else if (id == ID_GAME_SETTINGS) game_settings();
        else if (id == ID_REMOVE) { g_remove_unknown = 1; show_unknown(); update_title(); }
        else if (id == ID_SAVE) {
            if (save_file()) { read_file(); show_unknown(); show_mode(); layout(); update_title(); }
        } else if (id == ID_CLOSE || id == IDCANCEL) SendMessageA(w, WM_CLOSE, 0, 0);
        return 0;
    }
    case WM_NOTIFY: {
        NMHDR *n = (NMHDR *)lp;
        if (n->idFrom != ID_LIST) break;
        if (n->code == LVN_ITEMCHANGED) {
            NMLISTVIEW *v = (NMLISTVIEW *)lp;
            if ((v->uChanged & LVIF_STATE) && (v->uNewState & LVIS_SELECTED)) {
                g_btn_item = -1;   // a click on the newly selected line isn't one on its Default button (not drawn yet)
                g_node = (int)v->lParam;
                g_sel = node_kind(v->lParam) == NODE_ENTRY ? (int)v->lParam : -1;
                show_editors();
            }
            return 0;
        }
        // a node opened or closed: a click on its triangle, a double click on it, the right / left arrow key (on a
        // line that is no open node the left key goes to the line that holds it)
        // a click on a flag's Value cell switches it, one on the Default button puts the default back
        if (n->code == NM_CLICK || n->code == NM_DBLCLK) {
            NMITEMACTIVATE *a = (NMITEMACTIVATE *)lp;
            LVHITTESTINFO hit = { a->ptAction, 0, -1, 0, 0 };
            SendMessageA(g_list, LVM_SUBITEMHITTEST, 0, (LPARAM)&hit);
            if (a->iItem >= 0 && a->iItem < g_nvis) {
                LPARAM p = node_param(g_vis[a->iItem].kind, g_vis[a->iItem].id);
                int tri = dpi_px(6) + g_vis[a->iItem].level * dpi_px(14) + dpi_px(16);   // about where the triangle ends
                RECT b;
                reset_rect(a->iItem, &b);
                RECT cell = { LVIR_BOUNDS, 1, 0, 0 }, cb;
                SendMessageA(g_list, LVM_GETSUBITEMRECT, a->iItem, (LPARAM)&cell);
                color_rect(&cell, &cb);
                if (node_kind(p) == NODE_ENTRY && hit.iSubItem == 1 && is_flag(&g_e[p])) flag_toggle((int)p);
                else if (node_kind(p) == NODE_ENTRY && hit.iSubItem == 1 && is_color(&g_e[p]) && PtInRect(&cb, a->ptAction)) {
                    if (n->code == NM_CLICK) pick_color((int)p);
                }
                else if (node_kind(p) == NODE_ENTRY && hit.iSubItem == 1 && n->code == NM_CLICK) editor_start();   // the real one there now
                else if (node_kind(p) == NODE_ENTRY && hit.iSubItem == COLS - 1 && a->iItem == g_btn_item && g_look[p].reset && PtInRect(&b, a->ptAction)) set_default((int)p);
                else if (n->code == NM_DBLCLK || a->ptAction.x < tri) toggle(g_node);
            }
            return 0;
        }
        if (n->code == LVN_KEYDOWN && g_nvis) {
            WORD k = ((NMLVKEYDOWN *)lp)->wVKey;
            int item = (int)SendMessageA(g_list, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
            if (k == VK_RIGHT && is_node(g_node) && !*open_of(g_node)) toggle(g_node);
            else if (k == VK_LEFT && is_node(g_node) && *open_of(g_node)) toggle(g_node);
            else if (k == VK_LEFT && parent_item(item) >= 0) {
                int up = parent_item(item);
                ListView_SetItemState(g_list, up, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                ListView_EnsureVisible(g_list, up, FALSE);
            }
            return 0;
        }
        if (n->code == NM_CUSTOMDRAW) {
            NMLVCUSTOMDRAW *cd = (NMLVCUSTOMDRAW *)lp;
            if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) return CDRF_NOTIFYSUBITEMDRAW;
            if (cd->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM)) return draw_cell(cd);
            if (cd->nmcd.dwDrawStage == (CDDS_ITEMPOSTPAINT | CDDS_SUBITEM)) { draw_cell_after(cd); return CDRF_DODEFAULT; }
        }
        break;
    }
    case WM_CLOSE: if (ask_close()) DestroyWindow(w); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(w, msg, wp, lp);
}

// the shipped ageofai.ini (resource 101), 0-ended
internal char *shipped_text(void) {
    HRSRC r = FindResourceA(NULL, MAKEINTRESOURCEA(101), MAKEINTRESOURCEA(10));   // RT_RCDATA
    HGLOBAL g = r ? LoadResource(NULL, r) : NULL;
    DWORD n = r ? SizeofResource(NULL, r) : 0;
    if (!g || !n) return NULL;
    char *t = (char *)malloc(n + 1);
    memcpy(t, LockResource(g), n);
    t[n] = 0;
    return t;
}

// ageofai_config.exe --settings-file on|off|state ["<game folder>"]: the Game page's button without the window (a
// script, the test runner) - for this program's folder or the one named. What happened in the console it was started
// from; exit 0 done (state: 1 on, 0 off), 1 not done, 2 a mistake in the arguments.
internal int settings_cli(const char *cmd) {
    char what[16] = "", dir[MAX_PATH] = "";
    const char *s = cmd + 15;
    while (*s == ' ') s++;
    int n = 0;
    while (*s && *s != ' ' && n < 15) what[n++] = *s++;
    what[n] = 0;
    while (*s == ' ') s++;
    if (*s) {
        lstrcpynA(dir, *s == '"' ? s + 1 : s, MAX_PATH - 1);
        char *q = strchr(dir, '"');
        if (q) *q = 0;
        if (dir[0] && dir[strlen(dir) - 1] != '\\') lstrcatA(dir, "\\");
    } else game_dir(dir);
    if (AttachConsole(ATTACH_PARENT_PROCESS)) { freopen("CONOUT$", "w", stdout); }
    char lle[MAX_PATH + 32];
    snprintf(lle, sizeof lle, "%s" LLE_FILE, dir);
    int st = lle_state(lle);
    if (!strcmp(what, "state")) { printf("%s: %s\n", lle, st < 0 ? "not readable" : st ? "on (ageofai.dll imported)" : "off"); return st > 0; }
    if (strcmp(what, "on") && strcmp(what, "off")) { printf("usage: ageofai_config --settings-file on|off|state [\"<game folder>\"]\n"); return 2; }
    const char *why = what[1] == 'n' ? lle_patch(dir) : lle_unpatch(dir);
    if (!why && what[1] == 'n' && old_dinput_remove(dir)) printf("%sdinput.dll (the mod's old one) removed\n", dir);
    printf("%s: %s\n", lle, why ? why : what[1] == 'n' ? "on" : "off");
    return why ? 1 : 0;
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show) {
    (void)prev;
    if (cmd && !strncmp(cmd, "--settings-file", 15)) return settings_cli(cmd);
    g_ini_eval = x_const_eval;
    g_ini_eval_vec2 = x_const_vec2;
    g_shipped = shipped_text();
    // the file: the one named on the command line, else ageofai\ageofai.ini in this program's folder (the game folder)
    if (cmd && cmd[0]) {
        lstrcpynA(g_ini_path, cmd[0] == '"' ? cmd + 1 : cmd, sizeof g_ini_path);
        char *q = strchr(g_ini_path, '"');
        if (q) *q = 0;
    } else {
        GetModuleFileNameA(NULL, g_ini_path, sizeof g_ini_path);
        char *s = strrchr(g_ini_path, '\\');
        lstrcpyA(s ? s + 1 : g_ini_path, "ageofai\\ageofai.ini");
    }
    if (GetFileAttributesA(g_ini_path) == INVALID_FILE_ATTRIBUTES) {
        char msg[MAX_PATH + 160], dir[MAX_PATH];
        snprintf(msg, sizeof msg, "%s\nisn't there. Make it with the mod's default settings?\n\n(ageofai_config.exe belongs next to "
                 "Empire Earth.exe; the mod reads ageofai.ini from the folder ageofai there.)", g_ini_path);
        if (!g_shipped || MessageBoxA(NULL, msg, TITLE, MB_YESNO | MB_ICONQUESTION) != IDYES) return 1;
        lstrcpynA(dir, g_ini_path, sizeof dir);   // its folder made first
        char *s = strrchr(dir, '\\');
        if (s) { *s = 0; CreateDirectoryA(dir, NULL); }
        FILE *f = fopen(g_ini_path, "wb");
        if (!f || fwrite(g_shipped, 1, strlen(g_shipped), f) != strlen(g_shipped)) {
            if (f) fclose(f);
            MessageBoxA(NULL, "The file could not be written.", TITLE, MB_OK | MB_ICONERROR);
            return 1;
        }
        fclose(f);
    }
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);
    theme_init(g_ini_path);
    HDC dc = GetDC(NULL);
    g_dpi = GetDeviceCaps(dc, LOGPIXELSY) / 96.0f;
    ReleaseDC(NULL, dc);
    NONCLIENTMETRICSA ncm;
    memset(&ncm, 0, sizeof ncm);
    ncm.cbSize = sizeof ncm;
    SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
    g_font = CreateFontIndirectA(&ncm.lfMessageFont);
    ncm.lfMessageFont.lfWeight = FW_BOLD;
    g_bold = CreateFontIndirectA(&ncm.lfMessageFont);
    ncm.lfMessageFont.lfStrikeOut = 1;
    g_strike[1] = CreateFontIndirectA(&ncm.lfMessageFont);
    ncm.lfMessageFont.lfWeight = FW_NORMAL;
    g_strike[0] = CreateFontIndirectA(&ncm.lfMessageFont);
    g_mono = CreateFontA(ncm.lfMessageFont.lfHeight, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");
    make_pages();
    make_groups();
    read_file();

    WNDCLASSA wc = { 0 };
    wc.style = CS_HREDRAW | CS_VREDRAW;   // a resize paints the whole window
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = g_pal.b_back;
    wc.hIcon = LoadIconA(inst, MAKEINTRESOURCEA(1));
    wc.lpszClassName = "AimodConfig";
    RegisterClassA(&wc);
    g_wnd = CreateWindowExA(0, wc.lpszClassName, TITLE, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT,
                            dpi_px(1180), dpi_px(760), NULL, NULL, inst, NULL);
    theme_window(g_wnd);
    create_controls();
    show_unknown();
    layout();
    fill_list(-1, 0);
    ShowWindow(g_wnd, show);
    SetFocus(g_list);
    MSG m;
    while (GetMessageA(&m, NULL, 0, 0) > 0) {
        if (m.message == WM_KEYDOWN && m.wParam == VK_F1 && !g_help_wnd) { help_open(); continue; }   // wherever the focus is
        if (g_help_wnd && IsDialogMessageA(g_help_wnd, &m)) continue;   // Esc and Enter close it
        if (IsDialogMessageA(g_wnd, &m)) continue;
        TranslateMessage(&m);
        DispatchMessageA(&m);
    }
    return 0;
}
