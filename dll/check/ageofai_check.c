// ageofai_check.exe: the .eeai files checked without the game - a personality folder as the game reads it at its start
// (every file, mod/ with it: their records, names, lines, fields, handlers, the must-say situations), a script
// (tests/scenarios, tests/probes) as a test run reads it before it runs. Each mistake one line, path:line: what - the
// form VS Code's problem matchers and most editors read (.vscode/tasks.json); exit 1 when there is one.
//
//   ageofai_check <personality folder>      every file of it (the folder with mod\ in it)
//   ageofai_check <file.eeai> ...           a personality file: its folder; any other: a script, with the
//                                           personalities of --ai <folder> or else config\personalities above it
//   ageofai_check <folder> ...              another folder: each of its .eeai files a script
//   ageofai_check                           the folder the game beside it reads (ageofai.ini's ai_dir)
//   ageofai_check --lsp                     the language server on stdin/stdout: these checks while an editor types
//                                           (check/lsp.c; VS Code: extensions/eeaimod-texts)
//
// One personality folder a run (the game reads one; its state isn't made to be read twice), scripts as many as given.
// The DLL's own code, compiled into a program of its own: the same checks, not a copy of them. Nothing of the game is
// there - its code is never called (the DLL's install isn't), and the game's addresses aren't this program's memory
// (no build known: g_exe_build -1; its image above them): a read of the game fails at once instead of reading this
// program. What only the game's data knows is left for the game: unit.<identifier> names (counted, said at the end).
#include "eeaimod.c"

internal char g_chk_dir[MAX_PATH];   // the folder of the files checked now (the mistakes name them relative to it)
internal char g_chk_ai[MAX_PATH];    // the personality folder read ("" none yet)
internal int g_chk_n;
internal void chk_told(const char *msg) {   // a mistake: its file's name made a path, "file:line: " in front
    char file[MAX_PATH], path[MAX_PATH];
    size_t n = strcspn(msg, ": ");
    if (n && n < 64 && msg[n] == ':') {   // "fuchs.eeai:12: ...", "fuchs.eeai: ...", "fuchs: include ..." (a file's name)
        lstrcpynA(file, msg, (int)n + 1);
        if (!strstr(file, ".eeai")) lstrcatA(file, ".eeai");
        snprintf(path, sizeof path, "%s%s", g_chk_dir, file);
        for (char *s = path; *s; s++) if (*s == '/') *s = '\\';
        if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
            const char *rest = msg + n + 1;
            int line = 1;   // a mistake of the whole file: its first line
            if (isdigit((unsigned char)*rest)) { line = atoi(rest); rest += strspn(rest, "0123456789"); if (*rest == ':') rest++; }
            while (*rest == ' ') rest++;
            printf("%s:%d: %s\n", path, line, rest);
            g_chk_n++;
            return;
        }
    }
    printf("%s: %s\n", g_chk_dir[0] ? g_chk_dir : "ageofai_check", msg);   // not of one file (the folder's)
    g_chk_n++;
}
internal int chk_is_folder(const char *dir) {   // a personality folder: mod\computer.eeai in it
    char p[MAX_PATH];
    snprintf(p, sizeof p, "%s\\mod\\computer.eeai", dir);
    return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
}
internal void chk_folder(const char *dir) {   // the personality folder dir as the game reads it - once a run
    char d[MAX_PATH];
    snprintf(d, sizeof d, "%s\\", dir);
    if (g_chk_ai[0]) {
        if (lstrcmpiA(g_chk_ai, d)) fprintf(stderr, "ageofai_check: %s left out - one personality folder a run (%s read)\n", dir, g_chk_ai);
        return;
    }
    lstrcpyA(g_chk_ai, d);
    lstrcpyA(g_chk_dir, d);
    lstrcpyA(g_ai_dir, d);
    lstrcpyA(g_lang, "en");
    char lang[MAX_PATH];   // the folder above the personalities', as ageofai.ini's
    snprintf(lang, sizeof lang, "%s\\..\\language.eeai", dir);
    words_read_file(lang, "language.eeai");
    personas_load();
    texts_load();
    if (g_texts_missing) chk_told("mod\\computer.eeai, mod\\prompt.eeai, mod\\units.eeai: not all there - not a personality folder");
}
// the personality folder of a script in dir - ai, or config\personalities in a folder above it - read (once a run):
// the names it may reach (persona.fuchs, its usings' namespaces)
internal void chk_folder_of(const char *dir, const char *ai) {
    char p[MAX_PATH] = "";
    if (ai) GetFullPathNameA(ai, MAX_PATH, p, NULL);
    else for (char up[MAX_PATH] = ""; !g_chk_ai[0];) {
        if (!up[0]) lstrcpyA(up, dir);
        snprintf(p, sizeof p, "%s\\config\\personalities", up);
        if (chk_is_folder(p)) break;
        p[0] = 0;
        char *s = strrchr(up, '\\');
        if (!s) break;
        *s = 0;
    }
    if (p[0]) chk_folder(p);
}
internal void chk_script(const char *path, const char *ai) {   // a script, after the personalities it may name (persona.fuchs)
    char dir[MAX_PATH];
    lstrcpyA(dir, path);
    char *slash = strrchr(dir, '\\');
    if (slash) *slash = 0;
    chk_folder_of(dir, ai);
    snprintf(g_chk_dir, sizeof g_chk_dir, "%s\\", dir);   // a script's mistakes name it without its folder
    char *text = script_read(path);   // read, checked and compiled as the game does it (test/scripts.c)
    struct xunit u;
    struct xcode *code;
    const char *why = "can't be read";
    int line = 0;
    if (!text || !script_compile(path, text, &u, &code, &why, &line)) { printf("%s:%d: %s\n", path, line > 0 ? line : 1, why); g_chk_n++; }
}
// without arguments, in the game folder (installed beside the DLL): the folder the game reads - <game>\ageofai\
// personalities\, or ageofai.ini's ai_dir as the DLL takes it (config_ai_dir); its window kept open when it is its own
// (started from Explorer: no console it was started in)
internal void chk_game(void) {
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    char *slash = strrchr(path, '\\');
    if (slash) slash[1] = 0;
    lstrcpyA(g_game_dir, path);
    wsprintfA(g_ai_dir, "%sageofai\\personalities\\", path);
    wsprintfA(g_aimod_ini, "%sageofai\\ageofai.ini", path);
    if (GetFileAttributesA(g_aimod_ini) != INVALID_FILE_ATTRIBUTES) settings_read(g_aimod_ini, NULL);
    config_ai_dir();
    if (g_ai_dir_why[0]) printf("ageofai_check: %s - %s instead\n", g_ai_dir_why, g_ai_dir);
    size_t n = strlen(g_ai_dir);
    if (n && g_ai_dir[n - 1] == '\\') g_ai_dir[n - 1] = 0;
    char dir[MAX_PATH];
    lstrcpyA(dir, g_ai_dir);
    printf("ageofai_check: %s\n", dir);
    chk_folder(dir);
    char own[MAX_PATH];   // the player's script of every game, beside ageofai.ini (test/scripts.c SETUP.EEAI)
    script_own_path(own);
    if (GetFileAttributesA(own) != INVALID_FILE_ATTRIBUTES) { printf("ageofai_check: %s\n", own); chk_script(own, NULL); }
}
// THE ENGINE'S SPEED, measured without the game (a change to expr.c: the same output, the time before and after):
//   ageofai_check --bench <script.eeai> [runs]   the script run dry (test/scripts.c THE DRY RUN: the clock jumps to where
//                                                it waits, its commands written, not run) - the first run's commands to
//                                                <script>.out, the best time of the runs
//   ageofai_check --eval <runs> <expression>     a text's expression worked out runs times (x_eval, no game: numbers,
//                                                texts, lists, the builtin functions) - its value and the time of one
internal double chk_ms(void) {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)f.QuadPart;
}
internal int chk_bench(const char *path, int runs) {
    char out[MAX_PATH], dir[MAX_PATH];
    lstrcpyA(dir, path);
    if (strrchr(dir, '\\')) *strrchr(dir, '\\') = 0;
    chk_folder_of(dir, NULL);   // the namespaces it may use (using aoai.unitkinds), as in a game
    char *text = script_read(path);
    struct xunit u;
    struct xcode *code;
    const char *why = "can't be read";
    int line = 0;
    double t0 = chk_ms(), best = 0;
    int lists = 0, dicts = 0;   // the lists and dicts it still holds at its first run's end (expr.c LISTS, DICTS)
    size_t left = 0;   // its values' region at a run's end (what it dropped on its way cleared out: expr.c xvm_gc)
    if (!text || !script_compile(path, text, &u, &code, &why, &line)) { printf("%s:%d: %s\n", path, line > 0 ? line : 1, why); return 1; }
    double compiled = chk_ms() - t0;
    snprintf(out, sizeof out, "%s.out", path);
    for (int i = 0; i < runs; i++) {
        struct xregion reg = { 0 }, *r0 = g_xr;
        reg.busy = 1;
        g_xr = &reg;
        g_dry_out = fopen(i ? "NUL" : out, "wb");
        if (!g_dry_out) { printf("%s: can't be written\n", out); return 1; }
        g_dry_now = 2.0;
        x_triggers_reset();
        g_x_hooks.now = dry_now; g_x_hooks.wait = NULL; g_x_hooks.command = dry_command; g_x_hooks.did = dry_did; g_x_hooks.note = NULL;
        g_x_machines = scripts_machines;
        t0 = chk_ms();
        struct xvm *m = xvm_new(code, 0);
        const char *stop = "no memory";
        if (m) m->reg = &reg;
        g_dry_vm = m;
        int r = m ? xvm_turn(m, &stop) : XVM_FAIL;
        while (r == XVM_YIELD) { dry_wait(m->wake); r = xvm_turn(m, &stop); }
        xhl_sweep();   // (the lists and dicts still held at the end: what it keeps, not what it dropped)
        if (!i) { lists = g_xhl_n; dicts = g_xdict_n; }
        g_dry_vm = NULL;
        double ms = chk_ms() - t0;
        if (r != XVM_DONE) fprintf(g_dry_out, "stopped at line %d - %s\n", m ? m->line : 0, stop);
        if (r != XVM_DONE && !i) printf("%s:%d: stopped - %s\n", path, m ? m->line : 0, stop);
        if (!i || ms < best) best = ms;
        if (reg.total + g_xt_keep.total > left) left = reg.total + g_xt_keep.total;   // (its triggers' with it)
        free(m);
        memset(&g_x_hooks, 0, sizeof g_x_hooks);
        g_xr = r0;
        x_region_free(&reg);
        fclose(g_dry_out);
        g_dry_out = NULL;
    }
    printf("%-28s %9.3f ms (best of %d; read and compiled in %.3f ms; its values take %u KB at the end, %d lists, %d dicts)\n",
           strrchr(path, '\\') ? strrchr(path, '\\') + 1 : path, best, runs, compiled, (unsigned)(left >> 10), lists, dicts);
    return 0;
}
internal int chk_eval(int runs, const char *src) {
    struct xctx c;
    struct xval v;
    char t[XVAL_CAP];
    int ok = 1;
    memset(&c, 0, sizeof c);
    c.found = 1; c.nogame = 1;
    double t0 = chk_ms();
    for (int i = 0; i < runs && ok; i++) ok = x_eval(src, &c, &v);
    double ms = chk_ms() - t0;
    if (!ok) { printf("%s: %s\n", src, c.failed ? g_x_last_fail : "not an expression"); return 1; }
    xto_text(&v, t, sizeof t);
    printf("%8.1f ns  %-44.44s = %.40s\n", ms * 1e6 / runs, src, t);
    return 0;
}
// one argument of the command line: a personality folder, a folder of scripts, a file (its folder, or a script)
internal void chk_arg(const char *arg, const char *ai) {
    char full[MAX_PATH], dir[MAX_PATH], up[MAX_PATH];
    DWORD at = GetFullPathNameA(arg, MAX_PATH, full, NULL) ? GetFileAttributesA(full) : INVALID_FILE_ATTRIBUTES;
    if (at == INVALID_FILE_ATTRIBUTES) { printf("ageofai_check: %s: no such file or folder\n", arg); g_chk_n++; return; }
    if ((at & FILE_ATTRIBUTE_DIRECTORY) && chk_is_folder(full)) { chk_folder(full); return; }
    if (at & FILE_ATTRIBUTE_DIRECTORY) {   // a folder of scripts (tests\scenarios): each of its .eeai files
        char pat[MAX_PATH], path[MAX_PATH];
        snprintf(pat, sizeof pat, "%s\\*.eeai", full);
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA(pat, &fd);
        if (h == INVALID_HANDLE_VALUE) return;
        do {
            snprintf(path, sizeof path, "%s\\%s", full, fd.cFileName);
            chk_script(path, ai);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
        return;
    }
    if (!lstrcmpiA((strrchr(full, '\\') ? strrchr(full, '\\') + 1 : full), "texfix.eeai")) { texfix_read_file(full, "texfix.eeai"); return; }
    if (!lstrcmpiA((strrchr(full, '\\') ? strrchr(full, '\\') + 1 : full), "language.eeai")) { words_read_file(full, "language.eeai"); return; }
    lstrcpyA(dir, full);
    char *slash = strrchr(dir, '\\');
    if (slash) *slash = 0;
    lstrcpyA(up, dir);   // a file of mod\: the folder above it
    slash = strrchr(up, '\\');
    if (slash && !lstrcmpiA(slash + 1, "mod")) *slash = 0;
    if (chk_is_folder(dir)) chk_folder(dir);
    else if (chk_is_folder(up)) chk_folder(up);
    else chk_script(full, ai);
}
#include "check/lsp.c"   // ageofai_check --lsp: the language server (an editor's mistakes while it is typed)
int main(int argc, char **argv) {
    const char *ai = NULL;
    int n = 0;
    if (argc >= 2 && !strcmp(argv[1], "--lsp")) {   // (the host: the server reads the files' tops as the check does - its records)
        InitializeCriticalSection(&g_x_lock);
        x_host_install();
        return lsp_main();
    }
    if (argc >= 3 && !strcmp(argv[1], LSP_CHECK)) {   // one check of the server's, the editor's texts on stdin
        InitializeCriticalSection(&g_x_lock);
        x_host_install();
        g_x_told = chk_told;
        lsp_child_texts();
        chk_arg(argv[2], NULL);
        return g_chk_n ? 1 : 0;
    }
    if (argc >= 3 && (!strcmp(argv[1], "--bench") || !strcmp(argv[1], "--eval"))) {
        InitializeCriticalSection(&g_x_lock);
        InitializeCriticalSection(&g_lock);
        x_host_install();
        g_x_told = chk_told;
        if (argv[1][2] == 'e') return argc >= 4 ? chk_eval(atoi(argv[2]) > 0 ? atoi(argv[2]) : 1, argv[3]) : 1;
        char full[MAX_PATH];
        GetFullPathNameA(argv[2], MAX_PATH, full, NULL);
        return chk_bench(full, argc >= 4 && atoi(argv[3]) > 0 ? atoi(argv[3]) : 5);
    }
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--ai") && i + 1 < argc) ai = argv[++i];
        else n++;
    }
    InitializeCriticalSection(&g_x_lock);
    x_host_install();
    g_x_told = chk_told;
    if (!n) {   // the game's own folder
        DWORD pids[2];
        int own = GetConsoleProcessList(pids, 2) == 1;
        chk_game();
        if (g_unit_nlater) printf("ageofai_check: %d unit.<identifier> name(s) not checked - the game's data checks them at its start\n", g_unit_nlater);
        printf("ageofai_check: %d mistake(s)\n", g_chk_n);
        if (own) { printf("\n(Enter closes this window - usage: ageofai_check <personality folder | file.eeai> ...)\n"); getchar(); }
        return g_chk_n ? 1 : 0;
    }
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--ai")) { i++; continue; }
        chk_arg(argv[i], ai);
    }
    if (g_unit_nlater) printf("ageofai_check: %d unit.<identifier> name(s) not checked - the game's data checks them at its start\n", g_unit_nlater);
    printf("ageofai_check: %d mistake(s)\n", g_chk_n);
    return g_chk_n ? 1 : 0;
}
