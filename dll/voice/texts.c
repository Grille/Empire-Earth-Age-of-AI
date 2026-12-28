// TEXTS: the mod's own words, from <game>\ageofai\personalities\mod\: system.eeai - the system lines the player reads, system = {
// ... }; prompt.eeai - the language model's instructions, prompt = { ... }, the last layer of every personality
// (persona.c FILES): a personality's own prompt = { ... } and its other layers' come first (tpl_find). English (the
// model is told which language to answer in). The files are part of the mod like the DLL: every key the code asks for
// must be in them (a missing one is a mistake, told when they are read); without them (or without computer.eeai) the
// mod says nothing - no personalities, no AI voice, no AI diplomacy (g_texts_missing). In braces: expressions, as in
// the personalities' lines - {me}, {them}, {them.epoch}, {opinion} (expr.c) - and a few texts only the code has
// ({tribute}, {terms}, ...: k_sys, k_tpl); an unknown one writes nothing (logged). "\n" in a value is a line break.
// The names outside the records (vars) are expressions for the texts: system.eeai's for what the player reads (a
// personality's own first), those of the file a prompt text comes from for the prompts. Included by eeaimod.c after
// persona.c.
// THE KEYS the code asks for - their texts are in the files only (mod/system.eeai, mod/prompt.eeai, a
// personality's prompt = { }): each key with the placeholders the code fills in it ({tribute}, {url} ...;
// the game's values - {me}, {minutes} - and the files' names are no placeholders)
struct text_key { const char *key, *ph; };
// k_sys: the system lines the player reads (mod/system.eeai)
internal const struct text_key k_sys[] = {
    { "now_enemy", "" }, { "now_ally", "" }, { "now_neutral", "" }, { "now_vassal", "" }, { "now_lord", "" }, { "vassal_ask_lord", "" }, { "vassal_truce", "" }, { "peace_mediated", "" }, { "mediated_broken", "" }, { "vassal_war", "names" }, { "vassal_peace", "names" }, { "diplo_vassal", "" }, { "first_contact", "" }, { "offer_by_stance", "" },
    { "block_peace", "ally" }, { "block_unity", "ally" }, { "veto_own", "ally" }, { "veto_block", "ally" },
    { "alliance_offer", "" }, { "capitulation", "tribute" }, { "capitulation_share", "tribute share" }, { "peace_offer", "" }, { "protection_offer", "" }, { "protection_offer_share", "share" }, { "vassal_demand", "" }, { "vassal_demand_share", "share" }, { "tribute_sent", "tribute" }, { "spoils_share", "tribute" }, { "spoils_resented", "" },
    { "victory_vassals", "" }, { "victory_none", "" }, { "victory_not_yet", "names" }, { "chat_unread", "" },
    { "chat_unanswered", "" }, { "chat_filtered", "" }, { "chat_nobody", "" }, { "chat_who", "names" },
    { "chat_down", "url" }, { "chat_busy", "" }, { "llm_down", "url error" }, { "llm_failed", "error" },
    { "llm_wait", "" }, { "llm_wait_down", "url" }, { "food", "" }, { "wood", "" },
    { "stone", "" }, { "gold", "" }, { "iron", "" }, { "nothing", "" }, { "of_income", "" }, { "opinion1", "" }, { "opinion2", "" },
    { "opinion3", "" }, { "opinion4", "" }, { "opinion5", "" },
};
#define N_SYS (int)(sizeof k_sys / sizeof *k_sys)
#include "texts_prompt.h"   // k_tpl: the language model's instructions
#define N_TPL (int)(sizeof k_tpl / sizeof *k_tpl)
internal char *g_sys_base[N_SYS];
internal int g_texts_loaded;

internal int text_index(const struct text_key *t, int n, const char *key) {
    for (int i = 0; i < n; i++) if (!strcmp(t[i].key, key)) return i;
    return -1;
}
internal void texts_dir(char *dir) {
    ai_folder("mod" OS_SEP, dir);   // <game>\ageofai\personalities\mod\, [general] ai_dir or [autotest] ai_dir - through its links
}
internal int g_texts_sys_n, g_texts_var_n;   // keys read (log)
// mod/system.eeai: system = { strings }, names (vars) - the format: expr.c THE TEXT FILES
internal void texts_key(void *arg, const char *sec, const char *key, struct tval *v, struct tlex *l) {
    (void)arg;
    if (!*sec) {
        if (!strcmp(key, "include") || !strcmp(key, "register_personality")) { tl_error(l, "include() and register_personality() are for the personalities"); return; }
        xvars_set(&g_vars_sys, key, v->src);
        g_texts_var_n++;
        return;
    }
    if (strcmp(sec, "system") && !x_code_record(sec)) {   // a record of the file's own: its members names (colors.dark)
        char k[200];
        snprintf(k, sizeof k, "%s.%s", sec, key);
        xvars_set(&g_vars_sys, k, v->src);
        g_texts_var_n++;
        return;
    }
    if (strcmp(sec, "system")) { tl_error(l, "a record this file can't have (system takes its texts)"); return; }
    int i = text_index(k_sys, N_SYS, key);
    if (i < 0) { tl_error(l, "an unknown key"); return; }
    if (v->kind != TV_STRING) { tl_error(l, "a string expected (\"...\")"); return; }
    free(g_sys_base[i]);
    g_sys_base[i] = os_strdup(v->text);
    g_texts_sys_n++;
}
internal void texts_file(void) {
    char path[MAX_PATH];
    texts_dir(path);
    os_strcat(path, "system.eeai");
    char *text = read_text_acp(path);
    if (!text) { x_error("mod/system.eeai: no such file - the mod says nothing"); g_texts_missing = 1; return; }
    g_vars_sys.ns = x_nsref_of("mod/system.eeai");   // its namespace (aoai.system): word.vassal is aoai.word's
    x_view_begin();   // what the system lines find: its own names (g_vars_sys), its namespace's, its usings'
    x_view_file("mod/system.eeai");
    tfile_parse_at(path, "mod/system.eeai", text, texts_key, NULL);
    x_view_end();
    free(text);
    for (int i = 0; i < N_SYS; i++) if (!g_sys_base[i]) x_error("mod/system.eeai: no text for %s", k_sys[i].key);
}
// THE PROMPTS: mod/prompt.eeai is read as a layer (persona.c lib_get into g_prompt), its prompt = { ... } as any
// personality's (persona_key): a text by key, kept in the file's persona
internal int tpl_key(const char *key) { return text_index(k_tpl, N_TPL, key); }
internal void persona_prompt_key(struct persona *p, const char *key, struct tval *v, struct tlex *l) {
    int i = tpl_key(key);
    if (i < 0) { tl_error(l, "an unknown prompt key"); return; }
    if (v->kind != TV_STRING) { tl_error(l, "a string expected (\"...\")"); return; }
    if (!p->prompt) p->prompt = calloc(N_TPL, sizeof *p->prompt);
    free(p->prompt[i]);
    p->prompt[i] = os_strdup(v->text);
}
internal void prompt_check(const struct persona *p) {   // mod/prompt.eeai: a text for every key
    for (int i = 0; i < N_TPL; i++) if (!p->prompt || !p->prompt[i]) x_error("mod/prompt.eeai: no text for %s", k_tpl[i].key);
}
// the text of prompt key for the model of AI pl: its personality's own, else the first of its layers' (mod/prompt.eeai
// the last); *vars: the names it is filled with - those of the file it came from (with its layers')
internal const char *tpl_find(ee_player *pl, const char *key, const struct xvars **vars) {
    const struct persona *p = persona_of(pl);
    if (!p) p = g_has_computer ? &g_computer : &g_prompt;   // an AI without a personality, a human player
    int i = tpl_key(key);
    if (i < 0) x_error("eeaimod: no prompt key %s", key);
    for (int l = -1; i >= 0 && l < p->nlayer && layer_counts(p, l, ST_PROMPT); l++) {
        const struct persona *q = l < 0 ? p : p->layer[l];
        if (q->prompt && q->prompt[i]) { *vars = &q->vars; return q->prompt[i]; }
    }
    *vars = &g_prompt.vars;
    return key;   // no such key, or none in mod/prompt.eeai (told when it was read)
}
internal const char *tpl_text(ee_player *pl, const char *key) { const struct xvars *v; return tpl_find(pl, key, &v); }
// expr.c x_name_check: the placeholders the code fills for a key (k_sys, k_tpl; a situation's description, sit_ and
// pair_, and a personality's line: {tribute}, {tribute_total} - line_ctx_init, llm_subst); for the names (vars: they
// may serve any key) and the rest: all of them
internal const char *x_code_placeholders(const char *file, const char *sec, const char *key) {
    static char one[400], all[2000];
    if (!all[0]) {
        os_strcpy(all, " tribute tribute_total ");
        for (int t = 0; t < 2; t++)
            for (int i = 0; i < (t ? N_TPL : N_SYS); i++) {
                const char *ph = t ? k_tpl[i].ph : k_sys[i].ph;
                for (const char *w = ph; *w; ) {
                    int n = (int)strcspn(w, " ");
                    char x[48];
                    snprintf(x, sizeof x, " %.*s ", n < 40 ? n : 40, w);
                    if (!strstr(all, x) && strlen(all) + n + 2 < sizeof all) os_strcat(all, x + 1);
                    w += n;
                    while (*w == ' ') w++;
                }
            }
    }
    (void)file;
    int sys = !strcmp(sec, "system"), tpl = !strcmp(sec, "prompt");   // system: only mod/system.eeai has it
    if (sys || tpl) {
        int i = sys ? text_index(k_sys, N_SYS, key) : text_index(k_tpl, N_TPL, key);
        int sit = tpl && (!strncmp(key, "sit_", 4) || !strncmp(key, "pair_", 5));
        os_sprintf(one, " %s %s", i < 0 ? "" : sys ? k_sys[i].ph : k_tpl[i].ph, sit ? "tribute tribute_total " : "");
        return one;
    }
    if (!strcmp(sec, "lines")) return " tribute tribute_total ";   // a personality's line (line_ctx_init)
    return all;
}
// the names the code guarantees for a key (g_x_host.has; !them: nobody there): lord where only a vassal's texts are said (diplo.c: is_vassal;
// diplo_vassal the diplomacy screen's vassal rows)
internal const char *x_code_has(const char *file, const char *sec, const char *key) {
    (void)file;
    if (!*sec && !strcmp(key, "on_second()")) return " !them ";   // of no one (persona.c ON_SECOND)
    if (!strcmp(sec, "system") && (!strcmp(key, "vassal_ask_lord") || !strcmp(key, "vassal_war") || !strcmp(key, "vassal_peace") || !strcmp(key, "diplo_vassal"))) return " lord ";
    if (!strcmp(sec, "prompt") && !strcmp(key, "terms_vassal")) return " lord ";
    if (!os_strcmpi(file, "language.eeai") && !strcmp(sec, "vassal_of")) return " lord ";   // used in diplo_vassal only
    return NULL;
}
// LANGUAGE.EEAI (base/words.c): a record per word, its entries the languages. The game's language's text or, while that
// isn't there, the English goes to word() and to the system lines' and personalities' names, word.vassal (those take
// expressions, so "Vassal of {lord}" is filled where such a name is used; {1} {2} are word_fill's).
// A word may be another's instead of a record of its own - map_forest_size = size: that word in every language,
// translated once where one word serves several places (a plain noun; a value that agrees with its noun - Small,
// Strong - stays a record per place, its translations differ by the noun's gender). Inside the file the words are its
// names as written (its view: only itself); from outside it word.size.
internal uint8_t g_word_own[N_WORDS], g_word_en[N_WORDS], g_word_rec[N_WORDS];
internal uint8_t g_word_told[N_WORDS];   // a mistake told in its line already: not again as one without English
internal int16_t g_word_alias[N_WORDS];   // the word this one is, +1 (0: none)
internal int g_word_alias_line[N_WORDS];
internal char *g_word_src[N_WORDS];       // the chosen text's source, for word.<name> (a word another one is)
internal const struct xnsref *g_word_ns;   // language.eeai's: namespace aoai.word
internal void words_alias(int i, const char *to, struct tlex *l) {
    int j = word_index(to);
    g_word_told[i] = 1;   // (set again below where it is one)
    if (j < 0) {   // (a name the file doesn't have: told as an unknown name already)
        if (x_var_known(to)) tl_error(l, "no such word: map_forest_size = size (a word of the mod)");
        return;
    }
    if (j == i) { tl_error(l, "a word that is itself"); return; }
    if (g_word_alias[i]) { tl_error(l, "this word is another one already"); return; }
    g_word_alias[i] = (int16_t)(j + 1);
    g_word_alias_line[i] = l->line;
    g_word_told[i] = 0;
}
internal void words_key(void *arg, const char *sec, const char *key, struct tval *v, struct tlex *l) {
    (void)arg;
    if (!*sec && word_index(key) >= 0) {   // map_forest_size = size
        const char *s = v->src;
        size_t k = strspn(s, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_");
        g_word_told[word_index(key)] = 1;
        if (v->kind == TV_EXPR && !strncmp(s, "word.", 5)) { tl_error(l, "word. is how other files name the words - here a word is named as written: map_forest_size = size"); return; }
        if (v->kind != TV_EXPR || !k || s[k]) { tl_error(l, "a word's record, or the name of another word: map_forest_size = size"); return; }
        words_alias(word_index(key), s, l);
        return;
    }
    if (!*sec || strchr(sec, '.')) { tl_error(l, "this file has records: a_word = { en = \"...\", de = \"...\" } - or a word another one is: map_forest_size = size"); return; }
    int i = word_index(sec);
    if (i < 0) { tl_error(l, "a word the mod doesn't use"); return; }
    g_word_rec[i] = 1;
    if (v->kind != TV_STRING) { tl_error(l, "a string expected (\"...\")"); return; }
    char tag[16];   // pt_br in the file (a name has no -): the game's pt-br
    os_strcpyn(tag, key, sizeof tag);
    for (char *s = tag; *s; s++) if (*s == '_') *s = '-';
    size_t r = 0, n = sizeof k_lang_alias / sizeof *k_lang_alias;
    while (r < n && strcmp(tag, k_lang_alias[r][0])) r++;
    if (r == n) { tl_error(l, "no language of the game: de en fr es it pl pt_br ru ko zh_cn zh_tw"); return; }
    int en = !strcmp(tag, "en"), own = lang_matches(tag);
    g_word_en[i] |= (uint8_t)en;
    if (own || (en && !g_word_own[i])) {
        word_set(i, v->text);
        x_ns_put(g_word_ns, k_words[i], v->src);   // aoai.word.<name>: the other files' word.vassal (expr.c NAMESPACES)
        free(g_word_src[i]);
        g_word_src[i] = os_strdup(v->src);
        g_word_own[i] = (uint8_t)own;
    }
}
internal void words_read_file(const char *path, const char *shown) {
    os_strcpyn(g_words_path, path, sizeof g_words_path);
    char *text = read_text_acp(path);
    if (!text) { x_error("%s: no such file - the mod's words on the game's screens are their keys", shown); return; }
    memset(g_word_alias, 0, sizeof g_word_alias);
    memset(g_word_rec, 0, sizeof g_word_rec);
    memset(g_word_told, 0, sizeof g_word_told);
    x_scan_ensure();   // (the other files scanned first: a later first scan would forget this one)
    x_scan_file("language.eeai", text);
    g_word_ns = x_nsref_of("language.eeai");
    if (strcmp(g_word_ns->ns, "aoai.word")) x_error("%s: namespace aoai.word at its top - the words are aoai.word's (word.vassal)", shown);
#ifdef EE_MOD_NATIVE
    // (OpenEE64: this PC's file in this PC's language, never the game's synced files - no decision reads them, expr.c
    // xe_ident. The namespace the words belong in, not the one a wrong file names: that one's other names stay usable)
    os_strcpyn(g_x_ns_pc, "aoai.word", sizeof g_x_ns_pc);
#endif
    x_view_begin();   // what the file sees: its own words, by their names (map_forest_size = size) - no other file's
    x_view_file("language.eeai");
    tfile_parse_at(path, shown, text, words_key, NULL);
    x_view_end();
    free(text);
    int own = 0, shared = 0;
    for (int i = 0; i < N_WORDS; i++) {   // a word another one is: that one's text, whatever order the file has them in
        if (!g_word_alias[i]) continue;
        int t = i, steps = 0;
        while (g_word_alias[t] && steps++ <= N_WORDS) t = g_word_alias[t] - 1;
        if (g_word_rec[i]) x_error("%s:%d: %s is another word and has a record too - one of them", shown, g_word_alias_line[i], k_words[i]);
        else if (g_word_alias[t]) x_error("%s:%d: %s: words that are each other, round in a circle", shown, g_word_alias_line[i], k_words[i]);
        else if (!g_word_en[t]) x_error("%s:%d: %s is %s, which has no English (en)", shown, g_word_alias_line[i], k_words[i], k_words[t]);
        else {
            word_set(i, g_word[t]);
            if (g_word_src[t]) x_ns_put(g_word_ns, k_words[i], g_word_src[t]);
            g_word_en[i] = 1;
            g_word_own[i] = g_word_own[t];
            shared++;
            continue;
        }
        g_word_en[i] = 1;   // (told already)
    }
    for (int i = 0; i < N_WORDS; i++) {
        if (!g_word_en[i] && !g_word_told[i]) x_error("%s: no English (en) for %s", shown, k_words[i]);
        own += g_word_own[i];
    }
    if (g_log) fprintf(g_log, "# language: %s %d words (%d another's), %d in language '%s', the rest English\n", shown, N_WORDS, shared, own, g_lang);
}
internal void words_read(void) {   // beside ageofai.ini (a test's: the shipped config\'s)
    char path[MAX_PATH];
    os_strcpyn(path, g_aimod_ini, sizeof path - 16);
    char *slash = strrchr(path, OS_SEP_C);
    os_strcpy(slash ? slash + 1 : path, "language.eeai");
    words_read_file(path, "language.eeai");
}
#ifdef EE_MOD_NATIVE
// OpenEE64: what the texts were made of forgotten, as a program has it before it read them - a game's personalities
// read again (persona.c persona_reload): mod/system.eeai's texts and names, the words' choices (language.eeai is read
// again: its names went with the namespaces' tables), a file's prompt texts (persona_free)
internal void texts_forget(void) {
    for (int i = 0; i < N_SYS; i++) { free(g_sys_base[i]); g_sys_base[i] = NULL; }
    xvars_free(&g_vars_sys);
    g_texts_loaded = 0;
    g_texts_sys_n = g_texts_var_n = 0;
    for (int i = 0; i < N_WORDS; i++) { free(g_word_src[i]); g_word_src[i] = NULL; }
    memset(g_word_own, 0, sizeof g_word_own);
    memset(g_word_en, 0, sizeof g_word_en);
    memset(g_word_alias_line, 0, sizeof g_word_alias_line);
}
#endif
internal void prompt_free(struct persona *p) {
    for (int i = 0; p->prompt && i < N_TPL; i++) free(p->prompt[i]);
    free(p->prompt);
    p->prompt = NULL;
}
internal void texts_load(void) {
    if (g_texts_loaded) return;
    g_texts_loaded = 1;
    texts_file();
    if (g_log) fprintf(g_log, "# texts: mod/system.eeai %d keys, %d names (vars)\n", g_texts_sys_n, g_texts_var_n);
}
// a system line's text: mod/system.eeai's (the key itself when it has none - told when it was read)
internal const char *sys_text(const char *key) {
    texts_load();
    int i = text_index(k_sys, N_SYS, key);
    return i >= 0 && g_sys_base[i] ? g_sys_base[i] : key;
}
// out = tmpl filled (x_fill, with these names - vars): its expressions - {me}, {them.epoch}, {opinion} - for pl speaking to
// other (NULL: the local player; in a system line the reader) with third as enemy, and the few texts only the code has
// - {tribute}, {terms} ... - from the name/value pairs (NULL-terminated). None of those may have a value's name: it
// would hide that value ({epoch} the other's here, mine in a line) - such a pair is a mistake. Returns the length.
internal void *g_xc_pl, *g_xc_other;   // tput: who llm_system's pieces are for
internal int tsubv_vars(char *out, int cap, const char *tmpl, ee_player *pl, ee_player *other, ee_player *third, va_list ap0,
                      const struct xvars *vars) {
    const char *pn[24], *pv[24];
    int np = 0;
    va_list ap;
    va_copy(ap, ap0);
    for (const char *n; np < 24 && (n = va_arg(ap, const char *)) != NULL; np++) {
        const char *v = va_arg(ap, const char *);
        if (g_x_host.is_value(n)) x_error("{%s}: a placeholder with the name of a value (eeaimod)", n);
        pn[np] = n;
        pv[np] = v ? v : "";
    }
    va_end(ap);
    struct xctx c = { 0 };
    c.pl = pl;
    c.other = other;
    c.third = third;
    c.pn = pn; c.pv = pv; c.np = np;
    c.vars[0] = vars;
    return x_fill(out, cap, tmpl, &c);
}
// a prompt piece (key) filled for pl speaking to other - pl's model is the one told it (tpl_find: its personality's)
internal int tsub(char *out, int cap, const char *key, ee_player *pl, ee_player *other, ...) {
    const struct xvars *vars;
    const char *tmpl = tpl_find(pl, key, &vars);
    va_list ap;
    va_start(ap, other);
    int n = tsubv_vars(out, cap, tmpl, pl, other, NULL, ap, vars);
    va_end(ap);
    return n;
}
// a prompt piece for pl speaking to other, third the enemy
internal int tsub3(char *out, int cap, const char *key, ee_player *pl, ee_player *other, ee_player *third, ...) {
    const struct xvars *vars;
    const char *tmpl = tpl_find(pl, key, &vars);
    va_list ap;
    va_start(ap, third);
    int n = tsubv_vars(out, cap, tmpl, pl, other, third, ap, vars);
    va_end(ap);
    return n;
}
// a system line about AI pl (me) for the reader other (them; NULL: the local player), third the enemy, filled (4
// rotating buffers: a few may be in use at once)
internal const char *sysf(const char *key, ee_player *pl, ee_player *other, ee_player *third, ...) {
    static char buf[4][512];
    static int k;
    char *out = buf[k++ & 3];
    va_list ap;
    va_start(ap, third);
    tsubv_vars(out, sizeof buf[0], sys_text(key), pl, other, third, ap, &g_vars_sys);
    va_end(ap);
    return out;
}
// append a prompt piece to t (cap bytes, *o used), filled for g_xc_pl towards g_xc_other - with a space between it and
// what is there (the ini trims its values), not before a line break or punctuation
internal void tput(char *t, int *o, int cap, const char *key, ...) {
    if (*o >= cap - 2) return;
    const struct xvars *vars;
    const char *p = tpl_find(g_xc_pl, key, &vars);
    if (*o && t[*o - 1] != ' ' && t[*o - 1] != '\n' && *p && *p != ' ' && *p != '\n' && !strchr(".,;:)", *p)) t[(*o)++] = ' ';
    va_list ap;
    va_start(ap, key);
    *o += tsubv_vars(t + *o, cap - *o, p, g_xc_pl, g_xc_other, NULL, ap, vars);
    va_end(ap);
}
internal const char *tnum(char *buf, int n) { os_sprintf(buf, "%d", n); return buf; }

// TEXTS CORPUS (texts corpus): every expression of the text files worked out, for comparing two builds of the
// engine (docs/testing.md "Text engine comparison") - the personalities' lines, vars, decide, colours and style,
// the system lines and prompt pieces filled, ageofai.ini's numbers; each for every AI speaking to every other player,
// the generators set to fixed values before each one and put back after (the game goes on as if nothing happened).
// One line each: what was worked out, whether it worked, its value (text, number, weight, items) and the generators'
// state after it (the draws it made).
internal FILE *g_corpus;
internal void corpus_esc(const char *s) {
    for (; *s; s++) {
        if (*s == '\n') fputs("\\n", g_corpus);
        else if (*s == '\\') fputs("\\\\", g_corpus);
        else fputc(*s, g_corpus);
    }
}
internal char g_corpus_msgs[2048];   // the mistakes' messages of one evaluation (x_error, g_x_capture)
internal void corpus_begin(void) { g_corpus_msgs[0] = 0; g_x_capture = g_corpus_msgs; g_x_capture_cap = sizeof g_corpus_msgs; }
internal void corpus_end(void) {
    g_x_capture = NULL;
    if (g_corpus_msgs[0]) { fputs(" msgs ", g_corpus); corpus_esc(g_corpus_msgs); }
    fputc('\n', g_corpus);
}
internal void corpus_val(const char *tag, const struct xval *v, int ok, int failed) {
    char t[XVAL_CAP];
    fprintf(g_corpus, "%s | ok %d failed %d", tag, ok, failed);
    if (ok && v->w) {
        xto_text(v, t, sizeof t);
        fprintf(g_corpus, " w %d n %d:%.9g s %d pl %d [", v->w, v->has_n, v->has_n ? v->n : 0, v->has_s, v->obj);
        corpus_esc(t);
        fputc(']', g_corpus);
        for (int i = 0; i < v->ln; i++) { xto_text(xl_at(v, i), t, sizeof t); fputs(i ? " | " : " items: ", g_corpus); corpus_esc(t); }
    }
    fprintf(g_corpus, " rnd %08x %08x", g_rnd, g_rnd_game);
}
internal void corpus_eval(const char *tag, const char *src, ee_player *pl, ee_player *other, ee_player *third, const struct xvars *own, int game, int nogame) {
    if (!src) return;
    uint32_t r0 = g_rnd, g0 = g_rnd_game;
    g_rnd = 0x13579BDFu; g_rnd_game = 0x2468ACE0u;
    struct line_ctx l;
    line_ctx_init(&l, pl, other, third);
    l.c.vars[1] = own;
    l.c.game = game;
    l.c.nogame = nogame;
    if (nogame) { l.c.pl = l.c.other = l.c.third = NULL; l.c.np = 0; }
    struct xval v;
    corpus_begin();
    int ok = x_eval(src, &l.c, &v);
    corpus_val(tag, &v, ok, l.c.failed);
    corpus_end();
    g_rnd = r0; g_rnd_game = g0;
}
internal void corpus_fill(const char *tag, const char *tmpl, ee_player *pl, ee_player *other, ee_player *third, const struct xvars *vars) {
    static const char *pn[200], *pv[200];
    static char names[200][48];
    static int np = -1;
    if (np < 0) {   // every placeholder the code fills somewhere, as "<name>"
        np = 0;
        const char *all = x_code_placeholders("", "", "");
        for (const char *s = all; *s && np < 200; ) {
            while (*s == ' ') s++;
            int k = (int)strcspn(s, " ");
            if (k && k < 40) { names[np][0] = 0; os_strcpyn(names[np], s, k + 1); pn[np] = names[np]; np++; }
            s += k;
        }
        static char vals[200][48];
        for (int i = 0; i < np; i++) { os_sprintf(vals[i], "<%s>", names[i]); pv[i] = vals[i]; }
    }
    uint32_t r0 = g_rnd, g0 = g_rnd_game;
    g_rnd = 0x13579BDFu; g_rnd_game = 0x2468ACE0u;
    struct xctx c = { 0 };
    c.pl = pl; c.other = other; c.third = third;
    c.pn = pn; c.pv = pv; c.np = np;
    c.vars[0] = vars;
    static char out[8192];
    corpus_begin();
    x_fill(out, sizeof out, tmpl, &c);
    g_x_capture = NULL;
    fprintf(g_corpus, "%s | failed %d [", tag, c.failed);
    corpus_esc(out);
    fprintf(g_corpus, "] rnd %08x %08x", g_rnd, g_rnd_game);
    corpus_end();
    g_rnd = r0; g_rnd_game = g0;
}
internal void texts_corpus(char *out, const char *path) {
    texts_load();
    g_corpus = os_fopen(path, "wb");
    if (!g_corpus) { REPLY("error: cannot write %s\n", path); return; }
    int np = nplayers(), n0 = 0;
    void *pls[PLAYER_SLOTS];
    for (int j = 1; j < np && j < PLAYER_SLOTS; j++) pls[j] = player_at(j);
    char tag[200];
    for (int pi = -1; pi < g_npersonas; pi++) {   // mod/computer.eeai, then the personalities
        struct persona *p = pi < 0 ? &g_computer : &g_personas[pi];
        const char *pf = p->file;
        os_sprintf(tag, "%s color", pf);
        corpus_eval(tag, p->color, NULL, NULL, NULL, &p->vars, 0, 1);
        for (int k = 0; k < p->nstyle; k++) { os_sprintf(tag, "%s style %s", pf, p->style_key[k]); corpus_eval(tag, p->style_val[k], NULL, NULL, NULL, &p->vars, 1, 1); }
        ee_player *ai = NULL;   // its lines read its own fields, whoever speaks them (persona.c THE CORPUS'S INSTANCE)
        for (int a = 1; a < np && a < PLAYER_SLOTS && !ai; a++) if (g_players[a] && pls[a]) ai = pls[a];
        persona_corpus_as(p, ai);
        for (int a = 1; a < np && a < PLAYER_SLOTS; a++) {
            if (!g_players[a] || !pls[a]) continue;
            for (int b = 1; b < np && b < PLAYER_SLOTS; b++) {
                if (b == a || !pls[b]) continue;
                ee_player *third = NULL;
                for (int t = 1; t < np && t < PLAYER_SLOTS && !third; t++) if (t != a && t != b && pls[t]) third = pls[t];
                for (int k = 0; k < L_N; k++) {
                    snprintf(tag, sizeof tag, "%s P%d>P%d line %s", pf, a, b, k_lines[k].key);
                    corpus_eval(tag, p->line[k], pls[a], pls[b], third, &p->vars, 0, 0);
                }
                for (int k = 0; k < p->vars.n; k++) {
                    if (strchr(p->vars.key[k], '(')) continue;
                    snprintf(tag, sizeof tag, "%s P%d>P%d vars %s", pf, a, b, p->vars.key[k]);
                    corpus_eval(tag, p->vars.val[k], pls[a], pls[b], third, &p->vars, 0, 0);
                }
                for (int k = 0; k < D_N; k++) {
                    snprintf(tag, sizeof tag, "%s P%d>P%d decide %s", pf, a, b, k_decide_keys[k]);
                    corpus_eval(tag, p->decide[k], pls[a], pls[b], third, &p->vars, 1, 0);
                }
                n0++;
            }
        }
    }
    persona_corpus_as(NULL, NULL);   // what each AI says next: with its own fields
    for (int a = 1; a < np && a < PLAYER_SLOTS; a++) {   // what each AI would say: the line chosen (its source, the situation)
        if (!g_players[a] || !pls[a]) continue;
        for (int b = 1; b < np && b < PLAYER_SLOTS; b++) {
            if (b == a || !pls[b]) continue;
            ee_player *third = NULL;
            for (int t = 1; t < np && t < PLAYER_SLOTS && !third; t++) if (t != a && t != b && pls[t]) third = pls[t];
            for (int k = 0; k < L_N; k++) {
                uint32_t r0 = g_rnd, g0 = g_rnd_game;
                g_rnd = 0x13579BDFu; g_rnd_game = 0x2468ACE0u;
                struct line_ctx l;
                line_ctx_init(&l, pls[a], pls[b], third);
                char buf[512];
                int kk = k, cnt = 0;
                corpus_begin();
                struct persona *p = line_source(pls[a], k, &kk, &l.c, 0, buf, sizeof buf, &cnt);
                snprintf(tag, sizeof tag, "said P%d>P%d %s", a, b, k_lines[k].key);
                fprintf(g_corpus, "%s | %s as %s, one of %d [", tag, p ? p->file : "-",
                        k_lines[kk].key, p ? cnt : 0);
                if (p) corpus_esc(buf);
                fprintf(g_corpus, "] rnd %08x %08x", g_rnd, g_rnd_game);
                corpus_end();
                g_rnd = r0; g_rnd_game = g0;
            }
        }
    }
    for (int a = 1; a < np && a < PLAYER_SLOTS; a++) {
        if (!g_players[a] || !pls[a]) continue;
        for (int b = 1; b < np && b < PLAYER_SLOTS; b++) {
            if (b == a || !pls[b]) continue;
            ee_player *third = NULL;
            for (int t = 1; t < np && t < PLAYER_SLOTS && !third; t++) if (t != a && t != b && pls[t]) third = pls[t];
            for (int k = 0; k < g_vars_sys.n; k++) {
                if (strchr(g_vars_sys.key[k], '(')) continue;
                snprintf(tag, sizeof tag, "mod/system P%d>P%d vars %s", a, b, g_vars_sys.key[k]);
                corpus_eval(tag, g_vars_sys.val[k], pls[a], pls[b], third, NULL, 0, 0);
            }
            const struct xvars *wt = x_ns_table("aoai.word", 0);   // the words, as the system lines name them (the rows of
            for (int k = 0; wt && k < wt->n; k++) {                // before 2026-11-29, when they were mod/system's)
                if (strchr(wt->key[k], '(') || strchr(wt->key[k], '.')) continue;
                char src[64];
                snprintf(src, sizeof src, "word.%s", wt->key[k]);
                snprintf(tag, sizeof tag, "mod/system P%d>P%d vars word.%s", a, b, wt->key[k]);
                corpus_eval(tag, src, pls[a], pls[b], third, NULL, 0, 0);
            }
            for (int i = 0; i < N_SYS; i++) { snprintf(tag, sizeof tag, "mod/system P%d>P%d %s", a, b, k_sys[i].key); corpus_fill(tag, sys_text(k_sys[i].key), pls[a], pls[b], third, &g_vars_sys); }
            for (int i = 0; i < N_TPL; i++) {   // as P<a>'s model is told it (its personality's, its layers', mod/prompt.eeai's)
                const struct xvars *vars;
                const char *t = tpl_find(pls[a], k_tpl[i].key, &vars);
                snprintf(tag, sizeof tag, "prompt P%d>P%d %s", a, b, k_tpl[i].key);
                corpus_fill(tag, t, pls[a], pls[b], third, vars);
            }
        }
    }
    {   // the hand-written cases (tests/text_engine_cases.txt: an expression a line, // comments): the syntax check,
        // then worked out with P2 speaking to P1 (P3 the enemy) with mod/computer.eeai's and mod/system.eeai's vars
        char cp[MAX_PATH], ln[1024], repo[MAX_PATH];   // the repository: EEAIMOD_REPO (run_test.ps1), else <game>\_aimod
        if (!os_getenv("EEAIMOD_REPO", repo, sizeof repo) || !repo[0]) os_sprintf(repo, "%s_aimod", g_game_dir);
        snprintf(cp, sizeof cp, "%s" OS_SEP "tests" OS_SEP "text_engine_cases.txt", repo);
        FILE *cf = os_fopen(cp, "rb");
        int no = 0;
        while (cf && fgets(ln, sizeof ln, cf)) {
            for (char *e = ln + strlen(ln); e > ln && (e[-1] == '\n' || e[-1] == '\r'); ) *--e = 0;
            no++;
            if (!ln[0] || x_comment(ln)) continue;
            const char *why = NULL;
            int syn = x_syntax(ln, &why);
            snprintf(tag, sizeof tag, "case %d syntax %d %s", no, syn, syn ? "" : why);
            corpus_eval(tag, ln, pls[2 < np ? 2 : 1], pls[1], 3 < np ? pls[3] : NULL, &g_computer.vars, 0, 0);
            snprintf(tag, sizeof tag, "case %d fill", no);
            corpus_fill(tag, ln, pls[2 < np ? 2 : 1], pls[1], 3 < np ? pls[3] : NULL, &g_vars_sys);
        }
        if (cf) fclose(cf);
    }
    {   // ageofai.ini's numbers: every key's value as the ini reader works it out
        FILE *ini = os_fopen(g_aimod_ini, "rb");
        char ln[512], sec[64] = "";
        while (ini && fgets(ln, sizeof ln, ini)) {
            char *s = ln;
            while (*s == ' ' || *s == '\t') s++;
            if (*s == '[') {   // the name up to its ']', cut to sec: a line of the file is up to 511 characters
                int n = (int)strcspn(s + 1, "]") + 1;
                os_strcpyn(sec, s + 1, n < (int)sizeof sec ? n : (int)sizeof sec);
                continue;
            }
            char *eq = strchr(s, '=');
            if (*s == ';' || *s == '#' || !eq) continue;
            *eq = 0;
            char *v = eq + 1, *c = strchr(v, ';');
            if (c) *c = 0;
            for (char *e = v + strlen(v); e > v && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ' || e[-1] == '\t'); ) *--e = 0;
            double x = 0;
            const char *why = NULL;
            int b;
            corpus_begin();
            int ok = x_const_eval(v, &x, &why, &b);
            g_x_capture = NULL;
            fprintf(g_corpus, "ageofai.ini [%s] %s = %s | ok %d %.9g %s", sec, s, v, ok, ok ? x : 0, ok ? "" : why);
            corpus_end();
        }
        if (ini) fclose(ini);
    }
    fclose(g_corpus);
    g_corpus = NULL;
    REPLY("ok: texts corpus written to %s (%d personality pairs)\n", path, n0);
}
// texts eval [P [Q]] <expression>: its value, P speaking to Q (the local player when left out), with
// mod/system.eeai's vars and P's personality's; texts line P <situation> [Q [R]]: the variant P would say now, filled
// (R: the third player - {enemy})
internal void cmd_texts(char *out, const char *args) {
    char path[MAX_PATH];
    if (!strncmp(args, "corpus", 6)) {   // texts corpus [file]: default ageofai_dumps\texts_corpus.txt
        const char *f = args + 6;
        while (*f == ' ') f++;
        if (*f) os_strcpyn(path, f, sizeof path);
        else os_sprintf(path, "%s" OS_SEP "texts_corpus.txt", g_dump_dir);
        texts_corpus(out, path);
        return;
    }
    if (!strncmp(args, "bench", 5)) {   // texts bench N P Q <expression>: N times as texts eval works it out - the time
        int cnt = 0, a = 0, b = 0, n = 0;   // and the draws one takes (filters in AI code must be quick)
        const char *s = args + 5;
        if (sscanf(s, "%d %d %d %n", &cnt, &a, &b, &n) < 3 || cnt < 1 || !s[n]) { REPLY("usage: texts bench N P Q <expression>\n"); return; }
        s += n;
        struct line_ctx l;
        line_ctx_init(&l, player_at(a), player_at(b), NULL);
        l.c.vars[0] = NULL;
        struct xval v;
        LARGE_INTEGER f, t0, t1;
        unsigned d0 = g_rnd_draws;
        int ok = 1;
        os_perf_freq(&f);
        os_perf_count(&t0);
        for (int i = 0; i < cnt && ok; i++) ok = x_eval(s, &l.c, &v);
        os_perf_count(&t1);
        char t[XVAL_CAP];
        if (!ok) { REPLY("error: %s\n", l.c.failed ? g_x_last_fail : "not an expression"); return; }
        xto_text(&v, t, sizeof t);
        REPLY("%.2f us each, %.1f draws each, %d times: %.60s\n", (double)(t1.QuadPart - t0.QuadPart) * 1e6 / (double)f.QuadPart / cnt,
              (double)(g_rnd_draws - d0) / cnt, cnt, t);
        return;
    }
    if (!strncmp(args, "eval", 4) || !strncmp(args, "line", 4)) {
        int line = args[0] == 'l', a = 0, b = -1, c3 = -1, n = 0;
        const char *s = args + 4;
        while (*s == ' ') s++;
        if (sscanf(s, "%d%n", &a, &n) == 1) {
            s += n;
            while (*s == ' ') s++;
            if (!line && sscanf(s, "%d%n", &b, &n) == 1) { s += n; while (*s == ' ') s++; }
        }
        char key[40] = "";
        if (line && sscanf(s, "%39s %d %d", key, &b, &c3) < 1) { REPLY("usage: texts line P situation [Q [R]]\n"); return; }
        unsigned h = local_player_index();
        void *pa = player_at(a), *pb = player_at(b >= 0 ? b : (int)h);
        struct line_ctx l;
        line_ctx_init(&l, pa, pb, c3 > 0 ? player_at(c3) : NULL);
        g_say_tribute[5] = 200;   // an example {tribute}
        if (!line) {
            struct xval v;
            char t[XVAL_CAP];
            l.c.vars[0] = NULL;
            if (!x_eval(s, &l.c, &v)) {
                if (l.c.failed) REPLY("error: %s\n", g_x_last_fail);
                else REPLY("error: not an expression: %s\n", s);
                return;
            }
            if (!v.w) { REPLY("nothing%s\n", l.c.failed ? "  (a mistake left something out - see the log)" : ""); return; }
            xto_text(&v, t, sizeof t);
            char num[48] = "";
            if (v.has_n && v.has_s) { struct xval nv; xnum(&nv, v.n); xto_text(&nv, num, sizeof num); }
            REPLY("%s%s%s%s%s  (%s%s", v.has_s ? "\"" : "", t, v.has_s ? "\"" : "", num[0] ? " = " : "", num,
                  v.kind == XV_REC ? "record" : v.kind == XV_VEC ? "vector" : v.kind == XV_FN ? "function" : v.ln ? "list" :
                  v.has_n && v.has_s ? "number and text" : v.has_s ? "text" : "number", l.c.failed ? "; a mistake left something out - see the log" : "");
            if (v.ln) REPLY("; a list of %d", v.ln);
            for (int i = 0; i < v.ln; i++) { xto_text(xl_at(&v, i), t, sizeof t); REPLY("%s%s", i ? " | " : ": ", t); }
            REPLY(")\n");
            return;
        }
        int k = -1;
        for (int i = 0; i < L_N; i++) if (!strcmp(k_lines[i].key, key)) k = i;
        if (k < 0 || !pa) { REPLY("error: no situation '%s' or no player %d\n", key, a); return; }
        int kk = k, cnt;
        char buf[256];
        struct persona *p = line_source(pa, k, &kk, &l.c, 0, buf, sizeof buf, &cnt);
        if (!p) { REPLY("P%d has no line for %s that may be said now\n", a, key); return; }
        REPLY("P%d %s%s%s, one of %d (%s): %s\n", a, key, kk != k ? " as " : "", kk != k ? k_lines[kk].key : "", cnt,
              p->file, buf);
        return;
    }
    int tn = 0;
    for (int i = 0; g_prompt.prompt && i < N_TPL; i++) tn += g_prompt.prompt[i] != NULL;
    REPLY("texts: mod/system.eeai %d of %d keys, mod/prompt.eeai %d of %d; language %s; names (vars): mod/system.eeai %d, "
          "mod/prompt.eeai %d%s\n", g_texts_sys_n, N_SYS, tn, N_TPL, g_lang, g_vars_sys.n, g_prompt.vars.n,
          g_texts_missing ? " - the mod's files are missing: it says nothing" : "");
}
