// THE SAME MOD AND SETTINGS ON EVERY PC OF A MULTIPLAYER GAME (the player 2026-12-02: "thats desperatly needed anyways,
// so much shit that could cause a desync"). The game is lockstep: every PC simulates every unit and every AI, so what
// of the mod changes the simulation must be alike on every PC, or the game falls apart. Each PC's ageofai.ini is its
// own; what must be alike: the mod's build (its DLL file's bytes), the personalities (their files' bytes - every AI
// runs on every PC) and every key that isn't [local] (rows.h SETTING_LOCAL: the picture, the camera, the sound, the
// editor's tools, the interface, where files are; a [vanilla] key must be alike even there) - the AI's ([ai_base] and
// the difficulties'), [general]'s, the fixes'. They can't be swapped for one game: nearly all of them are read once at
// the program's start (a part's copy of its keys in its install, a hook installed or not), so the host's values sent
// at its Start would have changed few of them.
// Each PC in a multiplayer lobby sends its fingerprint of them to every PC (mps_lobby_tick: the lobby screen's
// refresh, a test's lobby step - again every 5 s, for whoever joins later): the hashes of the build, the personalities
// and the keys, and a byte per key (its values' hash: the keys that differ named). The host's Start (mapgen.c
// hook_lobby_check) is refused while another human's PC hasn't sent one - a PC without the mod, or with
// vanilla_compatible on - or its differs: the game's error box names the PC and what differs, and nobody's game starts.
// The Age of AI map options and game rules are the host's alone (mapgen.c's and game_rules.c's own messages at its
// Start), [random_map] and [game_rules] are left out here.
// Not with vanilla_compatible (the mod changes nothing of the game then; a PC without the mod knows no such message).
#define MPS_FORMAT 1
#define MPS_KEYS 400               // the per-key bytes a fingerprint holds
internal uint8_t g_mps_row[SETTING_N];   // 1: a key that must be alike (mps_install)
internal int g_mps_keys;           // how many
struct mps_fp {
    uint8_t format, spare;
    uint16_t keys;                 // the per-key bytes that follow (this build's g_mps_keys)
    uint32_t dll, persona, values; // FNV-1a of the DLL file, the personalities' files, the keys' values
    uint8_t key[MPS_KEYS];         // a byte of each key's values' hash, in rows.h's order
};
internal uint32_t (*g_mps_persona_hash)(void);   // the personalities' files (the wiring sets it: voice/persona.c)
internal struct {
    int on, lobby;                 // installed; in a multiplayer lobby since its activation
    DWORD sent;                    // this PC's fingerprint last sent (GetTickCount, 0 never this lobby)
    uint32_t dll;                  // the DLL file's hash (once)
    struct { int got; struct mps_fp fp; } pc[17];   // the fingerprints seen this lobby by sender slot (16: the host's, 0xFE); got 2 unreadable
    char refused[1200];            // the host's last refusal (its box's text)
    char box[1400];                // the next box's text (mps_box_exec)
    DWORD values_sent;             // the host: its values last sent (GetTickCount)
    uint8_t *host;                 // a joined PC: the host's values as they come (MPS_CHUNKS x MPS_CHUNK)
    int host_n, host_chunks, host_ready;
    uint8_t have[64];
    int offer, taken;              // a joined PC: the button offered (the host's values here, unlike this PC's); taken this lobby
} g_mps;
#define MPS_CHUNK 460
#define MPS_CHUNKS 64
internal void mb_offer_changed(void);   // mapgen_button.c: the setup screen's button shown or hidden

internal uint32_t mps_fnv(uint32_t h, const void *p, size_t n) {
    const uint8_t *b = p;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}
// a row's bytes in struct settings / settings_ai (rows.h kinds: settings.c SET_FIELD_*); a text's up to its end
internal int mps_size(const struct setting_row *r, const uint8_t *at) {
    switch (r->kind) {
    case SETK_STR: return (int)strnlen((const char *)at, (size_t)r->a);
    case SETK_STR_P: return PLAYER_SLOTS * r->a;   // (each slot's text is zero-filled after its end: settings.c reads them so)
    case SETK_FLAGS: return r->a * (int)sizeof(int);
    default: return 4;
    }
}
#ifndef EE_MOD_NATIVE   // (retail's DLL: on OpenEE64 the game matches the mods itself, by version - mps_install)
internal uint32_t mps_dll_hash(void) {
    HMODULE self = NULL;
    char path[MAX_PATH];
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)(uintptr_t)mps_dll_hash, &self)
        || !GetModuleFileNameA(self, path, sizeof path)) return 0;
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    uint32_t h = 2166136261u;
    static uint8_t buf[65536];
    DWORD got;
    while (ReadFile(f, buf, sizeof buf, &got, NULL) && got) h = mps_fnv(h, buf, got);
    CloseHandle(f);
    return h;
}
#endif
internal void mps_fp_make(struct mps_fp *fp) {
    memset(fp, 0, sizeof *fp);
    fp->format = MPS_FORMAT;
#ifndef EE_MOD_NATIVE
    if (!g_mps.dll) g_mps.dll = mps_dll_hash();
#endif
    fp->dll = g_mps.dll;
    fp->persona = g_mps_persona_hash ? g_mps_persona_hash() : 0;
    uint32_t all = 2166136261u;
    int k = 0;
    for (int i = 0; i < SETTING_N; i++) {
        const struct setting_row *r = &k_settings[i];
        if (!g_mps_row[i]) continue;
        uint32_t h = 2166136261u;
        for (int d = 0; d < (r->ai ? 3 : 1); d++) {   // (an [ai_base] key: every difficulty's)
            const uint8_t *at = (r->ai ? (const uint8_t *)&g_set_ai[d] : (const uint8_t *)&g_set) + r->off;
            h = mps_fnv(h, at, (size_t)mps_size(r, at));
        }
        all = mps_fnv(all, &h, 4);
        if (k < MPS_KEYS) fp->key[k] = (uint8_t)(h ^ h >> 8 ^ h >> 16 ^ h >> 24);
        k++;
    }
    fp->keys = (uint16_t)(k < MPS_KEYS ? k : MPS_KEYS);
    fp->values = all;
}

// THE HOST'S SETTINGS TAKEN (the player 2026-12-02: "do the take the host's settings button"): a joined PC whose
// keys differ from the host's gets the host's values - the host sends them when a fingerprint unlike its own comes
// (again at most every 5 s), in chunks of the mod's message: format, chunk, chunks, the bytes' count (2), then the
// bytes - every key that must be alike, its whole field (a text zero-filled), in rows.h's order, [ai_base]'s per
// difficulty. The setup screen's button (mapgen_button.c: the options button's place, which a joined PC has free)
// shows on it while they differ from its own; its click writes the keys that differ into this PC's ageofai.ini - a
// test's into its ini's [autotest] - and a box says to start the game again: nearly every key is read at the start.
internal int mps_raw(const struct setting_row *r) {
    switch (r->kind) {
    case SETK_STR: return r->a;
    case SETK_STR_P: return PLAYER_SLOTS * r->a;
    case SETK_FLAGS: return r->a * (int)sizeof(int);
    default: return 4;
    }
}
internal int mps_pack(uint8_t *out, int cap) {   // -> the bytes (out NULL: counted)
    int n = 0;
    for (int i = 0; i < SETTING_N; i++) {
        const struct setting_row *r = &k_settings[i];
        if (!g_mps_row[i]) continue;
        for (int d = 0; d < (r->ai ? 3 : 1); d++) {
            int s = mps_raw(r);
            const uint8_t *at = (r->ai ? (const uint8_t *)&g_set_ai[d] : (const uint8_t *)&g_set) + r->off;
            if (out && n + s <= cap) {
                memcpy(out + n, at, (size_t)s);
                if (r->kind == SETK_STR) { size_t l = strnlen((const char *)at, (size_t)s); memset(out + n + l, 0, (size_t)s - l); }
            }
            n += s;
        }
    }
    return n;
}
internal void mps_values_send(void) {
    static uint8_t blob[MPS_CHUNKS * MPS_CHUNK], msg[6 + MPS_CHUNK];
    DWORD now = os_ticks();
    if (g_mps.values_sent && now - g_mps.values_sent < 5000) return;
    int n = mps_pack(blob, sizeof blob), chunks = (n + MPS_CHUNK - 1) / MPS_CHUNK;
    if (n > (int)sizeof blob || n > 0xFFFF) return;
    for (int c = 0; c < chunks; c++) {
        int len = n - c * MPS_CHUNK < MPS_CHUNK ? n - c * MPS_CHUNK : MPS_CHUNK;
        msg[0] = MPS_FORMAT; msg[1] = (uint8_t)c; msg[2] = (uint8_t)chunks; msg[3] = 0;
        msg[4] = (uint8_t)(n & 0xFF); msg[5] = (uint8_t)(n >> 8);
        memcpy(msg + 6, blob + c * MPS_CHUNK, (size_t)len);
        if (!mod_msg_send(MOD_MSG_HOST_VALUES, msg, 6 + len)) return;
    }
    g_mps.values_sent = now ? now : 1;
    if (g_log) log_locked("# mp settings: the host's values sent (a PC's settings differ: %d bytes in %d messages)\n", n, chunks);
}
// the button's state on a joined PC: the host's values here, unlike this PC's, not taken yet
internal void mps_offer_update(void) {
    int was = g_mps.offer;
    const struct mps_fp *h = g_mps.pc[16].got == 1 ? &g_mps.pc[16].fp : NULL;
    struct mps_fp me;
    if (h) mps_fp_make(&me);
    g_mps.offer = !net_hosting() && !g_mps.taken && g_mps.host_ready && h && h->dll == me.dll && h->values != me.values;
    if (g_mps.offer != was) {
        if (g_log) log_locked("# mp settings: the host's settings %s\n", g_mps.offer ? "offered (they differ from this PC's): the setup screen's button" : "no longer offered");
        mb_offer_changed();
    }
}
internal void mps_values_seen(int from, const uint8_t *data, int len) {
    if (from != 0xFE || net_hosting()) return;   // (only the host's, only on a joined PC)
    if (len < 6 || data[0] != MPS_FORMAT || !data[2] || data[2] > MPS_CHUNKS || data[1] >= data[2]) return;
    int c = data[1], n = data[4] | data[5] << 8;
    if (n != mps_pack(NULL, 0)) {
        if (g_log && !g_mps.host_n) log_locked("# mp settings: the host's values not taken (%d bytes, this build's %d: another build's keys)\n", n, mps_pack(NULL, 0));
        g_mps.host_n = n;
        return;
    }
    if (!g_mps.host && !(g_mps.host = malloc(MPS_CHUNKS * MPS_CHUNK))) return;
    if (g_mps.host_chunks != data[2] || g_mps.host_n != n) { memset(g_mps.have, 0, sizeof g_mps.have); g_mps.host_chunks = data[2]; g_mps.host_n = n; }
    memcpy(g_mps.host + c * MPS_CHUNK, data + 6, (size_t)(len - 6));
    g_mps.have[c] = 1;
    int all = 1;
    for (int k = 0; k < g_mps.host_chunks; k++) all &= g_mps.have[k];
    if (all && !g_mps.host_ready && g_log) log_locked("# mp settings: the host's values came (%d bytes)\n", n);
    g_mps.host_ready = all;
    mps_offer_update();
}
internal void *g_mps_box_vt[UI_ACTION_SLOTS];
internal void __thiscall mps_box_exec(void *action) {
    (void)action;
    error_box_text(g_mps.box);
}
// a value's text as the file has it - a share's and a factor's, a real's with every digit a float holds (the
// fingerprint compares the bytes: the log's 4 digits would not read back alike)
internal void mps_text(const struct setting_row *r, const uint8_t *at, char *out, int cap) {
    float f;
    switch (r->kind) {
    case SETK_SHARE: case SETK_FACTOR: memcpy(&f, at, 4); snprintf(out, (size_t)cap, "%.9g%%", (double)f * 100.0); break;
    case SETK_REAL: memcpy(&f, at, 4); snprintf(out, (size_t)cap, "%.9g", (double)f); break;
    default: setting_text(r, at, out, cap);
    }
}
// the click: the keys that differ written -> how many (and those that would not read back alike, logged)
internal int mps_take(void) {
    if (!g_mps.offer || !g_mps.host) return 0;
    static const char *const diff_sec[3] = { "ai_easy", "ai_base", "ai_hard" };
    int n = 0, wrote = 0, odd = 0;
    char v[MAX_PATH + 64], key[64];
    static uint8_t tmp[16 * MAX_PATH];
    for (int i = 0; i < SETTING_N; i++) {
        const struct setting_row *r = &k_settings[i];
        if (!g_mps_row[i]) continue;
        for (int d = 0; d < (r->ai ? 3 : 1); d++) {
            int s = mps_raw(r);
            const uint8_t *host = g_mps.host + n, *own = (r->ai ? (const uint8_t *)&g_set_ai[d] : (const uint8_t *)&g_set) + r->off;
            n += s;
            int same = r->kind == SETK_STR ? !strncmp((const char *)host, (const char *)own, (size_t)r->a) : !memcmp(host, own, (size_t)s);
            if (same) continue;
            const char *sec = g_autotest ? "autotest" : r->ai ? diff_sec[d] : r->sec, *file = g_autotest ? g_ini : g_aimod_ini;
            if (g_autotest && r->ai && d != 1) continue;   // (a test's [autotest] has one value a key: the medium's)
            for (int p = 0; p < (r->kind == SETK_STR_P ? PLAYER_SLOTS : 1); p++) {
                const struct setting_row one = r->kind == SETK_STR_P ? (struct setting_row){ r->sec, r->key, r->name, SETK_STR, r->ai, r->off, 0, r->def_s, NULL, r->a, 0 } : *r;
                const uint8_t *at = host + (r->kind == SETK_STR_P ? p * r->a : 0);
                mps_text(&one, at, v, sizeof v);
                if (r->kind == SETK_STR_P) snprintf(key, sizeof key, "%s%d", g_autotest ? r->name : r->key, p);
                else os_strcpyn(key, g_autotest ? r->name : r->key, sizeof key);
                os_ini_set(sec, key, v, file);
                // (read back as the file will be: alike, or told)
                if (one.kind != SETK_STR && mps_raw(&one) <= (int)sizeof tmp && setting_value(&one, file, sec, key, v, tmp) && memcmp(tmp, at, (size_t)mps_raw(&one))) odd++;
            }
            wrote++;
            if (g_log) log_locked("# mp settings: the host's [%s] %s = %s taken\n", sec, r->key, r->kind == SETK_STR_P ? "(a value per player)" : v);
        }
    }
    g_mps.taken = 1;
    mps_offer_update();
    if (g_log) log_locked("# mp settings: the host's settings taken - %d values written to %s%s\n", wrote, g_autotest ? g_ini : g_aimod_ini,
                          odd ? " (some won't read back to the very bits: the fingerprint may still differ)" : "");
    snprintf(g_mps.box, sizeof g_mps.box, "%s (%d)", word("mp_taken"), wrote);
    ui_action_queue_own(g_mps_box_vt, (void *)mps_box_exec);
    return wrote;
}

// mptake: the button's click on a joined PC (a test's lobby has no screen) - the host's settings into its ini
internal void cmd_mptake(char *out, const char *args) {
    (void)args;
    if (!g_mps.offer) { REPLY("error: nothing offered (host's values %s, host's fingerprint %s, taken %d)\n", g_mps.host_ready ? "here" : "not here",
                              g_mps.pc[16].got ? "here" : "not here", g_mps.taken); return; }
    REPLY("ok: %d values written\n", mps_take());
}

// IN A MULTIPLAYER LOBBY: this PC's fingerprint to every PC - now and every 5 s (the host keeps the latest by sender)
internal void mps_lobby_tick(void) {
    if (!g_mps.on || !g_mps.lobby || !game_server()) return;
    if (game_time()) { g_mps.lobby = 0; return; }   // (the game runs: the lobby is over - nothing more in its turns)
    DWORD now = os_ticks();
    if (g_mps.sent && now - g_mps.sent < 5000) return;
    struct mps_fp fp;
    mps_fp_make(&fp);
    if (!mod_msg_send(MOD_MSG_FINGERPRINT, &fp, (int)sizeof fp)) return;
    if (!g_mps.sent && g_log) log_locked("# mp settings: this PC's fingerprint sent (dll %08X, personalities %08X, %d keys %08X)\n", fp.dll, fp.persona, fp.keys, fp.values);
    g_mps.sent = now ? now : 1;
}
internal void mps_fp_seen(int from, const uint8_t *data, int n) {
    int at = from == 0xFE ? 16 : from & 15;
    if (n != (int)sizeof(struct mps_fp) || data[0] != MPS_FORMAT) {
        if (g_log && g_mps.pc[at].got != 2) log_locked("# mp settings: a fingerprint not readable (from slot %d, %d bytes, format %d) - another build's\n", from, n, n > 0 ? data[0] : -1);
        g_mps.pc[at].got = 2;
        return;
    }
    if (!g_mps.pc[at].got && g_log) log_locked("# mp settings: the fingerprint of slot %d came\n", from);
    memcpy(&g_mps.pc[at].fp, data, sizeof(struct mps_fp));
    g_mps.pc[at].got = 1;
    if (at == 16) { mps_offer_update(); return; }   // (the host's: a joined PC's button)
    if (!net_hosting()) return;
    struct mps_fp me;   // the host: a PC unlike it gets its values (the button there)
    mps_fp_make(&me);
    if (g_mps.pc[at].fp.dll == me.dll && g_mps.pc[at].fp.values != me.values) mps_values_send();
}
// a lobby set up (single player, host, joined): what came in an earlier one is not this one's
internal void mps_lobby_begin(int multiplayer) {
    g_mps.lobby = multiplayer;
    g_mps.sent = g_mps.values_sent = 0;
    memset(g_mps.pc, 0, sizeof g_mps.pc);
    g_mps.host_ready = g_mps.host_n = g_mps.host_chunks = g_mps.taken = 0;
    memset(g_mps.have, 0, sizeof g_mps.have);
    if (g_mps.offer) { g_mps.offer = 0; mb_offer_changed(); }
}

// THE HOST'S START: every other human's PC has sent a fingerprint like the host's own -> 1, else 0 and the box's text in
// g_mps.refused. humans: the lobby's
internal int mps_check(int humans) {
    struct mps_fp me;
    mps_fp_make(&me);
    int seen = 0, at = 0, cap = (int)sizeof g_mps.refused;
    char *o = g_mps.refused;
    o[0] = 0;
    for (int s = 0; s < 16 && at < cap - 80; s++) {
        if (!g_mps.pc[s].got) continue;
        seen++;
        const struct mps_fp *fp = &g_mps.pc[s].fp;
        if (g_mps.pc[s].got == 2 || fp->dll != me.dll || fp->keys != me.keys) { at += snprintf(o + at, (size_t)(cap - at), "\n%s %d: %s", word("mp_pc"), seen, word("mp_other_build")); continue; }
        if (fp->persona != me.persona) at += snprintf(o + at, (size_t)(cap - at), "\n%s %d: %s", word("mp_pc"), seen, word("mp_other_personalities"));
        if (fp->values == me.values) continue;
        at += snprintf(o + at, (size_t)(cap - at), "\n%s %d: %s", word("mp_pc"), seen, word("mp_other_settings"));
        int named = 0;
        for (int i = 0, k = 0; i < SETTING_N && at < cap - 40; i++) {
            if (!g_mps_row[i]) continue;
            if (k < me.keys && fp->key[k] != me.key[k]) at += snprintf(o + at, (size_t)(cap - at), "%s%s", named++ ? ", " : " ", k_settings[i].key);
            k++;
        }
    }
    if (seen < humans - 1 && at < cap - 80)
        at += snprintf(o + at, (size_t)(cap - at), "\n%s (%d / %d)", word("mp_no_fingerprint"), seen, humans - 1);
    if (g_log) log_locked("# mp settings: the host's Start - %d of %d other PCs' fingerprints%s%s\n", seen, humans - 1,
                          o[0] ? ", refused:" : ", all alike", o);
    return !o[0];
}
// the Start button's check passed on a multiplayer game's host (mapgen.c hook_lobby_check): 0 refused, the box queued
internal int mps_host_start(int humans) {
    if (!g_mps.on || mps_check(humans)) return 1;
    snprintf(g_mps.box, sizeof g_mps.box, "%s%s", word("mp_start_refused"), g_mps.refused);
    ui_action_queue_own(g_mps_box_vt, (void *)mps_box_exec);
    return 0;
}
// the host's last Start refused here (a test's lobby presses it again: test/netgame.c)
internal int mps_refused(void) { return g_mps.refused[0] != 0; }

internal void mps_install(void) {
    for (int i = 0; i < SETTING_N; i++) g_mps_row[i] = os_strcmp(k_settings[i].sec, "random_map") && os_strcmp(k_settings[i].sec, "game_rules");   // (the host's: mapgen.c, game_rules.c)
#define MPS_LOCAL(key) g_mps_row[SETTING_##key] = 0;
    SETTING_LOCAL(MPS_LOCAL)
#undef MPS_LOCAL
    g_mps_keys = 0;
    for (int i = 0; i < SETTING_N; i++) g_mps_keys += g_mps_row[i];
    if (g_set.vanilla_compatible) { if (g_log) fprintf(g_log, "# mp settings: off (vanilla_compatible)\n"); return; }
#ifdef EE_MOD_NATIVE
    // OpenEE64 matches every PC's mods itself: the same mods at the same version, and the Mods page's settings, which
    // the host's game gives the others (docs/openee64.md "Settings"). A file's bytes are no part of it: the same
    // version is the same mod on every system
    if (g_log) fprintf(g_log, "# mp settings: off (OpenEE64 matches the mods by version)\n");
    return;
#endif
    mod_msg_on(MOD_MSG_FINGERPRINT, mps_fp_seen);
    mod_msg_on(MOD_MSG_HOST_VALUES, mps_values_seen);
    g_mps.on = 1;
    if (g_log) fprintf(g_log, "# mp settings: %d keys must be alike on every PC of a multiplayer game%s\n", g_mps_keys,
                       g_mps_keys > MPS_KEYS ? " - MORE than a fingerprint names (MPS_KEYS)" : "");
}
