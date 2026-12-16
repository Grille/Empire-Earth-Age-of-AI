// FORCES: what the AI knows of the land and the armies on it - continents (area ids), whether a stored attack
// subgroup is still one of its own, an objective building of the target, an enemy army in its territory, a unit's
// walk and fight. Included by eeaimod.c after defence.c (grid_each, is_soldier) and attack.c (threat_at, seen_by);
// used by landing.c, fleet.c, expand.c, cover.c, mass.c and the test commands. (Was assault.c: the mod-led land
// assault, removed - docs/experiments.md.)

// The continent of a tile: EEAIContinentManager (global object 0x917BC8) 0x425F9F thiscall(mgr, int pt[2], kind) - the
// area at the tile (0x425F16), its +0x84 (kind 1: the ocean) or +0x86 (kind 2: the land continent). Reference save:
// both AIs' towns, the player's base and outposts on land continent 2, the water at P3's docks ocean 1; a few areas
// (the player's camp at 108,75) have neither - taken as passable.
// SPACE AS A SEA (Art of Conquest; the player 2026-11-23: space is "just another sea layer"): on a map with space
// tiles the sea at a space tile is its space region (the continent manager's kind 3) as SEA_SPACE + its id - so the
// sea code (the territories' seas, the ferry and its shores, the crossing, the docks by their sea) takes a space region
// for a sea like any. Water and space never join (no ship enters space, no spaceship water: docs/engine-notes.md
// "Space"); a planet's land is land (kind 2) as an island's.
#define SEA_SPACE 0x8000u
internal int sea_is_space(unsigned oc) { return oc >= SEA_SPACE; }
internal unsigned area_id(ivec2 p, int kind) {
    if (p.x < 0 || p.y < 0) return 0;
    unsigned a = kind == 2 ? ter_ledge(p) : 0;   // territory.c A SITE ON A LEDGE
    if (!a) a = map_area(p, kind);
    if (kind == 1 && !a && map_has_space(game_map())) { unsigned s = map_area(p, 3); if (s) a = SEA_SPACE + s; }
    return a;
}
internal unsigned cont_at(ivec2 p) { return area_id(p, 2); }
internal int cont_ok(ivec2 p, unsigned hc) {   // land of continent hc (or an area without ids that is no ocean)
    unsigned c = area_id(p, 2);
    return c == hc || (c == 0 && area_id(p, 1) == 0 && p.x >= 0 && p.y >= 0);
}

// still one of AI pl's attack subgroups? A stored subgroup pointer can be deleted by the game between two ticks (a
// group finished, an attack called off) - reading its members then crashed (landing test: a freed record list)
internal int asg_live(ee_player *pl, ee_attack_subgroup *sg) {
    ee_combat_mgr *cbm = player_get_combat_mgr(pl); ee_attack_cmd *cmd = cbm ? combat_mgr_get_commander(cbm) : NULL;
    if (!cmd || !sg) return 0;
    uint8_t *dq = attack_cmd_groups_at(cmd);
    unsigned first = deque_front(dq), cnt = deque_count(dq);
    for (unsigned k = 0; k < cnt && k < 64; k++) {
        ee_attack_group *g = deque_at(dq, first + k);
        for (ee_attack_subgroup **sp = g ? attack_group_get_subgroups_begin(g) : NULL; sp && sp < attack_group_get_subgroups_end(g); sp++)
            if (*sp == sg) return 1;
    }
    return 0;
}

struct obj_scan { ee_player *pl; ee_player *target; unsigned pi, cont; int x, y; ee_unit *best; float score; };
internal void objective_unit(ee_unit *u, void *ctx) {
    struct obj_scan *s = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    int fam = unit_type_get_class_id(td);
    if (unit_get_owner(u) != s->target || (!class_is_building(fam)) || !unit_alive(u) ||
        is_wall(unit_type_get_id(td)) || !seen_by(u, s->pl))
        return;
    int x = unit_get_x(u), y = unit_get_y(u);
    float dx = (float)(x - s->x), dy = (float)(y - s->y), sc = sqrtf(dx * dx + dy * dy) + 3.0f * threat_at(s->pi, iv2(x, y));
    if (s->best && sc >= s->score) return;
    if (!cont_ok(iv2(x, y), s->cont)) return;
    s->best = u; s->score = sc;
}
internal ee_unit *enemy_objective(ee_player *pl, unsigned pi, ee_player *target, unsigned cont, int x, int y) {
    struct obj_scan s = { pl, target, pi, cont, x, y, NULL, 0 };
    grid_each(objective_unit, &s);
    return s.best;
}

internal int is_aa(ee_unit *u) {   // anti-air units (AA tank, Stinger, Skywatcher): they stay home (landing.c)
    int t = unit_type_id(u);
    return t == UT(AA10_TANK) || t == UT(AA10_STINGER_SOLDIER) || t == UT(AA13_TANK_SKYWATCHER);
}
internal int goal_near(ee_unit *u, float x, float y, float r) {   // walking there already
    ee_goal *g = unit_get_goal(u);
    return g && goal_is_location(g) && fabsf(goal_get_dest_x(g) - x) < r && fabsf(goal_get_dest_y(g) - y) < r;
}
internal int unit_fighting(ee_unit *u) {
    ee_goal *g = unit_get_goal(u); ee_unit *t = g && goal_is_attack(g) ? goal_get_target(g) : NULL;
    return t && unit_alive(t);
}

struct threat_scan { ee_player *pl; int nb; ivec2 b[512]; int ne; ivec2 e[512]; };   // own buildings, enemy soldiers
internal void home_threat_unit(ee_unit *u, void *ctx) {
    struct threat_scan *h = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    ee_player *o = unit_get_owner(u);
    if (!o || !unit_alive(u)) return;
    int fam = unit_type_get_class_id(td);
    if (o == h->pl) {
        if ((class_is_building(fam)) && !is_wall(unit_type_get_id(td)) && h->nb < 512) h->b[h->nb++] = unit_get_tile(u);
    } else if (player_get_index(o) > 0 && is_enemy(h->pl, o) && (is_soldier(td) || is_siege(unit_type_get_id(td))) &&
               seen_by(u, h->pl) && h->ne < 512) h->e[h->ne++] = unit_get_tile(u);
}
// enemy soldiers and siege the AI sees within 20 tiles of any of its buildings: an army in its territory
internal int home_threat(ee_player *pl) {
    static struct threat_scan h;
    h.pl = pl; h.nb = h.ne = 0;
    grid_each(home_threat_unit, &h);
    int n = 0;
    for (int e = 0; e < h.ne; e++)
        for (int b = 0; b < h.nb; b++) {
            if (ivec2_dist2(h.e[e], h.b[b]) <= 400) { n++; break; }
        }
    return n;
}
