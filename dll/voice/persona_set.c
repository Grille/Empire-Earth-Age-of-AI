// THE PERSONALITIES IN A SAVED GAME, AND READ AGAIN FROM THEIR FILES. Everything made of the personalities' files - the
// personalities, their bases (mod/computer.eeai, prompt.eeai, units.eeai ...), the namespaces' names, mod/system.eeai's -
// is a set (struct persona_set): the one in play stands where the code reads it (g_personas, g_computer, g_xns ...),
// another is kept beside it whole, and one takes the other's place by a copy of the tables' heads.
// - A saved game holds the set it is played with (block "personalities"), its code compiled (expr.c SAVED TEXTS), as it
//   holds its scripts: a file changed or gone since, a newer mod, another personality folder change nothing in it. What
//   is not a personality's stays today's: the system lines (mod/system.eeai's system record) and the words
//   (language.eeai), both what this PC shows. A save without the block (made before 2026-12-15) plays today's files.
// - persona reload (a pipe command) reads the files into a new set that goes on where the old one was - in a loaded game
//   too, where nothing else changes it -, or tells the files' mistakes and leaves the old one.
// OpenEE64 has neither: a game there plays its synced files, the host's, read at its start (persona.c persona_reload).
#ifndef EE_MOD_NATIVE
struct persona_set {
    struct persona_set *next;         // the old ones' (g_ps_old)
    int saved;                        // a save's: its tables in reg, its codes in place of the mod's while it is in play
    uint32_t hash;                    // the files it was made of (persona_files_hash)
    struct persona *personas;
    int npersonas;
    struct persona *libs[MAX_LIBS];   // (&g_computer and &g_prompt among them, in play or not)
    int nlibs;
    struct persona computer, prompt;
    int has_computer, missing, loaded;
    struct xvars sys;
    char *sys_base[N_SYS];            // a save's: the files' set's
    struct xns **ns;
    int nns, cns;
    struct xregion reg;
    struct xcodes codes;
};
internal struct persona_set *g_ps_now;     // the set in play (NULL: the files', as read at the start)
internal struct persona_set *g_ps_files;   // the files', while a save's is in play
// taken out of play: a script's variable, a line being worked out may still hold code or names of theirs - freed at the
// next game's start, once the last one's scripts are gone
internal struct persona_set *g_ps_old;

internal int ps_is_words(const char *ns) { return g_word_ns && !strcmp(ns, g_word_ns->ns); }   // aoai.word: this PC's, no set's
internal struct persona_set *ps_take(void) {   // the set in play, put aside: none is then
    struct persona_set *s = g_ps_now ? g_ps_now : calloc(1, sizeof *s);
    struct persona *a = !s || s->saved ? NULL : calloc((size_t)g_npersonas + 1, sizeof *a);
    if (!s || (!s->saved && !a)) { if (!g_ps_now) free(s); return NULL; }
    if (a) { free(s->personas); s->personas = a; }
    memcpy(s->personas, g_personas, (size_t)g_npersonas * sizeof *g_personas);
    s->npersonas = g_npersonas;
    memcpy(s->libs, g_libs, sizeof s->libs);
    s->nlibs = g_nlibs;
    s->computer = g_computer; s->prompt = g_prompt;
    s->has_computer = g_has_computer; s->missing = g_texts_missing; s->loaded = g_texts_loaded;
    s->hash = g_persona_hash;
    s->sys = g_vars_sys;
    memcpy(s->sys_base, g_sys_base, sizeof s->sys_base);
    s->ns = g_xns; s->nns = g_xns_n; s->cns = g_xns_cap;
    x_codes_on(&s->codes, 0);
    memset(g_personas, 0, sizeof g_personas);
    memset(&g_computer, 0, sizeof g_computer);
    memset(&g_prompt, 0, sizeof g_prompt);
    memset(&g_vars_sys, 0, sizeof g_vars_sys);
    memset(g_sys_base, 0, sizeof g_sys_base);
    g_npersonas = g_nlibs = g_has_computer = g_texts_missing = g_texts_loaded = 0;
    g_xns = NULL;
    g_xns_n = g_xns_cap = 0;
    g_ps_now = NULL;
    return s;
}
internal void ps_put(struct persona_set *s) {   // ... in play (none was: ps_take)
    memcpy(g_personas, s->personas, (size_t)s->npersonas * sizeof *g_personas);
    g_npersonas = s->npersonas;
    memcpy(g_libs, s->libs, sizeof g_libs);
    g_nlibs = s->nlibs;
    g_computer = s->computer; g_prompt = s->prompt;
    g_has_computer = s->has_computer; g_texts_missing = s->missing; g_texts_loaded = s->loaded;
    g_persona_hash = s->hash;
    g_vars_sys = s->sys;
    memcpy(g_sys_base, s->sys_base, sizeof g_sys_base);
    g_xns = s->ns; g_xns_n = s->nns; g_xns_cap = s->cns;
    x_codes_on(&s->codes, 1);
    g_ps_now = s;
}
internal void ps_old(struct persona_set *s) { s->next = g_ps_old; g_ps_old = s; }
internal void ps_free(struct persona_set *s) {
    if (s->saved) {
        x_region_free(&s->reg);
        x_codes_free(&s->codes);
    } else {
        for (int i = 0; i < s->npersonas; i++) persona_free(&s->personas[i]);
        free(s->personas);
        for (int i = 0; i < s->nlibs; i++)
            if (s->libs[i] != &g_computer && s->libs[i] != &g_prompt) { persona_free(s->libs[i]); free(s->libs[i]); }
        persona_free(&s->computer);
        persona_free(&s->prompt);
        xvars_free(&s->sys);
        for (int i = 0; i < N_SYS; i++) free(s->sys_base[i]);
        for (int i = 0; i < s->nns; i++) { xvars_free(&s->ns[i]->v); free(s->ns[i]); }
        free(s->ns);
    }
    free(s);
}
internal void personas_game_start(void) {   // a game's start: the last one's own set, if it had one, goes - the files' again
    struct persona_set *s = g_ps_files ? ps_take() : NULL;
    if (!s) return;
    ps_old(s);
    ps_put(g_ps_files);
    g_ps_files = NULL;
}
internal void personas_old_free(void) {   // ... and after the last one's scripts are gone
    while (g_ps_old) { struct persona_set *s = g_ps_old; g_ps_old = s->next; ps_free(s); }
}

// THE BLOCK: its format, the files' hash; the situations, decisions and prompt keys the mod knew that wrote it (a newer
// one's: ps_newer); the namespaces and usings the names are worked out with; the texts with their codes (expr.c SAVED
// TEXTS); then the tables, each text by its number: mod/system.eeai's names, the namespaces', the bases, the
// personalities. What the mod has in a table of its own by number (a situation, a trait ...) is written by its key.
#define PERSONA_SET_FORMAT 1
#define N_ST_REC (int)(sizeof k_st_rec / sizeof *k_st_rec)
struct ps_out { struct pbuf o; struct xtexts t; const struct xnsref **ref; int nref, cref; };   // o: the tables
internal int ps_ref(struct ps_out *w, const struct xnsref *r) {   // its number, -1 none
    if (!r) return -1;
    for (int i = 0; i < w->nref; i++) if (w->ref[i] == r) return i;
    void *q = x_grow(w->ref, &w->cref, w->nref + 1, sizeof *w->ref);
    if (!q) { w->o.bad = 1; return -1; }
    w->ref = q;
    w->ref[w->nref] = r;
    return w->nref++;
}
internal void ps_text(struct ps_out *w, const char *src) { pb_int(&w->o, x_texts_add(&w->t, src, 1)); }
internal void ps_vars(struct ps_out *w, const struct xvars *v) {
    pb_int(&w->o, ps_ref(w, v->ns));
    pb_int(&w->o, v->n);
    for (int i = 0; i < v->n; i++) {
        pb_str(&w->o, v->key[i]);
        ps_text(w, v->val[i]);
        pb_int(&w->o, ps_ref(w, v->own[i]));
    }
}
internal void ps_pairs(struct ps_out *w, char *const *key, char *const *val, int n) {
    pb_int(&w->o, n);
    for (int i = 0; i < n; i++) { pb_str(&w->o, key[i]); ps_text(w, val[i]); }
}
internal void ps_persona(struct ps_out *w, const struct persona *p) {
    struct pbuf *o = &w->o;
    int n = 0;
    pb_str(o, p->file);
    ps_text(w, p->name); ps_text(w, p->title); ps_text(w, p->civ); ps_text(w, p->color);
    pb_str(o, p->character);
    pb_int(o, T_N + LN_N + 1);
    for (int t = 0; t < T_N; t++) { pb_str(o, k_trait_keys[t]); pb_int(o, p->trait[t]); pb_int(o, p->trait_set >> t & 1); }
    for (int t = 0; t < LN_N; t++) { pb_str(o, k_lean_keys[t]); pb_int(o, p->lean[t]); pb_int(o, p->lean_set >> t & 1); }
    pb_str(o, "gender"); pb_int(o, p->gender); pb_int(o, 1);   // (since 2026-12-21: an older save's has none)
    ps_pairs(w, p->style_key, p->style_val, p->nstyle);
    ps_pairs(w, p->prio_key, p->prio_val, p->nprio);
    for (int k = 0; k < L_N; k++) n += p->line[k] != NULL;
    pb_int(o, n);
    for (int k = 0; k < L_N; k++) if (p->line[k]) { pb_str(o, k_lines[k].key); ps_text(w, p->line[k]); }
    n = 0;
    for (int k = 0; k < D_N; k++) n += p->decide[k] != NULL;
    pb_int(o, n);
    for (int k = 0; k < D_N; k++) if (p->decide[k]) { pb_str(o, k_decide_keys[k]); ps_text(w, p->decide[k]); }
    n = 0;
    for (int k = 0; p->prompt && k < N_TPL; k++) n += p->prompt[k] != NULL;
    pb_int(o, n);
    for (int k = 0; p->prompt && k < N_TPL; k++)   // (texts, not expressions: their {placeholders} are)
        if (p->prompt[k]) { pb_str(o, k_tpl[k].key); pb_int(o, x_texts_add(&w->t, p->prompt[k], 0)); }
    ps_vars(w, &p->vars);
    n = 0;   // the records it overrides, by name
    for (int r = 0; r < N_ST_REC; r++) n += p->stop >> r & 1;
    pb_int(o, n);
    for (int r = 0; r < N_ST_REC; r++) if (p->stop >> r & 1) pb_str(o, k_st_rec[r]);
    pb_int(o, p->nfield);
    for (int i = 0; i < p->nfield; i++) {
        pb_str(o, p->field_name[i]); pb_str(o, p->field_type[i]); pb_int(o, p->field_line[i]);
        ps_text(w, p->field_src[i]);
    }
    pb_int(o, p->nlayer);
    for (int i = 0; i < p->nlayer; i++) {
        int k = 0;
        while (k < g_nlibs && g_libs[k] != p->layer[i]) k++;
        pb_int(o, k);
    }
}
internal uint8_t *persona_set_save(uint32_t *size) {
    struct ps_out w = { 0 };
    struct pbuf o = { 0 };
    LARGE_INTEGER f, a, b;
    int nns = 0;
    *size = 0;
    if (!g_has_computer) return NULL;   // (the mod's files missing: nothing to keep)
    os_perf_freq(&f);
    os_perf_count(&a);
    ps_vars(&w, &g_vars_sys);
    for (int i = 0; i < g_xns_n; i++) nns += !ps_is_words(g_xns[i]->name);
    pb_int(&w.o, nns);
    for (int i = 0; i < g_xns_n; i++) {
        if (ps_is_words(g_xns[i]->name)) continue;
        pb_str(&w.o, g_xns[i]->name);
        ps_vars(&w, &g_xns[i]->v);
    }
    pb_int(&w.o, g_nlibs);
    for (int i = 0; i < g_nlibs; i++) ps_persona(&w, g_libs[i]);
    pb_int(&w.o, g_npersonas);
    for (int i = 0; i < g_npersonas; i++) ps_persona(&w, &g_personas[i]);
    pb_int(&o, PERSONA_SET_FORMAT);
    pb_int(&o, (int32_t)g_persona_hash);
    pb_int(&o, L_N);
    for (int k = 0; k < L_N; k++) pb_str(&o, k_lines[k].key);
    pb_int(&o, D_N);
    for (int k = 0; k < D_N; k++) pb_str(&o, k_decide_keys[k]);
    pb_int(&o, N_TPL);
    for (int k = 0; k < N_TPL; k++) pb_str(&o, k_tpl[k].key);
    pb_int(&o, w.nref);
    for (int i = 0; i < w.nref; i++) {
        pb_str(&o, w.ref[i]->ns);
        pb_int(&o, w.ref[i]->nuse);
        for (int u = 0; u < w.ref[i]->nuse; u++) pb_str(&o, w.ref[i]->use[u]);
    }
    int nt = w.t.n;
    x_texts_save(&o, &w.t);
    uint32_t texts = o.n;
    pb_put(&o, w.o.b, w.o.n);
    os_perf_count(&b);
    int bad = o.bad || w.o.bad;
    log_locked("# persona: the personalities saved%s: %d, %d texts and %d in them, %u KB (%u KB their texts and code) in %.1f ms\n",
               bad ? " - FAILED, no memory" : "", g_npersonas, nt, w.t.n - nt, o.n / 1024, texts / 1024,
               (double)(b.QuadPart - a.QuadPart) * 1000.0 / (double)f.QuadPart);
    free(w.o.b);
    free(w.ref);
    x_texts_free(&w.t);
    if (bad) { free(o.b); return NULL; }
    *size = o.n;
    return o.b;
}

// READING IT: into a set of its own, its tables and texts in the set's region
struct ps_in {
    struct pread *r;
    const char **text;
    int ntext;
    struct xnsref *ref;
    int nref;
    char (*key[3])[48];   // the keys the writing mod knew: situations, decisions, prompts
    int nkey[3];
};
internal int ps_count(struct pread *r, int max) {   // a count, 0..max and no more than the bytes left
    int n = pr_int(r);
    if (n < 0 || n > max || (uint32_t)n > r->n - r->o) { r->bad = 1; return 0; }
    return n;
}
internal void ps_get_str(struct pread *r, char *out, int cap) {   // a text of fewer than cap characters
    char *s = pr_str(r);
    if (!s || (int)strlen(s) >= cap) { r->bad = 1; out[0] = 0; }
    else os_strcpyn(out, s, cap);
    free(s);
}
internal char *ps_get_text(struct ps_in *in) {   // a text by its number, NULL none (the set's region's: never freed alone)
    int i = pr_int(in->r);
    if (i < -1 || i >= in->ntext) { in->r->bad = 1; return NULL; }
    return i < 0 ? NULL : (char *)in->text[i];
}
internal const struct xnsref *ps_get_ref(struct ps_in *in) {
    int i = pr_int(in->r);
    if (i < -1 || i >= in->nref) { in->r->bad = 1; return NULL; }
    return i < 0 ? NULL : &in->ref[i];
}
// an entry whose name and source are kept elsewhere (a save's region, the files' set), over one of its name
internal void ps_var(struct xvars *v, const char *key, const char *val, const struct xnsref *own) {
    int i = xvars_find(v, key);
    if (i < 0 && v->n == XVARS_MAX) return;
    if (i < 0) i = xvars_slot(v, key);
    v->key[i] = (char *)key;
    v->val[i] = (char *)val;
    v->own[i] = own;
    if (strchr(key, '.')) v->dotted = 1;
}
internal void ps_get_vars(struct ps_in *in, struct xvars *v) {   // over what v has
    char key[256];
    const struct xnsref *ns = ps_get_ref(in);
    if (!v->ns) v->ns = ns;
    for (int n = ps_count(in->r, XVARS_MAX); n > 0 && !in->r->bad; n--) {
        ps_get_str(in->r, key, sizeof key);
        const char *val = ps_get_text(in);
        const struct xnsref *own = ps_get_ref(in);
        if (val && !in->r->bad) ps_var(v, x_strdup(key, strlen(key)), val, own ? own : ns);
    }
}
internal int ps_get_pairs(struct ps_in *in, char **key, char **val) {   // (at most 16: struct persona's)
    char k[256];
    int n = ps_count(in->r, 16), o = 0;
    for (int i = 0; i < n && !in->r->bad; i++) {
        ps_get_str(in->r, k, sizeof k);
        char *t = ps_get_text(in);
        if (t) { key[o] = (char *)x_strdup(k, strlen(k)); val[o++] = t; }
    }
    return o;
}
// THE SITUATIONS' OLD NAMES (persona.c k_line_old): a save from before them has its lines, prompts and handlers so
internal int ps_line_is(const char *key, const char *line) {   // a save's key is the situation line's: its name, or an old one
    for (int i = 0; i < N_LINE_OLD; i++) if (!strcmp(key, k_line_old[i][0]) && !strcmp(line, k_line_old[i][1])) return 1;
    return !strcmp(key, line);
}
internal void ps_tpl_name(char *key, size_t cap) {   // a save's prompt key by today's name (sit_, pair_ of an old one: the first new one's)
    size_t pre = !strncmp(key, "sit_", 4) ? 4 : !strncmp(key, "pair_", 5) ? 5 : 0;
    const char *now = pre ? line_new_name(key + pre, strlen(key + pre)) : NULL;
    if (now) snprintf(key + pre, cap - pre, "%s", now);
}
internal void ps_get_persona(struct ps_in *in, struct persona *p, struct persona_set *s) {
    struct pread *r = in->r;
    char key[64];
    memset(p, 0, sizeof *p);
    ps_get_str(r, p->file, sizeof p->file);
    p->name = ps_get_text(in); p->title = ps_get_text(in); p->civ = ps_get_text(in); p->color = ps_get_text(in);
    ps_get_str(r, p->character, sizeof p->character);
    for (int t = 0; t < T_N; t++) p->trait[t] = 50;   // (one this mod has and the save's had not)
    for (int t = 0; t < LN_N; t++) p->lean[t] = 50;
    for (int n = ps_count(r, 256); n > 0 && !r->bad; n--) {
        ps_get_str(r, key, sizeof key);
        int v = pr_int(r), set = pr_int(r) & 1;
        for (int t = 0; t < T_N; t++) if (!strcmp(key, k_trait_keys[t])) { p->trait[t] = v; p->trait_set |= (unsigned)set << t; }
        for (int t = 0; t < LN_N; t++) if (!strcmp(key, k_lean_keys[t])) { p->lean[t] = v; p->lean_set |= (unsigned)set << t; }
        if (!strcmp(key, "gender") && v >= 0 && v <= 2) p->gender = v;
    }
    p->nstyle = ps_get_pairs(in, p->style_key, p->style_val);
    p->nprio = ps_get_pairs(in, p->prio_key, p->prio_val);
    for (int n = ps_count(r, 4096); n > 0 && !r->bad; n--) {   // (a situation this mod has no more: left out)
        ps_get_str(r, key, sizeof key);
        char *t = ps_get_text(in);
        for (int k = 0; k < L_N; k++) if (ps_line_is(key, k_lines[k].key)) p->line[k] = t;
    }
    for (int n = ps_count(r, 256); n > 0 && !r->bad; n--) {
        ps_get_str(r, key, sizeof key);
        char *t = ps_get_text(in);
        for (int k = 0; k < D_N; k++) if (!strcmp(key, k_decide_keys[k])) p->decide[k] = t;
    }
    for (int n = ps_count(r, 4096); n > 0 && !r->bad; n--) {
        ps_get_str(r, key, sizeof key);
        char *t = ps_get_text(in);
        if (!p->prompt) {
            p->prompt = x_alloc(N_TPL * sizeof *p->prompt);
            if (!p->prompt) { r->bad = 1; break; }
            memset(p->prompt, 0, N_TPL * sizeof *p->prompt);
        }
        ps_tpl_name(key, sizeof key);
        int k = tpl_key(key);
        if (k >= 0) p->prompt[k] = t;
    }
    ps_get_vars(in, &p->vars);
    for (int i = 0, n = p->vars.n; i < n && !r->bad; i++) {   // its handlers of old situations, by the new names too
        const char *on = p->vars.key[i];
        size_t m = strncmp(on, "on_", 3) ? 0 : strcspn(on + 3, "(");
        for (int o = 0; m && o < N_LINE_OLD; o++) {
            if (strlen(k_line_old[o][0]) != m || strncmp(on + 3, k_line_old[o][0], m)) continue;
            char name[64];
            snprintf(name, sizeof name, "on_%s()", k_line_old[o][1]);
            if (xvars_find(&p->vars, name) < 0) ps_var(&p->vars, x_strdup(name, strlen(name)), p->vars.val[i], xvars_ns_at(&p->vars, i));
        }
    }
    for (int n = ps_count(r, 32); n > 0 && !r->bad; n--) {
        ps_get_str(r, key, sizeof key);
        for (int k = 0; k < N_ST_REC; k++) if (!strcmp(key, k_st_rec[k])) p->stop |= 1u << k;
    }
    p->nfield = ps_count(r, PFIELDS);
    for (int i = 0; i < p->nfield && !r->bad; i++) {
        ps_get_str(r, p->field_name[i], sizeof p->field_name[0]);
        ps_get_str(r, p->field_type[i], sizeof p->field_type[0]);
        p->field_line[i] = pr_int(r);
        p->field_src[i] = ps_get_text(in);
        if (!p->field_src[i]) r->bad = 1;
    }
    p->nlayer = ps_count(r, LAYERS_MAX);
    for (int i = 0; i < p->nlayer && !r->bad; i++) {
        int k = pr_int(r);
        if (k < 0 || k >= s->nlibs) r->bad = 1; else p->layer[i] = s->libs[k];
    }
    p->registered = 1;
}
// WHAT A NEWER MOD KNOWS AND THE SAVE'S DID NOT: a situation, a decision, a prompt, on_second() - the save's computer.eeai and
// prompt.eeai have none for it, and nobody would speak of it: today's files' then, with the names they may need (those
// the save's own file hasn't)
internal void ps_newer(const struct ps_in *in, struct persona *p, const struct persona *now) {
    int took = 0;
    for (int kind = 0; kind < 3; kind++)
        for (int k = 0, n = kind == 0 ? L_N : kind == 1 ? D_N : now->prompt && p->prompt ? N_TPL : 0; k < n; k++) {
            const char *key = kind == 0 ? k_lines[k].key : kind == 1 ? k_decide_keys[k] : k_tpl[k].key;
            char *src = kind == 0 ? now->line[k] : kind == 1 ? now->decide[k] : now->prompt[k];
            int known = !src;
            for (int i = 0; i < in->nkey[kind] && !known; i++) known = kind == 0 ? ps_line_is(in->key[0][i], key) : !strcmp(in->key[kind][i], key);
            if (known) continue;
            if (kind == 0) p->line[k] = src; else if (kind == 1) p->decide[k] = src; else p->prompt[k] = src;
            took++;
        }
    const char *par;
    if (!xvars_fn(&p->vars, "on_second", &par) && xvars_fn(&now->vars, "on_second", &par)) took++;   // what the AI does of its own accord was the mod's until 2026-12-20 (ai/deeds.c)
    for (int i = 0; took && i < now->vars.n; i++)
        if (xvars_find(&p->vars, now->vars.key[i]) < 0) ps_var(&p->vars, now->vars.key[i], now->vars.val[i], xvars_ns_at(&now->vars, i));
    if (took) log_locked("# persona: %d texts of %s.eeai the save's mod didn't know yet: today's\n", took, now->file);
}
// the set read whole, with files' (the files' set) where a save has nothing; 0: not what was written - s is then only
// to be freed. Nothing in play is changed by it
internal int ps_read(struct pread *r, struct persona_set *s, const struct persona_set *files, int *ntext) {
    struct ps_in in;
    memset(&in, 0, sizeof in);
    in.r = r;
    if (pr_int(r) != PERSONA_SET_FORMAT) return 0;
    s->hash = (uint32_t)pr_int(r);
    for (int kind = 0; kind < 3; kind++) {
        int n = ps_count(r, 4096);
        in.key[kind] = x_alloc((size_t)n * sizeof *in.key[0] + 1);
        if (!in.key[kind]) return 0;
        for (int i = 0; i < n && !r->bad; i++) {
            ps_get_str(r, in.key[kind][i], sizeof *in.key[0]);
            if (kind == 2) ps_tpl_name(in.key[2][i], sizeof *in.key[0]);
        }
        in.nkey[kind] = n;
    }
    in.nref = ps_count(r, 4096);
    in.ref = x_alloc((size_t)in.nref * sizeof *in.ref + 1);
    if (!in.ref) return 0;
    memset(in.ref, 0, (size_t)in.nref * sizeof *in.ref);
    for (int i = 0; i < in.nref && !r->bad; i++) {
        ps_get_str(r, in.ref[i].ns, sizeof in.ref[0].ns);
        in.ref[i].nuse = ps_count(r, 8);
        for (int u = 0; u < in.ref[i].nuse; u++) ps_get_str(r, in.ref[i].use[u], sizeof in.ref[0].use[0]);
    }
    if (r->bad || !x_texts_load(r, &in.text, &in.ntext, &s->codes)) return 0;
    *ntext = in.ntext;
    // mod/system.eeai's names: today's are its lines' - the save's where it has no such name any more
    struct xvars *sys = x_alloc(sizeof *sys);
    if (!sys) return 0;
    memset(sys, 0, sizeof *sys);
    ps_get_vars(&in, sys);
    s->sys = files->sys;
    for (int i = 0; i < sys->n; i++)
        if (xvars_find(&s->sys, sys->key[i]) < 0) ps_var(&s->sys, sys->key[i], sys->val[i], xvars_ns_at(sys, i));
    memcpy(s->sys_base, files->sys_base, sizeof s->sys_base);
    s->loaded = 1;
    // the namespaces: the save's names, and today's it has none of (the words; a name a script of today asks for)
    int n = ps_count(r, 4096);
    s->ns = x_alloc((size_t)(files->nns + n) * sizeof *s->ns + 1);
    if (!s->ns) return 0;
    for (int i = 0; i < files->nns; i++) {
        if (!(s->ns[i] = x_alloc(sizeof **s->ns))) return 0;
        *s->ns[i] = *files->ns[i];
        s->nns++;
    }
    for (; n > 0 && !r->bad; n--) {
        char name[64];
        int i = 0;
        ps_get_str(r, name, sizeof name);
        while (i < s->nns && strcmp(s->ns[i]->name, name)) i++;
        if (i == s->nns) {
            if (!(s->ns[i] = x_alloc(sizeof **s->ns))) return 0;
            memset(s->ns[i], 0, sizeof **s->ns);
            os_strcpy(s->ns[i]->name, name);
            s->nns++;
        }
        ps_get_vars(&in, &s->ns[i]->v);
    }
    s->cns = s->nns;
    // the bases - one may name another that comes after it: their places first
    s->nlibs = ps_count(r, MAX_LIBS);
    uint32_t at = r->o;
    static struct persona skip;
    for (int pass = 0; pass < 2 && !r->bad; pass++) {
        r->o = at;
        for (int i = 0; i < s->nlibs && !r->bad; i++) {
            struct persona *p = !pass ? &skip : s->libs[i] == &g_computer ? &s->computer : s->libs[i] == &g_prompt ? &s->prompt : s->libs[i];
            ps_get_persona(&in, p, s);
            if (pass) continue;
            int comp = !strcmp(skip.file, "mod/computer"), prompt = !strcmp(skip.file, "mod/prompt");
            if (comp) s->has_computer = 1;
            s->libs[i] = comp ? &g_computer : prompt ? &g_prompt : x_alloc(sizeof *s->libs[i]);
            if (!s->libs[i]) return 0;
        }
    }
    s->npersonas = ps_count(r, MAX_PERSONAS);
    s->personas = x_alloc((size_t)s->npersonas * sizeof *s->personas + 1);
    if (!s->personas) return 0;
    for (int i = 0; i < s->npersonas && !r->bad; i++) ps_get_persona(&in, &s->personas[i], s);
    if (r->bad || !s->has_computer) return 0;
    ps_newer(&in, &s->computer, &files->computer);
    ps_newer(&in, &s->prompt, &files->prompt);
    return 1;
}
internal void persona_set_load(const uint8_t *b, uint32_t size) {
    struct pread r = { b, size, 0, 0 };
    LARGE_INTEGER f, t0, t1;
    os_perf_freq(&f);
    os_perf_count(&t0);
    if (g_texts_missing) { log_locked("# persona: the save's personalities left out - the mod's own files are missing\n"); return; }
    struct persona_set *s = calloc(1, sizeof *s), *now = s ? ps_take() : NULL;
    if (!now) { free(s); return; }
    s->saved = 1;
    const struct persona_set *files = now->saved ? g_ps_files : now;
    struct xregion *r0 = g_xr;
    int ntext = 0;
    g_xr = &s->reg;
    int ok = ps_read(&r, s, files, &ntext);
    g_xr = r0;
    if (!ok) {
        ps_put(now);
        ps_free(s);
        notice("a save's personalities can't be read",
               "broken, or a newer version of the mod wrote them - the AIs play the personality files as they are now");
        return;
    }
    if (now->saved) ps_old(now); else g_ps_files = now;
    ps_put(s);
    os_perf_count(&t1);
    log_locked("# persona: the save's own personalities play: %d, %d texts (%d with their code) in %.1f ms - the files %s\n",
               g_npersonas, ntext, s->codes.n, (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart,
               g_ps_files->hash == s->hash ? "are the same" : "have changed since (persona reload reads them)");
}
internal void personas_loaded(void) {   // a loaded game's state read: a save without the block
    if (!g_ps_files && g_has_computer) log_locked("# persona: the files' personalities play - the save has none of its own that can be read\n");
}
internal const char *persona_set_from(void) {
    return !g_ps_files ? "the files'" : g_ps_files->hash == g_persona_hash ? "the save's own, the files are the same" :
           "the save's own, the files have changed since: persona reload";
}
// persona set_roundtrip (tests): the set saved and read back as a save and its load do - it plays from then on
internal void persona_set_roundtrip(char *out) {
    uint32_t n = 0;
    struct persona_set *was = g_ps_now;
    uint8_t *b = persona_set_save(&n);
    if (b) persona_set_load(b, n);
    free(b);
    if (!n || !g_ps_files || g_ps_now == was) { REPLY("error: not saved or not read back (the log says why)\n"); return; }
    REPLY("%u bytes saved and read back: %d personalities play from them\n", n, g_npersonas);
}

// PERSONA RELOAD: the files read again, in a running game or before one. All or nothing: a mistake anywhere in them -
// each told in the reply - and the personalities stay as they were. Else every AI plays its personality's file as it is
// now: its lines, decisions, priorities, leanings and style at once, its fields as they stand (by name, as a load's:
// pinst_restore); its name, colour and civilization it keeps. One whose file is gone has none. Not in a multiplayer
// game: every PC would have to do it in the same step, with the same files.
internal void ps_map(int *at, int n, char (*file)[40]) {   // personalities' numbers, by their files' names in the new set
    for (int i = 0; i < n; i++) at[i] = at[i] >= 0 && at[i] < MAX_PERSONAS ? persona_find(file[at[i]]) : -1;
}
internal void persona_reload_files(char *out) {
    static char told[2400];
    static char file[MAX_PERSONAS][40];
    if (g_mp) { REPLY("error: not in a multiplayer game - every PC plays the same files from its start\n"); return; }
    int used[MAX_PERSONAS];
    memcpy(used, g_persona_used, sizeof used);
    for (int i = 0; i < MAX_PERSONAS; i++) os_strcpy(file[i], i < g_npersonas ? g_personas[i].file : "");
    uint32_t nstate = 0;
    uint8_t *state = persona_state_save(&nstate);
    struct xnsref *refs = calloc((size_t)g_nsref_n + 1, sizeof *refs);   // (x_nsref_of writes a file's anew in its place)
    int nrefs = refs ? g_nsref_n : 0;
    for (int i = 0; i < nrefs; i++) refs[i] = *g_nsrefs[i];
    struct persona_set *was = refs ? ps_take() : NULL;
    if (!was) { free(refs); free(state); REPLY("error: no memory\n"); return; }
    const struct persona_set *files = was->saved ? g_ps_files : was;
    for (int i = 0; i < files->nns; i++) {   // the words stay (language.eeai is read at the start)
        const struct xvars *w = &files->ns[i]->v;
        struct xvars *t = ps_is_words(files->ns[i]->name) ? x_ns_table(files->ns[i]->name, 1) : NULL;
        for (int k = 0; t && k < w->n; k++) xvars_set_own(t, w->key[k], w->val[k], xvars_ns_at(w, k));
    }
    char *cap0 = g_x_capture;
    int capn0 = g_x_capture_cap;
    told[0] = 0;
    g_x_capture = told;
    g_x_capture_cap = sizeof told;
    g_texts_sys_n = g_texts_var_n = 0;
    personas_load();
    texts_load();
    g_x_capture = cap0;
    g_x_capture_cap = capn0;
    if (told[0] || g_texts_missing) {
        struct persona_set *bad = ps_take();
        if (bad) ps_old(bad);
        ps_put(was);
        for (int i = 0; i < nrefs; i++) *g_nsrefs[i] = refs[i];
        g_xfn_scanned = 0;   // (the files scanned again when next asked for: they will have changed)
        free(refs);
        free(state);
        log_locked("# persona: reload: mistakes in the files - the personalities stay as they were\n");
        REPLY("error: mistakes in the files, the personalities stay as they were: %s\n", told[0] ? told : "the mod's own files are missing");
        return;
    }
    free(refs);
    g_persona_hash = persona_files_hash();
    ps_old(was);
    if (was->saved) { ps_old(g_ps_files); g_ps_files = NULL; }
    int had[PLAYER_SLOTS], play = 0, gone = 0;
    memcpy(had, g_persona_of, sizeof had);
    ps_map(g_persona_of, PLAYER_SLOTS, file);
    ps_map(g_persona_given, PLAYER_SLOTS, file);
    ps_map(g_plan_persona, PLAYERS_MAX, file);
    ps_map(g_setup_persona, PLAYER_SLOTS, file);
    memset(g_persona_used, 0, sizeof g_persona_used);
    for (int i = 0; i < MAX_PERSONAS; i++) {
        int k = file[i][0] ? persona_find(file[i]) : -1;
        if (k >= 0) g_persona_used[k] = used[i];
    }
    for (int i = 0; i < PLAYER_SLOTS; i++) pinst_clear(&g_pinst[i]);   // (made again from the files, then the fields as they stood)
    if (state) persona_state_load(state, nstate);
    free(state);
    for (int i = 0; i < PLAYER_SLOTS; i++) {
        if (had[i] < 0) continue;
        if (g_persona_of[i] < 0) { gone++; REPLY("P%d: %s.eeai is no more - no personality\n", i, file[had[i]]); continue; }
        play++;
        if (g_players[i]) persona_play(g_players[i], (unsigned)i);
    }
    log_locked("# persona: reload: %d personalities read from the files, %d AIs go on with theirs, %d without\n", g_npersonas, play, gone);
    REPLY("%d personalities read from the files, %d AIs go on with theirs\n", g_npersonas, play);
}
#else
internal void personas_game_start(void) {}
internal void personas_old_free(void) {}
internal void personas_loaded(void) {}
internal const char *persona_set_from(void) { return "the game's synced files"; }
internal void persona_reload_files(char *out) { REPLY("error: a game here plays its synced files, read at its start\n"); }
internal void persona_set_roundtrip(char *out) { REPLY("error: no personalities in a save here\n"); }
#endif
