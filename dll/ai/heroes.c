// THE HEROES - strategists and warriors while the game's computer player is off (the player 2026-11-30: "the ai never
// trains the hero units, wich is a huge disatavantage, but it also need to be able to use them"). The data has two a
// epoch, trained at a Town Center or Capitol, each line one upgrade a epoch ("Hero 1/2 Upgrade", research.c ranks 2
// and 4: it turns the hero of the line into the next one): the STRATEGIST (h1_*_heal, class Land Priest of family
// Hero) heals the units round it while it stands (the priests' heal search, unit.cs heal_search_s) and has a Battle
// Cry (a power of its own tech, calamity 20..22: battlecry_7/8/9 by its reach - the game's own AI cast it with its
// "negative morale" analyser on enemy units); the WARRIOR (h2_*_morale, class Land Military Hero) is a strong fighter
// whose morale (EEAEMoraleFromMilitaryHeroes) strengthens its soldiers round it. Neither is one of stations.c's
// soldiers (econ.c land_soldier: class Land only): they are this file's alone. Every HR_EVERY for each AI:
//   TRAINING  - ONE HERO (HR_ONE): the newest strategist it can train (the most hit points: the line's upgrade makes
//               the next), a warrior only where it can train no strategist; none ordered while one is in a queue of
//               its; WITH AN ARMY of HR_ARMY land soldiers at least - then its price is held by the priority list's row
//               "hero" (priority.c) and it is ordered when the bank holds it; HR_LOSS_MAX of a kind lost within
//               HR_LOSS_WINDOW: none of that kind trained meanwhile (the other kind then).
//   THE GROUPS - its land soldiers (stations.c's main force: no siege, ram, anti-air) in groups, each within
//               HR_GROUP_R of its first: HR_GROUP soldiers at least; a group fighting (enemy soldiers it sees within
//               HR_FIGHT_R of its middle) counts twice. A hero goes with the group of its land worth the most: the
//               soldiers within HR_ARMY_R of it (its army: a push is several groups), halved at HR_FAR tiles from the hero
//               (ITS GROUP, THE ARMY); a kind's heroes each with one of their own while there are enough; none: home.
//   WARRIORS  - an attack-move to their group's middle (they fight what they meet) unless fighting already within
//               HR_NEAR of it.
//   STRATEGISTS - where their soldiers are hurt, by attack-moves (WHERE THEY ARE HURT, hr_hurt_spot); none hurt:
//               HR_BEHIND tiles behind their group's middle (away from the enemy soldiers by it, else from where
//               the force meets the enemy: stations.c sn_need_at), and further back until no enemy soldier is within
//               HR_KEEP (OUT OF THE MELEE: one within HR_DANGER sends it there at once), by a move, ordered seldom (it heals whom it meets:
//               A MOVE THERE, SELDOM) - an attack-move with no enemy soldier near, else a forced one, a fight broken off
//               (A HEALER, NOT A FIGHTER). A BATTLE CRY: the
//               enemy soldiers it sees within HR_CRY_LOOK, the place with the most of them within HR_CRY_R - HR_CRY_N
//               at least and HR_CRY_OWN of its own soldiers within HR_CRY_OWN_R of it (its own finish them) - gets the
//               cry on the enemy soldier nearest that place, with the power for it (the power's own check first).
//   HURT      - under HR_HURT of its hit points a hero goes back (a warrior to a strategist of its own within
//               HR_HEALER_R that isn't back itself, else home; a strategist home) until it has HR_WELL of them again.
//   AFTER A CRY - a hero still standing HR_CAST_STUCK after its cast, the cast its goal (the game's walk away after it
//               never ordered), gets its order of now over it: NO WALK AFTER THE CRY.
// "# heroes:" at every cry and training, and once a minute in tests.
#define HR_EVERY 2000
#define HR_TRAIN_EVERY 20000
#define HR_ONE 1
#define HR_ARMY 20
#define HR_BANK 1
#define HR_LOSSES 8
#define HR_LOSS_WINDOW 600000
#define HR_LOSS_MAX 2
#define HR_GROUP 5
#define HR_GROUP_R 10
#define HR_GROUPS 64   // groups of HR_GROUP soldiers weighed (a bit each in taken)
#define HR_FIGHT_R 12
#define HR_NEAR 5
#define HR_BEHIND 3
#define HR_KEEP 7              // OUT OF THE MELEE: the place this far from every enemy soldier ...
#define HR_KEEP_MAX 15         // ... moved on a tile at a time up to this many
#define HR_DANGER 5            // ... and an enemy soldier this near the hero sends it there at once
#define HR_SUPPORT_MOVE 6      // A MOVE THERE, SELDOM: the place moved this far from the last order's
#define HR_SUPPORT_R 10        // ... or the hero this far from it
#define HR_SUPPORT_WAIT 30000  // ... this long after the last order
#define HR_ARMY_R 20           // ITS GROUP, THE ARMY: a group's worth, its land soldiers within this of its middle ...
#define HR_FAR 60              // ... halved at this many tiles from the hero
#define HR_SWITCH 1.5f         // ITS GROUP KEPT: another group takes it with this times the worth of its own
#define HR_BY_GROUP 18         // the log's "by a group": a strategist this near a group's middle
#define HR_CRY_LOOK 12
#define HR_CRY_R 5
#define HR_CRY_N 5
#define HR_CRY_OWN 3
#define HR_CRY_OWN_R 10
#define HR_CRY_WAIT 15000    // a cry ordered: none ordered again for this while the hero has a goal (holy.c A GIVEN ORDER)
#define HR_CAST_STUCK 3000   // NO WALK AFTER THE CRY: this long after its cast with the cast still its goal, it is ordered on
#define HR_HURT 0.4f
#define HR_WELL 0.8f
#define HR_HEALER_R 40
#define HR_UNITS 32
enum { HRK_WARRIOR, HRK_STRATEGIST, HRK_N };
internal const char *const k_hr_name[HRK_N] = { "warrior", "strategist" };
internal struct hr_st {
    uint32_t t, log_t, train_t;
    struct { int id; uint8_t back; uint32_t cry_t; int pw; ivec2 to; uint32_t to_t, cast_t; ivec2 hs; } h[HR_UNITS]; int nh;   // its heroes: going back (HURT), its last cry ordered, its power then, its last support order's place and time, since when it stands after a cast, the place it heals at (WHERE THEY ARE HURT; -1 none)
    int last[HRK_N]; uint32_t lost[HRK_N][HR_LOSSES]; unsigned nlost[HRK_N];
    unsigned trained[HRK_N], cries, refused, backs, poor, small, groups, supports, unstuck, by, off, fights, heals, outs, hurt_looks, hurt_orders, hurt_searches, hurt_switches; unsigned long with;
} g_hr[PLAYER_SLOTS];
internal int g_v_hr_stale = -1;   // [autotest] v_hero_stale: 0 the variant players' heroes keep old places under an order
internal unsigned g_hr_restaled;   // the log: moves under an order pointed at its place
internal int g_v_hr_keep = -1;   // [autotest] v_hero_keep: 0 the variant players' strategists stand HR_BEHIND behind their group's middle, wherever the enemy is
#define HR_KEEP_ON(idx) PV(idx, g_v_hr_keep, 1)
internal int g_v_hr_front = -1;   // [autotest] v_hero_front: 0 the variant players' heroes trained where the game picks
#define HR_FRONT_ON(idx) PV(idx, g_v_hr_front, 1)
internal int g_v_hr_hurt = -1;   // [autotest] v_hero_hurt: 0 the variant players' strategists stand behind their group (WHERE THEY ARE HURT off)
#define HR_HURT_ON(idx) PV(idx, g_v_hr_hurt, 1)
internal void heroes_new_game(void) {
    memset(g_hr, 0, sizeof g_hr); memset(g_hr_want, 0, sizeof g_hr_want); g_hr_restaled = 0;
    if (g_autotest) g_v_hr_stale = ini_int("autotest", "v_hero_stale", -1, g_ini);   // NO OLD PLACES UNDER IT
    if (g_autotest) g_v_hr_keep = ini_int("autotest", "v_hero_keep", -1, g_ini);   // OUT OF THE MELEE
    if (g_autotest) g_v_hr_front = ini_int("autotest", "v_hero_front", -1, g_ini);   // TRAINED BY THE FIGHT
    if (g_autotest) g_v_hr_hurt = ini_int("autotest", "v_hero_hurt", -1, g_ini);   // WHERE THEY ARE HURT
}
// a hero the mod plays: of family Hero, of a kind, trained at a Town Center or Capitol (a scenario's heroes - the Pope,
// Tariq, the campaigns' - are no one's to train: tech 14xx and none of those makers; they stay the scenario's); -1 not
internal int hr_kind(ee_tech_tree *tt, int type) {   // the data's, the same in every player's tree
    static int8_t known[G_TYPES_N];   // + 2: 1 not a hero, 2 warrior, 3 strategist (0 not looked at yet)
    if (type < 0 || type >= G_TYPES_N) return -1;
    if (known[type]) return known[type] - 2;
    if (!tt) return -1;
    ee_unit_type *td = type_data(type);
    int k = -1;
    if (td && unit_type_get_id(td) == type && unit_type_get_family(td) == KIND_HERO && unit_type_get_tech(td) >= 2000) {
        int cls = unit_type_get_class_id(td);
        k = cls == CLS_LAND_MILITARY_HERO ? HRK_WARRIOR : cls == CLS_LAND_PRIEST ? HRK_STRATEGIST : -1;
        ee_tech *t = k >= 0 ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        int *mb = d ? tech_data_get_makers_begin(d) : NULL, *me = d ? tech_data_get_makers_end(d) : NULL, made = 0;
        for (int *m = mb; mb && me > mb && me - mb < 16 && m < me; m++) made |= *m == UT(B_TOWN_CENTER) || *m == UT(B_CAPITOL);
        if (!made) k = -1;
    }
    known[type] = (int8_t)(k + 2);
    return k;
}
// a strategist type's Battle Cry: the power tech it alone makes (dbtechtree "Sargon - Battlecry" 1906 ...: tech type
// 5, its maker the hero), 0 none
internal int hr_cry_tech(ee_tech_tree *tt, int type) {
    static int known[G_TYPES_N];   // the tech + 1, -1 none (0 not looked at yet)
    if (type < 0 || type >= G_TYPES_N) return 0;
    if (known[type]) return known[type] > 0 ? known[type] - 1 : 0;
    if (!tt) return 0;
    known[type] = -1;
    for (int id = 14; id < G_TECH_IDS; id++) {
        ee_tech *t = tech_tree_lookup(tt, id);
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        if (!d || tech_data_get_is_object(d) || tech_data_get_calamity(d) <= 0) continue;
        int *mb = tech_data_get_makers_begin(d), *me = tech_data_get_makers_end(d), made = 0;
        for (int *m = mb; mb && me > mb && me - mb < 16 && m < me; m++) made |= *m == type;
        if (made) { known[type] = id + 1; break; }
    }
    return known[type] > 0 ? known[type] - 1 : 0;
}
internal int hr_lost(struct hr_st *h, int k, uint32_t now) {
    int n = 0;
    for (unsigned j = 0; j < HR_LOSSES && j < h->nlost[k]; j++) n += h->lost[k][j] && now >= h->lost[k][j] && now - h->lost[k][j] < HR_LOSS_WINDOW;
    return n;
}
// to tile to - an attack-move (it fights on the way) or a plain move -, not when within by of it or on its way there.
// NOT ON TOP OF A HEAL (watched 2026-11-30 in a test, the orders of the strategist every look: one attack-move more
// queued at each support order, 5 after 2 minutes, 26-42 in a long run - it walked off old places one after the
// other): a heal is a goal the game pushes in front of the order it has, and so is a cast's walk into reach, and an
// order given (append 0) replaces only the front one - so given while it healed or cast it left the attack-move (and
// the cast) before it queued behind. Ordered - a cry too - only with one goal at most: a heal takes seconds, the next
// look gets its turn. (A halt first - the
// slot dropped - would clear them, but crashed the movement's code when given in the player's turn: work.c.)
// NO OLD PLACES UNDER IT (the player 2026-12-08: "huge fights are going on and the heros are nowhere to be seen"; in
// tests from his save the strategists had 3 - 12 orders in 22% of the looks): the orders given over a fight broken off
// (A HEALER, NOT A FIGHTER) and over a cast it stood on (NO WALK AFTER THE CRY) still replaced only the front goal,
// the fight or the cast, and left the move under it - one old place more each time, walked to one after the other
// once the new one was reached (one strategist's queue held two places 15 - 30 tiles off the fight for 6 minutes), and
// with them queued hr_free held every order back. So an order given points every move queued under it at its own
// place (a move not begun has no path yet: it ends where it starts), and a hero whose orders under the front are only
// such moves is free for the next order (it replaces the front, the rest follow it). MEASURED 2026-12-08 on his save
// (152 -> 175 min, 6 games each, P6 and P7 with their strategists; v_hero_stale=0 the old way): its looks by a fighting
// group 57% against 46% (P6, one front: 79% against 54%, more in each game; P7, its two fronts 130 tiles apart, the
// walk between them the rest: 33% against 37%), strategists lost 2 against 5.
#define HR_STATE 0x1F40
#define HR_STALE(idx) PV(idx, g_v_hr_stale, 1)
internal int hr_free(ee_unit *u, int stale) {
    int n = unit_orders(u);
    if (n <= 1) return 1;
    if (!stale) return 0;
    ee_goal *f = unit_order_at(u, 0);   // a heal, a fight, a cast in front: its turn first (NOT ON TOP OF A HEAL)
    if (!f || !goal_is_location(f)) return 0;
    for (int i = 1; i < n && i < 64; i++) {
        ee_goal *q = unit_order_at(u, i);
        if (!q || !goal_is_location(q)) return 0;
    }
    return 1;
}
internal void hr_restale(ee_unit *u) {   // NO OLD PLACES UNDER IT: the moves under the front at the front's place
    ee_goal *f = unit_order_at(u, 0);
    if (!f || !goal_is_location(f)) return;
    float x = goal_get_dest_x(f), y = goal_get_dest_y(f), z = goal_get_dest_z(f);
    for (int i = 1, n = unit_orders(u); i < n && i < 64; i++) {
        ee_goal *q = unit_order_at(u, i);
        if (!q || !goal_is_location(q) || (goal_get_dest_x(q) == x && goal_get_dest_y(q) == y)) continue;
        goal_set_dest_x(q, x); goal_set_dest_y(q, y); goal_set_dest_z(q, z);
        g_hr_restaled++;
    }
}
// over: a cast it is stuck on (NO WALK AFTER THE CRY) - the order replaces it wherever the hero stands
internal int hr_go(ee_unit *u, ivec2 to, int attack, int by, int over) {
    ivec2 p = unit_get_tile(u);
    ee_goal *g = unit_get_goal(u);
    ee_player *o = unit_get_owner(u);
    int stale = HR_STALE(o ? pslot(player_get_index(o)) : 0);
    if (!over) {
        if (ivec2_dist2(p, to) <= by * by) return 0;
        if (!hr_free(u, stale)) return 0;   // NOT ON TOP OF A HEAL
        if (g && goal_is_location(g) && fabsf(goal_get_dest_x(g) - (float)to.x) < 3.0f && fabsf(goal_get_dest_y(g) - (float)to.y) < 3.0f) return 0;
    }
    int given;
    if (!attack) given = unit_goal(u, goal_move((float)to.x + 0.5f, (float)to.y + 0.5f), 0, HR_STATE);
    else {
        float xy[2] = { (float)to.x + 0.5f, (float)to.y + 0.5f };
        void *mem = goal_move_alloc();
        ee_goal *ga = mem ? goal_attack_move_init(mem, xy) : NULL;
        given = unit_goal(u, ga, 0, HR_STATE);
    }
    if (given && stale) hr_restale(u);
    return given;
}
internal int hr_foe_soldier(ee_player *pl, ee_unit *u, ee_unit_type *td) {   // an enemy land fighter it sees
    ee_player *o = unit_get_owner(u);
    int f = unit_type_get_class_id(td);
    return o && hl_foe(pl, o) && unit_alive(u) && unit_on_map(u) && (f == CLS_LAND || f == CLS_LAND_MILITARY_HERO) &&
           is_soldier(td) && seen_by(u, pl);
}
internal int hr_foes_within(ee_player *pl, ivec2 c, int r, unsigned land) {   // the enemy soldiers it sees within r of c
    int n = 0;
    for (struct grid_it it = grid_it_box(c.x, c.y, r, 1); grid_it_next(&it); ) {
        if (!hr_foe_soldier(pl, it.u, it.td)) continue;
        ivec2 q = unit_get_tile(it.u);
        n += ivec2_dist2(q, c) <= r * r && (!land || bk_land_of(q) == land);
    }
    return n;
}
// ITS GROUP, THE ARMY: a group's worth to a hero at p - its army halved at HR_FAR tiles
internal float hr_worth(int army, ivec2 at, ivec2 p) { return (float)army * (float)HR_FAR / ((float)HR_FAR + sqrtf((float)ivec2_dist2(at, p))); }
// WHERE THEY ARE HURT (the player 2026-12-09: "the hero is still being wasted, most of its time spend walking around
// instead of healing, it should be where units are getting hurt and get attack moves there"; in tests from his save
// zz_drip the strategists healed in 8% of their looks, were ordered every 2 s while an enemy was near and sent 20 - 25
// tiles an order, its group a different one of 6 - 55 soldiers each minute or two). A strategist standing heals only
// those in its small healing radius; on an attack-move it looks over its sight for one to heal and walks there, and
// after a heal for the next (Data\Unit AI Scripts\healer.tai). So it goes where its soldiers are hurt: of its land
// soldiers within HR_HURT_LOOK on its land under HR_HURT_MIN of their hit points, the place with the most hit points
// missing within HR_HURT_R (those an enemy hits now twice), its worth halved at HR_FAR tiles from the hero as a group's;
// it keeps its place until another is worth HR_SWITCH times as much (its place's worth 0: the best at once). Moved
// back a tile at a time, at most HR_HURT_BACK, while an enemy soldier is within HR_HURT_KEEP (out of the blows, its
// heals in reach). There an attack-move: ordered when the place moved HR_SUPPORT_MOVE, and once there with no heal for
// HR_HURT_SEARCH one more over its own place (a heal search over its sight). A fight it picked is broken off by a
// forced move to the place; HURT sends it home as before. None hurt: behind its group as before.
// MEASURED 2026-12-09 one-sided (one AI's strategist so, the other's the old way - v_hero_hurt=0 -, P2 and P3 in turn,
// 6 games each way): zz_drip 150.6 -> 171 min looks healing 35.4% against 25.9%, orders 59 against 84 an AI,
// strategists lost 2 against 0 in 12; zz_reach 134 -> 164 min 35.2% against 20.2%, 95 against 133, lost 4 against 4;
// each strategist's share 22 - 48% (median 35) against 3 - 54% (median 22); looks fighting 2% against 0.3%; the
// battles within noise (kills +3 and +9 a game, se 23 and 15). On.
#define HR_HURT_LOOK 40
#define HR_HURT_R 6
#define HR_HURT_MIN 0.9f
#define HR_HURT_KEEP 3
#define HR_HURT_BACK 4
#define HR_HURT_SEARCH 6000
struct hr_hurt { ivec2 p; float w; };
internal float hr_hurt_at(const struct hr_hurt *hu, int n, ivec2 c, ivec2 *mid) {   // the hit points missing within HR_HURT_R of c, their middle
    float w = 0.0f, sx = 0.0f, sy = 0.0f;
    for (int b = 0; b < n; b++)
        if (ivec2_dist2(hu[b].p, c) <= HR_HURT_R * HR_HURT_R) { w += hu[b].w; sx += hu[b].w * (float)hu[b].p.x; sy += hu[b].w * (float)hu[b].p.y; }
    if (mid && w > 0.0f) *mid = iv2((int)lroundf(sx / w), (int)lroundf(sy / w));
    return w;
}
// the place for the strategist at p (its land), its kept place kp (-1: none); 0: nobody hurt there. *switched: another than kp
internal int hr_hurt_spot(ee_player *pl, ivec2 p, unsigned land, ivec2 kp, ivec2 *out, int *switched) {
    static struct hr_hurt *hu;
    int n = 0;
    for (struct grid_it it = grid_it_box(p.x, p.y, HR_HURT_LOOK, 1); grid_it_next(&it) && list_room(hu, n + 1); ) {
        ee_unit *u = it.u;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !unit_on_map(u) || !land_soldier(unit_type_get_id(it.td))) continue;
        ivec2 q = unit_get_tile(u);
        if (ivec2_dist2(q, p) > HR_HURT_LOOK * HR_HURT_LOOK || (land && bk_land_of(q) != land)) continue;
        float hp = (float)unit_get_hp(u), mx = (float)unit_hp_max(u);
        if (mx <= 0.0f || hp >= HR_HURT_MIN * mx) continue;
        ee_unit *a = unit_get_attacker(u);
        ee_player *ao = a && unit_alive(a) ? unit_get_owner(a) : NULL;
        hu[n].p = q; hu[n].w = (mx - hp) * (ao && hl_foe(pl, ao) ? 2.0f : 1.0f); n++;
    }
    int bi = -1;
    float bw = 0.0f;
    for (int a = 0; a < n; a++) {
        float w = hr_hurt_at(hu, n, hu[a].p, NULL) * (float)HR_FAR / ((float)HR_FAR + sqrtf((float)ivec2_dist2(hu[a].p, p)));
        if (w > bw) { bw = w; bi = a; }
    }
    if (bi < 0) return 0;
    ivec2 km = kp, bm = hu[bi].p;
    float kw = kp.x >= 0 ? hr_hurt_at(hu, n, kp, &km) * (float)HR_FAR / ((float)HR_FAR + sqrtf((float)ivec2_dist2(kp, p))) : 0.0f;
    hr_hurt_at(hu, n, hu[bi].p, &bm);
    *switched = !(kw > 0.0f && bw < HR_SWITCH * kw);
    *out = *switched ? bm : km;
    return 1;
}
internal void hr_log(struct hr_st *h, unsigned idx, uint32_t now, const int *have, const int *making) {
    if (!g_log || !g_autotest || (h->log_t && now - h->log_t < 60000)) return;
    h->log_t = now ? now : 1;
    log_locked("# heroes: P%u at %.1f min: %d warriors, %d strategists, %d in training | so far trained %u warriors, %u strategists, %u battle cries, %u support orders, %u refused by the power's check, %u ordered on after a cast with no walk, %u gone back hurt, %u looks the bank couldn't pay it, %u with too small an army, lost in 10 minutes %d warriors %d strategists | %u groups of soldiers | strategists' looks by a group %u, away %u, fighting %u, healing %u, soldiers by them %lu, stepped out of the melee %u | moves under an order pointed at its place %u | where its soldiers are hurt: looks %u, orders %u (searches %u), places changed %u\n",
               idx, now / 60000.0, have[0], have[1], making[0] + making[1], h->trained[0], h->trained[1], h->cries, h->supports, h->refused, h->unstuck, h->backs, h->poor, h->small,
               hr_lost(h, 0, now), hr_lost(h, 1, now), h->groups, h->by, h->off, h->fights, h->heals, h->with, h->outs, g_hr_restaled, h->hurt_looks, h->hurt_orders, h->hurt_searches, h->hurt_switches);
}
internal void heroes_tick(ee_player *pl, uint32_t now) {
    unsigned idx = pl ? pslot(player_get_index(pl)) : 0;
    struct hr_st *h = &g_hr[idx];
    if (!pl || GAME_AI(idx)) return;
    if (now < h->t) memset(h, 0, sizeof *h);
    if (h->t && now - h->t < HR_EVERY) return;
    h->t = now ? now : 1;
    static ee_unit *hero[HR_UNITS];
    static int hk[HR_UNITS];
    static ivec2 *sol, *town;
    int nhero = 0, nsol = 0, ntown = 0, have[HRK_N] = { 0, 0 }, making[HRK_N] = { 0, 0 }, centre = 0;
    ee_tech_tree *tt = player_get_tech_tree(pl);
    FOR_PLAYER_UNITS(u, pl) {
        ee_unit_type *td = unit_get_type_data(u);
        if (!td || !unit_alive(u) || !unit_on_map(u)) continue;
        int t = unit_type_get_id(td), k = hr_kind(tt, t);
        if (k >= 0) {
            have[k]++;
            if (nhero < HR_UNITS) { hk[nhero] = k; hero[nhero++] = u; }
        } else if (land_soldier(t) && !is_aa(u)) {
            list_add(sol, nsol, unit_get_tile(u));
        } else if (t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL) || t == UT(B_SETTLEMENT)) {
            if (!unit_is_built(u)) continue;
            list_add(town, ntown, unit_get_tile(u));
            if (t == UT(B_SETTLEMENT)) continue;
            centre = 1;
            int *qb = unit_get_queue_begin(u), *qe = unit_get_queue_end(u), nq = qb && qe > qb ? (int)(qe - qb) : 0;
            for (int j = -1; j < nq && tt; j++) {   // ONE AT A TIME: a hero in its queue (econ.c units_queued reads them so)
                int id = j < 0 ? unit_get_producing(u) : qb[j];
                ee_tech *tc = id > 13 && id != 100000 ? tech_tree_lookup(tt, id) : NULL;
                ee_tech_data *d = tc ? tech_get_data(tc) : NULL;
                int kq = d && tech_data_get_is_object(d) ? hr_kind(tt, tech_data_get_unit_type(d)) : -1;
                if (kq >= 0) making[kq]++;
            }
        }
    }
    for (int k = 0; k < HRK_N; k++) {   // the lost: a fall in the count (killed or converted)
        for (int j = have[k]; j < h->last[k]; j++) h->lost[k][h->nlost[k]++ % HR_LOSSES] = now ? now : 1;
        h->last[k] = have[k];
    }
    // TRAINING
    if (centre && tt && (!h->train_t || now < h->train_t || now - h->train_t >= HR_TRAIN_EVERY)) {
        h->train_t = now ? now : 1;
        int want = HR_ONE;
        int best[HRK_N] = { -1, -1 }, bhp[HRK_N] = { 0, 0 };
        for (int t = 0; t < G_TYPES_N; t++) {
            int k = hr_kind(tt, t);
            if (k < 0) continue;
            ee_unit_type *td = type_data(t);
            ee_tech *tc = tech_tree_lookup(tt, unit_type_get_tech(td));
            if (!tc || !tech_get_available(tc) || tech_get_disabled(tc) || unit_type_get_hp(td) <= bhp[k]) continue;   // a unit's tech is available, never researched
            int sum = 0;
            for (int r = 2; r < 7; r++) sum += unit_cost(pl, t, r);
            if (sum <= 0) continue;
            best[k] = t; bhp[k] = unit_type_get_hp(td);
        }
        // ONE HERO (the player 2026-11-30: "it has to chosse betwen them, only ever one hero, the strategist is usualy
        // more usefull"): the strategist, a warrior only where it can train no strategist
        int type = -1, k = -1;
        if (best[HRK_STRATEGIST] >= 0 && hr_lost(h, HRK_STRATEGIST, now) < HR_LOSS_MAX) { type = best[HRK_STRATEGIST]; k = HRK_STRATEGIST; }
        else if (best[HRK_WARRIOR] >= 0 && hr_lost(h, HRK_WARRIOR, now) < HR_LOSS_MAX) { type = best[HRK_WARRIOR]; k = HRK_WARRIOR; }
        int due = type >= 0 && !making[0] && !making[1] && have[0] + have[1] < want;
        // WITH AN ARMY (the player 2026-11-30: "espacial the strategist is a force multiplier, if the ai dosnt have an army
        // alredy it wont do much good, but it can make existing units way more effective and durable"): due only with
        // HR_ARMY land soldiers of its on the map - then its price is the priority list's row "hero" until it is ordered
        if (due && nsol < HR_ARMY) { due = 0; h->small++; }
        for (int r = 0; r < 7; r++) g_hr_want[idx][r] = due && r >= 2 ? unit_cost(pl, type, r) : 0;
        for (int r = 2; r < 7 && due; r++)
            if (player_get_stock(pl, r) < HR_BANK * unit_cost(pl, type, r)) { due = 0; h->poor++; }
        ee_civ_mgr *cm = player_get_civ_mgr(pl);
        ee_unit_mgr *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
        if (due && um && can_build(pl, type)) {
            // TRAINED BY THE FIGHT (the player 2026-12-08: "training units where they are actualy wanted is a general
            // point"; in tests from his save a strategist lost at the front was trained again at its Capitol 170 tiles
            // off - the game hands a request without a region to the region with the most producers, home): while its
            // force meets the enemy (stations.c sn_need_at) the request names the territory of its Town Center or
            // Capitol nearest that place (one on the same land first; econ.c train_ter_for, train_at); none trains it
            // there now, the game's pick. MEASURED
            // 2026-12-08 on his save (152 -> 190 min, the strategists of P6 and P7 killed at 156, 167 and 178 min by a
            // test script, 8 games each; v_hero_front=0 the game's pick): from the training to its first look by a
            // fighting group 5.4 minutes against 5.9 (36 and 39 heroes), walks of 180 tiles and more from the far Town
            // Center 1 against 3. A region is coarse (that one: the region named held a Town Center 20 tiles from the
            // front, the hero came out at the far one): since 2026-12-08 the request is held to the territory of that
            // Town Center or Capitol (econ.c TRAINED WHERE WANTED). MEASURED the same way (8 games each, the region
            // against the territory): first seen within 25 tiles of the building named 3 of 45 against 42 of 48 (most 1
            // to 9 tiles) - but the wait for its first fight the same, 5.3 minutes: the nearest one stood 20 to 57 tiles
            // from where the force met the enemy, the hero's group often further
            int req[4] = { type, 1, 0, 0 };
            ivec2 front, mat = iv2(-1, -1);
            unsigned ter = TER_NONE;
            ee_unit *mk = NULL;
            if (HR_FRONT_ON(idx) && sn_need_at(idx, &front)) ter = train_ter_for(pl, um, type, front, &mk);
            unsigned got = 0;
            g_priority_mil = 1;   // its own order: no substitute, and the row "hero" leaves it its price (S_ORDER)
            int there = ter != TER_NONE ? train_at(um, req, ter, NULL) : -1;
            if (there > 0) { got = (unsigned)there; mat = unit_get_tile(mk); }
            else hook_train_units(um, req, (uintptr_t)&got);   // none trains it there now: the game's pick
            g_priority_mil = 0;
            h->trained[k] += got;
            if (got) memset(g_hr_want[idx], 0, sizeof g_hr_want[idx]);
            if (g_log) log_locked("# heroes: P%u at %.1f min: trains a %s, type %d (%u ordered; %d land soldiers)%s\n",
                                  idx, now / 60000.0, k_hr_name[k], type, got, nsol, mat.x >= 0 ? " - by the fight" : "");
            if (g_log && mat.x >= 0) log_locked("# heroes: P%u at %.1f min: ... in territory %u, its Town Center or Capitol at %d,%d %.0f tiles from where its force meets the enemy (%d,%d)\n",
                                                idx, now / 60000.0, ter, mat.x, mat.y, sqrtf((float)ivec2_dist2(mat, front)), front.x, front.y);
        }
    }
    if (!nhero) { hr_log(h, idx, now, have, making); return; }
    // THE GROUPS
    static struct { ivec2 seed; long sx, sy; int n, fight; unsigned land; ivec2 at; } *grp;   // every lone soldier a group at first
    int ng = 0;
    for (int i = 0; i < nsol; i++) {
        int g = 0;
        while (g < ng && ivec2_dist2(grp[g].seed, sol[i]) > HR_GROUP_R * HR_GROUP_R) g++;
        if (g == ng) {
            if (!list_room(grp, ng + 1)) continue;
            grp[ng].seed = sol[i]; grp[ng].sx = grp[ng].sy = 0; grp[ng].n = 0; ng++;
        }
        grp[g].sx += sol[i].x; grp[g].sy += sol[i].y; grp[g].n++;
    }
    int nb = 0;
    for (int g = 0; g < ng && nb < HR_GROUPS; g++) {
        if (grp[g].n < HR_GROUP) continue;
        grp[nb] = grp[g];
        grp[nb].at = iv2((int)(grp[g].sx / grp[g].n), (int)(grp[g].sy / grp[g].n));
        grp[nb].land = bk_land_of(grp[nb].at);
        grp[nb].fight = raiders_near(pl, grp[nb].at, HR_FIGHT_R) > 0;
        nb++;
    }
    static int army[HR_GROUPS];   // ITS GROUP, THE ARMY: the soldiers within HR_ARMY_R of each group's middle, twice while it fights
    for (int g = 0; g < nb; g++) {
        army[g] = 0;
        for (int i = 0; i < nsol; i++) army[g] += ivec2_dist2(sol[i], grp[g].at) <= HR_ARMY_R * HR_ARMY_R;
        if (grp[g].fight) army[g] *= 2;
    }
    h->groups = (unsigned)nb;
    ivec2 front;
    int fight = sn_need_at(idx, &front);
    // the heroes' notes: those still there kept
    int nk = 0;
    for (int k = 0; k < h->nh; k++) {
        int there = 0;
        for (int i = 0; i < nhero && !there; i++) there = unit_get_serial(hero[i]) == h->h[k].id;
        if (there) h->h[nk++] = h->h[k];
    }
    h->nh = nk;
    uint64_t taken[HRK_N] = { 0, 0 };   // the groups a kind's heroes have
    for (int i = 0; i < nhero; i++) {
        ee_unit *u = hero[i];
        int k = hk[i], id = unit_get_serial(u), hi = 0;
        while (hi < h->nh && h->h[hi].id != id) hi++;
        if (hi == h->nh) {
            if (h->nh == HR_UNITS) continue;
            memset(&h->h[hi], 0, sizeof h->h[hi]); h->h[hi].id = id; h->h[hi].hs = iv2(-1, -1); h->nh++;
        }
        ivec2 p = unit_get_tile(u);
        unsigned land = bk_land_of(p);
        ivec2 home = p;
        for (int t = 0, bd = -1, bs = 0; t < ntown; t++) {
            int d = ivec2_dist2(town[t], p), same = land && bk_land_of(town[t]) == land;
            if (bd < 0 || same > bs || (same == bs && d < bd)) { bd = d; bs = same; home = town[t]; }
        }
        float hp = (float)unit_get_hp(u), full = (float)unit_type_get_hp(unit_get_type_data(u));
        if (!h->h[hi].back && hp < HR_HURT * full) { h->h[hi].back = 1; h->backs++; }
        else if (h->h[hi].back && hp >= HR_WELL * full) h->h[hi].back = 0;
        // A HEALER, NOT A FIGHTER (the player 2026-12-07: "the hero also sometiome sgets bogged down attaking a unit,
        // wich is a complete waste for the strategiy hero, its an support unit, not a fighter"): its type has a weapon,
        // and the game lets a unit pick a fight when its stance may or a move not forced (an attack-move) is in its
        // queue (the AoC decompilation's EEUnitAI kTriggerCanISeeEnemy, ShouldIRetaliate). Its own stance, Healing
        // Hero (dbunitbehavior.dat's 7th), targets no one and doesn't flee: standing it heals and never fights. Moving,
        // its script (Data\Unit AI Scripts: hero.tai, its generic movement.tai and healer.tai) looks for an enemy and
        // then for a unit to heal only on an attack-move - an enemy in sight and in its weapon's range it fights, else
        // it heals on the way; a forced move does neither. So: an attack-move while no enemy soldier is within
        // HR_CRY_LOOK of it, a forced move else, and a fight broken off by a forced move at once (below); stage.c's
        // pushes leave it out. (Tried 2026-12-07: forced moves only - its heals a third fewer; the Scout stance too - it
        // flees, its heals halved.)
        ee_goal *g = unit_get_goal(u);
        int pw = unit_get_power(u);
        if (h->h[hi].cry_t && (pw < h->h[hi].pw || now < h->h[hi].cry_t || now - h->h[hi].cry_t >= HR_CRY_WAIT || !g)) h->h[hi].cry_t = 0;   // the cry spent, or let go
        if (h->h[hi].cry_t) continue;   // on its way to cry
        // NO WALK AFTER THE CRY (the player 2026-12-07, his game at 85 min: "the selected hero is stuck screaching
        // witout ever casting its warcry properly" - P2's strategist had cried at 83.8 min and stood since, its goal the
        // cast and its state the flee after it): the game hands that flee to the game's own computer player's attack
        // group unit (spec unit.state_post_cast), which orders nothing when its 12 random places away all miss the
        // caster's region - the game's AI orders its units on later, this file never ordered over a cast. holy.c's
        // AFTER A CAST, NOT THE GAME'S AI now ends the cast at rest instead; where that hook isn't (OpenEE64), a look
        // HR_CAST_STUCK after it is found so, the order it would get now replaces the cast, wherever it stands
        int over = 0;
        if (g && goal_is_cast(g) && unit_after_cast(u)) {
            if (!h->h[hi].cast_t) h->h[hi].cast_t = now ? now : 1;
            else over = now < h->h[hi].cast_t || now - h->h[hi].cast_t >= HR_CAST_STUCK;
        } else h->h[hi].cast_t = 0;
        if (over) {
            h->unstuck++;
            h->h[hi].cast_t = 0;
            if (g_log) log_locked("# heroes: P%u at %.1f min: a %s at %d,%d stood after its cast with no walk away - ordered on\n",
                                  idx, now / 60000.0, k_hr_name[k], p.x, p.y);
        }
        if (h->h[hi].back) {   // HURT
            ivec2 to = home;
            if (k == HRK_WARRIOR) {
                int bd = -1;
                for (int j = 0; j < nhero; j++) {
                    if (hk[j] != HRK_STRATEGIST) continue;
                    int sj = unit_get_serial(hero[j]), back = 0;
                    for (int m = 0; m < h->nh; m++) if (h->h[m].id == sj) back = h->h[m].back;
                    ivec2 q = unit_get_tile(hero[j]);
                    int d = ivec2_dist2(q, p);
                    if (back || d > HR_HEALER_R * HR_HEALER_R || (land && bk_land_of(q) != land) || (bd >= 0 && d >= bd)) continue;
                    bd = d; to = q;
                }
            }
            hr_go(u, to, 0, k == HRK_WARRIOR && (to.x != home.x || to.y != home.y) ? 2 : 4, over);
            continue;
        }
        if (k == HRK_STRATEGIST) {   // the log's "by a group", fighting and healing
            if (g && goal_is_attack(g)) h->fights++;
            else if (g && goal_is_heal(g)) h->heals++;
            int by = 0;
            for (int g2 = 0; g2 < nb && !by; g2++) by = ivec2_dist2(p, grp[g2].at) <= HR_BY_GROUP * HR_BY_GROUP;
            if (by) h->by++;
            else h->off++;
            for (int j = 0; j < nsol; j++) h->with += ivec2_dist2(p, sol[j]) <= HR_BY_GROUP * HR_BY_GROUP;
        }
        // ITS GROUP, THE ARMY (the player's save 2026-12-07 at 134 min: the biggest group of its land, wherever it was,
        // sent the strategist 80 tiles and more in a third of its orders, and elsewhere again within seconds when the
        // groups, made anew each look, changed their order; the nearest group instead - 31a6732f - kept it in its town
        // with the trainees by the barracks while two pushes of 100 and more went on, the player 2026-12-07: "wtf is the
        // selected hero doing here? its needed in the two large pushes"): of its land's groups the one worth the most -
        // its army (the soldiers within HR_ARMY_R of it, twice while it fights) halved at HR_FAR tiles from the hero; a
        // kind's heroes each one of their own while there are enough
        int gi = -1;
        float gw = 0.0f;
        for (int pass = 0; pass < 2 && gi < 0; pass++)
            for (int g2 = 0; g2 < nb; g2++) {
                if ((land && grp[g2].land != land) || (!pass && (taken[k] >> g2 & 1))) continue;
                float w = hr_worth(army[g2], grp[g2].at, p);
                if (gi < 0 || w > gw) { gi = g2; gw = w; }
            }
        // ITS GROUP KEPT (2026-11-30, watched in a test: two groups of like size took turns as the biggest, and the
        // strategist was sent from one to the other every few looks, 14 orders in 50 s, its heals broken off): the
        // group nearest its last order's place stays its own until another is worth HR_SWITCH times as much
        if (gi >= 0 && h->h[hi].to_t) {
            int ki = -1, kd = 0;
            for (int g2 = 0; g2 < nb; g2++) {
                if (land && grp[g2].land != land) continue;
                int d = ivec2_dist2(grp[g2].at, h->h[hi].to);
                if (d <= (HR_GROUP_R + HR_BEHIND) * (HR_GROUP_R + HR_BEHIND) && (ki < 0 || d < kd)) { ki = g2; kd = d; }
            }
            // none there: the groups are made anew each look from whichever soldier comes first, and a group of 9 split
            // into two under HR_GROUP for a look (watched 2026-12-07: sent 120 tiles off and back in 6 s) - its soldiers
            // still by that place, HR_GROUP of them, are its group
            if (ki < 0 && nb < HR_GROUPS && list_room(grp, nb + 1)) {
                long sx = 0, sy = 0;
                int n = 0;
                for (int j = 0; j < nsol; j++)
                    if (ivec2_dist2(sol[j], h->h[hi].to) <= (HR_GROUP_R + HR_BEHIND) * (HR_GROUP_R + HR_BEHIND)) { sx += sol[j].x; sy += sol[j].y; n++; }
                if (n >= HR_GROUP) {
                    grp[nb].n = n; grp[nb].at = iv2((int)(sx / n), (int)(sy / n)); grp[nb].land = bk_land_of(grp[nb].at);
                    grp[nb].fight = raiders_near(pl, grp[nb].at, HR_FIGHT_R) > 0;
                    army[nb] = 0;
                    for (int j = 0; j < nsol; j++) army[nb] += ivec2_dist2(sol[j], grp[nb].at) <= HR_ARMY_R * HR_ARMY_R;
                    if (grp[nb].fight) army[nb] *= 2;
                    if (!land || grp[nb].land == land) ki = nb++;
                }
            }
            if (ki >= 0 && ki != gi && hr_worth(army[gi], grp[gi].at, p) < HR_SWITCH * hr_worth(army[ki], grp[ki].at, p)) gi = ki;
        }
        if (gi >= 0) taken[k] |= 1ull << gi;
        if (gi < 0) { hr_go(u, home, 0, 6, over); continue; }
        ivec2 at = grp[gi].at;
        if (k == HRK_WARRIOR) {
            if (g && goal_is_attack(g) && ivec2_dist2(p, at) <= (HR_GROUP_R + HR_NEAR) * (HR_GROUP_R + HR_NEAR)) continue;   // fighting by its group
            hr_go(u, at, 1, HR_NEAR, over);
            continue;
        }
        // STRATEGISTS: A BATTLE CRY
        int tech = hr_cry_tech(tt, unit_type_id(u));
        ee_tech *ct = tech && tt ? tech_tree_lookup(tt, tech) : NULL;
        ee_tech_data *cd = ct ? tech_get_data(ct) : NULL;
        int cal = cd ? tech_data_get_calamity(cd) : -1, cost = cal >= 0 ? calamity_cost(cal) : -1;
        static ee_unit **seen;
        int nseen = 0; long ex = 0, ey = 0;
        for (struct grid_it it = grid_it_box(p.x, p.y, HR_CRY_LOOK, 1); grid_it_next(&it) && list_room(seen, nseen + 1); ) {
            if (!hr_foe_soldier(pl, it.u, it.td)) continue;
            ivec2 q = unit_get_tile(it.u);
            if (ivec2_dist2(q, p) > HR_CRY_LOOK * HR_CRY_LOOK || (land && bk_land_of(q) != land)) continue;
            seen[nseen++] = it.u; ex += q.x; ey += q.y;
        }
        // A CRY BREAKS OFF A HEAL (the player 2026-11-30: "yes, allow an interupt there" - waiting for one heal at
        // most it cried 7 times in 18 minutes against about 25): the cast takes the front goal's place and ends, the
        // move under it goes on; never over a cast
        if (cost > 0 && pw >= cost && nseen >= HR_CRY_N && !(g && goal_is_cast(g) && !over)) {
            int bn = 0; ivec2 bat = p;
            for (int a = 0; a < nseen; a++) {
                ivec2 q = unit_get_tile(seen[a]);
                int c = 0;
                for (int b = 0; b < nseen; b++) c += ivec2_dist2(unit_get_tile(seen[b]), q) <= HR_CRY_R * HR_CRY_R;
                if (c > bn) { bn = c; bat = q; }
            }
            if (bn >= HR_CRY_N && hl_own_near(pl, bat, HR_CRY_OWN_R) >= HR_CRY_OWN) {
                ee_unit *tg = NULL;
                int td2 = 0;
                for (int a = 0; a < nseen; a++) {
                    int d = ivec2_dist2(unit_get_tile(seen[a]), bat);
                    if (!tg || d < td2) { tg = seen[a]; td2 = d; }
                }
                ivec2 tp = unit_get_tile(tg);
                if (calamity_check(cal, u, tg, tp.x, tp.y) != 0) h->refused++;
                else {
                    void *mem = goal_cast_alloc();
                    ee_goal *gc = mem ? goal_cast_init(mem, u, tg, tp.x, tp.y, tech) : NULL;
                    if (gc && unit_goal(u, gc, 0, 0x1F40)) {
                        h->h[hi].cry_t = now ? now : 1; h->h[hi].pw = pw; h->cries++;
                        if (g_log) log_locked("# heroes: P%u at %.1f min: a strategist at %d,%d gives its battle cry at %d,%d - %d enemy soldiers there, %d seen (power %d, cost %d)\n",
                                              idx, now / 60000.0, p.x, p.y, tp.x, tp.y, bn, nseen, pw, cost);
                        continue;
                    }
                }
            }
        }
        // WHERE THEY ARE HURT (above hr_hurt_spot)
        ivec2 hs;
        int sw = 0;
        if (HR_HURT_ON(idx) && hr_hurt_spot(pl, p, land, h->h[hi].hs, &hs, &sw)) {
            h->hurt_looks++;
            if (sw && h->h[hi].hs.x >= 0 && ivec2_dist2(hs, h->h[hi].hs) > HR_HURT_R * HR_HURT_R) h->hurt_switches++;
            h->h[hi].hs = hs;
            if (nseen) {   // out of the blows: back from the enemy soldiers it sees
                float ux = (float)hs.x - (float)ex / (float)nseen, uy = (float)hs.y - (float)ey / (float)nseen, ul = sqrtf(ux * ux + uy * uy);
                if (ul < 1.0f) { ux = (float)(home.x - hs.x); uy = (float)(home.y - hs.y); ul = sqrtf(ux * ux + uy * uy); }
                ivec2 b0 = hs;
                for (int s = 1; s <= HR_HURT_BACK && ul >= 1.0f && hr_foes_within(pl, hs, HR_HURT_KEEP, land); s++) {
                    ivec2 nx = iv2(b0.x + (int)lroundf(ux / ul * (float)s), b0.y + (int)lroundf(uy / ul * (float)s));
                    if (!map_tile_at(nx.x, nx.y) || (land && bk_land_of(nx) != land)) break;
                    hs = nx;
                }
            }
            uint32_t since = h->h[hi].to_t && now >= h->h[hi].to_t ? now - h->h[hi].to_t : 0xFFFFFFFFu;
            int d2 = ivec2_dist2(p, hs), given = 0;
            if (g && goal_is_attack(g)) given = hr_go(u, hs, 0, 0, 1);   // A HEALER, NOT A FIGHTER: the fight broken off
            else if (g && goal_is_heal(g)) { }   // healing: its turn
            else if (d2 > HR_NEAR * HR_NEAR) {   // on its way: again when the place moved, or long after the last order
                if (!h->h[hi].to_t || ivec2_dist2(h->h[hi].to, hs) > HR_SUPPORT_MOVE * HR_SUPPORT_MOVE || since >= HR_SUPPORT_WAIT || !g)
                    given = hr_go(u, hs, 1, 0, over);
            } else if (over || (!g && since >= HR_HURT_SEARCH)) {   // there, nothing to heal in its reach: a search over its sight
                float xy[2] = { (float)hs.x + 0.5f, (float)hs.y + 0.5f };
                void *mem = over || hr_free(u, HR_STALE(idx)) ? goal_move_alloc() : NULL;
                ee_goal *ga = mem ? goal_attack_move_init(mem, xy) : NULL;
                if (ga && unit_goal(u, ga, 0, HR_STATE)) { given = 1; h->hurt_searches++; }   // (refused: unit_goal deleted it)
            }
            if (given) {
                h->hurt_orders++; h->supports++;
                h->h[hi].to = hs; h->h[hi].to_t = now ? now : 1;
                if (g_log && g_autotest) log_locked("# heroes: P%u at %.1f min: the strategist at %d,%d goes to %d,%d where its soldiers are hurt\n", idx, now / 60000.0, p.x, p.y, hs.x, hs.y);
            }
            continue;
        }
        h->h[hi].hs = iv2(-1, -1);
        // behind its group: away from the enemy soldiers by it, else from where the force meets the enemy
        ivec2 from =nseen ? iv2((int)(ex / nseen), (int)(ey / nseen)) : fight ? front : home;
        if (!nseen && !fight) from = iv2(2 * at.x - home.x, 2 * at.y - home.y);
        float dx = (float)(at.x - from.x), dy = (float)(at.y - from.y), dl = sqrtf(dx * dx + dy * dy);
        ivec2 bt = dl < 1.0f ? at : iv2(at.x + (int)(dx / dl * HR_BEHIND), at.y + (int)(dy / dl * HR_BEHIND));
        if (land && bk_land_of(bt) != land) bt = at;
        // OUT OF THE MELEE (the player 2026-12-08: "the hero shouldnt tank sustained damage anyways, being placed behind
        // its soldiers most of the time"; in tests from his save 95% of the hit points the strategists lost went with 4
        // enemy soldiers or more within 4 tiles of them, 44% to blows from a tile away - the place HR_BEHIND tiles behind
        // the group's middle stood in the fight once the lines met, and a heal took it further in): the place moves on
        // away from the enemy, a tile at a time up to HR_KEEP_MAX, until no enemy soldier is within HR_KEEP of it (out of
        // the archers' reach), and with one within HR_DANGER of the hero it goes there at once - a heal or a fight broken
        // off, a cast not. MEASURED 2026-12-08 on his save (152 -> 175 min, 6 games each, P6 and P7 with their
        // strategists; v_hero_keep=0 the old place): hit points the strategists lost 5,969 against 14,685, strategists
        // lost 2 against 7; their heals 8% fewer, battle cries about the same (20.7 against 22.4 a game)
        int danger = 0;
        if (nseen && HR_KEEP_ON(idx)) {
            float ux = dl < 1.0f ? 0.0f : dx / dl, uy = dl < 1.0f ? 0.0f : dy / dl;
            if (dl < 1.0f) {
                float hx = (float)(home.x - at.x), hy = (float)(home.y - at.y), hl = sqrtf(hx * hx + hy * hy);
                if (hl >= 1.0f) { ux = hx / hl; uy = hy / hl; }
            }
            for (int s = 1; s <= HR_KEEP_MAX && (ux != 0.0f || uy != 0.0f) && hr_foes_within(pl, bt, HR_KEEP, land); s++) {
                ivec2 nx = iv2(at.x + (int)lroundf(ux * (float)(HR_BEHIND + s)), at.y + (int)lroundf(uy * (float)(HR_BEHIND + s)));
                if (!map_tile_at(nx.x, nx.y) || (land && bk_land_of(nx) != land)) break;
                bt = nx;
            }
            int nd = -1;
            for (int a = 0; a < nseen; a++) {
                int d = ivec2_dist2(unit_get_tile(seen[a]), p);
                if (nd < 0 || d < nd) nd = d;
            }
            danger = nd >= 0 && nd <= HR_DANGER * HR_DANGER && !(g && goal_is_cast(g)) && ivec2_dist2(p, bt) > 2 * 2;
            if (danger) h->outs++;
        }
        // A MOVE THERE, SELDOM (the player 2026-11-30: "rarely letting it finish a heal, the ai should giv it
        // attack moves commands, the strategist wont fight anething but heal any unit in range one after another, so
        // the ai dosnt has to micor it"): its heal is a goal of its own, so a plain move given whenever the goal wasn't
        // a move to the place - every look the enemy or the group moved - broke off each heal. Ordered again only when
        // the place moved HR_SUPPORT_MOVE from the last order's, or HR_SUPPORT_WAIT after it with the hero still
        // further than HR_SUPPORT_R from it (stuck, or the order lost). An attack-move only with no enemy near since
        // 2026-12-07: A HEALER, NOT A FIGHTER
        int d2 = ivec2_dist2(p, bt), away = d2 > HR_SUPPORT_R * HR_SUPPORT_R;
        uint32_t since = h->h[hi].to_t && now >= h->h[hi].to_t ? now - h->h[hi].to_t : 0xFFFFFFFFu;
        int fights = (g && goal_is_attack(g)) || danger;   // A HEALER, NOT A FIGHTER (and OUT OF THE MELEE): a forced move over it, wherever it stands
        int busy = !over && !fights && !away && g && !goal_is_location(g);   // healing within reach of the place: the heal goes on
        if (fights || (!busy && (over || !h->h[hi].to_t || ivec2_dist2(h->h[hi].to, bt) > HR_SUPPORT_MOVE * HR_SUPPORT_MOVE || (away && since >= HR_SUPPORT_WAIT)))) {
            int given = (over || fights || d2 > HR_NEAR * HR_NEAR) && hr_go(u, bt, !nseen && !fights, 0, over || fights);
            if (given) {
                h->supports++;
                if (g_log && g_autotest) log_locked("# heroes: P%u at %.1f min: the strategist at %d,%d moves to %d,%d behind its group of %d at %d,%d\n",
                                                    idx, now / 60000.0, p.x, p.y, bt.x, bt.y, grp[gi].n, at.x, at.y);
            }
            if (given || d2 <= HR_NEAR * HR_NEAR) { h->h[hi].to = bt; h->h[hi].to_t = now ? now : 1; }   // put off by a heal: asked again next look
        }
    }
    hr_log(h, idx, now, have, making);
}
