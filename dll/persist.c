// SAVED GAMES: the mod's own state goes into a file next to the save. Included by eeaimod.c after diplo.c.
//
// The game saves its own AI managers (build, civilization, research, resource, unit, wall), the stances, names and
// colours; what the mod rebuilds by itself (income rates, defence layout, siege, threat) needs nothing. Lost without
// this file: opinions and grudges, alliance times, who capitulated to whom, pending offers and promised tribute, the
// "already said" flags of the situations, the army accounts of the budget, the language model's memories (what it
// and you, and the AIs among themselves, said - block llm_memory), the diplomacy screen's talk (block talk) and the offers written on it (drafts), who killed which types of whose and when (kill_log),
// what each AI's personality remembers (its fields, let at a file's top - persona_state, matched by name on load), the
// mod's armies (who is in the force, whether it is out - the game saves only the members' ai_held), the scripts
// (setup.eeai, a test's: their sources, variables, triggers and timers - block scripts, test/scripts.c), the wrecks
// going down and the corpses kept past the game's time (block remains, engine/collect_remains.c).
//
// Every save goes through 0x540ACA cdecl(UString *file, int, int, UString folder by value) -> 0 on success
// (save dialog EEASaveGame::vf1, autosave, quicksave, the network save message: 4 call sites, all redirected). After a
// successful save <game>\<folder><file without .ees>.ageofai is written: a header with the .ees file's size and write
// time, then named blocks {tag, size, layout, bytes}. On a saved-game start (game start hook, mode 2) the matching
// .ageofai is read after the new-game resets: only if size and write time still match the .ees (a save made later
// without the mod leaves a stale file behind), and only blocks whose tag, size and layout match (a newer DLL with
// other layouts just starts fresh for those). All times inside are game times, which the save restores.
// Layout: the size alone let a struct changed to the same size through (fields reordered, int <-> float) - its
// bytes became other values. Each block carries a hash of its variable's definition, the structs it names and the
// macros of its sizes (scripts/build/persist_layout.py -> persist_layout.h, run by build.sh); a variable block of one
// type's entries (k_var_types) carries its type's, by its typedef. Files of format 1 (no
// layout word: the saves made before it) are read as they always were, blocks matched by tag and size only.
// A block of an earlier era of the players' number (its tables by player PLAYER_SLOTS long then: 16 before
// 2026-12-18) is copied into the tables now through its type of then (persist_layout.py ERAS -> k_layout_era).
// On OpenEE64 the same bytes go into the saved game itself, the game's place for a module's own state (below,
// "OPENEE64: THE STATE IN THE SAVE ITSELF"): no file beside it.
internal int g_persist = 1;   // ageofai.ini [general] save_state
internal const struct { const char *tag; void *p; size_t n; } k_blocks[] = {
#define B(x) { #x, &x, sizeof x }
    B(g_diplo_seen), B(g_diplo_prev), B(g_diplo_due), B(g_war_since), B(g_ally_since), B(g_peace_due),
    B(g_peace_refused), B(g_offer_t), B(g_offer_last), B(g_opinion), B(g_mem), B(g_ido), B(g_regard), B(g_cause_last), B(g_war_betrayal), B(g_diplo_answers),
    B(g_lc_hem),   // ai/landclaim.c HEMMED IN: whose land lies round each AI's
    B(g_vs_serve),   // ai/vassals.c SERVED WELL OR ILL: what each vassal lost lately under its lord
    B(g_pressure), B(g_offer_kind), B(g_truce), B(g_promise), B(g_capit_last), B(g_demand_last), B(g_peace_since), B(g_ally_strain), B(g_ally_idle), B(g_lord), B(g_own_prev), B(g_ws), B(g_sit),
    B(g_no_citizens_since), B(g_bud), B(g_talk_last), B(g_talk_any), B(g_offer_ignored), B(g_lord_since),
    B(g_kills), B(g_kills_light), B(g_kills_min), B(g_kills_min_t), B(g_attack_sent), B(g_hist), B(g_offer_vs), B(g_hlog), B(g_hum),
    B(g_scen_game),   // econ.c: a scenario's game (game_ai_scenarios) - the save's own flags don't tell
    B(g_cp_off),   // engine/civ_powers.c: a game without AoC's civilization powers (skirmish_civ_powers)
    B(g_nv_acc),   // navy.c: the navy account (the map kind is found again)
    B(g_armies),  // armies.c: the force - its members and whether it is out (the game saves only their ai_held); pointers found again by id
    B(g_ho_human), B(g_ho_ai),   // test/takeover.c: a handover's observer (kept in) and its stand-in
    B(g_pl),   // plans.c: each AI's strategy plan, its levers and when it was picked (a loaded game plays on with it)
    B(g_rt), B(g_rt_decay_t),   // returns.c: what each kind of force brought back - the plans' and the air's evidence
    B(g_sw_keep),   // ai/spentwalls.c: the forts' squares, front walls and border gaps its walls stand by (the plans that held them are forgotten)
    B(g_sw_lost),   // ... and the holes the enemy shot into them
    B(g_sw_gates),   // ... and its gates: where they stood, which way, gone and to be laid again
    B(g_sw_once),   // ... and the tiles of its walls seen closing something (ONCE CLOSED: never taken down for closing nothing)
    B(g_gate_lock),   // ai/gatelock.c: the gates the AIs locked (the lock itself is in the game's save)
    B(g_found), B(g_found_town), B(g_found_ntown),   // ai/founding.c: the search for the first town, its parties and what it gave up - pointers found again by id
    B(g_neutral),   // game/neutral.c: the neutral stances (the game's array holds 0 for them)
    B(g_tr_pend), B(g_tr_threat), B(g_tr_made), B(g_tr_share), B(g_tr_free), B(g_trade), B(g_supply), B(g_mr), B(g_haggle), B(g_mediate), B(g_lc), B(g_tsp), B(g_sch), B(g_frf), B(g_fight_obs), B(g_contact), B(g_deeds),   // ai/treaty.c: the proposals waiting for a human, the threats; ai/trade.c: the trade offers made, the minutes short; ai/landclaim.c: the AIs' claims on others' mines; ai/trespass.c: the warnings and ultimatums over trespass; ai/friendly.c: the protests over friendly fire; ai/airstrike.c: the enemy fighters' fire at its bombers, expected and taken; ai/contact.c: who has met whom
#undef B
};
internal uint8_t *llm_mem_save(uint32_t *size);              // llm.c: the language model's memories (variable size)
internal void llm_mem_load(const uint8_t *p, uint32_t size);
internal uint8_t *talk_save(uint32_t *size);                 // chat.c: the talk with each player (the diplomacy screen's)
internal void talk_load(const uint8_t *p, uint32_t size);
internal uint8_t *ds_drafts_save(uint32_t *size);            // screens/diplomacy.c: the offers you wrote and haven't sent
internal void ds_drafts_load(const uint8_t *p, uint32_t size);
internal uint8_t *persona_set_save(uint32_t *size);          // persona_set.c: the personalities themselves
internal void persona_set_load(const uint8_t *p, uint32_t size);
internal uint8_t *persona_state_save(uint32_t *size);        // persona.c: the personalities' fields (let), per AI
internal void persona_state_load(const uint8_t *p, uint32_t size);
internal uint8_t *persona_pick_save(uint32_t *size);         // persona.c: which AI has which personality, whether the game gives them
internal void persona_pick_load(const uint8_t *p, uint32_t size);
internal uint8_t *game_rules_save(uint32_t *size);           // engine/game_rules.c: the rules of an "Age of AI" variant's game
internal void game_rules_load(const uint8_t *p, uint32_t size);
internal uint8_t *uc_remains_save(uint32_t *size);           // engine/collect_remains.c: the wrecks and the corpses kept
internal void uc_remains_load(const uint8_t *p, uint32_t size);
// the blocks of a variable size: their own format, checked as they are read (a layout hash only by k_var_types)
internal const struct { const char *tag; uint8_t *(*save)(uint32_t *size); void (*load)(const uint8_t *p, uint32_t size); } k_var_blocks[] = {
    { "llm_memory", llm_mem_save, llm_mem_load },
    { "talk", talk_save, talk_load },   // chat.c
    { "drafts", ds_drafts_save, ds_drafts_load },   // screens/diplomacy.c
    { "kill_log", kill_log_save, kill_log_load },   // diplo.c
    { "g_intel", intel_save, intel_load },   // intel.c: what each AI remembers (honest_vision) - buildings matched to their units again
#ifndef EE_MOD_NATIVE   // (OpenEE64: a game plays its synced files, the host's - eeaimod.c game_synced_personalities)
    { "personalities", persona_set_save, persona_set_load },   // persona_set.c - before the two that name one of them
#endif
    { "persona_state", persona_state_save, persona_state_load },   // persona.c
    { "persona_pick", persona_pick_save, persona_pick_load },   // persona.c
    { "game_rules", game_rules_save, game_rules_load },   // engine/game_rules.c
    { "scripts", scripts_state_save, scripts_state_load },   // test/scripts.c: the scripts, their variables, triggers and timers
    { "remains", uc_remains_save, uc_remains_load },   // engine/collect_remains.c: the corpses kept and the wrecks going down
};
// the variable blocks of one type's entries: its layout hashed as a fixed block's (persist_layout.py: its typedef, the
// types it holds and the macros of its sizes) - a save's block of another layout is not read
internal const struct { const char *tag, *type; } k_var_types[] = {
    { "remains", "uc_saved" },
};
struct persist_head { char magic[8]; uint32_t version, game_time; uint64_t ees_size; FILETIME ees_time; };
#define PERSIST_FORMAT 2   // 1: blocks {tag[32], size, bytes}; 2: {tag[32], size, layout, bytes}
#define PERSIST_MAX_BLOCK (64u << 20)   // more is a broken file (the largest, g_intel, is 0.7 MB and 32 bytes a unit remembered)
#include "persist_layout.h"
internal uint32_t block_layout(const char *tag) {   // 0: no hash (a variable block not in k_var_types: its own format, checked as it is read)
    for (size_t i = 0; i < sizeof k_layout / sizeof *k_layout; i++) if (!strcmp(k_layout[i].tag, tag)) return k_layout[i].hash;
    return 0;
}
// a block saved while the tables by player had another size (base/players.h: a save of before 16 players, its
// tables 16 long - player 16 none): its entry of k_layout_era, by its size and layout (format 1: its size) -> -1 none
internal int block_era(const char *tag, uint32_t n, uint32_t lay, int v1) {
    for (size_t i = 0; i < sizeof k_layout_era / sizeof *k_layout_era; i++)
        if (k_layout_era[i].load && !strcmp(k_layout_era[i].tag, tag) && k_layout_era[i].size == n && (v1 || k_layout_era[i].hash == lay)) return (int)i;
    return -1;
}

internal int ees_stamp(const char *ees, uint64_t *size, FILETIME *t) {
    os_file_data a;
    if (!os_file_info(ees, &a)) return 0;
    *size = ((uint64_t)a.nFileSizeHigh << 32) | a.nFileSizeLow;
    *t = a.ftLastWriteTime;
    return 1;
}
// <game dir>\<folder><file> with .ees, and the same with .ageofai
internal void persist_paths(const char *folder, const char *file, char *ees, char *side) {
    char dir[MAX_PATH];
    os_strcpyn(dir, g_game_dir, MAX_PATH);   // not the config's folder: under autotest that can be _aimod\config
    os_sprintf(ees, "%s%s%s", dir, folder ? folder : "", file);
    size_t n = strlen(file);
    int has_ext = n > 4 && !os_strcmpi(file + n - 4, ".ees");
    if (!has_ext) os_strcat(ees, ".ees");
    os_strcpy(side, ees);
    os_strcpy(side + strlen(side) - 4, ".ageofai");
}

// THE STATE AS BYTES: the head, then each block {tag[32], size, layout, bytes} - what a .ageofai file holds, and on
// OpenEE64 what the module keeps in the saved game itself (persist_install). NULL when memory ran out
struct persist_buf { uint8_t *p; size_t n, cap; int bad; };
internal void persist_put(struct persist_buf *b, const void *v, size_t n) {
    if (b->bad) return;
    if (b->n + n > b->cap) {
        size_t cap = b->cap ? b->cap : 1 << 16;
        while (cap < b->n + n) cap *= 2;
        uint8_t *p = realloc(b->p, cap);
        if (!p) { b->bad = 1; return; }
        b->p = p;
        b->cap = cap;
    }
    memcpy(b->p + b->n, v, n);
    b->n += n;
}
internal void persist_put_block(struct persist_buf *b, const char *name, const void *p, uint32_t n, uint32_t lay) {
    char tag[32] = { 0 };
    os_strcpyn(tag, name, sizeof tag);
    persist_put(b, tag, sizeof tag);
    persist_put(b, &n, sizeof n);
    persist_put(b, &lay, sizeof lay);
    persist_put(b, p, n);
}
internal uint8_t *persist_bytes(const struct persist_head *h, size_t *size) {
    struct persist_buf b = { 0 };
    persist_put(&b, h, sizeof *h);
    for (size_t i = 0; i < sizeof k_blocks / sizeof *k_blocks; i++)
        persist_put_block(&b, k_blocks[i].tag, k_blocks[i].p, (uint32_t)k_blocks[i].n, block_layout(k_blocks[i].tag));
    for (size_t i = 0; i < sizeof k_var_blocks / sizeof *k_var_blocks; i++) {
        uint32_t mn;
        uint8_t *mp = k_var_blocks[i].save(&mn);
        if (!mp) continue;
        persist_put_block(&b, k_var_blocks[i].tag, mp, mn, block_layout(k_var_blocks[i].tag));
        free(mp);
    }
    if (b.bad) { free(b.p); return NULL; }
    *size = b.n;
    return b.p;
}

internal void persist_write(const char *folder, const char *file) {
    char ees[MAX_PATH * 2], side[MAX_PATH * 2];
    persist_paths(folder, file, ees, side);
    struct persist_head h = { "EEAIMOD", PERSIST_FORMAT, game_time(), 0, { 0, 0 } };
    if (!ees_stamp(ees, &h.ees_size, &h.ees_time)) {
        if (g_log) fprintf(g_log, "# persist: saved game %s not found - no state file\n", ees);
        return;
    }
    size_t n;
    uint8_t *bytes = persist_bytes(&h, &n);
    FILE *f = bytes ? os_fopen(side, "wb") : NULL;
    if (!f) { free(bytes); if (g_log) fprintf(g_log, "# persist: can't write %s\n", side); return; }
    fwrite(bytes, 1, n, f);
    free(bytes);
    fclose(f);
    if (g_log) { fprintf(g_log, "# persist: state saved with %s at %.1f min\n", side, h.game_time / 60000.0); fflush(g_log); }
    // the game deletes old autosaves: drop state files whose save is gone
    char pat[MAX_PATH * 2], *slash = strrchr(side, OS_SEP_C);
    if (!slash) return;
    int dl = (int)(slash - side) + 1;   // (wsprintf has no %.*s)
    os_strcpyn(pat, side, dl + 1);
    os_strcat(pat, "*.ageofai");
    os_find_data fd;
    os_find fh = os_find_first(pat, &fd);
    for (int more = fh != INVALID_HANDLE_VALUE; more; more = os_find_next(fh, &fd)) {
        char other[MAX_PATH * 2];
        os_strcpyn(other, side, dl + 1);
        os_strcat(other, fd.cFileName);
        os_strcpy(other + strlen(other) - 8, ".ees");
        if (os_file_attr(other) == INVALID_FILE_ATTRIBUTES) {
            os_strcpy(other + strlen(other) - 4, ".ageofai");
            if (os_file_delete(other) && g_log)
                fprintf(g_log, "# persist: removed %s (its save is gone)\n", fd.cFileName);
        }
    }
    if (fh != INVALID_HANDLE_VALUE) os_find_close(fh);
}

internal void god_save_begin(void), god_save_end(void);   // engine/godmode.c
internal int __cdecl hook_save_game(void *file, int a, int b, struct ustring folder) {
    // the folder is passed by value and destroyed by the original: read both names first
    char fname[MAX_PATH] = "", dname[MAX_PATH] = "";
    const char *fp = file ? string_text(file) : NULL, *dp = string_text(folder.raw);
    if (fp) os_strcpyn(fname, fp, MAX_PATH);
    if (dp) os_strcpyn(dname, dp, MAX_PATH);
    god_save_begin();   // switched by godmode / playas: saved as this PC's own player
    int r = save_game(file, a, b, folder);
    god_save_end();
    if (g_log) fprintf(g_log, "# persist: game saved as \"%s\" in \"%s\" (result %d)\n", fname, dname, r);
#ifndef EE_MOD_NATIVE   // (OpenEE64: the state is in the save itself, persist_install)
    if (!r && g_persist && fname[0]) persist_write(dname, fname);   // 0 = saved (else the error dialog 0x65C6A9)
#endif
    if (!r && fname[0]) editor_test_saved(dname, fname);   // the editor's test: its scenario kept
    return r;
}

// the head of a state's bytes: this mod's, of a format it reads -> 1 (v1: format 1, no layout word); -1 a newer mod's
// format (told in the log); 0 not the mod's
internal int persist_head_ok(const uint8_t *p, size_t len, struct persist_head *h, int *v1, const char *what) {
    if (!p || len < sizeof *h) return 0;
    memcpy(h, p, sizeof *h);
    if (memcmp(h->magic, "EEAIMOD", 8)) return 0;
    if (h->version != 1 && h->version != PERSIST_FORMAT) {   // a newer mod's file: its blocks can't be read
        if (g_log) fprintf(g_log, "# persist: %s has format %u (this mod reads 1 and %d) - ignored, the AIs start fresh\n",
                           what, h->version, PERSIST_FORMAT);
        return -1;
    }
    *v1 = h->version == 1;   // format 1 (saves made before): no layout word, blocks matched by tag and size
    return 1;
}

// the blocks after the head put back: each whose tag, size and layout match (a newer DLL with other layouts just
// starts fresh for those); a block cut short ends it (a broken file), the blocks before it kept
internal void persist_blocks(const uint8_t *p, size_t len, int v1, const char *what, const char *name, uint32_t saved_at) {
    int got = 0, skipped = 0, broken = 0;
    size_t head = 32 + 4 + (v1 ? 0 : 4);
    if (g_log) fprintf(g_log, "# persist: %s has format %d (blocks matched by tag, size%s)\n", what, v1 ? 1 : PERSIST_FORMAT,
                       v1 ? " - no layout check" : " and layout");
    while (len >= head) {
        char tag[32];
        uint32_t n, lay = 0;
        memcpy(tag, p, sizeof tag);
        tag[31] = 0;
        memcpy(&n, p + 32, sizeof n);
        if (!v1) memcpy(&lay, p + 36, sizeof lay);
        p += head;
        len -= head;
        if (n > PERSIST_MAX_BLOCK || n > len) { broken = 1; break; }
        size_t i = 0, j = 0;
        int e;
        while (i < sizeof k_blocks / sizeof *k_blocks && strcmp(k_blocks[i].tag, tag)) i++;
        while (j < sizeof k_var_blocks / sizeof *k_var_blocks && strcmp(k_var_blocks[j].tag, tag)) j++;
        if (j < sizeof k_var_blocks / sizeof *k_var_blocks && !v1 && lay != block_layout(tag)) {
            skipped++;
            if (g_log) fprintf(g_log, "# persist: block %s skipped (another layout)\n", tag);
        } else if (j < sizeof k_var_blocks / sizeof *k_var_blocks) { k_var_blocks[j].load(p, n); got++; }
        else if (i < sizeof k_blocks / sizeof *k_blocks && k_blocks[i].n == n && (v1 || lay == block_layout(tag))) {
            memcpy(k_blocks[i].p, p, n);
            got++;
        } else if (i < sizeof k_blocks / sizeof *k_blocks && (e = block_era(tag, n, lay, v1)) >= 0) {
            k_layout_era[e].load(p);   // AN EARLIER ERA'S: its tables by player the size they had then, copied over
            got++;
            if (g_log) fprintf(g_log, "# persist: block %s of %d player slots taken into %d\n", tag, k_layout_era[e].slots, PLAYER_SLOTS);
        } else {
            skipped++;
            if (g_log) fprintf(g_log, "# persist: block %s skipped (%s)\n", tag, i == sizeof k_blocks / sizeof *k_blocks ?
                               "unknown" : k_blocks[i].n != n ? "another size" : "another layout");
        }
        p += n;
        len -= n;
    }
    if (broken && g_log) fprintf(g_log, "# persist: %s ends in a broken block - the rest left out\n", what);
    intel_loaded();
    armies_loaded();
    founding_loaded();
    mem_loaded();   // (ai/memory.c: opinions its totals don't make go on as "earlier")
    mem_kills_loaded();
    if (g_log) fprintf(g_log, "# persist: state of %s restored (saved at %.1f min): %d blocks, %d skipped\n", name,
                       saved_at / 60000.0, got, skipped);
}

// a saved game starts (game start hook, after the new-game resets): its state file, if it belongs to it
internal void persist_load(const char *name) {
#ifdef EE_MOD_NATIVE
    (void)name;   // OpenEE64: the save's own state comes as the game loads it (persist_install's reader)
#else
    if (!g_persist || !name || !name[0]) return;
    char ees[MAX_PATH * 2], side[MAX_PATH * 2];
    persist_paths("data" OS_SEP "Saved Games" OS_SEP, name, ees, side);
    FILE *f = os_fopen(side, "rb");
    if (!f) { if (g_log) fprintf(g_log, "# persist: no state file for %s\n", name); return; }
    // read whole before any of it is used: a block cut short (a broken file) left half old, half new state
    long len = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
    uint8_t *bytes = len > 0 && !fseek(f, 0, SEEK_SET) ? malloc((size_t)len) : NULL;
    size_t got = bytes ? fread(bytes, 1, (size_t)len, f) : 0;
    fclose(f);
    struct persist_head h, now;
    int v1 = 0, ok = persist_head_ok(bytes, got, &h, &v1, side);
    if (ok < 0) { free(bytes); return; }   // a newer mod's file (told)
    ok = ok && ees_stamp(ees, &now.ees_size, &now.ees_time) && h.ees_size == now.ees_size &&
#ifdef _WIN32
         !CompareFileTime(&h.ees_time, &now.ees_time);
#else
         h.ees_time.dwLowDateTime == now.ees_time.dwLowDateTime &&
         h.ees_time.dwHighDateTime == now.ees_time.dwHighDateTime;   // (CompareFileTime's 0: the same time)
#endif
    if (!ok) {
        free(bytes);
        if (g_log) fprintf(g_log, "# persist: %s doesn't belong to this save (made without the mod?) - ignored\n", side);
        return;
    }
    persist_blocks(bytes + sizeof h, got - sizeof h, v1, side, name, h.game_time);
    free(bytes);
#endif
}

#ifdef EE_MOD_NATIVE
// OPENEE64: THE STATE IN THE SAVE ITSELF (ee/EEModSavedState.h). The game keeps the module's bytes in its saved game's
// mods block - no .ageofai file beside it, so nothing to match by size and time. Written as any save is made (not the
// scenario editor's scenarios: no game runs there, and a game begun from one starts fresh); read back as the game
// loads a file, inside its game start after the mod's new-game resets (hook_game_start: its persist_load is retail's
// place for the same), NULL for a file that holds none (a scenario, a save made without the mod: the AIs start fresh)
int ageofai_keep_saved_state(uint8_t *(*save)(size_t *size), void (*load)(const uint8_t *p, size_t size));   // openee64/api/main.cpp
int ageofai_in_scenario_editor(void);   // openee64/api/main.cpp
internal uint8_t *persist_save_state(size_t *size) {
    if (!g_persist || ageofai_in_scenario_editor()) return NULL;
    struct persist_head h = { "EEAIMOD", PERSIST_FORMAT, game_time(), 0, { 0, 0 } };
    uint8_t *bytes = persist_bytes(&h, size);
    if (g_log) {
        if (bytes) fprintf(g_log, "# persist: state kept in the save at %.1f min (%.0f KB)\n", h.game_time / 60000.0, *size / 1024.0);
        else fprintf(g_log, "# persist: no memory for the state - the save holds none\n");
        fflush(g_log);
    }
    return bytes;
}
internal void persist_load_state(const uint8_t *p, size_t len) {
    struct persist_head h;
    int v1 = 0;
    if (!g_persist || !p || !len) {
        if (g_log && g_persist) fprintf(g_log, "# persist: the file holds no state of the mod - the AIs start fresh\n");
        return;
    }
    int ok = persist_head_ok(p, len, &h, &v1, "the save's state");
    if (ok <= 0) {
        if (g_log && !ok) fprintf(g_log, "# persist: the save's state is not the mod's - ignored\n");
        return;
    }
    persist_blocks(p + sizeof h, len - sizeof h, v1, "the save's state", "the saved game", h.game_time);
    takeover_loaded();   // (retail's after persist_load: a handover's observer of the save)
}
#endif

// all call sites of the save function: E8 rel32 to it in .text
internal void persist_install(void) {
    g_persist = g_set.save_state;
    int sites = patch_save_game(hook_save_game);
#ifdef EE_MOD_NATIVE
    int kept = ageofai_keep_saved_state(persist_save_state, persist_load_state);
    if (g_log) fprintf(g_log, "# persist: save_state=%d, save hooks %d/4, the state in the save %s\n", g_persist, sites,
                       kept ? "kept" : "FAILED");
#else
    if (g_log) fprintf(g_log, "# persist: save_state=%d, save hooks %d/4\n", g_persist, sites);
#endif
}
