// Unit type (object) data 0x9418A0[type]: 0x300 slots in the 2017 update (the game's own loops end at 0x9424A0; type
// ids 0..723 are used, the slots after them are empty), 0x367 in Art of Conquest (its new types from 768 on - the
// space units among them: until 2026-11-23 the mod read 0x300 there and knew none of them); past the table other data
// (AoC's ends at 0x964498, a float of the display's). Every read goes through here: NULL outside the build's table
// (type_table_count) and for an empty slot. G_TYPES_N: the arrays by type, room for the larger of the two.
#define G_TYPES_N 0x380
// Tech ids (the tech tree's lookup, 0x4019A1): the 2017 update's end at 13xxx, Art of Conquest's at 15038 (its Space
// Age's 15001-15038 - until 2026-11-24 the mod's loops stopped at 15000 and its AIs researched none of them: the
// player's game, "all the space age technologies arent getting researched"). G_TECH_IDS: every loop and array by id.
#define G_TECH_IDS 16384
internal inline ee_unit_type *type_data(int t) { return t >= 0 && t < type_table_count() ? type_table()[t] : NULL; }
// MAY IT BUILD ONE (the player 2026-11-19, a campaign: "the ai places some buildings even if its not allowed to"): the
// game's own question as the player's build click asks it (player_can_have of the type's tech, as can_build does) but
// for the cost - a scenario's disabled building, an epoch not reached, no unit of its that builds it, a type's
// population limit. Cost aside: a foundation is paid as it is laid, and the mod lays some when the money is there
internal inline int may_build(ee_player *pl, int type) {
    ee_unit_type *td = pl && type > 0 ? type_data(type) : NULL;
    int tech = td ? unit_type_get_tech(td) : 0;
    return td && tech > 0 && tech != 100000 && player_can_have(pl, tech, 0x20, 1, 0, 3, 0);
}
// MAY THE AI LAY ONE: may_build, and the scenario lets this computer player build - its AI toggle Build/Repair (the
// editor's player dialog, the trigger Set AI Toggle; the player 2026-11-19: an AI meant to build nothing built in a
// campaign - the toggle was asked by build.c, creep.c and expand.c only, docks, harbour towers, defences, walls,
// bunkers, landings, granaries and the build queue laid theirs regardless)
internal inline int ai_may_lay(ee_player *pl, int type) { return pl && player_ai_toggle(pl, SM_AIT_BUILD_REPAIR) && may_build(pl, type); }
// told of a foundation the mod lays itself (walls.c walls_laid: what the game's own placings get from its hook - a
// leaning type stood onto the ground, a tower's tiles noted for the walls' joins). Without it the mod's AI's AA missile
// towers stood level on a hill, half in it (the player, 2026-11-20: "la rocket towers arent fittet to terrain like the 88
// guns are")
internal void (*g_foundation_laid)(ee_unit *b, int type);
// NOT UNDER AN ENEMY'S GUNS (ai/creep.c lay_in_reach): a foundation of type at x, y for pl refused where a defence
// of an enemy it knows takes it on by itself; NULL: none asked
internal int (*g_lay_refused)(ee_player *pl, int type, int x, int y);
// THE LORD'S PLACES COME FIRST (ai/mining.c mr_guest): player o's citizens work at site only by pl's leave, and go when
// pl's own come - a click of pl's on it counts their places as free; NULL: none asked
internal int (*g_site_guest)(ee_player *pl, int o, ee_unit *site);
// a foundation of type laid out at x, y for pl when its AI may lay one (ai_may_lay) - every building the mod's AI lays
// itself goes through here; NULL: none. An Airport only where its whole strip fits (game/api/player.c airport_fits:
// the game's own placing tests its hangar alone, the player's preview every runway piece too - the player
// 2026-11-24: "placing that foundation should be a hard refusal like the player gets")
internal inline ee_unit *lay_foundation(ee_player *pl, int type, int x, int y) {
    if (is_airport_type(type) && !airport_fits(pl, x, y)) return NULL;
    if (g_lay_refused && g_lay_refused(pl, type, x, y)) return NULL;
    ee_unit *b = ai_may_lay(pl, type) ? place_foundation(pl, type, x, y) : NULL;
    if (b && g_foundation_laid) g_foundation_laid(b, type);
    return b;
}
// a foundation taken up again: gone without a trace, its price back - the whole of it while nobody has built on it, else
// the share not built. The removal alone (vf24 (0, 0, 0)) gives nothing back, though the mod took it to (2026-12-16: the
// wood before and after one the same): the laying pays the price (0x62EF8A, with paid_for set on it), and the game's
// own round for blocked foundations (0x465C9F) adds it to the stock itself. 0x20: the producer the laying pays by
internal inline void foundation_take_up(ee_unit *b) {
    ee_player *pl = unit_get_owner(b);
    ee_unit_type *td = unit_get_type_data(b);
    ee_unit *ph = unit_get_physics(b);
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    ee_tech *tech = tt && td ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
    int hp = unit_get_hp(b), full = unit_hp_max(b);
    if (tech && ph && unit_get_paid_for(ph) && !unit_is_built(b))
        player_refund_tech(pl, tech, 0x20, hp <= 1 || full <= 0 ? 1.0f : hp < full ? 1.0f - (float)hp / (float)full : 0.0f);
    unit_destroy(b, 0, 0, 0);
}
// a building of type laid out at x, y (0, 0: a spot of its own) by pl's build manager when its AI may lay one
// (ai_may_lay) - every placement of the build manager's the mod asks for or lets through (econ.c hook_place) goes
// through here; 0: refused. An Airport at a spot only where its whole strip fits (lay_foundation); at a spot of the
// game's own (0, 0) its computer player's search tests the whole strip itself (0x466xxx)
internal inline char lay_queued(ee_build_mgr *bm, int type, int x, int y) {
    ee_player *pl = build_mgr_get_player(bm);
    if ((x || y) && is_airport_type(type) && !airport_fits(pl, x, y)) return 0;
    if ((x || y) && g_lay_refused && g_lay_refused(pl, type, x, y)) return 0;
    return ai_may_lay(pl, type) ? build_mgr_place(bm, type, x, y) : 0;
}
// a wall of type from a to b ordered from pl's wall manager when its AI may lay one (ai_may_lay) - every wall the mod's
// AI orders goes through here; 0: refused. THE ONE WAY IN: lay_foundation, lay_queued, lay_wall are the mod's AI's
// only ways to the game's laying (scripts/build/style.py refuses place_foundation, build_mgr_place, build_wall in ai/)
internal inline int lay_wall(ee_player *pl, void *wall_mgr, int *a, int *b, int type) {
    if (!ai_may_lay(pl, type)) return 0;
    build_wall(wall_mgr, a, b, type);
    return 1;
}


// WHAT A UNIT TAKES ON BY ITSELF: the auto-target search's candidate test (unit_functions.target_ok - a unit's idle scan,
// an attack-move's look) with rules that strike a candidate out, from parts that can't call each other (ai/spoils.c:
// a resigned player's units take no building; engine/groupmove.c: an attack-move formation on its march takes no
// building that can't attack). One hook over the test's call sites, the rules asked in turn
typedef int (*target_skip_fn)(ee_unit *searcher, ee_player *pl, ee_unit *cand);
#define TARGET_SKIPS 4
internal target_skip_fn g_target_skips[TARGET_SKIPS];
internal int g_target_skip_n, g_target_hooked, g_target_sites;
internal char __thiscall hook_target_ok(ee_target_search *s, ee_unit *u) {
    char ok = target_ok(s, u);
    if (!ok) return ok;
    ee_unit *me = target_search_get_unit(s);
    ee_player *pl = target_search_get_player(s);
    for (int i = 0; i < g_target_skip_n; i++)
        if (g_target_skips[i](me, pl, u)) return 0;
    return ok;
}
// a rule added (at install: once per process); the hook put in with the first. Its call sites patched, *of of them
internal int target_skip_add(target_skip_fn f, int *of) {
    int known = 0;
    for (int i = 0; i < g_target_skip_n; i++) known |= g_target_skips[i] == f;
    if (!known && g_target_skip_n < TARGET_SKIPS) g_target_skips[g_target_skip_n++] = f;
    if (!g_target_sites) g_target_hooked = patch_target_ok(hook_target_ok, &g_target_sites);
    if (of) *of = g_target_sites;
    return g_target_hooked;
}
// games begun (eeaimod.c's new game counts them): what the render thread keeps of one game's map - the ground's heights
// (engine/collect_ground.c), the bent objects (render_units.c) - made anew after it
internal volatile LONG g_game_starts;

internal ee_player *resource_mgr_player(ee_resource_mgr *rm) {
    ee_civ_mgr *owner = resource_mgr_get_owner(rm);
    return owner ? civ_mgr_get_player(owner) : NULL;
}

// RTTI class name of a polymorphic object (MSVC: vtable[-1] -> complete object locator, +0xC type
// descriptor, name at +8 like ".?AVEEUGGather@@"). 64-bit (OpenEE64): the locator's fields are 32-bit offsets from
// the image's start, which its own offset at +0x14 gives, and the name is at +0x10 of the descriptor.
// Linux and macOS (OpenEE64, Itanium's C++ ABI): vtable[-1] is the class's std::type_info, its mangled name after
// its own virtual table's pointer ("10EEUGGather"); given as MSVC's text ("EEUGGather@@"), each class's made once and
// kept (callers keep the text).
#if defined(EE_MOD_NATIVE) && !defined(_WIN32)
internal const char *rtti_name(void *obj) {
    if (!obj) return "none";
    const char *m = *(const char **)(((uint8_t **)*(void **)obj)[-1] + sizeof(void *));
    static struct { const char *m; char n[80]; } seen[512];
    static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
    unsigned h = (unsigned)(((uintptr_t)m >> 3) % 512u);
    pthread_mutex_lock(&lock);
    for (unsigned k = 0; k < 512; k++, h = (h + 1) % 512u) {
        if (seen[h].m == m) break;
        if (seen[h].m) continue;
        const char *s = m;
        char *o = seen[h].n;
        if (*s == 'N') s++;   // a nested name: its parts joined by ::
        for (int first = 1; *s >= '0' && *s <= '9'; first = 0) {
            long n = strtol(s, (char **)&s, 10);
            int room = (int)(sizeof seen[h].n - 3 - (size_t)(o - seen[h].n));
            if (!first && room > 2) { *o++ = ':'; *o++ = ':'; room -= 2; }
            int c = n < room ? (int)n : room;
            memcpy(o, s, (size_t)c);
            o += c;
            s += n;
        }
        if (o == seen[h].n) { os_strcpyn(o, m, (int)sizeof seen[h].n - 3); o += strlen(o); }
        memcpy(o, "@@", 3);
        seen[h].m = m;
        break;
    }
    pthread_mutex_unlock(&lock);
    return seen[h].m == m ? seen[h].n : m;
}
#else
internal const char *rtti_name(void *obj) {
    if (!obj) return "none";
    uint8_t *col = ((uint8_t **)*(void **)obj)[-1];
#if defined(EE_MOD_NATIVE)
    uint8_t *image = col - *(int32_t *)(col + 0x14);
    const char *n = (const char *)(image + *(int32_t *)(col + 0xC)) + 0x10;
#else
    const char *n = *(const char **)(col + 0xC) + 8;
#endif
    return n[0] == '.' && n[1] == '?' && n[2] == 'A' ? n + 4 : n;
}
#endif

// a record of a player's statistics series, {value, time} (player_stats_get_begin): two unsigned longs, 8 bytes each
// on Linux and macOS (the value the low half of the first)
#if defined(EE_MOD_NATIVE) && !defined(_WIN32)
#define STAT_POINT_BYTES 16
#else
#define STAT_POINT_BYTES 8
#endif

// The characters of the game's UString or UWideString: their pointer follows the virtual table's (+4; 64-bit +8)
internal inline const char *string_text(const void *s) { return FIELD(s, sizeof(void *), const char *); }

#if defined(EE_MOD_NATIVE)
// OPENEE64 (Windows, Linux and macOS alike): the game's containers are its C++ library's (Microsoft's, libstdc++,
// libc++). A std::vector of pointers is read in place, +0 first and +8 last on all three. A std::deque never is: the
// layer reads it as the std::deque it is (openee64/api/world.cpp) - an index counts from the front (deque_front is 0),
// its count goes by its elements' size (deque_count_sized; deque_count is a deque of pointers'), and a deque of
// numbers is read by a typed reader that narrows them to ints (below).
#define VECTOR_FIRST 0
#define VECTOR_LAST 8
unsigned deque_count_sized(const void *dq, unsigned size);
uint8_t *deque_slot(const void *dq, unsigned off, unsigned size);
internal inline unsigned deque_count(const void *dq) { return deque_count_sized(dq, (unsigned)sizeof(void *)); }
internal inline unsigned deque_front(const void *dq) { (void)dq; return 0; }
internal inline unsigned deque_map_size(const void *dq) { return dq ? 1 : 0; }
internal void *deque_at(uint8_t *dq, unsigned off) {
    void **e = (void **)deque_slot(dq, off, sizeof(void *));
    return e ? *e : NULL;
}
// THE DEQUES OF NUMBERS (OpenEE64 holds them as longs, 8 bytes on Linux and macOS): each read by the layer as its own
// type (openee64/api/ai_managers.cpp, attack.cpp), i counting from the front; the entry is narrowed to ints into out,
// which is returned, NULL past the end. A build manager's queue of an epoch (build_mgr_queue_at): {type, x, y}
unsigned build_queue_count(const void *dq);
int *build_queue_entry(const void *dq, unsigned i, int *out);
// a unit manager's request list (unit_mgr_request_at): {type, count, town, continent}
unsigned um_request_count(const void *dq);
int *um_request(const void *dq, unsigned i, int *out);
// an attack subgroup's route (attack_subgroup_route_at): its tile {x, y}
unsigned route_count(const void *dq);
int *route_point(const void *dq, unsigned i, int *out);
#else
// A std::vector of the runtime library's: +4 first, +8 last, +0xC the storage's end
#define VECTOR_FIRST 4
#define VECTOR_LAST 8
// An MSVC std::deque (the runtime library's, the same in both builds): +4 its map of blocks, +8 the map's size, +0xC
// the front element's index, +0x10 the count - its elements' size sets how many a block holds.
internal inline unsigned deque_map_size(const void *dq) { return FIELD(dq, 8, unsigned); }
internal inline unsigned deque_front(const void *dq) { return FIELD(dq, 0xC, unsigned); }
internal inline unsigned deque_count(const void *dq) { return FIELD(dq, 0x10, unsigned); }

// Element i of an MSVC std::deque<T*> (block of 1024 pointers; container +4 map, +8 map size), as the
// game's iterator deref 0x5F1BC6 computes it.
internal void *deque_at(uint8_t *dq, unsigned off) {
    unsigned blk = off >> 10, mapsz = deque_map_size(dq);
    if (blk >= mapsz) blk -= mapsz;
    return FIELD(dq, 4, void ***)[blk][off & 1023];
}
// ... element i set, and the list cut to its first n (pointers: nothing to free)
internal void deque_put(uint8_t *dq, unsigned off, void *p) {
    unsigned blk = off >> 10, mapsz = deque_map_size(dq);
    if (blk >= mapsz) blk -= mapsz;
    FIELD(dq, 4, void ***)[blk][off & 1023] = p;
}
internal inline void deque_cut(uint8_t *dq, unsigned n) { if (n < deque_count(dq)) FIELD(dq, 0x10, unsigned) = n; }
// its count: an MSVC deque keeps it apart from its elements, whatever their size
internal inline unsigned deque_count_sized(const void *dq, unsigned size) {
    (void)size;
    return dq ? deque_count(dq) : 0;
}

// THE DEQUES OF NUMBERS, as OpenEE64 reads them (above): i counts from the front, the entry is copied into out, which
// is returned, NULL past the end. A build manager's queue of an epoch (build_mgr_queue_at): {type, x, y}, 12 bytes,
// 0x155 to a block
internal inline unsigned build_queue_count(const void *dq) { return dq ? deque_count(dq) : 0; }
internal inline int *build_queue_entry(const void *dq, unsigned i, int *out) {
    if (!dq) return NULL;
    unsigned first = deque_front(dq), n = deque_count(dq), msz = deque_map_size(dq);
    uint8_t **map = FIELD(dq, 4, uint8_t **);
    if (i >= n || !map || !msz || first >= msz * 0x155 || n > msz * 0x155) return NULL;
    unsigned idx = first + i, blk = idx / 0x155;
    if (blk >= msz) blk -= msz;
    if (!map[blk]) return NULL;
    memcpy(out, map[blk] + (idx % 0x155) * 12, 12);
    return out;
}
// a unit manager's request list (unit_mgr_request_at): {type, count, town, continent}, 16 bytes, 256 to a block
// (0x4910BD)
internal inline unsigned um_request_count(const void *dq) { return dq ? deque_count(dq) : 0; }
internal inline int *um_request(const void *dq, unsigned i, int *out) {
    if (!dq || i >= deque_count(dq)) return NULL;
    unsigned off = deque_front(dq) + i, blk = off >> 8, mapsz = deque_map_size(dq);
    uint8_t **map = FIELD(dq, 4, uint8_t **);
    if (!map) return NULL;
    if (mapsz && blk >= mapsz) blk -= mapsz;
    if (!map[blk]) return NULL;
    memcpy(out, map[blk] + (off & 255) * 16, 16);
    return out;
}
// an attack subgroup's route (attack_subgroup_route_at): {x, y, ?}, 12 bytes, 0x155 to a block; out gets x, y
internal inline unsigned route_count(const void *dq) { return dq ? deque_count(dq) : 0; }
internal inline int *route_point(const void *dq, unsigned i, int *out) {
    if (!dq || i >= deque_count(dq)) return NULL;
    unsigned idx = deque_front(dq) + i, blk = idx / 0x155, msz = deque_map_size(dq);
    uint8_t **map = FIELD(dq, 4, uint8_t **);
    if (!map || !msz) return NULL;
    if (blk >= msz) blk -= msz;
    if (!map[blk]) return NULL;
    memcpy(out, map[blk] + (idx % 0x155) * 12, 8);
    return out;
}
#endif
