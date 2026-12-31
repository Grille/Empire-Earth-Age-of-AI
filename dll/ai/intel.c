// INTEL: what an AI knows about its enemies. Included by eeaimod.c after landing.c.
//
// [ai_base] honest_vision (default 1): 0: the mod takes whatever stands on ground an AI has explored for seen. 1: an AI
// knows what a human in its place would - the user: "planning ahead, assuming the enemy has towers and a defence army
// before I ever saw his base, knowing that the huge army I saw 5 minutes ago didn't just disappear because I can't see
// it now":
// - seen now: the unit's tile in its sight, the game's count (attack.c seen_by);
// - memory: every enemy unit seen, with tile, hit points, attack and time; buildings stay known until their spot is
//   looked at again and they are gone; soldiers, ships and aircraft count for 10 minutes at the last place seen
//   (moved on when that place is looked at and they are not there - still in the army estimate). As many as there are
//   (1024 an AI until 2026-12-19, the oldest forgotten then: past minute 150 of a big game, at once with a Library of
//   Alexandria);
// - looked at: the tile in its sight, by whatever shows it (its and its allies' units, the Library's and the Pharos'
//   sight); per 6x6-tile cell the last time its middle was;
// - assumptions: a place not looked at for 3 minutes is assumed held by a quarter of the army it remembers.
// - REVEALED ATTACKERS (with honest_vision; a key of its own, reveal_attackers, until 2026-11-27): an enemy unit that
//   is hitting one of the AI's own units (its last attacker, unit +0x1DC - the game drops it when the attack goal no
//   longer aims at it) counts as seen now, as the player sees the shooter for a moment (the player, 2026-11-04: "as a
//   player i see enemy units for a second when my units get damaged by it"). Without it the artillery behind the
//   player's line shelled the mod's force from beyond its sight unknown: on his save "choke wolf" his Artillery (range
//   12) killed 8-15k of P3's gold + iron in 27 minutes, counter-fire saw it 4 times, the force judged itself 2-3x the
//   enemy it saw and came back trading 5000-8000 hit points for 0-1200 (docs/economy.md "Where it goes: the losses").
//   Seen so, it is remembered where it stood like everything seen. Measured: the save (3 timings) on / off - P3's units
//   lost 22-28k / 22k gold + iron, razed 29, 30, 47 / 31, 41, 57: knowing alone changed nothing (its judgement still
//   took the position for beatable); head-to-head from WWI (Continental, 4 AIs, 12 mirrored games) off - on alive
//   -0.12 (0.16), soldiers +0.3 (16.2), kills +0.7 (30.6), razed -1.3 (13.8): nothing. On (the player's call); the
//   shooters' spots feed airstrike.c.
// The systems ask through seen_by (attack.c), intel_soldiers, intel_army, intel_looked_ago - with 0 those give the
// game's view (nothing remembered, everything looked at now), so every system works under both.
#define INTEL_CELL 6
#define INTEL_NC (600 / INTEL_CELL + 1)   // the map up to 600 tiles (150 until 2026-10-20: on Large / Huge maps, up to ~330 tiles, everything beyond 150 counted as never looked at - landing.c assumed every beach there held)
// kind 0 building, 1 soldier, 2 ship, 3 aircraft, 4 other; id the unit's serial (0 with no unit). EVERY TABLE HERE GOES
// BY THE SERIAL, never by the address alone (lockstep: an address is the PC's allocator's - a new unit at a dead one's
// address took over its record, or was remembered, on one PC and not on another; a serial is never another unit's)
// x < 0: moved on from where it was seen last, that place INTEL_MOVED(x), y (-1: from before 2026-12-31, not known)
#define INTEL_MOVED(x) (-2 - (x))
struct intel_rec { ee_unit *u; int id, owner, type, kind, x, y, hp; float att; uint32_t t; };
#define INTEL_REVEAL 512
// serials (open addressing, cap a power of two, a quarter full at most), each with a number of its own
struct id_map { int *id, *v; unsigned cap; };
internal struct intel {
    struct intel_rec *r; int n, cap;
    struct id_map known;                 // buildings remembered
    struct id_map moving;                // the soldiers, ships, aircraft and the rest it remembers (HONEST INTELLIGENCE FILES); not saved
    uint32_t looked[INTEL_NC][INTEL_NC];
    uint32_t now, last;
    unsigned seen_now, dropped, moved;
} g_intel[PLAYER_SLOTS];

// reveal_attackers, not saved: what hits its units at the last scan (open addressing by serial), the same as a list -
// where each stood, how far from the unit it hit, a building or not (airstrike.c: the shooters) -, revealed so (summed)
internal struct {
    int u[INTEL_REVEAL];
    struct { ivec2 at; short d, bld, gun; } sh[INTEL_REVEAL / 2]; int nsh;
    unsigned n;
} g_rev[PLAYER_SLOTS];
internal int g_intel_seed;   // a saved game without the AIs' memories: they start remembering the buildings of their enemies
internal unsigned intel_hash(int id) { return (unsigned)id * 2654435761u; }
// emptied, with room for n; 0 without memory (then it holds nothing)
internal int id_map_reset(struct id_map *m, int n) {
    unsigned cap = m->cap ? m->cap : 4096;
    while (cap < 4u * (unsigned)n) cap *= 2;
    if (cap != m->cap) {
        free(m->id); free(m->v);
        m->id = malloc(cap * sizeof *m->id); m->v = malloc(cap * sizeof *m->v);
        m->cap = m->id && m->v ? cap : 0;
        if (!m->cap) { free(m->id); free(m->v); m->id = m->v = NULL; return 0; }
    }
    memset(m->id, 0, m->cap * sizeof *m->id);
    return 1;
}
internal void id_map_put(struct id_map *m, int id, int v) {
    if (!m->cap || !id) return;
    unsigned h = intel_hash(id) & (m->cap - 1);
    while (m->id[h] && m->id[h] != id) h = (h + 1) & (m->cap - 1);
    m->id[h] = id; m->v[h] = v;
}
internal int id_map_get(const struct id_map *m, int id) {   // -1: not in it
    if (!m->cap || !id) return -1;
    for (unsigned h = intel_hash(id) & (m->cap - 1); m->id[h]; h = (h + 1) & (m->cap - 1)) if (m->id[h] == id) return m->v[h];
    return -1;
}
// a record more, empty; NULL without memory
internal struct intel_rec *intel_more(struct intel *in) {
    if (in->n == in->cap) {
        int cap = in->cap ? 2 * in->cap : 1024;
        struct intel_rec *r = realloc(in->r, (size_t)cap * sizeof *r);
        if (!r) return NULL;
        in->r = r; in->cap = cap;
    }
    memset(&in->r[in->n], 0, sizeof *in->r);
    return &in->r[in->n++];
}
internal void intel_clear(struct intel *in) {
    free(in->r); free(in->known.id); free(in->known.v); free(in->moving.id); free(in->moving.v);
    memset(in, 0, sizeof *in);
}
internal void intel_new_game(int from_save) {
    for (int p = 0; p < PLAYER_SLOTS; p++) intel_clear(&g_intel[p]);
    memset(g_rev, 0, sizeof g_rev);
    g_intel_seed = from_save;
}
// SAVED (persist.c, block g_intel): {INTEL_SAVED, INTEL_NC, the players' slots}, then each player's: {n, now, last, seen_now,
// dropped, moved}, its cells looked at, its n records - without units and serials, which are the session's (intel_tick
// finds the buildings again). A save made before 2026-12-19 holds the table as it was: 1024 records an AI
#define INTEL_SAVED 0x32544E49u
struct intel_saved { int owner, type, kind, x, y, hp; float att; uint32_t t; };
struct intel_before { struct intel_rec r[1024]; int n, known[4096]; uint32_t looked[INTEL_NC][INTEL_NC], now, last; unsigned seen_now, dropped, moved; };
internal uint8_t *intel_save(uint32_t *size) {
    size_t n = 3 * 4;
    for (int p = 0; p < PLAYER_SLOTS; p++) n += 6 * 4 + sizeof g_intel[p].looked + (size_t)g_intel[p].n * sizeof(struct intel_saved);
    uint8_t *b = malloc(n), *o = b;
    *size = b ? (uint32_t)n : 0;
    if (!b) return NULL;
    uint32_t head[3] = { INTEL_SAVED, INTEL_NC, PLAYER_SLOTS };
    memcpy(o, head, sizeof head); o += sizeof head;
    for (int p = 0; p < PLAYER_SLOTS; p++) {
        const struct intel *in = &g_intel[p];
        uint32_t h[6] = { (uint32_t)in->n, in->now, in->last, in->seen_now, in->dropped, in->moved };
        memcpy(o, h, sizeof h); o += sizeof h;
        memcpy(o, in->looked, sizeof in->looked); o += sizeof in->looked;
        for (int k = 0; k < in->n; k++) {
            const struct intel_rec *e = &in->r[k];
            struct intel_saved q = { e->owner, e->type, e->kind, e->x, e->y, e->hp, e->att, e->t };
            memcpy(o, &q, sizeof q); o += sizeof q;
        }
    }
    return b;
}
internal void intel_load(const uint8_t *b, uint32_t size) {
    uint32_t head[3] = { 0 };
    for (int p = 0; p < PLAYER_SLOTS; p++) intel_clear(&g_intel[p]);
    if (size >= sizeof head) memcpy(head, b, sizeof head);
    if (head[0] != INTEL_SAVED) {   // as it was before
        struct intel_before *w = size == sizeof *w * PLAYER_SLOTS || size == sizeof *w * 16 ? malloc(sizeof *w) : NULL;
        if (g_log) fprintf(g_log, "# intel: the save's memories are %s\n", w ? "of 1024 records an AI - taken over" : "of another format - left out");
        for (unsigned p = 0; w && p < size / sizeof *w && p < PLAYER_SLOTS; p++) {
            struct intel *in = &g_intel[p];
            memcpy(w, b + p * sizeof *w, sizeof *w);
            for (int k = 0; k < w->n && k < 1024; k++) { struct intel_rec *e = intel_more(in); if (e) *e = w->r[k]; }
            memcpy(in->looked, w->looked, sizeof in->looked);
            in->now = w->now; in->last = w->last; in->seen_now = w->seen_now; in->dropped = w->dropped; in->moved = w->moved;
        }
        free(w);
        return;
    }
    if (head[1] != INTEL_NC) return;
    const uint8_t *o = b + sizeof head, *end = b + size;
    for (unsigned p = 0; p < head[2] && p < PLAYER_SLOTS; p++) {
        struct intel *in = &g_intel[p];
        uint32_t h[6];
        if ((size_t)(end - o) < sizeof h + sizeof in->looked) return;
        memcpy(h, o, sizeof h); o += sizeof h;
        memcpy(in->looked, o, sizeof in->looked); o += sizeof in->looked;
        if ((size_t)(end - o) / sizeof(struct intel_saved) < h[0]) return;
        in->now = h[1]; in->last = h[2]; in->seen_now = h[3]; in->dropped = h[4]; in->moved = h[5];
        for (uint32_t k = 0; k < h[0]; k++, o += sizeof(struct intel_saved)) {
            struct intel_saved q;
            struct intel_rec *e = intel_more(in);
            if (!e) break;
            memcpy(&q, o, sizeof q);
            *e = (struct intel_rec){ NULL, 0, q.owner, q.type, q.kind, q.x, q.y, q.hp, q.att, q.t };
        }
    }
}
internal void intel_loaded(void) {   // the memories came with the save: their unit pointers are of the old session
    for (int p = 0; p < PLAYER_SLOTS; p++) {
        struct intel *in = &g_intel[p];
        if (in->n) g_intel_seed = 0;
        for (int k = 0; k < in->n; k++) { in->r[k].u = NULL; in->r[k].id = 0; }
        id_map_reset(&in->known, 0); id_map_reset(&in->moving, 0);
    }
}
internal int intel_remembers(ee_player *pl, ee_unit *u) { return id_map_get(&g_intel[pslot(player_get_index(pl))].known, unit_get_serial(u)) >= 0; }
// a field gun: siege, artillery, the medieval field weapons (the ballista: "the group killer", the player), the
// cannons - what shells a force from where it can't answer, in every age (airstrike.c's shooters, skirmish.c)
internal int sh_gun(ee_unit_type *td) {
    int f = td ? unit_type_get_family(td) : -1;
    return td && unit_type_get_class_id(td) == CLS_LAND && (is_siege(unit_type_get_id(td)) || f == KIND_ARTILLERY || f == KIND_MEDIEVAL_FIELD_WEAPON || f == KIND_MACHINES || f == KIND_SIEGE);
}
internal int intel_revealed(unsigned pi, ee_unit *u) {
    if (pi >= PLAYER_SLOTS || !u) return 0;
    int *rev = g_rev[pi].u, id = unit_get_serial(u);
    for (unsigned h = intel_hash(id) & (INTEL_REVEAL - 1); rev[h]; h = (h + 1) & (INTEL_REVEAL - 1))
        if (rev[h] == id) return 1;
    return 0;
}
internal int intel_kind(ee_unit_type *td) {
    int fam = unit_type_get_class_id(td);
    if (class_is_structure(fam)) return 0;   // a gate stays where it was, as the wall pieces (class building) beside it
    if (is_soldier(td) || is_siege(unit_type_get_id(td))) return 1;
    if (fam == CLS_NAVAL) return 2;
    if (is_air_class(fam)) return 3;
    return 4;
}
// ms since a unit of pl or an ally was near (x, y); 0 with honest_vision off (the game's view: everything at once)
internal uint32_t intel_looked_ago(ee_player *pl, int x, int y) {
    struct intel *in = &g_intel[pslot(player_get_index(pl))];
    if (!g_honest_vision) return 0;
    int cx = x / INTEL_CELL, cy = y / INTEL_CELL;
    if (cx < 0 || cy < 0 || cx >= INTEL_NC || cy >= INTEL_NC) return 0xFFFFFFFFu;
    return in->looked[cx][cy] ? in->now - in->looked[cx][cy] : 0xFFFFFFFFu;
}
// soldiers (and siege) remembered within r tiles of (x, y) and not seen now, seen within the last 5 minutes: hit
// points and attack summed, how many. Nothing with honest_vision off (all of them are seen)
internal void intel_soldiers(ee_player *pl, int x, int y, int r, float *hp, float *att, float *pw, int *n) {
    struct intel *in = &g_intel[pslot(player_get_index(pl))];
    if (!g_honest_vision) return;
    for (int k = 0; k < in->n; k++) {
        struct intel_rec *e = &in->r[k];
        if (e->kind != 1 || e->x < 0 || e->t == in->last || in->now - e->t > 300000) continue;
        if (ivec2_dist2(iv2(e->x, e->y), iv2(x, y)) > r * r) continue;
        *hp += (float)e->hp; *att += e->att; (*n)++;
        if (pw) *pw += (float)e->hp * e->att;
    }
}
// the enemy army it knows of: soldiers seen within 10 minutes (seen now included), summed
internal void intel_army(ee_player *pl, float *hp, float *att, float *pw, int *n) {
    struct intel *in = &g_intel[pslot(player_get_index(pl))];
    for (int k = 0; k < in->n; k++)
        if (in->r[k].kind == 1 && in->now - in->r[k].t <= 600000) {
            *hp += (float)in->r[k].hp; *att += in->r[k].att; (*n)++;
            if (pw) *pw += (float)in->r[k].hp * in->r[k].att;
        }
}

// HONEST INTELLIGENCE FILES (with honest_vision; a key of its own, honest_intel, until 2026-11-27; the
// player 2026-11-11, on training by need measured without a gain: the AI "just magicly knows what counters to train").
// The game's AI keeps a file on each player (EECPIntelligencePlayerFile) and fills it every 30 s from that player's whole
// unit list, no fog (docs/engine-notes.md "The intelligence files see everything"): the unit types its unit selector
// trains counters to (army.c FILL trains from those requests), the strength by domain and the known area its attacks
// pick their target by, its clusters of the player's units. For a mod AI with honest_vision the walk's hit-point test
// (ai_managers.c patch_intel_file_hp) also leaves out an enemy unit the AI neither sees now (seen_by: in its sight,
// a building it has seen, a unit hitting its own) nor remembers (a soldier, ship or aircraft of its memory:
// 10 minutes); an ally's file and its own stay whole. The known area the game seeds with the walk's first unit, known
// or not, is set back to the empty area and seeded by the first unit counted. Left: a remembered unit counts where it
// is now, not where it was seen (the file reads the unit) - in the known area and the clusters only.
// Measured (Continental large from epoch 5, 60 min): the mod against itself (h2h mirrored, 10 games, B with the whole
// files) B - A soldiers +14.5 (se 4.8), kills +8.3 (10.9), losses -8.8 (14.3), razed +1.0 (4.1), alive +0.05 (0.05); against
// the non-cheating game AI (10 each) whole / honest: won 5 / 4, razed 14.7 / 12.9, own losses 64 / 42, soldiers 112 / 123.
// On by the rule (the AI at its strongest without cheating): what it costs is a few soldiers in the field.
internal uintptr_t g_hif_skip;   // the walk's next unit (the jle's target)
internal struct { ee_intel_file *f; int seeded; } g_hif_walk;
internal struct { unsigned known, all, walks; } g_hif_n[PLAYER_SLOTS][PLAYER_SLOTS];   // [AI][player]: the last walk's units counted, alive; walks
internal int hif_remembers(int ai, ee_unit *u) { return id_map_get(&g_intel[pslot(ai)].moving, unit_get_serial(u)) >= 0; }
// the walk's test of unit u (alive: the game's hit-point test) in the file f of computer player cp: 1 counts it
__attribute__((used)) int __cdecl hif_counts(ee_player *cp, ee_intel_file *f, ee_unit *u, int alive) {
    ee_player *o = f ? intel_file_get_player(f) : NULL;
    int ai = cp ? player_get_index(cp) : -1, op = o ? player_get_index(o) : -1;
    if (ai <= 0 || ai >= PLAYER_SLOTS || op < 0 || op >= PLAYER_SLOTS || g_players[ai] != cp || is_vanilla(cp) || !g_honest_vision
        || !u || !is_enemy(cp, o)) return alive;
    if (player_get_units(o) == u) {   // BASIC: the game's own walk, at its list's head - the walk's start: the known area as the file's reset leaves it, for the first unit counted
        g_hif_walk.f = f; g_hif_walk.seeded = 0;
        intel_file_set_area_left(f, 0); intel_file_set_area_right(f, 0); intel_file_set_area_top(f, 0); intel_file_set_area_bottom(f, 0);
        g_hif_n[ai][op].known = g_hif_n[ai][op].all = 0; g_hif_n[ai][op].walks++;
    }
    if (!alive) return 0;
    g_hif_n[ai][op].all++;
    if (!seen_by(u, cp) && !hif_remembers(ai, u)) return 0;
    g_hif_n[ai][op].known++;
    if (g_hif_walk.f == f && !g_hif_walk.seeded) {
        g_hif_walk.seeded = 1;
        intel_file_set_area_left(f, unit_get_x(u)); intel_file_set_area_right(f, unit_get_x(u));
        intel_file_set_area_top(f, unit_get_y(u)); intel_file_set_area_bottom(f, unit_get_y(u));
    }
    return 1;
}
// in place of the jle (a call): the flags the hit points' cmp's, the file in esi, the unit in edi, the computer player at
// [ebp+8] (the update's frame); returns to the unit, or leaves it out at the loop's end
__attribute__((naked, used)) void hif_thunk(void) {
    X86_THUNK("pushl %eax\n\t"
            "pushl %ecx\n\t"
            "pushl %edx\n\t"
            "setg %al\n\t"
            "movzbl %al, %eax\n\t"
            "pushl %eax\n\t"
            "pushl %edi\n\t"
            "pushl %esi\n\t"
            "pushl 8(%ebp)\n\t"
            "call _hif_counts\n\t"
            "addl $16, %esp\n\t"
            "testl %eax, %eax\n\t"
            "popl %edx\n\t"
            "popl %ecx\n\t"
            "popl %eax\n\t"
            "jz 1f\n\t"
            "ret\n"
            "1:\n\t"
            "addl $4, %esp\n\t"
            "jmp *_g_hif_skip");
}
internal void hif_log(unsigned pi, uint32_t now) {   // once a game minute in tests: what each file on an enemy holds
    static uint32_t t[PLAYER_SLOTS];
    if (!g_log || !g_autotest || !g_hif_skip || (t[pi] && now >= t[pi] && now - t[pi] < 60000)) return;
    t[pi] = now ? now : 1;
    char line[512]; int n = 0;
    line[0] = 0;
    for (int o = 0; o < PLAYER_SLOTS && n < (int)sizeof line - 64; o++)
        if (g_hif_n[pi][o].walks) n += snprintf(line + n, sizeof line - (size_t)n, " P%d %u of %u (%u walks)", o, g_hif_n[pi][o].known, g_hif_n[pi][o].all, g_hif_n[pi][o].walks);
    if (n) fprintf(g_log, "# intel: P%u at %.1f min, the game's files on its enemies - units counted of the living:%s\n", pi, now / 60000.0, line);
}

struct intel_scan {
    ee_player *pl; unsigned pi;
    // every unit, in the grid's order (the simulation's: the same in every run of a game), and their serials sorted for
    // intel_live (a record's unit is read only when its serial is in there - by address, a new unit at a dead one's
    // address passed for it, and whether one did was each PC's allocator's). The records are made in
    // the grid's order: in the address order (until 2026-10-22) the memory's order, so the float sums over it followed
    // the heap - which differs between two runs of the same game, more so under load
    // The list grows with the units (6000 until 2026-11-21: past them a remembered building was taken for gone - not
    // live); cut: it could not grow, nothing is gone for not being in it then
    int nlive, cap_live, cut; ee_unit **live; int *by_id;
    int nat; ee_unit *at[INTEL_REVEAL / 2]; short at_d[INTEL_REVEAL / 2];   // reveal_attackers: enemy units hitting its own, from how far
};
internal void intel_unit(ee_unit *u, void *ctx) {
    struct intel_scan *s = ctx;
    ee_player *o = unit_get_owner(u);
    if (!o || !unit_alive(u) || !unit_on_map(u)) return;
    int oi = player_get_index(o);
    if (oi <= 0 || oi >= PLAYER_SLOTS) return;
    if (s->nlive == s->cap_live) {
        int cap = s->cap_live ? 2 * s->cap_live : 8192;
        ee_unit **nl = realloc(s->live, (size_t)cap * sizeof *nl);
        if (nl) s->live = nl;
        int *na = nl ? realloc(s->by_id, (size_t)cap * sizeof *na) : NULL;
        if (na) { s->by_id = na; s->cap_live = cap; }
    }
    if (s->nlive < s->cap_live) s->live[s->nlive++] = u; else s->cut = 1;
    if (o == s->pl && s->nat < INTEL_REVEAL / 2) {
        ee_unit *a = unit_get_attacker(u);
        ee_player *ao = a ? unit_get_owner(a) : NULL;
        if (ao && player_get_index(ao) > 0 && is_enemy(s->pl, ao) && unit_alive(a) && unit_on_map(a)) {
            s->at_d[s->nat] = (short)sqrtf((float)ivec2_dist2(unit_get_tile(a), unit_get_tile(u)));
            s->at[s->nat++] = a;
        }
    }
}
internal int intel_live(struct intel_scan *s, int id) {   // ter_int_cmp: serials are positive, the difference fits
    return id && sim_bsearch(&id, s->by_id, (size_t)s->nlive, sizeof *s->by_id, ter_int_cmp) != NULL;
}
internal void intel_tick(ee_player *pl, uint32_t now) {
    unsigned pi = pslot(player_get_index(pl));
    struct intel *in = &g_intel[pi];
    if (now < in->now) intel_clear(in);   // a new game
    if (!g_honest_vision || (in->now && now - in->now < 3000)) return;
    static struct intel_scan s;
    s.pl = pl; s.pi = pi; s.nlive = 0; s.nat = 0; s.cut = 0;
    grid_each(intel_unit, &s);
    if (s.nlive) {   // the lists are made at the first unit
        for (int k = 0; k < s.nlive; k++) s.by_id[k] = unit_get_serial(s.live[k]);
        sim_sort(s.by_id, (size_t)s.nlive, sizeof *s.by_id, ter_int_cmp);
    }
    in->last = in->now = now;
    int *rev = g_rev[pi].u;
    memset(g_rev[pi].u, 0, sizeof g_rev[pi].u);   // what hits its units now (half full at most: the probe ends)
    g_rev[pi].nsh = 0;
    for (int k = 0; k < s.nat; k++) {
        int id = unit_get_serial(s.at[k]);
        unsigned h = intel_hash(id) & (INTEL_REVEAL - 1);
        while (rev[h] && rev[h] != id) h = (h + 1) & (INTEL_REVEAL - 1);
        if (rev[h]) continue;
        rev[h] = id; g_rev[pi].n++;
        int fam = unit_type_get_class_id(unit_get_type_data(s.at[k]));
        g_rev[pi].sh[g_rev[pi].nsh].at = unit_get_tile(s.at[k]); g_rev[pi].sh[g_rev[pi].nsh].d = s.at_d[k];
        g_rev[pi].sh[g_rev[pi].nsh].gun = (short)sh_gun(unit_get_type_data(s.at[k]));
        g_rev[pi].sh[g_rev[pi].nsh++].bld = class_is_building(fam);
    }
    static uint32_t rev_log[PLAYER_SLOTS];
    if (g_log && now / 600000 != rev_log[pi] / 600000)
        fprintf(g_log, "# intel: P%u at %u min: %u revealed hitting its units (summed over its 3-s scans)\n", pi, now / 60000, g_rev[pi].n);
    rev_log[pi] = now;
    // looked at now
    int size = game_map() ? (int)map_get_size(game_map()) : 0;
    for (int cx = 0; cx < INTEL_NC && cx * INTEL_CELL + INTEL_CELL / 2 < size; cx++)
        for (int cy = 0; cy < INTEL_NC && cy * INTEL_CELL + INTEL_CELL / 2 < size; cy++)
            if (tile_in_sight(map_tile_at(cx * INTEL_CELL + INTEL_CELL / 2, cy * INTEL_CELL + INTEL_CELL / 2), pi)) in->looked[cx][cy] = now;
    // a saved game without memories (made before honest_vision, or without the mod): the buildings of its enemies, as
    // a human loading the game sees them on the explored map. Records without a unit (restored from a save): buildings
    // matched to the one standing at that spot
    int seed = g_intel_seed && now > 60000 && !in->n;
    static int *lost, lost_cap;   // the buildings' records without a unit
    int nlost = 0;
    if (lost_cap < in->n) { int *q = realloc(lost, (size_t)in->cap * sizeof *q); if (q) { lost = q; lost_cap = in->cap; } }
    for (int k = 0; k < in->n && nlost < lost_cap; k++) if (!in->r[k].u && in->r[k].kind == 0) lost[nlost++] = k;
    for (int k = 0; k < s.nlive && (seed || nlost); k++) {
        ee_unit *u = s.live[k];
        ee_unit_type *td = unit_get_type_data(u);
        ee_player *o = unit_get_owner(u);
        if (!is_enemy(pl, o) || intel_kind(td) != 0) continue;
        int x = unit_get_x(u), y = unit_get_y(u), t = unit_type_get_id(td), oi = pslot(player_get_index(o));
        if (seed) {
            struct intel_rec *e = intel_more(in);
            if (!e) break;
            float r, a = 0;
            defence_stats(u, &r, &a);
            e->u = u; e->id = unit_get_serial(u); e->owner = oi; e->type = t; e->kind = 0; e->x = x; e->y = y;
            e->hp = unit_get_hp(u); e->att = a; e->t = now;
            continue;
        }
        for (int j = 0; j < nlost; j++) {
            struct intel_rec *e = &in->r[lost[j]];
            if (e->u || e->x != x || e->y != y || e->type != t || e->owner != oi) continue;
            e->u = u; e->id = unit_get_serial(u);
            break;
        }
    }
    if (seed && g_log) fprintf(g_log, "# intel: P%u at %.1f min: a save without memories - remembers %d buildings of its enemies\n", pi, now / 60000.0, in->n);
    // what it sees now: into the memory
    static struct id_map at;   // its records by serial
    id_map_reset(&at, in->n + s.nlive);
    for (int k = 0; k < in->n; k++) id_map_put(&at, in->r[k].id, k);
    in->seen_now = 0;
    for (int k = 0; k < s.nlive; k++) {
        ee_unit *u = s.live[k];
        ee_player *o = unit_get_owner(u);
        if (!is_enemy(pl, o)) continue;
        if (!unit_in_sight(u, pi) && !intel_revealed(pi, u)) continue;
        in->seen_now++;
        int oi = pslot(player_get_index(o)), id = unit_get_serial(u), j = id_map_get(&at, id);
        struct intel_rec *e = j >= 0 ? &in->r[j] : intel_more(in);
        if (!e) break;
        if (j < 0) id_map_put(&at, id, in->n - 1);
        ee_unit_type *td = unit_get_type_data(u);
        e->u = u; e->id = id; e->owner = oi; e->type = unit_type_get_id(td); e->kind = intel_kind(td);
        e->x = unit_get_x(u); e->y = unit_get_y(u); e->hp = unit_get_hp(u);
        float a = 0, r;
        if (e->kind == 0) defence_stats(u, &r, &a);
        else a = e->hp > 0 ? unit_power(u) / (float)e->hp : 0;
        e->att = a; e->t = now;
    }
    // what it looked at and did not find: buildings gone; soldiers moved on (or dead - seen dying when they were seen
    // the last time); old sightings forgotten
    int n = 0;
    for (int k = 0; k < in->n; k++) {
        struct intel_rec *e = &in->r[k];
        int keep = 1;
        if (e->t != now) {
            int live = s.cut || intel_live(&s, e->id), looked = e->x >= 0 && tile_in_sight(map_tile_at(e->x, e->y), pi);
            if (e->kind == 0) {
                ee_player *o = game_player(e->owner);
                keep = looked ? live && o && is_enemy(pl, o) : live || now - e->t > 6000;
                // a remembered building no longer on the map (destroyed out of sight) keeps its spot but not its pointer:
                // the memory is freed, and a new building allocated there counted as remembered (seen_by). Without a
                // unit it is matched again like a record from a save - to a building of that owner and type at its spot
                if (!live) { e->u = NULL; e->id = 0; }
            }
            else if (!live && now - e->t <= 6000) keep = 0;   // seen until the last look and gone now: died in sight
            else {
                if (looked) { e->x = INTEL_MOVED(e->x); in->moved++; }   // not there any more: somewhere
                if (now - e->t > 600000) keep = 0;
            }
        }
        if (keep) in->r[n++] = *e; else in->dropped++;
    }
    in->n = n;
    id_map_reset(&in->known, in->n); id_map_reset(&in->moving, in->n);
    for (int k = 0; k < in->n; k++) id_map_put(in->r[k].kind == 0 ? &in->known : &in->moving, in->r[k].id, k);
    hif_log(pi, now);
}

// intel P (test): what AI P knows - mode, what it sees now and remembers per owner and kind, looked cells,
// the army it knows of
internal void cmd_intel(char *out, const char *args) {
    int p = atoi(args);
    if (p <= 0 || p >= PLAYER_SLOTS || !g_players[p]) { REPLY("error: intel P\n"); return; }
    struct intel *in = &g_intel[p];
    REPLY("P%d: honest_vision %d, %d records, %u seen at the last look (%.1f min), %u dropped, %u moved on\n", p, g_honest_vision, in->n,
          in->seen_now, in->now / 60000.0, in->dropped, in->moved);
    static const char *kinds[] = { "buildings", "soldiers", "ships", "aircraft", "other" };
    for (int o = 1; o < PLAYER_SLOTS; o++)
        for (int k = 0; k < 5; k++) {
            int now_n = 0, rem = 0, lost = 0;
            for (int j = 0; j < in->n; j++) {
                struct intel_rec *e = &in->r[j];
                if (e->owner != o || e->kind != k) continue;
                if (e->t == in->last) now_n++; else if (e->x < 0) lost++; else rem++;
            }
            if (now_n + rem + lost) REPLY("  P%d %-9s: %d seen now, %d remembered where they were, %d somewhere\n", o, kinds[k], now_n, rem, lost);
        }
    int cells = 0, recent = 0;
    for (int x = 0; x < INTEL_NC; x++)
        for (int y = 0; y < INTEL_NC; y++) {
            if (!in->looked[x][y]) continue;
            cells++;
            recent += in->now - in->looked[x][y] <= 180000;
        }
    float hp = 0, att = 0; int n = 0;
    intel_army(g_players[p], &hp, &att, NULL, &n);
    REPLY("  cells looked at: %d ever, %d within 3 minutes (of %d); the army it knows of: %d soldiers, strength %.0f\n", cells, recent,
          INTEL_NC * INTEL_NC, n, sqrtf(hp * att));
}

// vis P [target] (test): what the per-unit visibility value (unit +0x14 -> +0xC, uint16 per player; seen_by tests
// its low byte) means for moving units - "seen now" or "seen once". For each enemy unit of AI P: the value, and the
// distance to the nearest unit or building of P (its eyes); a histogram by distance and kind.
struct vis_scan {
    ee_player *pl, *target;
    int allies;                          // its allies' units are eyes too (shared vision)
    int ne; ivec2 *eye;             // P's own units and buildings
    int nu; ee_unit *u[4000];            // the enemies
};
internal void vis_unit(ee_unit *u, void *ctx) {
    struct vis_scan *s = ctx;
    ee_player *o = unit_get_owner(u);
    if (!unit_alive(u) || !o || !unit_on_map(u)) return;
    if (o == s->pl || (s->allies && player_get_index(o) > 0 && is_ally(s->pl, o))) { list_add(s->eye, s->ne, unit_get_tile(u)); }   // a neutral shares no sight
    else if ((s->target ? o == s->target : is_enemy(s->pl, o)) && player_get_index(o) > 0) list_add(s->u, s->nu, u);
}
internal void *g_vis_find[PLAYER_SLOTS];
internal void vis_owner(ee_unit *u, void *ctx) {   // player objects by index, also of humans (g_players holds the AIs)
    (void)ctx;
    ee_player *o = unit_get_owner(u);
    int i = o ? player_get_index(o) : -1;
    if (i > 0 && i < PLAYER_SLOTS) g_vis_find[i] = o;
}
internal unsigned vis_raw(ee_unit *u, unsigned pi) {
    ee_unit_vis *v = unit_get_vis(u);
    uint16_t *vis = v ? unit_vis_get_seen(v) : NULL;
    return vis ? vis[pi] : 0xFFFFu;
}
internal void cmd_vis(char *out, const char *args) {
    int p = 0, t = 0;
    sscanf(args, "%d %d", &p, &t);
    memset(g_vis_find, 0, sizeof g_vis_find);
    grid_each(vis_owner, NULL);
    if (p <= 0 || p >= PLAYER_SLOTS || !g_vis_find[p]) { REPLY("error: vis P [target]\n"); return; }
    static struct vis_scan s;
    s.ne = s.nu = 0;
    s.pl = g_vis_find[p];
    s.target = t > 0 && t < PLAYER_SLOTS ? g_vis_find[t] : NULL;
    s.allies = strstr(args, "allies") != NULL;
    grid_each(vis_unit, &s);
    // [kind: 0 building, 1 soldier/siege, 2 ship, 3 aircraft, 4 other][distance bin: <=8, <=15, <=25, >25][low byte 0 / !=0]
    static const char *kinds[] = { "building", "soldier", "ship", "aircraft", "other" };
    int h[5][4][2] = { 0 }, hi[5][4] = { 0 }, shown = 0;
    for (int k = 0; k < s.nu; k++) {
        ee_unit *u = s.u[k];
        ee_unit_type *td = unit_get_type_data(u);
        int x = unit_get_x(u), y = unit_get_y(u), fam = unit_type_get_class_id(td);
        int kind = class_is_building(fam) ? 0 : (is_soldier(td) || is_siege(unit_type_get_id(td))) ? 1 : fam == CLS_NAVAL ? 2 : is_air_class(fam) ? 3 : 4;
        float bd = 1e9f;
        for (int e = 0; e < s.ne; e++) {
            float d2 = (float)ivec2_dist2(s.eye[e], iv2(x, y));
            if (d2 < bd) bd = d2;
        }
        float d = sqrtf(bd);
        int bin = d <= 8 ? 0 : d <= 15 ? 1 : d <= 25 ? 2 : 3;
        unsigned v = vis_raw(u, (unsigned)p);
        h[kind][bin][(v & 0xFF) != 0]++;
        hi[kind][bin] += (v >> 8) != 0;
        if (shown < 30 && kind != 0 && (strstr(args, "all") || ((v & 0xFF) != 0) != (d <= 12))) {
            shown++;
            REPLY("  P%d type %d (%s) at %d,%d: value %04X, nearest eye of P%d %.1f tiles\n", unit_owner_index(u),
                  unit_type_get_id(td), kinds[kind], x, y, v, p, d);
        }
    }
    if (strstr(args, "far")) {   // the land tiles farthest from every unit (P's side and its enemies): where nobody looks
        int bx[5] = { 0 }, by[5] = { 0 }; float bd[5] = { 0 };
        for (int x = 2; x < 148; x += 3)
            for (int y = 2; y < 148; y += 3) {
                if (!area_id(iv2(x, y), 2) || area_id(iv2(x, y), 1)) continue;
                float m = 1e9f;
                for (int e = 0; e < s.ne && m > 0; e++) { float d2 = (float)ivec2_dist2(s.eye[e], iv2(x, y)); if (d2 < m) m = d2; }
                for (int k = 0; k < s.nu && m > 0; k++) {
                    float d2 = (float)ivec2_dist2(unit_get_tile(s.u[k]), iv2(x, y));
                    if (d2 < m) m = d2;
                }
                for (int j = 0; j < 5; j++)
                    if (m > bd[j]) { for (int i = 4; i > j; i--) { bd[i] = bd[i - 1]; bx[i] = bx[i - 1]; by[i] = by[i - 1]; } bd[j] = m; bx[j] = x; by[j] = y; break; }
            }
        REPLY("farthest land from every unit:");
        for (int j = 0; j < 5; j++) REPLY(" %d,%d (%.0f)", bx[j], by[j], sqrtf(bd[j]));
        REPLY("\n");
    }
    REPLY("explore all (player +0x465):");
    for (int q = 1; q < PLAYER_SLOTS; q++) if (g_vis_find[q]) REPLY(" P%d %d (vision slot +0x45C: %d)", q, player_get_explore_all(g_vis_find[q]), player_get_index(g_vis_find[q]));
    REPLY("\n");
    REPLY("P%d: %d own units/buildings, %d enemy units; per kind and distance to the nearest eye (<=8, <=15, <=25, >25): seen (low byte) / all, high byte set\n",
          p, s.ne, s.nu);
    for (int k = 0; k < 5; k++) {
        REPLY("  %-9s", kinds[k]);
        for (int b = 0; b < 4; b++) REPLY("  %4d/%-4d hi %-4d", h[k][b][1], h[k][b][0] + h[k][b][1], hi[k][b]);
        REPLY("\n");
    }
}

// vistrack P x y r (test): remember (add) the units within r tiles of x, y; vistrack P: those units now - tile, hit points,
// their visibility value for P, the distance to the nearest unit of P or its allies
internal ee_unit *g_vt_u[32]; internal int g_vt_n;
internal void cmd_vistrack(char *out, const char *args) {
    int p = 0, x = -1, y = -1, r = 0;
    int na = sscanf(args, "%d %d %d %d", &p, &x, &y, &r);
    memset(g_vis_find, 0, sizeof g_vis_find);
    grid_each(vis_owner, NULL);
    if (p <= 0 || p >= PLAYER_SLOTS || !g_vis_find[p]) { REPLY("error: vistrack P [x y r]\n"); return; }
    static struct vis_scan s;
    s.ne = s.nu = 0;
    s.pl = g_vis_find[p]; s.allies = 1;
    grid_each(vis_unit, &s);
    if (na == 4) {
        // appended: several groups can be tracked
        for (int k = 0; k < s.nu && g_vt_n < 32; k++) {
            if (ivec2_dist2(unit_get_tile(s.u[k]), iv2(x, y)) <= r * r) g_vt_u[g_vt_n++] = s.u[k];
        }
        REPLY("tracking %d units\n", g_vt_n);
    }
    for (int k = 0; k < g_vt_n; k++) {
        ee_unit *u = g_vt_u[k];
        int alive = 0;
        for (int j = 0; j < s.nu && !alive; j++) alive = s.u[j] == u;
        if (!alive) { REPLY("  #%d gone\n", k); continue; }
        int ux = unit_get_x(u), uy = unit_get_y(u);
        float bd = 1e9f;
        for (int e = 0; e < s.ne; e++) {
            float d2 = (float)ivec2_dist2(s.eye[e], iv2(ux, uy));
            if (d2 < bd) bd = d2;
        }
        REPLY("  #%d type %d at %d,%d hp %d: value %04X, nearest eye of P%d or allies %.1f\n", k, unit_type_id(u),
              ux, uy, unit_get_hp(u), vis_raw(u, (unsigned)p), p, sqrtf(bd));
        ee_unit_vis *v = unit_get_vis(u);
        uint16_t *vv = v ? unit_vis_get_seen(v) : NULL;
        if (vv) REPLY("      slots 0-7: %04X %04X %04X %04X %04X %04X %04X %04X\n", vv[0], vv[1], vv[2], vv[3], vv[4], vv[5], vv[6], vv[7]);
    }
}

// THE MAP HANDED OVER ([ai_base] honest_map; the player 2026-11-20, an AI laid a Settlement by a mine it had never
// seen): a computer player's first update marks every tile it has never explored explored (EEMap::explore_all at
// EEComputerPlayer::update's one-time setup) - from its first second explored_by, the game's own tests and every check
// of the mod's on them know the whole map's ground and all on it. On: not for the mod's players with the game's
// computer player off - their tiles stay as the start left them (the start's sight, the setup's revealed map), the
// rest explored as their units see it; the game's computer player (aoai_enabled = 0, a scenario's) gets the map as before, its
// code was written for it. The tiles' state is the game's and saved with it: nothing of the mod's to persist.
internal int g_honest_map;
internal void __thiscall hook_cp_explore_all(ee_map *map, ee_player *pl) {
    unsigned idx = pslot(player_get_index(pl));
    if (g_honest_map && !is_vanilla(pl) && !GAME_AI(idx)) {
        if (g_log) log_locked("# intel: P%u starts with the map unexplored (honest_map)\n", idx);
        return;
    }
    map_explore_all(map, pl);
}

internal void intel_install(void) {
    g_honest_map = g_set_ai[1].honest_map;
    int hm = g_honest_map ? patch_cp_explore_all(hook_cp_explore_all) : -1;
    if (g_log) fprintf(g_log, "# intel: honest_map %d: %s\n", g_honest_map,
                       hm > 0 ? "the mod's players start with the map unexplored" : hm < 0 ? "the map handed over (off)" : "NOT PATCHED (another exe?)");
    g_honest_vision = g_set_ai[1].honest_vision;
    int hif = g_honest_vision ? patch_intel_file_hp(hif_thunk, &g_hif_skip) : -1;
    if (g_log) fprintf(g_log, "# intel: the game's files on its enemies %s\n",
                       hif > 0 ? "hold what it sees and remembers" : hif < 0 ? "whole (off)" : "whole - NOT PATCHED (another exe?)");
    if (g_log) fprintf(g_log, "# intel: honest_vision %d (%s)\n", g_honest_vision,
                       g_honest_vision ? "what it sees, remembers and assumes" : "all on explored ground");
}

