// Hardware write-watchpoint (debug register DR0) for reverse engineering: logs every instruction that
// writes the watched address, with the value and a short EBP-chain backtrace. Enabled from the autotest
// ini ("watch=<hexaddr>", optional "watch_len=1|2|4") so it covers loading and game start. A helper
// thread re-applies the debug registers to every thread of the process every 20 ms, which also catches
// threads created later. Included by eeaimod.c.

#ifdef _WIN32
internal uintptr_t g_watch_addr;
internal int g_watch_len = 1;
internal volatile LONG g_watch_hits;
#define WATCH_MAX_HITS 20000

internal LONG CALLBACK watch_handler(EXCEPTION_POINTERS *ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP) return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *c = ep->ContextRecord;
    if (!(c->Dr6 & 1)) return EXCEPTION_CONTINUE_SEARCH;
    c->Dr6 = 0;
    if (os_atomic_inc(&g_watch_hits) <= WATCH_MAX_HITS && g_log) {
        uint32_t v = 0;
        memcpy(&v, (void *)g_watch_addr, (size_t)g_watch_len);
        char line[400];
        int n = os_sprintf(line, "# watch %08lx: after eip=%08lx value=%lu thread=%lu stack:",
                           (unsigned long)g_watch_addr, (unsigned long)c->Eip, (unsigned long)v, os_thread_id());
        uintptr_t *fp = (uintptr_t *)c->Ebp;
        for (int d = 0; d < 8 && fp; d++) {
            uintptr_t pair[2];
            SIZE_T got;
            if (!ReadProcessMemory(GetCurrentProcess(), fp, pair, sizeof pair, &got)) break;
            n += os_sprintf(line + n, " %08lx", (unsigned long)pair[1]);
            if (pair[0] <= (uintptr_t)fp) break;
            fp = (uintptr_t *)pair[0];
        }
        os_lock_enter(&g_lock);
        fprintf(g_log, "%s\n", line);
        fflush(g_log);
        os_lock_leave(&g_lock);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}

internal void watch_apply_all(DWORD self) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    THREADENTRY32 te = { .dwSize = sizeof te };
    DWORD pid = GetCurrentProcessId();
    DWORD len_bits = g_watch_len == 4 ? 3 : g_watch_len == 2 ? 1 : 0;
    DWORD dr7 = 1 | (1u << 16) | (len_bits << 18);   // L0, RW0 = 01 (write), LEN0
    for (BOOL ok = Thread32First(snap, &te); ok; ok = Thread32Next(snap, &te)) {
        if (te.th32OwnerProcessID != pid || te.th32ThreadID == self) continue;
        HANDLE t = OpenThread(THREAD_GET_CONTEXT | THREAD_SET_CONTEXT | THREAD_SUSPEND_RESUME, FALSE, te.th32ThreadID);
        if (!t) continue;
        CONTEXT c = { .ContextFlags = CONTEXT_DEBUG_REGISTERS };
        if (SuspendThread(t) != (DWORD)-1) {
            if (GetThreadContext(t, &c) && (c.Dr0 != g_watch_addr || (c.Dr7 & 0xF0003) != dr7)) {
                c.Dr0 = g_watch_addr;
                c.Dr7 = (c.Dr7 & ~0xF0003u) | dr7;
                SetThreadContext(t, &c);
            }
            ResumeThread(t);
        }
        CloseHandle(t);
    }
    CloseHandle(snap);
}

internal OS_THREAD(watch_thread, unused) {
    (void)unused;
    DWORD self = os_thread_id();
    for (;;) {
        watch_apply_all(self);
        os_sleep(20);
    }
}

// Start or move the watchpoint at runtime (control command "watch <hexaddr> [len]").
internal void watch_set(uintptr_t addr, int len) {
    static int started;
    g_watch_len = (len == 2 || len == 4) ? len : 1;
    g_watch_addr = addr & ~(uintptr_t)(g_watch_len - 1);
    g_watch_hits = 0;
    if (!started) {
        started = 1;
        AddVectoredExceptionHandler(1, watch_handler);
        os_thread_close(os_thread_new(watch_thread, NULL));
    }
    if (g_log) fprintf(g_log, "# watch: write watchpoint on %08lx len %d\n", (unsigned long)g_watch_addr, g_watch_len);
}

// Experimental byte patches from the autotest ini: patch1..patch16 = <hexaddr>:<original hex>:<new hex>.
// Applied only when the original bytes match, so a wrong address can't corrupt code.
internal void apply_ini_patches(const char *ini) {
    for (int i = 1; i <= 16; i++) {
        char key[16], val[160];
        os_sprintf(key, "patch%d", i);
        os_ini_get("autotest", key, "", val, sizeof val, ini);
        if (!val[0]) continue;
        char *c1 = strchr(val, ':'), *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
        uint8_t orig[64], repl[64];
        unsigned no = 0, nr = 0, b;
        int ok = c1 && c2;
        if (ok) {
            for (char *p = c1 + 1; p + 1 < c2 && no < sizeof orig && sscanf(p, "%2x", &b) == 1; p += 2) orig[no++] = (uint8_t)b;
            for (char *p = c2 + 1; p[0] && p[1] && nr < sizeof repl && sscanf(p, "%2x", &b) == 1; p += 2) repl[nr++] = (uint8_t)b;
        }
        uint8_t *at = (uint8_t *)(uintptr_t)strtoul(val, NULL, 16);
        ok = ok && no && no == nr && !memcmp(at, orig, no);
        if (ok) {
            DWORD old;
            VirtualProtect(at, nr, PAGE_EXECUTE_READWRITE, &old);
            memcpy(at, repl, nr);
            VirtualProtect(at, nr, old, &old);
            FlushInstructionCache(GetCurrentProcess(), at, nr);
        }
        if (g_log) fprintf(g_log, "# patch%d %s: %s\n", i, val, ok ? "applied" : "REJECTED (bytes differ or bad syntax)");
    }
}

internal void watch_start(const char *ini) {
    apply_ini_patches(ini);
    char buf[32];
    os_ini_get("autotest", "watch", "", buf, sizeof buf, ini);
    if (!buf[0]) return;
    g_watch_addr = (uintptr_t)strtoul(buf, NULL, 16);
    g_watch_len = ini_int("autotest", "watch_len", 1, ini);
    if (g_watch_len != 2 && g_watch_len != 4) g_watch_len = 1;
    g_watch_addr &= ~(uintptr_t)(g_watch_len - 1);   // debug registers need aligned addresses
    AddVectoredExceptionHandler(1, watch_handler);
    os_thread_close(os_thread_new(watch_thread, NULL));
    if (g_log) fprintf(g_log, "# watch: write watchpoint on %08lx len %d\n", (unsigned long)g_watch_addr, g_watch_len);
}
#else   // Linux/macOS: no debug registers set from here, and no retail code for the ini's byte patches - said, not done
internal void watch_set(uintptr_t addr, int len) {
    if (g_log) fprintf(g_log, "# watch: no write watchpoint on this system (%08lx len %d)\n", (unsigned long)addr, len);
}
internal void watch_start(const char *ini) {
    char buf[32];
    os_ini_get("autotest", "watch", "", buf, sizeof buf, ini);
    if (buf[0] && g_log) fprintf(g_log, "# watch: no write watchpoint on this system (%s)\n", buf);
}
#endif

// Crash log: the first access violations / illegal instructions with module+offset and an EBP-chain
// backtrace. First-chance, so exceptions the game handles itself show up too: each code address is logged once,
// at most 8 different ones a session (handled exceptions repeating at one place - IsBadReadPtr probes raise them - used up
// the old cap of 8 lines before the real crash came). Everything under g_lock with static buffers: a stack overflow
// (0xC00000FD) leaves the handler a few KB of stack - for it one short line without formatting functions.
#ifdef _WIN32
#define CRASH_SITES 8
internal uintptr_t g_crash_eip[CRASH_SITES];
internal int g_crash_n;
internal char g_crash_line[2400], g_crash_at[160], g_crash_path[MAX_PATH];
internal uintptr_t g_crash_words[256];
// A call through a null pointer (the code address in the first 64 KB) is never an exception anyone handles on purpose,
// and where a module's thread catches it itself the top-level filter never runs: the player's game, 2026-11-27, died in a
// thread of the graphics driver (nvwgf2um.dll) calling 0 - no crash box, no report, only the log's line. Such a one goes
// to the crash box at once (crash_box.c sets this; NULL without it). So does 0xC0000002: the game's msvcrt raises it
// from _purecall (a virtual call on an object being destroyed) and then ends the process itself - the player's game of
// 2026-12-02 died so in the units' draw (in_model_ok on a model's frame half torn down) with no box, as an island test
// run had before.
internal LONG (WINAPI *g_crash_fatal)(EXCEPTION_POINTERS *ep);

// THE ADDRESS SPACE: a 32-bit game has 2 GB of it unless its exe carries the 4 GB flag (Large Address Aware) - then
// 64-bit Windows gives it 4. The game, the mod and the graphics driver take 1.3 GB and more of it on a big map, and
// NVIDIA's driver maps its shader cache (NvMemMapStorage.dll, the .nvph file) as one view of 1 GB: a gigantic map of
// the mod's own, headless with the full picture (2026-12-10), 2330 MB in use with the flag, 1024 of them that view;
// without the flag the lower 2 GB held 1344 MB, its largest free block 197 MB, and no view. A player's game without
// the flag (GitHub issue 11, 2026-12-09: 1756 MB in use, driver 591.86, a 440-tile map) died in NvMemMapStorage on
// one of the driver's threads, writing through a null pointer. Nothing gives a running process more: Windows reads
// the flag from the exe's header at its start (ageofai_config.exe's Game page sets it) - so the log says what the
// game has, a game without it gets a notice, and a crash's line says how full the space was.
internal void mem_space(unsigned *used_mb, unsigned *free_max_mb) {   // MB in use and the largest free block
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    uintptr_t a = (uintptr_t)si.lpMinimumApplicationAddress, end = (uintptr_t)si.lpMaximumApplicationAddress;
    uint64_t used = 0, free_max = 0;
    MEMORY_BASIC_INFORMATION mbi;
    while (a < end && VirtualQuery((void *)a, &mbi, sizeof mbi)) {
        if (mbi.State == MEM_FREE) { if (mbi.RegionSize > free_max) free_max = mbi.RegionSize; }
        else used += mbi.RegionSize;
        if ((uintptr_t)mbi.BaseAddress + mbi.RegionSize <= a) break;
        a = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
    }
    *used_mb = (unsigned)(used >> 20);
    *free_max_mb = (unsigned)(free_max >> 20);
}

internal void memory_check(void) {
    if (!g_log) return;
    MEMORYSTATUSEX ms = { .dwLength = sizeof ms };
    BOOL wow = FALSE;
    if (!GlobalMemoryStatusEx(&ms)) return;
    IsWow64Process(GetCurrentProcess(), &wow);   // a 32-bit program on 64-bit Windows: the flag would give it 4 GB
    const uint8_t *exe = (const uint8_t *)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(exe + ((const IMAGE_DOS_HEADER *)exe)->e_lfanew);
    int laa = (nt->FileHeader.Characteristics & IMAGE_FILE_LARGE_ADDRESS_AWARE) != 0;
    unsigned total = (unsigned)(ms.ullTotalVirtual >> 20), used, free_max;
    mem_space(&used, &free_max);
    fprintf(g_log, "# memory: the address space %u MB (the exe's 4 GB flag %s%s), %u MB in use, the largest free block %u MB\n",
            total, laa ? "set" : "not set", wow ? "" : ", not on 64-bit Windows", used, free_max);
    if (wow && total < 3072)
        notice("the game has 2 GB of memory, not 4",
               "its exe hasn't the 4 GB flag (Large Address Aware): big maps run out of memory, and the graphics driver finds no room "
               "for its shader cache - a crash. ageofai_config.exe, the Game page: Allow 4 GB (the game closed)");
}

internal void crash_addr(char *buf, size_t cap, uintptr_t a) {
    HMODULE hm = NULL;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)a, &hm) && GetModuleFileNameA(hm, g_crash_path, sizeof g_crash_path)) {
        const char *b = strrchr(g_crash_path, 0x5C);
        snprintf(buf, cap, "%08lx(%s+%lx)", (unsigned long)a, b ? b + 1 : g_crash_path, (unsigned long)(a - (uintptr_t)hm));
        return;
    }
    // no module there now: one unloaded before? ntdll keeps the last unloads (base, size, name - its entries from +0x14
    // a WCHAR[32]); a game that started up crashed now and then in a window procedure at ...f9c7 of a freed module,
    // every time at another base (GOG's DirectX wrapper as _ddraw.dll in the game folder: the engine loads every DLL
    // there and unloads it again). Every unload at that place: a base used again (Mss32.dll's after _ddraw.dll's) would
    // otherwise hide the one whose code it was
    typedef void (WINAPI *unload_trace_fn)(ULONG **size, ULONG **count, void **trace);
    unload_trace_fn trace_ex = (unload_trace_fn)(void *)GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlGetUnloadEventTraceEx");
    ULONG *size = NULL, *count = NULL;
    uint8_t **trace = NULL;
    if (trace_ex) trace_ex(&size, &count, (void **)&trace);
    int n = snprintf(buf, cap, "%08lx", (unsigned long)a), first = 1;
    if (size && count && trace && *trace && *size >= 0x54 && *count <= 1024)
        for (ULONG i = 0; i < *count && n < (int)cap - 60; i++) {
            const uint8_t *e = *trace + i * *size;
            uintptr_t base = *(const uintptr_t *)e;
            if (!base || a < base || a >= base + *(const SIZE_T *)(e + 4)) continue;
            n += snprintf(buf + n, cap - n, "%s%.32ls+%lx", first ? "(unloaded " : " or ", (const wchar_t *)(e + 0x14), (unsigned long)(a - base));
            first = 0;
        }
    if (!first) snprintf(buf + n, cap - n, ")");
}

internal void (*g_crash_seen)(void);   // crash_box.c: its filter in front again, before Windows looks for a handler

internal char *crash_hex(char *p, uint32_t v) {   // 8 hex digits, no library call (stack overflow path)
    for (int s = 28; s >= 0; s -= 4) *p++ = "0123456789abcdef"[(v >> s) & 15];
    return p;
}

internal LONG CALLBACK crash_handler(EXCEPTION_POINTERS *ep) {
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if ((code & 0xF0000000) != 0xC0000000)   // errors only (an island run ended with 0xC0000002 and no log line)
        return EXCEPTION_CONTINUE_SEARCH;
    if (g_crash_seen && code != 0xC00000FD) g_crash_seen();   // (a stack overflow leaves no room for its log line)
    if (!g_log) return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *c = ep->ContextRecord;
    int fatal = ((code == 0xC0000005 && c->Eip < 0x10000) || code == 0xC0000002) && g_crash_fatal;
    os_lock_enter(&g_lock);
    int i = 0;
    while (i < g_crash_n && g_crash_eip[i] != c->Eip) i++;
    if (i < g_crash_n || g_crash_n == CRASH_SITES || !g_log) {
        os_lock_leave(&g_lock);
        return fatal ? g_crash_fatal(ep) : EXCEPTION_CONTINUE_SEARCH;
    }
    g_crash_eip[g_crash_n++] = c->Eip;
    char *line = g_crash_line;
    if (code == 0xC00000FD) {   // stack overflow: code, address, esp, ebp only
        char *p = line;
        memcpy(p, "# exception c00000fd at ", 24); p += 24;
        p = crash_hex(p, c->Eip);
        memcpy(p, " (stack overflow) esp=", 22); p += 22;
        p = crash_hex(p, c->Esp);
        memcpy(p, " ebp=", 5); p += 5;
        p = crash_hex(p, c->Ebp);
        *p++ = 10; *p = 0;
        fputs(line, g_log);
        fflush(g_log);
        os_lock_leave(&g_lock);
        return EXCEPTION_CONTINUE_SEARCH;
    }
    char *at = g_crash_at;
    crash_addr(at, sizeof g_crash_at, c->Eip);
    int n = snprintf(line, sizeof g_crash_line, "# exception %08lx at %s thread %lu", code, at, os_thread_id());
    if (code == 0xC0000005 && ep->ExceptionRecord->NumberParameters >= 2)   // access violation: what and where
        n += snprintf(line + n, sizeof g_crash_line - n, ", %s %08lx",
                      ep->ExceptionRecord->ExceptionInformation[0] == 8 ? "execute"
                      : ep->ExceptionRecord->ExceptionInformation[0] ? "write" : "read",
                      (unsigned long)ep->ExceptionRecord->ExceptionInformation[1]);
    n += snprintf(line + n, sizeof g_crash_line - n, "; eax=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx; stack:",
                  c->Eax, c->Ecx, c->Edx, c->Esi, c->Edi);
    uintptr_t *fp = (uintptr_t *)c->Ebp;
    for (int d = 0; d < 10 && fp && n < (int)sizeof g_crash_line - 200; d++) {
        uintptr_t pair[2];
        SIZE_T got;
        if (!ReadProcessMemory(GetCurrentProcess(), fp, pair, sizeof pair, &got)) break;
        crash_addr(at, sizeof g_crash_at, pair[1]);
        n += snprintf(line + n, sizeof g_crash_line - n, " %s", at);
        if (pair[0] <= (uintptr_t)fp) break;
        fp = (uintptr_t *)pair[0];
    }
    // code without frame pointers (DDRAW.dll, drivers) breaks the chain: also list stack words that point into
    // a module's code, the likely return addresses
    n += snprintf(line + n, sizeof g_crash_line - n, "; scan:");
    uintptr_t *words = g_crash_words;
    SIZE_T got = 0;
    ReadProcessMemory(GetCurrentProcess(), (void *)c->Esp, words, sizeof g_crash_words, &got);
    for (size_t k = 0, shown = 0; k < got / sizeof *words && shown < 30 && n < (int)sizeof g_crash_line - 200; k++) {
        HMODULE hm;
        MEMORY_BASIC_INFORMATION mbi;
        if (words[k] >= g_code_lo && words[k] < g_code_hi) {   // the game's code (its pages may not say execute)
            n += snprintf(line + n, sizeof g_crash_line - n, " [%u]%08lx", (unsigned)k, (unsigned long)words[k]);
            shown++;
            continue;
        }
        if (words[k] < 0x10000 || !VirtualQuery((void *)words[k], &mbi, sizeof mbi)
            || !(mbi.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY | PAGE_EXECUTE))
            || !GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   (LPCSTR)words[k], &hm)) continue;
        crash_addr(at, sizeof g_crash_at, words[k]);
        n += snprintf(line + n, sizeof g_crash_line - n, " [%u]%s", (unsigned)k, at);
        shown++;
    }
    // the handlers Windows asks before the crash box, the nearest first: a crash without the box ended at one of them
    n += snprintf(line + n, sizeof g_crash_line - n, "; handlers:");
    uintptr_t rec = (uintptr_t)((NT_TIB *)NtCurrentTeb())->ExceptionList;
    for (int k = 0; k < 8 && rec && rec != (uintptr_t)-1 && n < (int)sizeof g_crash_line - 200; k++) {
        uintptr_t pair[2];
        if (!ReadProcessMemory(GetCurrentProcess(), (void *)rec, pair, sizeof pair, &got)) break;
        crash_addr(at, sizeof g_crash_at, pair[1]);
        n += snprintf(line + n, sizeof g_crash_line - n, " %s", at);
        rec = pair[0];
    }
    unsigned used, free_max;   // a driver or the game out of address space faults on a null it didn't check
    mem_space(&used, &free_max);
    snprintf(line + n, sizeof g_crash_line - n, "; memory: %u MB in use, the largest free block %u MB", used, free_max);
    fprintf(g_log, "%s\n", line);
    fflush(g_log);
    os_lock_leave(&g_lock);
    return fatal ? g_crash_fatal(ep) : EXCEPTION_CONTINUE_SEARCH;
}
#else   // Linux/macOS: no exception handler of the mod's (a signal handler would be one); a code address as a number
// alone - its module and offset would need dladdr, which glibc declares only under _GNU_SOURCE
internal void crash_addr(char *buf, size_t cap, uintptr_t a) { snprintf(buf, cap, "%08lx", (unsigned long)a); }
#endif
