// TEST COMMANDS: control-pipe commands that only tests use - spawning, giving, hurting, moving units, forcing an
// attack or a call-off, scripted armies (wave, charge), and looks into the game's data (techs, type data, unit
// info). Included by eeaimod.c last (it uses the statics of every feature file); dispatched by control.c's execute
// (its forward declarations). The commands that show a feature's own state (attacks, intel, landing, defence ...)
// stay with their feature.

// ---- from econ.c ----
// explored <player>: how many of the map's objects the player has explored (the game's own test, unit_vis_explored) - the
// setup's reveal map (randmap.c reveal_map) explores them all at the start, its fog stays
internal void cmd_explored(char *out, const char *args) {
    int p = atoi(args), n = 0, seen = 0;
    ee_player *pl = game_player(p);
    if (!pl) { REPLY("error: no player %d\n", p); return; }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) { n++; seen += explored_by(it.u, pl) != 0; }
    REPLY("P%d explored %d of %d map objects (explore all %d)\n", p, seen, n, player_get_explore_all(pl));
}

// epochup P: player P - any, the tests' idle human too - gets its next epoch at once, unpaid (tech_tree_epoch_next: the tech
// tree's epoch, its event and what becomes available; the epoch tech itself stays unresearched - tech_grant refuses
// epoch techs, category 3). For epoch_pacing=follow's test: the human ahead at a set minute.
internal void cmd_epochup(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = player_at(p);
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    if (!tt) { REPLY("error: no player %d\n", p); return; }
    int e = tech_tree_get_epoch(tt);
    tech_tree_epoch_next(tt);
    REPLY("P%d epoch %d -> %d\n", p, e, tech_tree_get_epoch(tt));
}
// lineup P T: player P's line upgrade of type T researched for nothing - what a research or an epoch's grant ends in: its
// effect (kind 0x13) the game's own upgrade of every finished object of T (0x5BA59D)
internal void cmd_lineup(char *out, const char *args) {
    int p = 0, from = 0;
    sscanf(args, "%d %d", &p, &from);
    ee_player *pl = player_at(p);
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    if (!tt) { REPLY("error: no player %d\n", p); return; }
    for (int id = 1000; id < G_TECH_IDS; id++) {
        ee_tech *t = tech_tree_lookup(tt, id);
        ee_tech_data *d = t ? tech_get_data(t) : NULL;
        int ei = d ? tech_data_get_effects(d) : -1;
        if (ei < 0 || ei > 0x5DC) continue;
        ee_epoch_techs *list = epoch_tech_list(ei);
        unsigned count = epoch_techs_get_count(list), *ids = epoch_techs_get_ids(list);
        for (unsigned k = 0; ids && k < count && k < 16; k++) {
            if (ids[k] >= 2000) continue;
            ee_effect *ef = tech_effect(ids[k]);
            if (effect_get_kind(ef) != 0x13 || effect_get_type(ef) != from) continue;
            int r = tech_grant(t);
            REPLY("P%d tech %d: %d -> %d granted (%d)\n", p, id, from, effect_get_new_type(ef), r);
            return;
        }
    }
    REPLY("error: no line upgrade of type %d\n", from);
}
// tech P id...: the player's tech record (tech tree lookup 0x4019A1): first bytes, the data's cost, category, object, unit type and the techs it requires
internal void cmd_tech(char *out, const char *args) {
    int p = 0, n = 0, id;
    sscanf(args, "%d%n", &p, &n);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    if (!tt) { REPLY("error: no player %d\n", p); return; }
    args += n;
    while (sscanf(args, "%d%n", &id, &n) == 1) {
        args += n;
        ee_tech *t = tech_tree_lookup(tt, id);
        if (!t) { REPLY("%d: none\n", id); continue; }
        REPLY("%d:", id);
        for (int i = 0; i < 0x20; i++) REPLY(" %02x", ((const uint8_t *)t)[i]);
        ee_tech_data *d = tech_get_data(t);
        if (d) REPLY(" | cost %d,%d,%d,%d,%d", tech_data_get_cost(d, 2), tech_data_get_cost(d, 3), tech_data_get_cost(d, 4), tech_data_get_cost(d, 5), tech_data_get_cost(d, 6));
        if (d) REPLY(" | category %d object %d type %d requires %d %d %d %d", tech_data_get_category(d), tech_data_get_is_object(d), tech_data_get_unit_type(d),
                     tech_data_get_requires(d, 0), tech_data_get_requires(d, 1), tech_data_get_requires(d, 2), tech_data_get_requires(d, 3));
        int ei = d ? tech_data_get_effects(d) : -1;
        REPLY(" | effects %d:", ei);
        if (ei >= 0 && ei <= 0x5DC) {   // effect list 0x93B1B8 + ei*0x10 (+4 ids, +8 count), effect 0x919E70 + id*0x44
            ee_epoch_techs *list = epoch_tech_list(ei);
            unsigned count = epoch_techs_get_count(list), *ids = epoch_techs_get_ids(list);
            for (unsigned k = 0; ids && k < count && k < 16; k++) {
                if (ids[k] >= 2000) { REPLY(" %u?", ids[k]); continue; }
                ee_effect *ef = tech_effect(ids[k]);
                REPLY(" %u(%x/%x/%x)", ids[k], effect_get_type(ef), effect_get_kind(ef), effect_get_attr(ef));
            }
        }
        REPLY("\n");
    }
}

// techs P: the techs player P has researched (tech record +4), and which are new since the last call - with their
// tech epoch (record +0x14) and cost; tests: what an AI gets at an epoch advance
internal void cmd_techs(char *out, const char *args) {
    static uint8_t seen[PLAYER_SLOTS][16384];
    int p = atoi(args), total = 0;
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    if (!tt) { REPLY("error: no player %d\n", p); return; }
    REPLY("P%d epoch %d, new:", p, tech_tree_get_epoch(tt));
    for (int id = 0; id < 16384; id++) {
        ee_tech *t = tech_tree_lookup(tt, id);
        int done = t && tech_get_researched(t);
        total += done;
        if (done && !seen[p][id] && strlen(out) < 15000) {
            ee_tech_data *d = tech_get_data(t);
            REPLY(" %d(e%d", id, tech_get_epoch(t));
            if (d) REPLY(" %d/%d/%d/%d/%d", tech_data_get_cost(d, 2), tech_data_get_cost(d, 3), tech_data_get_cost(d, 4), tech_data_get_cost(d, 5), tech_data_get_cost(d, 6));
            REPLY(")");
        }
        seen[p][id] = (uint8_t)done;
    }
    REPLY(" - %d researched\n", total);
}

// watchtech P id: hardware write-watch on player P's tech record +4 (researched): who researches it. Tests.
internal void watch_set(uintptr_t addr, int len);
internal void cmd_watchtech(char *out, const char *args) {
    int p = 0, id = 0;
    sscanf(args, "%d %d", &p, &id);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    ee_tech *t = tt ? tech_tree_lookup(tt, id) : NULL;
    if (!t) { REPLY("error: no tech %d for P%d\n", id, p); return; }
    watch_set((uintptr_t)tech_researched_at(t), 1);
    REPLY("ok: watching tech %d of P%d at %p (researched %d)\n", id, p, (void *)tech_researched_at(t), tech_get_researched(t));
}

// rlist P: the research manager's per-epoch tech lists (cm+0x40: +0x18 + e*0x10 = vector begin/end of tech ids,
// +0x114 current epoch); * = researched (tech +4)
internal void cmd_rlist(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    void *cm = pl ? player_get_civ_mgr(pl) : NULL;
    ee_research_mgr *rs = cm ? civ_mgr_get_research_mgr(cm) : NULL; ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    if (!rs || !tt) { REPLY("error: no AI player %d\n", p); return; }
    int cur = research_mgr_get_current(rs);
    REPLY("P%d research epoch %d\n", p, cur);
    for (int e = -1; e <= 13; e++) {   // -1: the list at +8
        int n = research_mgr_epoch_count(rs, e);
        if (n <= 0 || n > 500) continue;
        REPLY("list %d:", e);
        for (int i = 0; i < n; i++) {
            int id = research_mgr_epoch_id(rs, e, i);
            ee_tech *t = tech_tree_lookup(tt, id);
            REPLY(" %d%s", id, t && tech_get_researched(t) ? "*" : "");
        }
        REPLY("\n");
    }
}

// tinfo P type...: type data of unit types - class +0x4B4, hit points +0x55C, attack +0x510, range +0x420 - and
// whether player P could train/build one now (0x555710: available, affordable, a building/builder)
internal void cmd_tinfo(char *out, const char *args) {
    int p = 0, n = 0, t;
    sscanf(args, "%d%n", &p, &n);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    if (!pl) { REPLY("error: no player %d\n", p); return; }
    args += n;
    while (sscanf(args, "%d%n", &t, &n) == 1) {
        args += n;
        ee_unit_type *td = type_data(t);
        if (!td) { REPLY("%d: none\n", t); continue; }
        int k = unit_type_get_weapon(td);   // hit factors: its weapon against ships (9 frigates, 21 battleships) and space (56 capital ships, 57 fighters, 58 corvettes)
        REPLY("%d: family %d hp %d attack %d range %.1f size %d can %d offered %d resource %d hit category %d weapon %d vs 9/21 %.2f/%.2f vs 56/57/58 %.2f/%.2f/%.2f (%s)\n", t, unit_type_get_class_id(td), unit_type_get_hp(td),
              unit_type_get_attack(td), unit_type_get_range(td), unit_type_get_size(td),
              can_build(pl, t), prio_buildable(pl, t), unit_type_get_resource_type(td), unit_type_get_family(td), k, nv_f(k, NV_C_FRIG), nv_f(k, NV_C_LINE),
              nv_f(k, NV_S_LINE), nv_f(k, NV_S_FIGHTER), nv_f(k, NV_S_FRIG), unit_type_get_name(td) ? unit_type_get_name(td) : "?");
        ee_tech_tree *tt = player_get_tech_tree(pl);   // what trains it (its tech's makers) and an aircraft's refuel place (1 Airport, 2 carrier)
        ee_tech *x = tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
        ee_tech_data *d = x ? tech_get_data(x) : NULL;
        int *b = d ? tech_data_get_makers_begin(d) : NULL, *e = d ? tech_data_get_makers_end(d) : NULL;
        REPLY("   tech %d made at", unit_type_get_tech(td));
        for (int *q = b; b && e > b && e - b < 16 && q < e; q++) REPLY(" %d", *q);
        REPLY(" | refuel at %d\n", unit_type_get_refuel_at(td));
    }
}

// placemap P T x y [r]: the ground r tiles round x,y (at most 30) for a building of type T of player P, a character a
// tile, x down and y right as basemap: + the mod would lay it there (ai/defence.c can_place_open), g the game's test
// says yes but it would move a neighbour's ground (THE GROUND UNDER THE NEIGHBOURS), a ... but it would shut a way in
// (packing.c NO SHUT-IN PLACES), B a building, r a resource (tree, crystal, mine, bush), u a unit, ~ water or space,
// . land it can't start on
internal void cmd_placemap(char *out, const char *args) {
    int p = 0, t = 0, x = 0, y = 0, r = 12;
    if (sscanf(args, "%d %d %d %d %d", &p, &t, &x, &y, &r) < 4) { REPLY("error: placemap P T x y [r]\n"); return; }
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    ee_map *map = game_map();
    if (!pl || !map || !type_data(t)) { REPLY("error: no player, map or type\n"); return; }
    if (r < 1) r = 1;
    if (r > 30) r = 30;
    int n = (int)map_get_size(map);
    REPLY("P%d type %d (size %d) round %d,%d (x down, y right)\n", p, t, unit_type_get_size(type_data(t)), x, y);
    for (int ax = x - r; ax <= x + r; ax++) {
        for (int ay = y - r; ay <= y + r; ay++) {
            char c = ' ';
            if (ax >= 0 && ay >= 0 && ax < n && ay < n) {
                ee_tile *tile = map_tile_at(ax, ay);
                int kind = tile ? tile_get_kind(tile) : -1;
                char o = 0;
                for (void *node = tile ? tile_get_objects(tile) : NULL; node && o != 'B'; node = tilenode_get_next(node)) {
                    ee_unit *u = tilenode_get_object(node);
                    ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
                    int cls = td ? unit_type_get_class_id(td) : -1;
                    if (class_is_structure(cls)) o = 'B';
                    else if (cls == CLS_RESOURCE) o = 'r';
                    else if (td && !o && cls != CLS_AMBIENT && cls != CLS_PROJECTILE) o = 'u';
                }
                int sz = unit_type_get_size(type_data(t)), cp = can_place(pl, t, iv2(ax, ay));
                c = cp && can_place_open(pl, t, iv2(ax, ay)) ? '+' : cp ? (!ground_unlevelled(t) && !ground_keeps(ax, ay, sz < 1 ? 1 : sz) ? 'g' : 'a') : o ? o : kind == 1 || kind == 12 ? '~' : '.';
                if (ax == x && ay == y) c = c == '+' ? '@' : '*';
            }
            REPLY("%c", c);
        }
        REPLY("\n");
    }
}

// drops P: the player's drop sites (x,y; g = granary, food only)
// huntcheck P x y [r]: the food animals within r tiles of x,y as work.c's hunt list judges them for AI player P - each
// filter of wk_animals (fierce, food left, the nearest drop site that takes hunters within food_hunt_range, the game's
// enemy_near, site_danger), HERDS KEPT's, the hunters on it and whether the last look listed it
internal void cmd_huntcheck(char *out, const char *args) {
    int p = -1, x = 0, y = 0, r = 6;
    if (sscanf(args, "%d %d %d %d", &p, &x, &y, &r) < 3) { REPLY("error: usage: huntcheck P x y [r]\n"); return; }
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    if (!pl) { REPLY("error: no AI player %d\n", p); return; }
    ee_civ_mgr *cm = player_get_civ_mgr(pl);
    void *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    static struct drop d[64];
    int nd = drop_sites(pl, d, 64);
    for (struct grid_it it = grid_it_box(x, y, r, 1); grid_it_next(&it); ) {
        ee_unit *a = it.u;
        if (!it.td || unit_type_get_family(it.td) != KIND_ANIMAL) continue;
        ivec2 pos = unit_get_tile(a);
        int best = -1;
        for (int i = 0; i < nd; i++) if (!d[i].food && (best < 0 || ivec2_dist2(pos, d[i].p) < best)) best = ivec2_dist2(pos, d[i].p);
        g_wkh_n = 0;
        int listed = 0;
        for (int k = 0; k < g_wka.n; k++) listed |= g_wka.e[k].u == a;
        REPLY("%p type %d at %d,%d hp %d res %d amount %d scale %.2f herd %p | fierce %d, drop d2 %d (reach %d), enemy_near %d, site_danger %d, herd takes %d, hunters %u, area %d | listed %d\n",
              (void *)a, unit_type_get_id(it.td), pos.x, pos.y, unit_get_hp(a), unit_get_resource(a), unit_get_amount(a), unit_get_scale(a),
              (void *)unit_get_herd(a), food_fierce(unit_type_get_id(it.td)), best, g_hunt_range * g_hunt_range,
              bm ? build_mgr_enemy_near(bm, pos.x, pos.y) : -1, site_danger(pl, a, 1), wk_herd_takes(a), site_gatherers(a),
              food_area(pos), listed);
    }
    g_wkh_n = 0;
}
internal void cmd_drops(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    if (!pl) { REPLY("error: no AI player %d\n", p); return; }
    static struct drop d[64];
    int nd = drop_sites(pl, d, 64);
    REPLY("P%d drop sites:", p);
    for (int i = 0; i < nd; i++) REPLY(" %d,%d%s", d[i].p.x, d[i].p.y, d[i].food ? "g" : "");
    REPLY("\n");
}

// ---- from attack.c ----
// attacknow P (test): AI P's next attack is due now (player +0xED8 = the game time) - the game launches it at its next
// look, if it has a target
internal void cmd_attacknow(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p > 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    if (!pl) { REPLY("error: no AI player %d\n", p); return; }
    uint32_t was = player_get_next_attack(pl);
    player_set_next_attack(pl, game_time());
    g_ar_push_now |= 1u << p;   // armies.c: the mod's force pushes too (the game moves its own time on before the force sees it)
    REPLY("P%d: next attack %.1f -> %.1f min\n", p, was / 60000.0, game_time() / 60000.0);
}

// nullmember P (test): the first member record (of an attack subgroup of AI P with 2+ members) loses its unit (+0x44
// = 0) - the state the engine guards (hook_group_stat, asg_purge) are for
internal void cmd_nullmember(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p > 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    ee_combat_mgr *cbm = pl ? player_get_combat_mgr(pl) : NULL; ee_attack_cmd *cmd = cbm ? combat_mgr_get_commander(cbm) : NULL;
    if (!cmd) { REPLY("error: no AI player %d with an attack commander\n", p); return; }
    uint8_t *dq = attack_cmd_groups_at(cmd);
    unsigned first = deque_front(dq), cnt = deque_count(dq);
    for (unsigned k = 0; k < cnt && k < 64; k++) {
        ee_attack_group *g = deque_at(dq, first + k);
        for (ee_attack_subgroup **sp = g ? attack_group_get_subgroups_begin(g) : NULL; sp && sp < attack_group_get_subgroups_end(g); sp++) {
            int n = 0, cit = 0;
            if (!*sp) continue;
            subgroup_count(*sp, &n, &cit);
            ee_asg_unit **b = attack_subgroup_get_units_begin(*sp);
            if (n < 2 || !b || !*b) continue;
            ee_unit *u = asg_unit_get_unit(*b);
            asg_unit_set_unit(*b, NULL);
            REPLY("P%d subgroup %p (vt %06x, %d members): record %p lost its unit %p\n", p, (void *)*sp,
                  *(unsigned *)*sp, n, (void *)*b, (void *)u);
            ee_player *target = attack_group_get_target(g);
            if (strstr(args, "off") && target) {   // and the attack called off at once, as diplo_safe_point does
                breach_forget(pl);
                asg_purge_all(pl);
                player_call_off_attacks(pl, target, 1);
                REPLY("P%d's attack on P%d called off\n", p, player_get_index(target));
            }
            return;
        }
    }
    REPLY("P%d: no attack subgroup with 2+ members (groups %u)\n", p, cnt);
}

// Enemy buildings of AI player P (all, seen or not): owner, type, tile, seen by P, known threat on them.
internal void cmd_targets(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    if (!pl) { REPLY("error: no AI player %d\n", p); return; }
    threat_refresh(pl, 0);
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) { REPLY("error: no map\n"); return; }
    unsigned n = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || (!class_is_building(unit_type_get_class_id(td))) || !is_enemy(pl, unit_get_owner(u)))
            continue;
        int x = unit_get_x(u), y = unit_get_y(u);
        if (strlen(out) > 15000) { REPLY("...\n"); return; }
        REPLY("  type %3d of P%d at %d,%d %s threat %.1f\n", unit_type_get_id(td),
              unit_owner_index(u), x, y, seen_by(u, pl) ? "seen  " : "unseen", threat_at(p, iv2(x, y)));
        n++;
    }
    REPLY("P%d: %u enemy buildings\n", p, n);
}

// spawn <player> <type> <x> <y> [count]: create units in a running game the way the game's own debug spawner does
// (0x64C561): an EEMHackANewUnit message (operator new 0x683718, 0x20 bytes; ctor 0x650B3C thiscall(int *type,
// float xy[2], char player)) handed to the lockstep server ([0x91984C] slot 6: (msg, 0xFF)). The simulation
// executes it in a coming tick (EEMHackANewUnit::vf10 0x4B7044: ground height, buildings checked against the
// map) - like any player command. Several units go on a grid of 2 tiles around x, y.
// give P amount R (test): player P's stock of resource R grows by amount - R 1 food .. 5 iron, 0 each of them (a
// script: resource.gold, resource.all)
internal void cmd_give(char *out, const char *args) {
    int p = 0, amount = 0, r = -1;
    ee_player *pl = sscanf(args, "%d %d %d", &p, &amount, &r) == 3 && p >= 0 && p < PLAYER_SLOTS ? game_player(p) : NULL;   // (a human too: a trade's other side)
    if (!pl || r < 0 || r > 5) { REPLY("error: give P amount R (R: 0 all, 1 food .. 5 iron - resource.all, resource.gold ...)\n"); return; }
    for (int k = 2; k < 7; k++) if (!r || k == r + 1) player_set_stock(pl, k, player_get_stock(pl, k) + amount);
    REPLY("P%d: stock %d/%d/%d/%d/%d\n", p, player_get_stock(pl, 2), player_get_stock(pl, 3), player_get_stock(pl, 4),
          player_get_stock(pl, 5), player_get_stock(pl, 6));
}

// train P type [count] (test): AI P orders count (default 1) units of a type through its own unit manager, as a
// priority order (the stock above the epoch reserve) - unlike spawn, the units come from its factories and join its pool
// enqueue P B T: P's first finished unit of type B (a building, a carrier) queues type T as a player's click does
// (EEUnit::enqueue): the stock before and after, the priority list's word, T's tech node (queueable)
internal void cmd_enqueue(char *out, const char *args) {
    int p = 0, b = 0, t = 0;
    sscanf(args, "%d %d %d", &p, &b, &t);
    ee_player *pl = (p > 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    ee_unit_type *td = type_data(t);
    if (!pl || !td || b <= 0) { REPLY("error: enqueue P B T\n"); return; }
    ee_unit *u = NULL;
    FOR_PLAYER_UNITS(x, pl) {
        if (u) break;
        ee_unit_type *xt = unit_get_type_data(x);
        if (xt && unit_type_get_id(xt) == b && unit_alive(x) && unit_is_built(x)) u = x;
    }
    if (!u) { REPLY("P%d: no finished unit of type %d\n", p, b); return; }
    int before[7];
    for (int r = 0; r < 7; r++) before[r] = player_get_stock(pl, r);
    ee_tech_tree *tt = player_get_tech_tree(pl);
    ee_tech *x = tt ? tech_tree_lookup(tt, unit_type_get_tech(td)) : NULL;
    REPLY("P%d: %d at %d,%d (room %d) queues %d (tech %d: node %p, available %d, queueable %d, researched %d), the priority list refuses %d | stock",
          p, b, unit_get_x(u), unit_get_y(u), unit_get_room(u), t, unit_type_get_tech(td), (void *)x, x ? tech_available(x) : -1,
          x ? tech_get_queueable(x) : -1, x ? tech_get_researched(x) : -1, prio_refuses(pl, t));
    unit_enqueue(u, unit_type_get_tech(td), 0);
    for (int r = 2; r < 7; r++) REPLY(" %d->%d", before[r], player_get_stock(pl, r));
    REPLY(" | node queueable now %d\n", x ? tech_get_queueable(x) : -1);
}
internal void cmd_train(char *out, const char *args) {
    int p = 0, type = 0, count = 1;
    sscanf(args, "%d %d %d", &p, &type, &count);
    ee_player *pl = (p > 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    void *cm = pl ? player_get_civ_mgr(pl) : NULL, *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um || type <= 0) { REPLY("error: train P type [count] (AI player)\n"); return; }
    int req[4] = { type, count, 0, 0 };
    unsigned got = 0;
    g_priority_mil = 1;
    hook_train_units(um, req, (uintptr_t)&got);
    g_priority_mil = 0;
    REPLY("P%d: %u of %d x type %d ordered\n", p, got, count, type);
}


// modmsg [bytes]: a message of the mod's own sent to every PC (game/api/messages.c mod_msg_send; default 16 bytes, at
// most MOD_MSG_MAX): its bytes a count, the game time it was sent and a pattern - each PC logs it when it is carried
// out (# modmsg: the sender's slot, the size, the pattern whole or not, the steps between) - tests: does it arrive,
// whole, on every PC, how late
internal void modmsg_test_seen(int from, const uint8_t *data, int n) {
    uint32_t seq = 0, sent = 0;
    int whole = n >= 8;
    if (whole) { memcpy(&seq, data, 4); memcpy(&sent, data + 4, 4); }
    for (int i = 8; whole && i < n; i++) whole = data[i] == (uint8_t)(seq * 31 + (unsigned)i);
    if (g_log) fprintf(g_log, "# modmsg: #%u from slot %d, %d bytes %s, sent at %u ms, carried out at %u ms (local player %u)\n",
                       seq, from, n, whole ? "whole" : "NOT WHOLE", sent, game_time(), local_player_index());
}
internal void cmd_modmsg(char *out, const char *args) {
    static uint32_t seq;
    uint8_t b[MOD_MSG_MAX];
    int n = 16;
    if (args && *args) n = atoi(args);
    if (n < 8 || n > MOD_MSG_MAX) { REPLY("error: modmsg [bytes]: 8 to %d\n", MOD_MSG_MAX); return; }
    uint32_t now = game_time();
    seq++;
    memcpy(b, &seq, 4);
    memcpy(b + 4, &now, 4);
    for (int i = 8; i < n; i++) b[i] = (uint8_t)(seq * 31 + (unsigned)i);
    if (!mod_msg_send(MOD_MSG_TEST, b, n)) { REPLY("error: not sent (no game, or the message not registered)\n"); return; }
    REPLY("sent #%u, %d bytes at %u ms\n", seq, n, now);
}
// cast P power x y (test): P's prophet nearest x, y (spawn one first) casts a power there, its power topped up -
// quake, fire, volcano, plague, hurricane, malaria (holy.c hl_cast: the power's own check, then the cast's goal)
internal void cmd_cast(char *out, const char *args) {
    static const char *const nm[6] = { "quake", "fire", "volcano", "plague", "hurricane", "malaria" };
    char w[16] = "";
    int p = 0, x = 0, y = 0, k = -1;
    if (sscanf(args, "%d %15s %d %d", &p, w, &x, &y) < 4) { REPLY("error: usage: cast P quake|fire|volcano|plague|hurricane|malaria x y\n"); return; }
    for (int i = 0; i < 6; i++) if (!strcmp(w, nm[i])) k = i;
    ee_player *pl = player_at(p);
    if (!pl || k < 0) { REPLY("error: no player %d or power '%s'\n", p, w); return; }
    ee_unit *best = NULL;
    float bd = 1e30f;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        if (unit_get_owner(it.u) != pl || unit_type_get_id(it.td) != UT(PROPHET) || !unit_alive(it.u)) continue;
        float dx = unit_get_x(it.u) - (float)x, dy = unit_get_y(it.u) - (float)y, d = dx * dx + dy * dy;
        if (d < bd) bd = d, best = it.u;
    }
    if (!best) { REPLY("error: P%d has no prophet (spawn one)\n", p); return; }
    unit_set_power(best, 1000);
    int ok = hl_cast(pl, best, iv2(x, y), k);
    REPLY("%s: P%d's prophet at %d,%d %s %s at %d,%d\n", ok ? "ok" : "error", p, unit_get_tile(best).x, unit_get_tile(best).y,
          ok ? "casts" : "refused (the power's check or the goal)", nm[k], x, y);
}

internal void cmd_spawn(char *out, const char *args) {
    int p, type, x, y, n = 1, off = 0;
    if (sscanf(args, "%d %d %d %d %d", &p, &type, &x, &y, &n) < 4 || p < 0 || p > PLAYERS_MAX || type < 0 || !type_data(type) || n < 1 || n > 100) {
        REPLY("error: usage: spawn <player> <type> <x> <y> [count]\n");
        return;
    }
    void *srv = game_server();
    if (!type_data(type) || !srv) { REPLY("error: no type %d or no game\n", type); return; }
    {   // off the map the game crashes (150,140 on a 128-tile map)
        ee_map *map = game_map(); ee_grid *grid = map ? map_get_grid(map) : NULL;
        int w = grid ? grid_get_cell_size(grid) * grid_get_nx(grid) : 0, h = grid ? grid_get_cell_size(grid) * grid_get_ny(grid) : 0;
        if (x < 1 || y < 1 || x >= w - 2 || y >= h - 2) { REPLY("error: %d,%d is off the map (%d x %d)\n", x, y, w, h); return; }
    }
    int side = 1;
    while (side * side < n) side++;
    for (int i = 0; i < n; i++) {
        float xy[2] = { (float)(x + (i % side) * 2) + 0.5f, (float)(y + (i / side) * 2) + 0.5f };
        if (!spawn_type_on_map(game_map(), type_data(type), xy)) { off++; continue; }
        void *msg = new_unit_msg_alloc();
        if (!msg) { REPLY("error: out of memory\n"); return; }
        new_unit_msg_init(msg, &type, xy, (char)p);
        server_send_all(srv, msg);
    }
    if (off == n) { REPLY("error: %d,%d is off the map's diamond, or a part of its ground\n", x, y); return; }
    REPLY("ok: %d x type %d (%s) for P%d at %d,%d queued%s\n", n - off, type, unit_ident(type), p, x, y,
          off ? " (the rest off the map's diamond)" : "");
}

// airraid P ax ay tx ty T W: P's air force raids as a player masses it (the player, 2026-11-11: "a proper bombing run is 2
// full airports with 15 bombers each ... single airplanes are useless, players mass them and do multiple runs, i usually
// keep the airport targets until i lost half the planes and are meeting resistance, enemy anti air and airfields are the
// first target, than economy"). Called every 20 s (a script's every): the wave is W of type T. While at least half of it
// lives, a run goes once two thirds of those alive are ready (no goal: landed and rearmed, in their airport or by it):
// each ready one gets a target within AIRRAID_R of tx, ty - the enemy's anti-air first (AA buildings and units), then its
// airports, then its citizens, then its other buildings, then anything - massed: each target as many as its hit points
// need (hp / the type's attack, one more), the nearest the attacker's airports (ax, ay) first in each kind; by the game's
// air order (airstrike.c as_order: a plane in its airport takes it). Fewer than half: home at least AIRRAID_REST and
// until three quarters of W are back. New ones come only as fast as the attacker could train them (the player,
// 2026-11-12: "building up bombers take time, they should only reinforced as fast as they can be repaired and
// retrained ... if our ai manages to shot down half the bombers that should matter"): one every S seconds (its
// airports' rate: the type's build time / their number), spawned at ax, ay up to W; the damaged repair in their
// airports by the game's own rules. S 0: the wave filled up at once after the rest (as before). "# airraid:" lines.
// THE WEAKEST SPOT (tx ty -1 -1; the player 2026-12-14: "a tactic that punishes weak anti air will never test well
// against" an AI): before each run the raid picks where to go as a player looks over the enemy's land - of the 8-tile
// cells within AIRRAID_REACH of ax, ay with any of the enemy's citizens and buildings, the one with the most worth
// (their base prices) for the anti-air covering it (worth / (1 + 2 x the AA guns and units whose reach + 2 covers its
// middle)), and goes at what stands within AIRRAID_SPOT_R of it - the few guns there first, as above.
#define AIRRAID_R 25
#define AIRRAID_REST 240000u
#define AIRRAID_REACH 70
#define AIRRAID_SPOT_R 10
#define AIRRAID_CELLS 96
internal int airraid_spot(ee_player *pl, int ax, int ay, int *tx, int *ty, float *worth, int *naa) {
    static float val[AIRRAID_CELLS][AIRRAID_CELLS];
    static uint8_t aa[AIRRAID_CELLS][AIRRAID_CELLS];
    memset(val, 0, sizeof val); memset(aa, 0, sizeof aa);
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        if (!o || o == pl || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(u) || !unit_on_map(u)) continue;
        ivec2 up = unit_get_tile(u);
        int fam = unit_type_get_family(it.td), ty2 = unit_type_get_id(it.td);
        if (fam == KIND_AA_BUILDING || fam == KIND_LAND_AA) {
            float r = unit_range(u) + 2.0f;
            for (int cx = (int)((up.x - r) / 8); cx <= (int)((up.x + r) / 8); cx++)
                for (int cy = (int)((up.y - r) / 8); cy <= (int)((up.y + r) / 8); cy++) {
                    if (cx < 0 || cy < 0 || cx >= AIRRAID_CELLS || cy >= AIRRAID_CELLS) continue;
                    float dx = (float)(cx * 8 + 4 - up.x), dy = (float)(cy * 8 + 4 - up.y);
                    if (dx * dx + dy * dy <= r * r && aa[cx][cy] < 255) aa[cx][cy]++;
                }
            continue;
        }
        if (!is_citizen_type(ty2) && !class_is_building(unit_type_get_class_id(it.td))) continue;
        int cx = up.x / 8, cy = up.y / 8;
        if (cx >= 0 && cy >= 0 && cx < AIRRAID_CELLS && cy < AIRRAID_CELLS) val[cx][cy] += (float)cv_value(o, ty2);
    }
    float best = 0;
    for (int cx = 0; cx < AIRRAID_CELLS; cx++)
        for (int cy = 0; cy < AIRRAID_CELLS; cy++) {
            if (val[cx][cy] <= 0 || ivec2_dist2(iv2(cx * 8 + 4, cy * 8 + 4), iv2(ax, ay)) > AIRRAID_REACH * AIRRAID_REACH) continue;
            float s = val[cx][cy] / (1.0f + 2.0f * (float)aa[cx][cy]);
            if (s > best) { best = s; *tx = cx * 8 + 4; *ty = cy * 8 + 4; *worth = val[cx][cy]; *naa = aa[cx][cy]; }
        }
    return best > 0;
}
internal struct { int phase; uint32_t t, made_t; unsigned runs, sent, refills, filled; } g_raid[PLAYER_SLOTS];
internal void cmd_airraid(char *out, const char *args) {
    int p, ax, ay, tx, ty, tt, w, every = 0;
    if (sscanf(args, "%d %d %d %d %d %d %d %d", &p, &ax, &ay, &tx, &ty, &tt, &w, &every) < 7 || p <= 0 || p > PLAYERS_MAX || w < 1 || every < 0 || !type_data(tt)) {
        REPLY("error: usage: airraid P ax ay tx ty T W [S] (tx ty -1 -1: the weakest spot)\n"); return;
    }
    ee_player *pl = player_at(p);
    ee_civ_mgr *cm = pl ? player_get_civ_mgr(pl) : NULL;
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    if (!um) { REPLY("error: P%d is no AI player\n", p); return; }
    uint32_t now = game_time();
    __typeof__(g_raid[0]) *r = &g_raid[p];
    if (now < r->t) memset(r, 0, sizeof *r);
    static ee_unit *pl_u[256];
    int alive = 0, ready = 0;
    uint8_t *q = type_list(um, tt);
    for (unsigned j = 0, f = q ? deque_front(q) : 0, c = q ? deque_count(q) : 0; j < c && alive < 256; j++) {
        ee_unit *u = deque_at(q, f + j);
        if (!u || !unit_alive(u) || unit_get_owner(u) != pl) continue;
        alive++;
        if (!unit_get_goal(u)) pl_u[ready++] = u;
    }
    if (every) {   // its production: one each S seconds while fewer than W
        if (!r->made_t || alive >= w) r->made_t = now ? now : 1;
        int n = (int)((now - r->made_t) / (every * 1000u));
        if (n > w - alive) n = w - alive;
        if (n > 0) {
            char a[96];
            static char o2[256];
            snprintf(a, sizeof a, "%d %d %d %d %d", p, tt, ax, ay, n);
            cmd_spawn(o2, a);
            r->made_t += (uint32_t)n * (uint32_t)every * 1000u;
            r->filled += (unsigned)n; alive += n;
        }
    }
    if (r->phase == 1 && every) {   // home: the rest's time and three quarters of the wave back
        if (now - r->t < AIRRAID_REST || alive * 4 < w * 3) { REPLY("ok: P%d's raid rests (%d of %d alive)\n", p, alive, w); return; }
        r->phase = 0; r->refills++;
        if (g_log) fprintf(g_log, "# airraid: P%d at %.1f min: the wave out again - %d of %d (%u made so far)\n", p, now / 60000.0, alive, w, r->filled);
        REPLY("ok: P%d's wave out again with %d\n", p, alive); return;
    }
    if (r->phase == 1) {   // home: the rest's time, then the wave filled up again
        if (now - r->t < AIRRAID_REST) { REPLY("ok: P%d's raid rests (%d of %d alive)\n", p, alive, w); return; }
        char a[96];
        static char o2[256];
        int n = w - alive;
        if (n > 100) n = 100;
        if (n > 0) { snprintf(a, sizeof a, "%d %d %d %d %d", p, tt, ax, ay, n); cmd_spawn(o2, a); }
        r->phase = 0; r->refills++; r->filled += (unsigned)(n > 0 ? n : 0);
        if (g_log) fprintf(g_log, "# airraid: P%d at %.1f min: the wave filled up again - %d more of type %d (%d alive of %d)\n", p, now / 60000.0, n, tt, alive, w);
        REPLY("ok: P%d's wave filled with %d\n", p, n); return;
    }
    if (alive * 2 < w) {
        r->phase = 1; r->t = now ? now : 1;
        if (g_log) fprintf(g_log, "# airraid: P%d at %.1f min: half the wave lost (%d of %d alive) - home %.0f min\n", p, now / 60000.0, alive, w, AIRRAID_REST / 60000.0);
        REPLY("ok: P%d's raid goes home\n", p); return;
    }
    if (!ready || ready * 3 < alive * 2) { REPLY("ok: P%d waits - %d of %d ready\n", p, ready, alive); return; }
    int rad = AIRRAID_R;
    if (tx < 0) {   // THE WEAKEST SPOT
        float worth = 0; int naa = 0;
        if (!airraid_spot(pl, ax, ay, &tx, &ty, &worth, &naa)) { REPLY("ok: P%d finds nothing of the enemy's within reach\n", p); return; }
        rad = AIRRAID_SPOT_R;
        if (g_log) fprintf(g_log, "# airraid: P%d at %.1f min: the weakest spot %d,%d - worth %.0f, anti-air %d\n", p, now / 60000.0, tx, ty, worth, naa);
    }
    // the targets by kind, the nearest the attacker's airports first
    struct tg { ee_unit *u; int kind, need; long d; };
    static struct tg t[512];
    int nt = 0, at = unit_type_get_attack(type_data(tt));
    if (at < 1) at = 1;
    for (struct grid_it it = grid_it_box(tx, ty, rad, 1); grid_it_next(&it) && nt < 512; ) {
        ee_unit *u = it.u;
        ee_player *o = unit_get_owner(u);
        if (!o || o == pl || player_get_index(o) <= 0 || !is_enemy(pl, o) || !unit_alive(u)) continue;
        ivec2 up = unit_get_tile(u);
        if (ivec2_dist2(up, iv2(tx, ty)) > rad * rad) continue;
        int fam = unit_type_get_family(it.td), cls = unit_type_get_class_id(it.td), ty2 = unit_type_get_id(it.td);
        int kind = fam == KIND_AA_BUILDING || fam == KIND_LAND_AA ? 0 : ty2 == UT(B_AIRPORT) ? 1 : is_citizen_type(ty2) ? 2 :
                   class_is_building(cls) ? 3 : 4;
        t[nt].u = u; t[nt].kind = kind; t[nt].need = unit_get_hp(u) / at + 1; t[nt].d = ivec2_dist2(up, iv2(ax, ay)); nt++;
    }
    for (int i = 1; i < nt; i++) {   // by kind, then the nearest
        struct tg x = t[i]; int j = i;
        while (j > 0 && (t[j - 1].kind > x.kind || (t[j - 1].kind == x.kind && t[j - 1].d > x.d))) { t[j] = t[j - 1]; j--; }
        t[j] = x;
    }
    int sent = 0, k = 0, on = 0, kinds[5] = { 0 };
    for (int i = 0; i < ready && k < nt; i++) {
        ee_goal *g = goal_attack(pl_u[i], t[k].u);
        if (as_order(pl_u[i], g)) { sent++; kinds[t[k].kind]++; }
        if (++on >= t[k].need) { k++; on = 0; }
    }
    r->runs++; r->sent += (unsigned)sent;
    if (g_log) fprintf(g_log, "# airraid: P%d at %.1f min: a run of %d (%d alive of %d, %d targets): at anti-air %d, airports %d, citizens %d, buildings %d, other %d\n",
                       p, now / 60000.0, sent, alive, w, nt, kinds[0], kinds[1], kinds[2], kinds[3], kinds[4]);
    REPLY("ok: P%d's run of %d at %d targets\n", p, sent, nt);
}
// spawnline <player> <type> <x0> <y0> <x1> <y1> [step]: one unit every <step> tiles (default 1) along the line,
// e.g. a wall. Same spawner as spawn.
internal void cmd_spawnline(char *out, const char *args) {
    int p, type, x0, y0, x1, y1, step = 1;
    if (sscanf(args, "%d %d %d %d %d %d %d", &p, &type, &x0, &y0, &x1, &y1, &step) < 6 || p < 0 || p > PLAYERS_MAX || type < 0 ||
        !type_data(type) || step < 1) {
        REPLY("error: usage: spawnline <player> <type> <x0> <y0> <x1> <y1> [step]\n");
        return;
    }
    void *srv = game_server();
    if (!type_data(type) || !srv) { REPLY("error: no type %d or no game\n", type); return; }
    ee_map *map = game_map();
    int dx = x1 - x0, dy = y1 - y0, len = abs(dx) > abs(dy) ? abs(dx) : abs(dy), n = 0;
    for (int i = 0; i <= len; i += step) {
        float xy[2] = { (float)x0 + (len ? (float)(dx * i) / (float)len : 0) + 0.5f,
                        (float)y0 + (len ? (float)(dy * i) / (float)len : 0) + 0.5f };
        if (!map || !spawn_type_on_map(map, type_data(type), xy)) continue;
        void *msg = new_unit_msg_alloc();
        if (!msg) break;
        new_unit_msg_init(msg, &type, xy, (char)p);
        server_send_all(srv, msg);
        n++;
    }
    REPLY("ok: %d x type %d (%s) for P%d from %d,%d to %d,%d queued\n", n, type, unit_ident(type), p, x0, y0, x1, y1);
}

// bqueue P: the build manager's per-epoch queues (bq_entry); $ = can be built now (0x555710, the build manager's
// check: available in this epoch, affordable, a builder)
internal void cmd_bqueue(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    void *cm = pl ? player_get_civ_mgr(pl) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    if (!bm) { REPLY("error: no AI player %d\n", p); return; }
    for (int e = 0; e < 14 && e < epoch_lists(); e++) {   // entries read by the layer's typed reader (game/world.c)
        uint8_t *dq = build_mgr_queue_at(bm, e);
        int ent[3];
        if (!build_queue_entry(dq, 0, ent)) continue;
        REPLY("epoch %d:", e);
        for (unsigned i = 0; i < 60 && build_queue_entry(dq, i, ent); i++)
            REPLY(" %d%s", ent[0], can_build(pl, ent[0]) ? "$" : "");
        REPLY("\n");
    }
}

// bqadd P T x y: AI player P's build manager gets a building of type T at x, y in its queue of the current epoch, as
// the mod's defence queues its towers - placed by the manager (EECPBuildManager.place: the game's own placing call)
internal void cmd_bqadd(char *out, const char *args) {
    int p, t, x, y;
    if (sscanf(args, "%d %d %d %d", &p, &t, &x, &y) < 4) { REPLY("error: usage: bqadd P T x y\n"); return; }
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    void *cm = pl ? player_get_civ_mgr(pl) : NULL;
    ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int e = pl ? current_epoch(pl) : -1;
    if (!bm || e < 0 || t < 0 || !type_data(t)) { REPLY("error: no AI player %d or type %d\n", p, t); return; }
    int entry[3] = { t, x, y };
    build_mgr_queue_add(bm, e, entry);
    REPLY("ok: P%d type %d at %d,%d queued (epoch %d)\n", p, t, x, y, e);
}

// canbuild P: every type the game lets player P build or train now (0x555710: available in this epoch, affordable,
// a builder) - which types of a family or class the data really offers (the Missile Base, campaign units)
internal void cmd_canbuild(char *out, const char *args) {
    int p = atoi(args);
    ee_player *pl = (p >= 0 && p < PLAYER_SLOTS) ? g_players[p] : NULL;
    if (!pl) { REPLY("error: no player %d\n", p); return; }
    REPLY("P%d can build:", p);
    for (int t = 0; t < G_TYPES_N && strlen(out) < 15000; t++)
        if (type_data(t) && can_build(pl, t))
            REPLY(" %d %s,", t, unit_ident(t));
    REPLY("\n");
}

// count P: all units and buildings of player P by type (type: count)
internal void cmd_count(char *out, const char *args) {
    int p = atoi(args);
    static int n[G_TYPES_N];   // every slot of the build's types table (AoC 0x367)
    memset(n, 0, sizeof n);
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) { REPLY("error: no map\n"); return; }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        ee_player *owner = unit_get_owner(u);
        if (!td || !owner || player_get_index(owner) != p) continue;
        int t = unit_type_get_id(td);
        if (t >= 0 && t < G_TYPES_N) n[t]++;
    }
    REPLY("P%d:", p);
    for (int t = 0; t < G_TYPES_N; t++) if (n[t]) REPLY(" %d:%d", t, n[t]);
    REPLY("\n");
}

// gridcheck: how the unit grid holds the units - per family: units, those in more than one cell (and the most cells),
// those not in the cell of their own position (a loop visiting each unit only there would miss them)
internal void cmd_gridcheck(char *out, const char *args) {
    (void)args;
    enum { HN = 16384 };
    static struct { ee_unit *u; int cells, own, fam; } h[HN];
    memset(h, 0, sizeof h);
    if (!game_map()) { REPLY("error: no map\n"); return; }
    int full = 0;
    for (struct grid_it it = grid_it_all(0); grid_it_next(&it); ) {
        unsigned k = ((uintptr_t)it.u >> 4) % HN, n = 0;
        while (h[k].u && h[k].u != it.u && n++ < HN) k = (k + 1) % HN;
        if (n >= HN) { full = 1; break; }
        if (!h[k].u) { h[k].u = it.u; h[k].fam = unit_type_get_class_id(it.td); }
        h[k].cells++;
        if (unit_get_x(it.u) / it.cs == it.cx && unit_get_y(it.u) / it.cs == it.cy) h[k].own = 1;
    }
    static int nu[64], nm[64], mx[64], no[64];
    memset(nu, 0, sizeof nu); memset(nm, 0, sizeof nm); memset(mx, 0, sizeof mx); memset(no, 0, sizeof no);
    for (int k = 0; k < HN; k++) {
        if (!h[k].u) continue;
        int f = h[k].fam & 63;
        nu[f]++;
        if (h[k].cells > 1) nm[f]++;
        if (h[k].cells > mx[f]) mx[f] = h[k].cells;
        if (!h[k].own) no[f]++;
    }
    REPLY("gridcheck%s (family: units, in 2+ cells, most cells, not in own cell):", full ? " (table full)" : "");
    for (int f = 0; f < 64; f++) if (nu[f]) REPLY(" f%d:%d/%d/%d/%d", f, nu[f], nm[f], mx[f], no[f]);
    REPLY("\n");
}

// objs P T: every unit of type T of player P - tile, hit points / the type's, goal (tests: are buildings finished?)
internal void cmd_objs(char *out, const char *args) {
    int p = 0, t = -1;
    sscanf(args, "%d %d", &p, &t);
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) { REPLY("error: no map\n"); return; }
    REPLY("P%d type %d:", p, t);
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        ee_player *owner = unit_get_owner(u);
        if (!td || !owner || player_get_index(owner) != p || (t >= 0 && unit_type_get_id(td) != t) || strlen(out) > 15000) continue;
        if (t < 0) REPLY(" T%d", unit_type_get_id(td));   // all types: each with its type
        REPLY(" [%d,%d hp %d/%d %s", unit_get_x(u), unit_get_y(u), unit_get_hp(u),
              unit_type_get_hp(td), rtti_name(unit_get_goal(u)));
        int fam = unit_type_get_class_id(td);
        if (class_is_structure(fam)) {   // a building's production: the tech it makes, its queue
            int cur = unit_get_producing(u), *qb = unit_get_queue_begin(u), *qe = unit_get_queue_end(u);
            int nq = qb && qe > qb && qe - qb < 4096 ? (int)(qe - qb) : 0;
            if ((cur > 0 && cur != 100000) || nq) REPLY(" making %d, queue %d (first %d)", cur, nq, nq ? qb[0] : -1);
        }
        REPLY("]");
    }
    REPLY("\n");
}

// found P T x y: lay out a building of type T for player P at x, y, unfinished (1 hp) - as the build manager does
// (0x62EF8A cdecl(player, type, x, y), which also pays its cost, except for fields). Tests: an enemy tower going up.
internal void cmd_found(char *out, const char *args) {
    int p, t, x, y;
    if (sscanf(args, "%d %d %d %d", &p, &t, &x, &y) < 4) { REPLY("error: usage: found P T x y\n"); return; }
    ee_player *pl = player_at(p);   // diplo.c: any player, human or AI
    if (!pl || t < 0 || !type_data(t)) { REPLY("error: no player %d or type %d\n", p, t); return; }
    ee_map *map = game_map();   // off the map the foundation's placement (0x62EF8A) crashed
    int n = map ? (int)map_get_size(map) : 0;
    if (x < 0 || y < 0 || x >= n || y >= n) { REPLY("error: %d,%d is off the map (%d tiles)\n", x, y, n); return; }
    if (unit_type_get_class_id(type_data(t)) == CLS_BUILDING && !area_id(iv2(x, y), 2)) { REPLY("error: %d,%d is not land\n", x, y); return; }
    int ok = can_place(pl, t, iv2(x, y));   // the placement test the player's click passes first (defence.c) - placed anyway
    ee_unit *u = place_foundation(pl, t, x, y);
    if (u && g_foundation_laid) g_foundation_laid(u, t);   // as the mod's AI lays one (game/world.c lay_foundation)
    REPLY("ok: type %d for P%d at %d,%d: %p%s\n", t, p, x, y, u, ok ? "" : " (a spot the player couldn't place it on)");
}

// wall P T x0 y0 x1 y1: AI player P's wall manager lays a wall of type T from x0, y0 to x1, y1 and sends its citizens
// near the start to build it - as the AI's own walls are ordered (defence.c). Tests: the wall's layout on the ground
// (engine/walls.c)
internal void cmd_wall(char *out, const char *args) {
    int p, t, a[2], b[2];
    if (sscanf(args, "%d %d %d %d %d %d", &p, &t, &a[0], &a[1], &b[0], &b[1]) < 6) { REPLY("error: usage: wall P T x0 y0 x1 y1\n"); return; }
    ee_player *pl = player_at(p);
    void *cm = pl ? player_get_civ_mgr(pl) : NULL, *wm = cm ? civ_mgr_get_wall_mgr(cm) : NULL;
    if (!wm || t < 0 || !type_data(t)) { REPLY("error: no AI player %d or type %d\n", p, t); return; }
    build_wall(wm, a, b, t);
    REPLY("ok: P%d wall %d from %d,%d to %d,%d ordered\n", p, t, a[0], a[1], b[0], b[1]);
}

// wallfit x0 y0 x1 y1: the walls in the box fitted onto the ground again, as a wall or a tower placed beside them has
// it (engine/walls.c wj_area). Tests: a fit again leaves a piece as it was
internal void cmd_wallfit(char *out, const char *args) {
    int x0, y0, x1, y1;
    if (sscanf(args, "%d %d %d %d", &x0, &y0, &x1, &y1) < 4) { REPLY("error: usage: wallfit x0 y0 x1 y1\n"); return; }
    if (!game_map()) { REPLY("error: no map\n"); return; }
    wj_area(x0, y0, x1, y1, "the pipe's wallfit");
    REPLY("ok: the walls from %d,%d to %d,%d fitted again\n", x0, y0, x1, y1);
}

// wallghost P T x0 y0 x1 y1: the placement preview of player P's wall of type T dragged from x0, y0 to x1, y1, as the
// interface's mouse moves make it (the game's wall_preview, a tile a step along the line); the ghosts it made printed
internal void cmd_wallghost(char *out, const char *args) {
    int p, t, x0, y0, x1, y1, tech = 0;
    if (sscanf(args, "%d %d %d %d %d %d", &p, &t, &x0, &y0, &x1, &y1) < 6) { REPLY("error: usage: wallghost P T x0 y0 x1 y1\n"); return; }
    ee_player *pl = player_at(p);
    ee_tech_tree *tt = pl ? player_get_tech_tree(pl) : NULL;
    ee_map *map = game_map();
    if (!tt || !map) { REPLY("error: no player %d or no map\n", p); return; }
    int size = (int)map_get_size(map);   // the layout reads every tile, and the square's corners have none: the mouse never gets there
    if (x0 < 0 || y0 < 0 || x1 < 0 || y1 < 0 || x0 >= size || y0 >= size || x1 >= size || y1 >= size || !map_tile_at(x0, y0) || !map_tile_at(x1, y1)) {
        REPLY("error: an end off the map (%d tiles)\n", size);
        return;
    }
    for (int id = 1; id < G_TECH_IDS && !tech; id++) {
        ee_tech *e = tech_tree_lookup(tt, id);
        ee_tech_data *d = e ? tech_get_data(e) : NULL;
        if (d && tech_data_get_unit_type(d) == t) tech = id;
    }
    if (!tech) { REPLY("error: no tech builds type %d\n", t); return; }
    int dx = x1 - x0, dy = y1 - y0, n = (abs(dx) > abs(dy) ? abs(dx) : abs(dy)) + 1;
    int *xy = game_new((uintptr_t)n * 8);
    for (int i = 0; i < n; i++) {
        float f = n > 1 ? (float)i / (float)(n - 1) : 0;
        xy[i * 2] = (int)floorf((float)x0 + 0.5f + f * (float)dx);
        xy[i * 2 + 1] = (int)floorf((float)y0 + 0.5f + f * (float)dy);
    }
    void *v[4] = { NULL, xy, xy + n * 2, xy + n * 2 };   // the runtime library's vector: begin, end, its capacity's end
    wall_preview((ee_tile_vec *)v, (uint32_t)tech, p);
    vector_free(v);
    void *gv = ghost_units();
    REPLY("ok: tech %d, %u ghosts\n", tech, vector_size(gv));
    for (uint32_t i = 0; i < vector_size(gv) && i < 64; i++) {
        ee_ghost_unit *g = *(ee_ghost_unit **)type_stats_game(gv, (int)i);
        REPLY("%d,%d anim %d can %d m %.3f %.3f %.3f | %.3f %.3f %.3f | up %.3f z %.3f\n", ghost_unit_get_tile_x(g), ghost_unit_get_tile_y(g), ghost_unit_get_anim(g), ghost_unit_get_can_place(g),
              ghost_unit_get_transform(g, 0), ghost_unit_get_transform(g, 1), ghost_unit_get_transform(g, 3), ghost_unit_get_transform(g, 4), ghost_unit_get_transform(g, 5), ghost_unit_get_transform(g, 7), ghost_unit_get_transform(g, 10), ghost_unit_get_transform(g, 11));
    }
}

// wallplace P T x0 y0 x1 y1 [editor]: player P's wall of type T laid from x0, y0 to x1, y1 by the game's own placing,
// finished and free (the tiles the player's wall takes: tests hold the preview against them); editor 1: with the
// placement test's flag the scenario editor's EESEAPlaceWall gives it
internal void cmd_wallplace(char *out, const char *args) {
    int p, t, x0, y0, x1, y1, editor = 0;
    if (sscanf(args, "%d %d %d %d %d %d %d", &p, &t, &x0, &y0, &x1, &y1, &editor) < 6) { REPLY("error: usage: wallplace P T x0 y0 x1 y1 [editor]\n"); return; }
    ee_player *pl = player_at(p);
    ee_map *map = game_map();
    if (!pl || t < 0 || !type_data(t) || !map) { REPLY("error: no player %d, type %d or map\n", p, t); return; }
    // both ends on the map: the map is a diamond in its square, the tiles off it none (map.tiles NULL), and the
    // layout (wall_layout 0x636CDC) reads each tile of the line as there - walls.scn 25,24 .. 35,44 crashed the game
    // at 0x636E30 (2026-11-28). The diamond is convex, so a line between two tiles on it stays on it, as a player's
    // drag between two clicks on the ground does
    uint32_t n = map_get_size(map);
    ee_tile **tiles = map_tile_table();
    int ends[2][2] = { { x0, y0 }, { x1, y1 } };
    for (int i = 0; i < 2; i++)
        if ((unsigned)ends[i][0] >= n || (unsigned)ends[i][1] >= n || !tiles || !tiles[(uint32_t)ends[i][1] * n + (uint32_t)ends[i][0]]) {
            REPLY("error: %d,%d is off the map (no tile there)\n", ends[i][0], ends[i][1]);
            return;
        }
    void *unused[4] = { NULL };
    wall_place((float)x0 + 0.5f, (float)y0 + 0.5f, (float)x1 + 0.5f, (float)y1 + 0.5f, type_data(t), pl, 0, editor, (ee_tile_vec *)unused);
    REPLY("ok: P%d wall %d laid from %d,%d to %d,%d\n", p, t, x0, y0, x1, y1);
}

// gate P T x y dir: player P's gate of type T laid over the five finished wall pieces centred on x, y along dir (1 x,
// 2 y, 3 x+1,y-1, 4 x+1,y+1) - as the gate button and the AI lay one (build_gate), only where gate_fits says it can
internal void cmd_gate(char *out, const char *args) {
    int p, t, tile[2], dir;
    if (sscanf(args, "%d %d %d %d %d", &p, &t, &tile[0], &tile[1], &dir) < 5) { REPLY("error: usage: gate P T x y dir\n"); return; }
    ee_player *pl = player_at(p);
    if (!pl || t < 0 || !type_data(t)) { REPLY("error: no player %d or type %d\n", p, t); return; }
    if (!gate_fits(pl, tile[0], tile[1], dir)) { REPLY("error: no five finished wall pieces of P%d at %d,%d along %d\n", p, tile[0], tile[1], dir); return; }
    build_gate(tile, p, unit_type_get_tech(type_data(t)), dir);
    REPLY("ok: P%d gate %d at %d,%d along %d\n", p, t, tile[0], tile[1], dir);
}

// build P bx by x y r [place]: player P's citizens within r tiles of x, y build (or repair) P's building at bx, by - the
// game's order (EEUGBuildRepair: new 0x5C, 0x60BAD0(goal, player, building, 1)). Tests: enemy builders at a tower.
// place: as the player's placing does instead (unit_build_next: no goal, the building first in the citizen's build list)
internal void cmd_build(char *out, const char *args) {
    int p, bx, by, x, y, r, n = 0;
    char kind[8] = "";
    if (sscanf(args, "%d %d %d %d %d %d %7s", &p, &bx, &by, &x, &y, &r, kind) < 6) { REPLY("error: usage: build P bx by x y r [place]\n"); return; }
    ee_player *pl = player_at(p);
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!pl || !grid) { REPLY("error: no player %d or map\n", p); return; }
    ee_unit *bld = NULL;
    ee_unit *civ[32];
    int nc = 0;
    for (struct grid_it it = grid_it_box(bx, by, 4, 1); grid_it_next(&it); ) {   // the building (a foundation: 0 hit points), within a tile
        int ux = unit_get_x(it.u), uy = unit_get_y(it.u), cls = unit_type_get_class_id(it.td);
        if (unit_get_owner(it.u) == pl && abs(ux - bx) <= 1 && abs(uy - by) <= 1 && (class_is_building(cls))) bld = it.u;
    }
    for (struct grid_it it = grid_it_box(x, y, r + 1, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (unit_get_owner(u) != pl || !unit_alive(u)) continue;
        int t = unit_type_get_id(td), ux = unit_get_x(u), uy = unit_get_y(u);
        if (is_citizen_type(t) && abs(ux - x) <= r && abs(uy - y) <= r && nc < 32) {
            int dup = 0;
            for (int k = 0; k < nc; k++) dup |= civ[k] == u;
            if (!dup) civ[nc++] = u;
        }
    }
    if (!bld) { REPLY("error: no building of P%d at %d,%d\n", p, bx, by); return; }
    for (int k = 0; k < nc; k++) {
        if (!strcmp(kind, "place")) { unit_build_next(civ[k], bld); n++; continue; }
        void *mem = goal_build_alloc();
        ee_goal *g = mem ? build_goal_init(mem, pl, bld, 1) : NULL;
        n += unit_goal(civ[k], g, 0, 0x1F51);
    }
    REPLY("ok: %d citizens of P%d build at %d,%d\n", n, p, bx, by);
}

// sitecheck bx by: the build site of the building at bx, by as the citizen script sees it (the player: citizens walk to a
// foundation and stand there) - each unit on or by its ground with the game's say whether it is in the way
// (unit_site_blocker: 2 is), and each citizen with a build order for it its BuildSiteValid (build_goal_site_valid; false
// turns a human player's order into a move there)
internal void cmd_sitecheck(char *out, const char *args) {
    int bx, by;
    if (sscanf(args, "%d %d", &bx, &by) < 2) { REPLY("error: usage: sitecheck bx by\n"); return; }
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) { REPLY("error: no map\n"); return; }
    ee_unit *bld = NULL;
    for (struct grid_it it = grid_it_box(bx, by, 4, 1); grid_it_next(&it); ) {
        int cls = unit_type_get_class_id(it.td);
        if (abs(unit_get_x(it.u) - bx) <= 1 && abs(unit_get_y(it.u) - by) <= 1 && (class_is_building(cls))) bld = it.u;
    }
    if (!bld) { REPLY("error: no building at %d,%d\n", bx, by); return; }
    ee_player *pl = unit_get_owner(bld);
    int type = unit_type_id(bld), sz = unit_type_get_size(unit_get_type_data(bld));
    REPLY("site %p type %d hp %d size %d (build_retry: %u citizens sent again, %u given up)\n", bld, type, unit_get_hp(bld), sz, g_br_retried, g_br_gave_up);
    for (struct grid_it it = grid_it_box(bx, by, sz + 3, 1); grid_it_next(&it); ) {
        if (it.u == bld) continue;
        vec3 q = unit_get_pos(it.u);
        ee_goal *g = unit_get_goal(it.u);
        int mine = g && goal_is_build(g) && goal_get_building(g) == bld;
        ee_player *owner = unit_get_owner(it.u);
        REPLY("  %p type %d P%d at %.2f,%.2f blocker %d", it.u, unit_type_get_id(it.td), owner ? player_get_index(owner) : -1, q.x, q.y,
              unit_site_blocker(it.u, pl, type, 0));
        if (mine) REPLY(" build order, site valid %d", build_goal_site_valid((ee_build_goal *)g));
        REPLY(" state %u\n", unit_ai_state_id(it.u));
    }
}

// watchtype P T [off]: hardware write-watch on the first unit of type T of player P, at offset off (default 0x2C,
// the type data: who changes a unit's type). Tests.
internal void watch_set(uintptr_t addr, int len);
internal void cmd_watchtype(char *out, const char *args) {
    int p = 0, t = 0;
    unsigned off = 0x2C;
    sscanf(args, "%d %d %x", &p, &t, &off);
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) { REPLY("error: no map\n"); return; }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        ee_player *owner = unit_get_owner(u);
        if (!td || !owner || player_get_index(owner) != p || unit_type_get_id(td) != t) continue;
        watch_set((unsigned)(uintptr_t)FIELD_AT(u, off), 4);
        REPLY("ok: watching unit %p +%x (type %d of P%d at %d,%d)\n", u, off, t, p, unit_get_x(u), unit_get_y(u));
        return;
    }
    REPLY("error: no unit of type %d for P%d\n", t, p);
}

// hurt P T x y r dmg: damage every object of type T of player P within r tiles of x, y the way an attack does
// (unit_damage, as the game's 0x61E0B2); attacker = the object itself, or by A a unit of player A's (its kill then)
// (tests: destroy farm fields, buildings)
internal void cmd_hurt(char *out, const char *args) {
    int p, t, x, y, r, dmg, by = 0, n = 0;
    if (sscanf(args, "%d %d %d %d %d %d by %d", &p, &t, &x, &y, &r, &dmg, &by) < 6 || dmg < 0) { REPLY("error: usage: hurt P T x y r dmg [by A] (P -1: any owner or none; dmg 0: removed)\n"); return; }
    ee_unit *hitter = NULL;
    ee_player *pa = by > 0 ? player_at(by) : NULL;
    if (pa) FOR_PLAYER_UNITS(u, pa) if (!hitter && unit_alive(u)) hitter = u;
    if (by > 0 && !hitter) { REPLY("error: P%d has no unit to hit with\n", by); return; }
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) { REPLY("error: no map\n"); return; }
    ee_unit *hit[64];
    for (struct grid_it it = grid_it_box(x, y, r, 1); n < 64 && grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        ee_player *owner = u ? unit_get_owner(u) : NULL;
        if (!td || (p >= 0 && (!owner || player_get_index(owner) != p)) || unit_type_get_id(td) != t || !unit_alive(u)) continue;
        if (abs(unit_get_x(u) - x) > r || abs(unit_get_y(u) - y) > r) continue;
        int dup = 0;
        for (int k = 0; k < n; k++) dup |= hit[k] == u;
        if (!dup) hit[n++] = u;
    }
    int size = p < 0 ? (int)map_get_size(map) : 0;   // any owner: the tiles' objects too (a forage patch, a mine, a tree: work.c wk_tile_site)
    for (int ty = y - r; ty <= y + r && size; ty++)
        for (int tx = x - r; tx <= x + r && n < 64; tx++) {
            if (tx < 0 || ty < 0 || tx >= size || ty >= size) continue;
            ee_tile *tile = map_tile_at(tx, ty);
            for (void *node = tile ? tile_get_objects(tile) : NULL; node && n < 64; node = tilenode_get_next(node)) {
                ee_unit *o = tilenode_get_object(node);
                ee_unit_type *td = o ? unit_get_type_data(o) : NULL;
                if (!td || unit_type_get_id(td) != t) continue;
                int dup = 0;
                for (int k = 0; k < n; k++) dup |= hit[k] == o;
                if (!dup) hit[n++] = o;
            }
        }
    for (int k = 0; k < n; k++) {   // collected first: a dying object may leave its cell
        if (dmg > 0) { unit_damage(hit[k], hitter ? hitter : hit[k], dmg, hitter ? by : p < 0 ? 0 : p, 1); continue; }
        ee_player *owner = unit_get_owner(hit[k]);   // removed, as the scenario's Remove (game_script/units.c): an animal killed leaves its food
        unit_destroy(hit[k], 0, 0, 0);
        if (owner && !unit_get_list_node(hit[k])) player_drop(owner, hit[k], 0);
    }
    if (dmg > 0) REPLY("ok: %d objects hit for %d\n", n, dmg);
    else REPLY("ok: %d objects removed\n", n);
}

// Soldiers of player P (any player, AI or not) grouped by current goal (unit+0x1EC): count, centre, and the
// goal's first dwords of the first unit (to find what it is after).
// STRESS WAVES (tests): a grown AI against ever stronger attacks. "wave A D pct [x y]" gives player A (e.g. the idle
// P1) pct% of player D's army, type by type - the most of each type D has had at a wave so far (a mirror: the right
// epoch, a fair mix, and waves that keep growing while D's army shrinks; ships and aircraft left out), at x,y
// (default: beside A's buildings); A and D are made enemies (the test maps ally the idle human with every AI).
// "charge A D" (then every 10 s, at most 80 orders a pass): each soldier of A attacks the nearest soldier of D within 15 tiles, else the nearest citizen within
// 20, else D's nearest building (one already fighting a unit of D keeps it). The first runs went for the nearest
// building only: 500 archers at the walls razed 16 buildings in 45 minutes. Setup lines, e.g. "@60 wave 1 2 50",
// "@60.5 charge 1 2" ... - the minute D falls (game over) is the score.
struct w_scan { int n; ee_unit *u[1024]; };
internal void units_of(int p, int want, struct w_scan *o) {   // want: 0 soldiers (cmd_army's filter), 1 the rest
                                                             // (buildings, walls, towers), 2 citizens
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    o->n = 0;
    if (!grid) return;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        ee_player *owner = unit_get_owner(u);
        if (!td || !owner || player_get_index(owner) != p || !unit_alive(u)) continue;
        int fam = unit_type_get_class_id(td), ty = unit_type_get_id(td);
        int civ = is_citizen_type(ty), sold = !civ && is_army_family(fam);
        if (want == 2 ? !civ : want == 1 ? civ || sold : !sold) continue;   // 1: the rest - buildings, walls, towers
        if (o->n < 1024) o->u[o->n++] = u;
    }
}
internal void cmd_wave(char *out, const char *args) {
    int a, d, pct, x = -1, y = -1;
    if (sscanf(args, "%d %d %d %d %d", &a, &d, &pct, &x, &y) < 3 || a < 0 || a > PLAYERS_MAX || d < 0 || d > PLAYERS_MAX || pct < 1) {
        REPLY("error: usage: wave A D pct [x y]\n");
        return;
    }
    static struct w_scan sc;
    ee_player **pls = game_players();
    if (!pls[a] || !pls[d]) { REPLY("error: no player %d or %d\n", a, d); return; }
    if (player_get_stance(pls[a], d) != 1) set_diplomacy(pls[a], pls[d], 1, 0);   // 1 = enemy
    if (player_get_stance(pls[d], a) != 1) set_diplomacy(pls[d], pls[a], 1, 0);
    // the spot: A's Town Center (or Capitol, or any building) at the first wave, kept for the later ones (D razes A's
    // base once they are at war). Beside A's buildings on a 2-tile grid, part of each wave stood in a pocket for good.
    static struct { uint32_t t; int x, y; } spot[PLAYER_SLOTS];
    if (game_time() < spot[a].t) spot[a].t = 0, spot[a].x = -1;   // a new game
    if (x < 0 && spot[a].t && spot[a].x >= 0) x = spot[a].x, y = spot[a].y;
    if (x < 0) {
        units_of(a, 1, &sc);
        for (int i = 0; i < sc.n; i++) {
            int t = unit_type_id(sc.u[i]);
            if (x < 0 || t == UT(B_TOWN_CENTER) || t == UT(B_CAPITOL)) x = unit_get_x(sc.u[i]), y = unit_get_y(sc.u[i]);
            if (t == UT(B_TOWN_CENTER)) break;
        }
        if (x < 0) { REPLY("error: P%d has no buildings, give x y\n", a); return; }
    }
    spot[a].t = game_time() ? game_time() : 1; spot[a].x = x; spot[a].y = y;
    units_of(d, 0, &sc);
    // the mix: per type the most D has had at a wave (new game: game time went back)
    static struct { uint32_t t; int nt, type[64], cnt[64], fam[64]; } mix[PLAYER_SLOTS];
    uint32_t now = game_time();
    if (now < mix[d].t) mix[d].nt = 0;
    mix[d].t = now;
    int ct[64] = { 0 }, total = 0, sent = 0, left = 0;
    for (int i = 0; i < sc.n; i++) {
        ee_unit_type *td = unit_get_type_data(sc.u[i]);
        int t = unit_type_get_id(td), j = 0;
        if (is_ship_or_air(td)) { left++; continue; }
        while (j < mix[d].nt && mix[d].type[j] != t) j++;
        if (j == mix[d].nt) {
            if (j == 64) continue;
            mix[d].type[j] = t; mix[d].cnt[j] = 0; mix[d].fam[j] = unit_type_get_class_id(td); mix[d].nt++;
        }
        ct[j]++; total++;
    }
    int base = 0;
    for (int j = 0; j < mix[d].nt; j++) {
        if (ct[j] > mix[d].cnt[j]) mix[d].cnt[j] = ct[j];
        base += mix[d].cnt[j];
    }
    int nt = mix[d].nt, *type = mix[d].type, *cnt = mix[d].cnt, *fam = mix[d].fam;
    REPLY("wave: P%d gets %d%% of P%d's army (%d soldiers now, mix of %d) at %d,%d:", a, pct, d, total, base, x, y);
    char tmp[256], args2[64];
    static const int ring[8][2] = { { 9, 0 }, { 0, 9 }, { -9, 0 }, { 0, -9 }, { 6, 6 }, { -6, 6 }, { -6, -6 }, { 6, -6 } };
    int chunk = 0;
    for (int j = 0; j < nt; j++) {
        int n = (cnt[j] * pct + 50) / 100;
        while (n > 0) {   // groups of 16 (a 4x4 grid, 2 tiles apart) around the spot
            int k = n > 16 ? 16 : n, r = chunk++ % 8;
            sprintf(args2, "%d %d %d %d %d", a, type[j], x + ring[r][0] - 3, y + ring[r][1] - 3, k);
            tmp[0] = 0;   // cmd_spawn appends its reply
            cmd_spawn(tmp, args2);
            n -= k; sent += k;
        }
        REPLY(" %dx%d(f%d)", (cnt[j] * pct + 50) / 100, type[j], fam[j]);
    }
    REPLY(" - %d units (%d ships/aircraft left out)\n", sent, left);
}
internal struct { int a, d; uint32_t t, logged; unsigned rot; } g_charge = { -1, -1, 0, 0, 0 };
internal void charge_pass(char *out, int a, int d) {
    int n = 0, kept = 0, idle = 0, marching = 0;
    static struct w_scan mine, foe, bld, civ;
    units_of(a, 0, &mine);
    units_of(d, 0, &foe);
    units_of(d, 1, &bld);
    units_of(d, 2, &civ);
    for (int i0 = 0; i0 < mine.n; i0++) {
        int i = (int)((i0 + g_charge.rot) % (unsigned)mine.n);
        ee_unit *u = mine.u[i];
        ee_goal *goal = unit_get_goal(u);
        if (goal && !strcmp(rtti_name(goal), "EEUGAttackUnit@@")) {
            ee_unit *t = goal_get_target(goal);
            void *to = t ? unit_get_owner(t) : NULL;
            if (to && player_get_index(to) == d && unit_alive(t)) { kept++; continue; }
        }
        if (goal && !strcmp(rtti_name(goal), "EEUGLocation@@")) { marching++; continue; }
        if (++idle > 80) continue;   // 80 orders a pass: 500 at once lost their goal within 10 s (the path search)
        float ux = (float)unit_get_x(u), uy = (float)unit_get_y(u), best = 15.0f * 15.0f;
        ee_unit *tgt = NULL;
        for (int k = 0; k < foe.n; k++) {
            float d2 = vec2_dist2(v2((float)unit_get_x(foe.u[k]), (float)unit_get_y(foe.u[k])), v2(ux, uy));
            if (d2 < best) { best = d2; tgt = foe.u[k]; }
        }
        if (!tgt) {
            best = 20.0f * 20.0f;
            for (int k = 0; k < civ.n; k++) {
                float d2 = vec2_dist2(v2((float)unit_get_x(civ.u[k]), (float)unit_get_y(civ.u[k])), v2(ux, uy));
                if (d2 < best) { best = d2; tgt = civ.u[k]; }
            }
        }
        if (!tgt) {
            best = 1e12f;
            for (int k = 0; k < bld.n; k++) {
                float d2 = vec2_dist2(v2((float)unit_get_x(bld.u[k]), (float)unit_get_y(bld.u[k])), v2(ux, uy));
                if (d2 < best) { best = d2; tgt = bld.u[k]; }
            }
        }
        if (!tgt) continue;
        float tx = (float)unit_get_x(tgt), ty = (float)unit_get_y(tgt);
        if (vec2_dist2(v2(tx, ty), v2(ux, uy)) > 20.0f * 20.0f)   // far: walk there first
            n += unit_goal(u, goal_move(tx + (ux - tx) * 0.1f, ty + (uy - ty) * 0.1f), 0, 0x1F40);
        else n += unit_goal(u, goal_attack(u, tgt), 0, 0x1F40);
    }
    g_charge.rot += 80;
    if (out) sprintf(out + strlen(out), "charge: P%d %d soldiers, %d without a target, %d sent, %d marching, %d fighting; P%d %d "
                     "soldiers, %d citizens, %d buildings\n", a, mine.n, idle, n, marching, kept, d, foe.n, civ.n, bld.n);
}
// charge A D: from now on every 10 s (attack_tick), logged every minute; "charge off" stops it
internal void cmd_charge(char *out, const char *args) {
    int a, d;
    if (!strncmp(args, "off", 3)) { g_charge.a = g_charge.d = -1; REPLY("charge: off\n"); return; }
    if (sscanf(args, "%d %d", &a, &d) < 2 || a < 0 || a > PLAYERS_MAX || d < 0 || d > PLAYERS_MAX) { REPLY("error: usage: charge A D | off\n"); return; }
    g_charge.a = a; g_charge.d = d; g_charge.t = g_charge.logged = game_time();
    charge_pass(out, a, d);
}
// hunter A D x y T N [S] | hunter off: HIT AND RUN - A's hunters pick off D's wounded as a player does (the player
// 2026-12-14: the mod's AIs share their blind spots - none runs down a unit walking to a Hospital, so how an AI heals
// measures the same against any of them; a scripted camp that charged in, even at the wounded only, was wiped out by
// a 280-soldier army within 2-4 minutes and killed 2 of the 35 that died on their way to heal). N groups of HN_G
// hunters of type T (fast ones: cavalry) wait at the camp x,y; every HN_TICK a waiting group of two or more takes a
// target - a soldier of D below HN_WOUNDED of its hit points, alone (fewer than 3 of D's soldiers at 75%+ within 8
// tiles), outside the reach of D's towers, within HN_REACH of the camp, no other group's; the lowest share left and
// the nearest the group first - and strikes it together; it runs back to the camp when the target is dead, a hunter is
// below half its hit points, the target is no longer alone or under a tower, HN_STRIKE_MS after it reached the target
// (within 6 tiles) or HN_RIDE_MS after it set out without reaching it (30 s from the order broke off 30 of 33 strikes
// on zz_drip: a target 45 tiles away is a minute's ride), and waits there again. New hunters one each S seconds (a player's stables) up to N x HN_G (0: none). "# hunter:" a minute: strikes,
// targets dead (of them held on their way to heal, cover.c), broken off, hunters lost.
// THE CAMP is where D isn't (zz_drip: a camp 30 tiles from D's Town Center lost every hunter to D's soldiers and made
// 2 strikes in 37 minutes): x,y is where the player wants it; while D has a soldier within HN_CAMP_FOE of the camp or a
// building within HN_CAMP_BLD, every HN_TICK it moves to the nearest spot round x,y (rings 4 tiles apart, out to
// HN_CAMP_MAX) that has neither, and the waiting go there.
#define HN_GROUPS 8
#define HN_G 3
#define HN_REACH 45
#define HN_WOUNDED 0.6f
#define HN_STRIKE_MS 20000u
#define HN_RIDE_MS 75000u
#define HN_TICK 2000u
#define HN_CAMP_FOE 12
#define HN_CAMP_BLD 14
#define HN_CAMP_MAX 48
internal struct hn_grp { int id[HN_G], n, state, tid, held; ee_unit *t; uint32_t since, contact; } g_hng[HN_GROUPS];
internal struct {
    int a, d, x, y, cx, cy, type, ng, every; uint32_t t, made_t, logged;
    unsigned strikes, dead, dead_held, broke, lost, made, moved, why[5];   // why broken off: hurt, time, no longer alone, a tower, the ride
} g_hn = { -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, { 0 } };
internal float hp_share(ee_unit *u) { int mx = unit_hp_max(u); return mx > 0 ? (float)unit_get_hp(u) / (float)mx : 1.0f; }
internal int hn_alone(ee_unit *t, const struct w_scan *foe) {   // fewer than 3 whole soldiers of its own within 8 tiles
    int n = 0;
    ivec2 p = unit_get_tile(t);
    for (int k = 0; k < foe->n && n < 3; k++)
        n += foe->u[k] != t && hp_share(foe->u[k]) >= 0.75f && ivec2_dist2(unit_get_tile(foe->u[k]), p) <= 64;
    return n < 3;
}
internal int hn_camp_ok(ivec2 p, const struct w_scan *foe, const struct w_scan *bld) {
    if (!area_id(p, 2)) return 0;   // land
    for (int k = 0; k < foe->n; k++) if (ivec2_dist2(unit_get_tile(foe->u[k]), p) <= HN_CAMP_FOE * HN_CAMP_FOE) return 0;
    for (int k = 0; k < bld->n; k++) if (ivec2_dist2(unit_get_tile(bld->u[k]), p) <= HN_CAMP_BLD * HN_CAMP_BLD) return 0;
    return 1;
}
internal void hn_camp(const struct w_scan *foe, const struct w_scan *bld) {   // THE CAMP: where D isn't
    if (hn_camp_ok(iv2(g_hn.cx, g_hn.cy), foe, bld)) return;
    for (int r = 0; r <= HN_CAMP_MAX; r += 4)
        for (int k = 0; k < (r ? 16 : 1); k++) {
            float a = (float)k * 0.3927f;   // 16 directions
            ivec2 q = iv2(g_hn.x + (int)lroundf((float)r * cosf(a)), g_hn.y + (int)lroundf((float)r * sinf(a)));
            if (!hn_camp_ok(q, foe, bld)) continue;
            g_hn.cx = q.x; g_hn.cy = q.y; g_hn.moved++;
            return;
        }
}
internal ee_unit *hn_member(struct hn_grp *g, int i) {
    ee_unit *u = unit_by_id((unsigned)g->id[i]);
    return unit_same(u, g->id[i]) && unit_alive(u) ? u : NULL;
}
internal int hn_in_group(int id) {
    for (int j = 0; j < g_hn.ng; j++) for (int i = 0; i < g_hng[j].n; i++) if (g_hng[j].id[i] == id) return 1;
    return 0;
}
internal void hn_home(struct hn_grp *g) {
    for (int i = 0; i < g->n; i++) {
        ee_unit *u = hn_member(g, i);
        if (u) unit_goal(u, goal_move((float)g_hn.cx + 0.5f + (float)(i % 3) - 1.0f, (float)g_hn.cy + 0.5f + (float)(i / 3) - 1.0f), 0, 0x1F40);
    }
    g->state = 2; g->t = NULL; g->tid = 0;
}
internal void hunter_pass(uint32_t now) {
    static struct w_scan mine, foe, bld;
    ee_player *pa = game_player(g_hn.a), *pd = game_player(g_hn.d);
    if (!pa || !pd) return;
    units_of(g_hn.a, 0, &mine);
    units_of(g_hn.d, 0, &foe);
    units_of(g_hn.d, 1, &bld);
    hn_camp(&foe, &bld);
    ivec2 camp = iv2(g_hn.cx, g_hn.cy);
    int have = 0;
    for (int j = 0; j < g_hn.ng; j++) {   // the dead out of the groups
        struct hn_grp *g = &g_hng[j];
        for (int i = g->n - 1; i >= 0; i--)
            if (!hn_member(g, i)) { g->id[i] = g->id[--g->n]; g_hn.lost++; }
        have += g->n;
        if (!g->n) g->state = 0;
    }
    for (int k = 0; k < mine.n; k++) {   // new hunters into the waiting groups
        ee_unit *u = mine.u[k];
        int id = unit_get_serial(u);
        if (unit_type_id(u) != g_hn.type || hn_in_group(id)) continue;
        for (int j = 0; j < g_hn.ng; j++)
            if (g_hng[j].state == 0 && g_hng[j].n < HN_G) {
                g_hng[j].id[g_hng[j].n++] = id; have++;
                unit_set_stance(u, 1);   // stand ground: it goes where it is sent, no chase of its own
                break;
            }
    }
    if (g_hn.every) {   // its stables: one each S seconds up to N x HN_G
        if (have >= g_hn.ng * HN_G) g_hn.made_t = now;
        int n = (int)((now - g_hn.made_t) / ((uint32_t)g_hn.every * 1000u));
        if (n > g_hn.ng * HN_G - have) n = g_hn.ng * HN_G - have;
        if (n > 0) {
            char a[96];
            static char o2[256];
            snprintf(a, sizeof a, "%d %d %d %d %d", g_hn.a, g_hn.type, g_hn.cx, g_hn.cy, n);
            o2[0] = 0; cmd_spawn(o2, a);
            g_hn.made_t += (uint32_t)n * (uint32_t)g_hn.every * 1000u; g_hn.made += (unsigned)n;
        }
    }
    for (int j = 0; j < g_hn.ng; j++) {
        struct hn_grp *g = &g_hng[j];
        if (!g->n) continue;
        float cx = 0, cy = 0, worst = 1.0f;
        for (int i = 0; i < g->n; i++) {
            ee_unit *u = hn_member(g, i);
            cx += (float)unit_get_x(u) / (float)g->n; cy += (float)unit_get_y(u) / (float)g->n;
            float h = hp_share(u);
            if (h < worst) worst = h;
        }
        ivec2 at = iv2((int)cx, (int)cy);
        if (g->state == 1) {   // STRIKE
            ee_unit *t = unit_same(g->t, g->tid) && unit_alive(g->t) ? g->t : NULL;
            if (!t) { g_hn.dead++; g_hn.dead_held += (unsigned)g->held; hn_home(g); continue; }
            if (!g->contact && ivec2_dist2(at, unit_get_tile(t)) <= 36) g->contact = now ? now : 1;
            int why = worst < 0.5f ? 0 : g->contact && now - g->contact > HN_STRIKE_MS ? 1 : !hn_alone(t, &foe) ? 2 :
                      cv_enemy_def(pa, unit_get_tile(t)) ? 3 : !g->contact && now - g->since > HN_RIDE_MS ? 4 : -1;
            if (why >= 0) { g_hn.broke++; g_hn.why[why]++; hn_home(g); continue; }
            for (int i = 0; i < g->n; i++) {
                ee_unit *u = hn_member(g, i);
                ee_goal *goal = unit_get_goal(u);
                if (!goal || strcmp(rtti_name(goal), "EEUGAttackUnit@@") || goal_get_target(goal) != t) unit_goal(u, goal_attack(u, t), 0, 0x1F40);
            }
            continue;
        }
        if (g->state == 2) {   // RUN: back at the camp, it waits
            if (ivec2_dist2(at, camp) <= 36) g->state = 0;
            continue;
        }
        if (g->n < 2) continue;   // WAIT: a target for two or more
        if (ivec2_dist2(at, camp) > 36) { hn_home(g); continue; }
        ee_unit *best = NULL;
        float bs = 1e12f;
        for (int k = 0; k < foe.n; k++) {
            ee_unit *t = foe.u[k];
            float h = hp_share(t);
            ivec2 tp = unit_get_tile(t);
            if (h >= HN_WOUNDED || !unit_on_map(t) || ivec2_dist2(tp, camp) > HN_REACH * HN_REACH) continue;
            int taken = 0;
            for (int i = 0; i < g_hn.ng && !taken; i++) taken = g_hng[i].state == 1 && g_hng[i].t == t;
            if (taken) continue;
            float s = (float)ivec2_dist2(tp, at) * (0.15f + h);
            if (s >= bs || !hn_alone(t, &foe) || cv_enemy_def(pa, tp)) continue;
            bs = s; best = t;
        }
        if (!best) continue;
        g->t = best; g->tid = unit_get_serial(best); g->state = 1; g->since = now ? now : 1; g->contact = 0;
        g->held = cv_held(&g_cv[pslot(g_hn.d)], best) ? 1 : 0;
        g_hn.strikes++;
        for (int i = 0; i < g->n; i++) { ee_unit *u = hn_member(g, i); unit_goal(u, goal_attack(u, best), 0, 0x1F40); }
    }
    if (g_log && g_autotest && now - g_hn.logged >= 60000) {
        int st[3] = { 0 };
        for (int j = 0; j < g_hn.ng; j++) if (g_hng[j].n) st[g_hng[j].state]++;
        g_hn.logged = now;
        os_lock_enter(&g_lock);
        fprintf(g_log, "# hunter: P%d at %.1f min: %d hunters at %d,%d (camp moved %u times) - groups waiting %d, striking %d, running %d | strikes %u, targets dead %u (%u of them on their way to heal), broken off %u (hurt %u, time %u, no longer alone %u, a tower %u, the ride %u), hunters lost %u, made %u\n",
                g_hn.a, now / 60000.0, have, g_hn.cx, g_hn.cy, g_hn.moved, st[0], st[1], st[2], g_hn.strikes, g_hn.dead, g_hn.dead_held, g_hn.broke,
                g_hn.why[0], g_hn.why[1], g_hn.why[2], g_hn.why[3], g_hn.why[4], g_hn.lost, g_hn.made);
        os_lock_leave(&g_lock);
    }
}
internal void cmd_hunter(char *out, const char *args) {
    int a, d, x, y, t, n, every = 0;
    if (!strncmp(args, "off", 3)) { g_hn.a = g_hn.d = -1; REPLY("hunter: off\n"); return; }
    if (sscanf(args, "%d %d %d %d %d %d %d", &a, &d, &x, &y, &t, &n, &every) < 6 || a < 0 || a > PLAYERS_MAX || d < 0 || d > PLAYERS_MAX || a == d ||
        n < 1 || n > HN_GROUPS || every < 0 || !type_data(t)) {
        REPLY("error: usage: hunter A D x y T N [S] | off (N groups of %d, at most %d)\n", HN_G, HN_GROUPS); return;
    }
    ee_player *pa = game_player(a), *pd = game_player(d);
    if (!pa || !pd) { REPLY("error: no player %d or %d\n", a, d); return; }
    if (player_get_stance(pa, d) != 1) set_diplomacy(pa, pd, 1, 0);   // 1 = enemy
    if (player_get_stance(pd, a) != 1) set_diplomacy(pd, pa, 1, 0);
    memset(&g_hn, 0, sizeof g_hn); memset(g_hng, 0, sizeof g_hng);
    g_hn.a = a; g_hn.d = d; g_hn.x = g_hn.cx = x; g_hn.y = g_hn.cy = y; g_hn.type = t; g_hn.ng = n; g_hn.every = every;
    g_hn.t = g_hn.logged = game_time();
    if (every) g_hn.made_t = g_hn.t - (uint32_t)(n * HN_G * every) * 1000u;   // the first all at once
    hunter_pass(g_hn.t);
    REPLY("hunter: P%d's %d groups of %d x type %d (%s) at %d,%d (wanted at %d,%d) against P%d's wounded\n", a, n, HN_G, t, unit_ident(t), g_hn.cx, g_hn.cy, x, y, d);
}
internal void hunter_tick(uint32_t now) {
    if (g_hn.d < 0) return;
    if (now < g_hn.t) { g_hn.a = g_hn.d = -1; return; }   // a new game
    if (now - g_hn.t < HN_TICK) return;
    g_hn.t = now;
    hunter_pass(now);
}
internal void seaop_tick(uint32_t now);   // testopp.c
internal void screen_tick(uint32_t now);   // landop.c
internal void charge_tick(uint32_t now) {
    seaop_tick(now);
    screen_tick(now);
    hunter_tick(now);
    if (g_charge.d < 0) return;
    if (now < g_charge.t) { g_charge.a = g_charge.d = -1; return; }   // a new game
    if (now - g_charge.t < 10000) return;
    g_charge.t = now;
    static char line[256];
    line[0] = 0;
    charge_pass(now - g_charge.logged >= 60000 ? line : NULL, g_charge.a, g_charge.d);
    if (line[0] && g_log) {
        g_charge.logged = now;
        os_lock_enter(&g_lock);
        fprintf(g_log, "# %.1f min %s", now / 60000.0, line);
        fflush(g_log);
        os_lock_leave(&g_lock);
    }
}
internal void cmd_army(char *out, const char *args) {
    int p = 0, only = -1;   // army P [type]: only that unit type
    sscanf(args, "%d %d", &p, &only);
    ee_map *map = game_map();
    ee_grid *grid = map ? map_get_grid(map) : NULL;
    if (!grid) { REPLY("error: no map\n"); return; }
    struct { const char *goal; int n; long sx, sy; ee_unit *first; } g[32];
    int ng = 0, total = 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        ee_player *owner = unit_get_owner(u);
        if (!td || !owner || player_get_index(owner) != p) continue;
        if (!is_army_family(unit_type_get_class_id(td))) continue;
        if (only >= 0 && unit_type_get_id(td) != only) continue;
        const char *gn = rtti_name(unit_get_goal(u));
        int j = 0;
        while (j < ng && g[j].goal != gn) j++;
        if (j == ng) { if (ng == 32) continue; g[ng].goal = gn; g[ng].n = 0; g[ng].sx = g[ng].sy = 0; g[ng].first = u; ng++; }
        g[j].n++; g[j].sx += unit_get_x(u); g[j].sy += unit_get_y(u);
        total++;
    }
    REPLY("P%d: %d soldiers\n", p, total);
    for (int j = 0; j < ng; j++) {
        REPLY("  %3d x %-28s centre %ld,%ld", g[j].n, g[j].goal, g[j].sx / g[j].n, g[j].sy / g[j].n);
        uint32_t *gd = ((uint32_t *)unit_get_goal(g[j].first));
        if (gd) for (int k = 0; k < 24; k++) REPLY(" %08x", gd[k]);
        REPLY("\n");
    }
}

// ---- from forces.c ----
// lands [K [X Y]] (test): the game's region numbers of kind K (1 water, 2 land - the default -, 3 space, 4 planets) over
// the whole map - how many numbers, each with its tiles (the largest first, 40 at most), and the map every few tiles
// (a letter a number, '.' none): one land in many numbers shows as a patchwork (kind 2 is counted on open ground: no
// cliff, no water - those have numbers of that kind too). With X Y: the 48 x 32 tiles round it
// tile by tile, twice - the numbers, and what is there (# cliff, ~ deep water, - shallows, s space, o a unit on the
// tile, . open ground)
internal void cmd_lands(char *out, const char *args) {
    static unsigned cnt[65536];
    ee_map *map = game_map();
    int n = map ? (int)map_get_size(map) : 0, kind = 2, ids = 0, step, wx = -1, wy = -1;
    if (sscanf(args, "%d %d %d", &kind, &wx, &wy) < 1 || kind < 1 || kind > 4) kind = 2;
    if (n <= 0) { REPLY("error: no map\n"); return; }
    if (wx >= 0 && wy >= 0) {
        REPLY("ok: kind %d round %d,%d (x %d.. left to right, y %d down to %d)\n", kind, wx, wy, wx - 24, wy + 16, wy - 15);
        for (int pass = 0; pass < 2; pass++) {
            for (int y = wy + 16; y >= wy - 15; y--) {
                for (int x = wx - 24; x < wx + 24; x++) {
                    ee_tile *t = x >= 0 && y >= 0 && x < n && y < n ? map_tile_at(x, y) : NULL;
                    unsigned a = t ? map_area(iv2(x, y), kind) : 0;
                    if (!t) REPLY(" ");
                    else if (!pass) REPLY("%c", a ? "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[a % 62] : '.');
                    else REPLY("%c", tile_is_cliff(t) ? '#' : tile_is_deep(t) ? '~' : tile_is_shallows(t) ? '-' : tile_is_space(t) ? 's' : tile_get_objects(t) ? 'o' : '.');
                }
                REPLY("\n");
            }
            REPLY("\n");
        }
        return;
    }
    memset(cnt, 0, sizeof cnt);
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {   // kind 2 on open ground only: a cliff run and a water have numbers of that kind too
        ee_tile *t = map_tile_at(x, y);
        if (kind != 2 || (t && !tile_is_cliff(t) && !tile_is_deep(t) && !tile_is_shallows(t) && !tile_is_space(t))) cnt[map_area(iv2(x, y), kind)]++;
    }
    for (int i = 1; i < 65536; i++) ids += cnt[i] != 0;
    REPLY("ok: %d numbers of kind %d on %d x %d tiles%s (%u tiles with none):", ids, kind, n, n, kind == 2 ? ", open ground counted" : "", cnt[0]);
    for (int k = 0; k < 40; k++) {
        int b = 0;
        for (int i = 1; i < 65536; i++) if (cnt[i] > cnt[b] || !b) b = i;
        if (!b || !cnt[b]) break;
        REPLY(" %d:%u", b, cnt[b]);
        cnt[b] = 0;
    }
    REPLY("\n");
    step = n / 56 + 1;
    for (int y = n - 1; y >= 0; y -= step) {
        for (int x = 0; x < n; x += step) { unsigned a = map_area(iv2(x, y), kind); REPLY("%c", a ? "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[a % 62] : '.'); }
        REPLY("\n");
    }
}
// continent x y ... (test): per tile its land continent and ocean ids, the area object (0x425F16) and its fields +0x40..
internal void cmd_continent(char *out, const char *args) {
    int v[16], n = sscanf(args, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4],
                          &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13], &v[14], &v[15]);
    for (int k = 0; k + 1 < n; k += 2) {
        int pt[2] = { v[k], v[k + 1] };
        unsigned w = area_id(iv2(v[k], v[k + 1]), 1);
        uint8_t *o = area_at(pt);
        REPLY("%d,%d: land %u ocean %u (the game's region by kind 1-4: %u %u %u %u), area %p (vt %06x)", v[k], v[k + 1], cont_at(iv2(v[k], v[k + 1])), w,
              map_area(iv2(v[k], v[k + 1]), 1), map_area(iv2(v[k], v[k + 1]), 2), map_area(iv2(v[k], v[k + 1]), 3), map_area(iv2(v[k], v[k + 1]), 4), (void *)o,
              o ? *(unsigned *)o : 0);
        if (o) for (int q = 0x40; q < 0x90; q += 4) REPLY(" %x", FIELD(o, q, unsigned));
        REPLY("\n");
    }
}

// ---- from forces.c ----
// aigroup P [x y] (test): AI P forms an attack group as the scenario effect "Create AI Military Group" does (attack.c
// ag_launch). Target: the enemy building nearest x,y (default: the centre of P's soldiers); units: P's land soldiers
// the combat manager calls free (0x4707D8: in no group).
struct ag_scan { ee_player *pl; ee_combat_mgr *cm; int n, ids[256]; long sx, sy; int x, y, nodef; ee_unit *best; long bd; };
internal void ag_unit(ee_unit *u, void *ctx) {
    struct ag_scan *s = ctx;
    ee_unit_type *td = unit_get_type_data(u);
    ee_player *owner = unit_get_owner(u);
    if (!unit_alive(u) || !owner || !td) return;
    int fam = unit_type_get_class_id(td), x = unit_get_x(u), y = unit_get_y(u);
    if (owner == s->pl && s->x < 0) {
        if (is_soldier(td) && !is_ship_or_air(td) && s->n < 256 &&
            combat_mgr_unit_free(s->cm, unit_get_physics(u))) {
            s->ids[s->n++] = unit_get_serial(u); s->sx += x; s->sy += y;
        }
    } else if (s->x >= 0 && is_enemy(s->pl, owner) && (class_is_building(fam))) {
        float r, a;
        if (s->nodef && defence_stats(u, &r, &a)) return;
        long d = ivec2_dist2(iv2(x, y), iv2(s->x, s->y));
        if (!s->best || d < s->bd) { s->best = u; s->bd = d; }
    }
}
internal void cmd_aigroup(char *out, const char *args) {
    int p = 0, x = -1, y = -1;
    if (sscanf(args, "%d %d %d", &p, &x, &y) < 3) x = y = -1;
    int nodef = strstr(args, "nodef") != NULL;   // aigroup P [x y] [nodef]: not a defence
    ee_player *pl = p > 0 && p < PLAYER_SLOTS ? g_players[p] : NULL;
    ee_combat_mgr *cm = pl ? player_get_combat_mgr(pl) : NULL; ee_attack_cmd *cmd = cm ? combat_mgr_get_commander(cm) : NULL;
    if (!cmd) { REPLY("error: aigroup P [x y] - no AI player %d\n", p); return; }
    static struct ag_scan s;
    memset(&s, 0, sizeof s);
    s.pl = pl; s.cm = cm; s.x = -1; s.nodef = nodef;
    grid_each(ag_unit, &s);
    if (!s.n) { REPLY("error: P%d has no free land soldiers\n", p); return; }
    s.x = x >= 0 ? x : (int)(s.sx / s.n); s.y = y >= 0 ? y : (int)(s.sy / s.n);
    grid_each(ag_unit, &s);
    if (!s.best) { REPLY("error: no enemy building\n"); return; }
    ee_unit *t = s.best;
    ee_player *tpl = unit_get_owner(t);
    int ok = 0, nsg = 0;
    ee_attack_group *g = ag_launch(pl, s.ids, s.n, t, &ok, &nsg);
    REPLY("P%d: %d free land soldiers (centre %ld,%ld) -> target type %d of P%d at %d,%d: %s, group %p with %d subgroups\n",
          p, s.n, s.sx / s.n, s.sy / s.n, unit_type_id(t), player_get_index(tpl), unit_get_x(t), unit_get_y(t),
          ok ? "accepted" : "refused (0x47067A)", (void *)g, nsg);
}

// ---- from intel.c ----
// calloff P T (test): AI P calls off its attack on T (the game's call-off at the next safe point, as fall_back's END)
internal void cmd_calloff(char *out, const char *args) {
    int p = 0, t = 0;
    if (sscanf(args, "%d %d", &p, &t) != 2 || p <= 0 || p >= PLAYER_SLOTS || t <= 0 || t >= PLAYER_SLOTS) { REPLY("error: calloff P T\n"); return; }
    g_cancel_why[p][t] = "test";
    cancel_citizen_attack(p, t);
    REPLY("P%d calls off its attack on P%d at the next safe point\n", p, t);
}

// aitoggle P [T 0|1] (test): AI P's scenario AI toggles (sm_ai_toggle: 0 active, 1 cheat, 2 attack, 3 defend, 4
// build/repair, 5 explore, 6 ignore, 7 gather), or one of them set as the trigger Set AI Toggle sets it (not Active)
internal void cmd_aitoggle(char *out, const char *args) {
    static const char *const nm[8] = { "active", "cheat", "attack", "defend", "build_repair", "explore", "ignore", "gather" };
    int p = 0, t = -1, on = 0, n = sscanf(args, "%d %d %d", &p, &t, &on);
    ee_player *pl = n >= 1 && p > 0 && p < PLAYER_SLOTS ? player_at(p) : NULL;
    if (!pl || (n != 1 && n != 3)) { REPLY("error: aitoggle P [T 0|1]\n"); return; }
    if (n == 3 && !player_set_ai_toggle(pl, t, on)) { REPLY("error: toggle %d can't be set here (0 active: the trigger's own way)\n", t); return; }
    REPLY("P%d:", p);
    for (int i = 0; i < 8; i++) REPLY(" %s %d", nm[i], player_ai_toggle(pl, i));
    REPLY("\n");
}

// ---- from offmap.c ----
// offmap x y (test): the unit nearest x, y (within 5 tiles) to a tile 3 past the map's east edge, through the guard
// (engine/offmap.c hook_set_tile); it should stand on the edge. offmap x y unlinked: taken out of the unit list first and
// moved 2 tiles east - without list_relink the game crashes at 0x628D6F
internal void __thiscall hook_set_tile(ee_unit *u, uint32_t x, uint32_t y, char link);
internal void cmd_offmap(char *out, const char *args) {
    int x = 0, y = 0;
    ee_map *map = game_map();
    if (sscanf(args, "%d %d", &x, &y) != 2 || !map) { REPLY("error: offmap x y\n"); return; }
    ee_unit *best = NULL;
    long bd = 26;
    for (struct grid_it it = grid_it_box(x, y, 5, 1); grid_it_next(&it); ) {
        long d = ivec2_dist2(unit_get_tile(it.u), iv2(x, y));
        if (it.td && unit_alive(it.u) && (unit_type_get_class_id(it.td) == CLS_LAND || is_citizen_type(unit_type_get_id(it.td))) && d < bd) { bd = d; best = it.u; }
    }
    if (!best) { REPLY("error: no land unit within 5 tiles of %d,%d\n", x, y); return; }
    int size = (int)map_get_size(map);
    if (strstr(args, "unlinked")) {
        unit_unlink(best);
        hook_set_tile(best, (uint32_t)(unit_get_x(best) + 2), (uint32_t)unit_get_y(best), 1);
        void **node = unit_get_list_node(best);
        REPLY("the unit at %d,%d taken out of the list and moved: now at %d,%d, %s the list\n", x, y, unit_get_x(best), unit_get_y(best), node && node[1] ? "in" : "NOT in");
        return;
    }
    hook_set_tile(best, (uint32_t)(size + 3), (uint32_t)unit_get_y(best), 1);
    REPLY("the unit at %d,%d sent to %d,%d: now at %d,%d (map %d)\n", x, y, size + 3, unit_get_y(best), unit_get_x(best), unit_get_y(best), size);
}

// camera follow <x> <y>: the camera on the unit nearest the tile's middle within 4 tiles and locked on it - the focus
// key's follow mode (EEUIEMGFollowUnit: camera_follow with the lock), which the headless game's keys can't reach
internal void cmd_camera_follow(char *out, int x, int y) {
    ee_unit *best = NULL;
    float bd = 1e30f;
    for (struct grid_it it = grid_it_box(x, y, 4, 1); grid_it_next(&it); ) {
        vec3 p = unit_get_pos(it.u);
        float dx = p.x - (float)x - 0.5f, dy = p.y - (float)y - 0.5f;
        if (dx * dx + dy * dy < bd) bd = dx * dx + dy * dy, best = it.u;
    }
    ee_camera *cam = game_camera();
    if (!best || !cam) { REPLY("error: no unit within 4 tiles of %d %d\n", x, y); return; }
    camera_follow(cam, best, 1, 1.0f, 0, 0);
    REPLY("ok: the camera follows %p (%s, locked %s)\n", (void *)best, camera_get_follow_unit(cam) ? "on it" : "NOT on it",
          camera_get_lock_unit(cam) ? "yes" : "no");
}

// ---- from aim.c ----
// uinfo x y [r]: units within r tiles: position, speed, facing, hit points, goal
internal void cmd_uinfo(char *out, const char *args) {
    int x = 0, y = 0, r = 3;
    sscanf(args, "%d %d %d", &x, &y, &r);
    if (!game_map()) { REPLY("error: no map\n"); return; }
    REPLY("t %u\n", game_time());
    for (struct grid_it it = grid_it_box(x, y, r, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        int ux = unit_get_x(u), uy = unit_get_y(u);
        if (abs(ux - x) > r || abs(uy - y) > r || strlen(out) > 15000) continue;
        ee_player *owner = unit_get_owner(u);
        vec3 pos = unit_get_pos(u), fwd = unit_get_facing(u);
        // + its state (the .tai's: 5000 Idle, 10003 Advance ...), orders queued, waypoints left, march (ff_watch_state:
        // -1 none; "lead": its formation's leader) - what has a unit standing about in the player's game
        ee_goal *g = unit_get_goal(u);   // where it goes: a move's point, an attack's target
        ee_unit *tg = g && goal_is_attack(g) ? goal_get_target(g) : NULL;
        // side: the model's x axis's rise (its roll; fwd's z its pitch); up: its z axis's height (its scale upwards)
        // wp: the waypoint it steers at now (the list's front; - none)
        float wp[3] = { -1, -1, 0 };
        int has_wp = unit_get_waypoints_left(u) > 0 && unit_waypoint(u, wp) == 0;
        REPLY("%p type %d P%d hp %d pos %.3f,%.3f,%.2f spd %.3f/%.3f fwd %.2f,%.2f,%.2f side %.2f up %.3f goal %s to %.0f,%.0f state %u orders %d wps %d wp %s%.2f,%.2f ff %d%s\n",
              u, unit_type_get_id(td), owner ? player_get_index(owner) : -1, unit_get_hp(u), pos.x, pos.y, pos.z,
              unit_get_speed(u), unit_get_speed_min(u), fwd.x, fwd.y, fwd.z, unit_get_matrix(u, 8), unit_get_matrix(u, 10), rtti_name(g),
              tg ? (float)unit_get_x(tg) : g ? goal_get_dest_x(g) : -1.0f, tg ? (float)unit_get_y(tg) : g ? goal_get_dest_y(g) : -1.0f,
              unit_ai_state_id(u), unit_orders(u), unit_get_waypoints_left(u), has_wp ? "" : "-", has_wp ? wp[0] : 0.0f, has_wp ? wp[1] : 0.0f,
              ff_watch_state(u), ff_leads(u) ? " lead" : "");
    }
}

// selected: what the player has selected (the player 2026-12-05: "the curently selected gate ...", "that was a problem a
// few time alredy, improve the pipe command fo future use") - each unit as uinfo has it, with its type's name, its
// territory and, for a wall piece or gate, what the AI makes of it: its gate's middle and lock (and whether the AI
// locked it), the town ring's line it is on, the spent walls' memory (seen closing, a shot hole beside it)
internal void cmd_selected(char *out, const char *args) {
    (void)args;
    ee_player *me = local_player();
    int *grp = me ? player_get_selected_group(me) : NULL;
    unsigned n = grp ? group_count(grp) : 0;
    REPLY("t %u, P%d has %u selected\n", game_time(), local_player_index(), n);
    for (unsigned i = 0; i < n && i < 64 && strlen(out) < 15000; i++) {
        ee_unit *u = group_get(grp, i);
        ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
        if (!td) continue;
        ee_player *owner = unit_get_owner(u);
        int pi = owner ? player_get_index(owner) : -1, x = unit_get_x(u), y = unit_get_y(u), type = unit_type_get_id(td);
        ee_goal *g = unit_get_goal(u);
        ee_unit *tg = g && goal_is_attack(g) ? goal_get_target(g) : NULL;
        ee_unit *ph = unit_get_physics(u);
        const char *name = unit_type_get_name(td);
        REPLY("%u: %p serial %d type %d (%s) P%d hp %d/%d at %d,%d territory %d%s goal %s to %.0f,%.0f\n", i, u, unit_get_serial(u), type, name ? name : "?", pi,
              unit_get_hp(u), unit_type_get_hp(td), x, y, (int)ter_near(x, y), ph && !unit_is_built(u) ? " (not finished)" : "", rtti_name(g),
              tg ? (float)unit_get_x(tg) : g ? goal_get_dest_x(g) : -1.0f, tg ? (float)unit_get_y(tg) : g ? goal_get_dest_y(g) : -1.0f);
        int gate = unit_type_get_class_id(td) == CLS_GATE;
        if (!gate && !is_wall(type)) continue;
        unsigned idx = pslot(pi);
        if (gate) {
            ee_unit *m = u;
            for (int k = 0; k < 8 && unit_get_chain(m); k++) m = unit_get_chain(m);
            REPLY("   a gate: its middle %d,%d, %s%s\n", unit_get_x(m), unit_get_y(m), unit_get_gate_locked(m) ? "locked" : "open",
                  pi > 0 && gate_lock_find(idx, unit_get_serial(m)) >= 0 ? " (by the AI: gatelock.c)" : "");
        }
        int holes = 0;
        for (int dy = -1; dy <= 1 && pi > 0; dy++) for (int dx = -1; dx <= 1; dx++) holes += (dx || dy) && sw_lost_at(idx, x + dx, y + dy);
        REPLY("   on the town ring's line %s, seen closing (spent walls) %s, shot holes beside it %d\n", pi > 0 && fit_on_line(idx, x, y) ? "yes" : "no",
              pi > 0 && sw_once_at(idx, x, y) ? "yes" : "no", holes);
    }
}
// move P x y r tx ty: units of player P within r tiles of x, y walk to tx, ty keeping their spread (tests)
internal void cmd_move(char *out, const char *args) {
    int p, x, y, r, tx, ty, n = 0;
    char kind[8] = "";   // "attack": an attack-move
    if (!strncmp(args, "walk ", 5)) {   // move walk P type r: each unit of that type walks r tiles from where it first stood and back, turn about
        static struct { ee_unit *u; vec2 home; int out; } w[128];
        if (sscanf(args + 5, "%d %d %d", &p, &x, &r) < 3) { REPLY("error: move walk P type r\n"); return; }
        for (struct grid_it it = grid_it_all(0); grid_it_next(&it); ) {
            if (unit_owner_index(it.u) != p || unit_type_id(it.u) != x || !unit_alive(it.u)) continue;
            int i = 0;
            while (i < 128 && w[i].u && w[i].u != it.u) i++;
            if (i == 128) continue;
            if (!w[i].u) { w[i].u = it.u; w[i].home = vec3_xy(unit_get_pos(it.u)); }
            static const int dx[4] = { 1, 0, -1, 0 }, dy[4] = { 0, 1, 0, -1 };
            w[i].out = !w[i].out;
            n += unit_goal(it.u, goal_move(w[i].home.x + dx[i & 3] * r * w[i].out, w[i].home.y + dy[i & 3] * r * w[i].out), 0, 0x1F40);
        }
        REPLY("ok: %d walking\n", n);
        return;
    }
    if (sscanf(args, "%d %d %d %d %d %d %7s", &p, &x, &y, &r, &tx, &ty, kind) < 6) { REPLY("error: usage: move P x y r tx ty [attack]\n"); return; }
    int attack = !strcmp(kind, "attack");
    if (!game_map()) { REPLY("error: no map\n"); return; }
    ee_unit *found[200];
    int nf = 0;
    for (struct grid_it it = grid_it_box(x, y, r, 1); nf < 200 && grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        ee_player *owner = unit_get_owner(u);
        if (!owner || player_get_index(owner) != p || unit_type_get_class_id(td) == CLS_BUILDING) continue;
        if (abs(unit_get_x(u) - x) > r || abs(unit_get_y(u) - y) > r) continue;
        found[nf++] = u;
    }
    for (int i = 0; i < nf; i++) {
        vec3 q = unit_get_pos(found[i]);
        float xy[2] = { (float)tx + q.x - (float)x, (float)ty + q.y - (float)y };
        void *mem = attack ? goal_move_alloc() : NULL;
        n += unit_goal(found[i], attack ? (mem ? goal_attack_move_init(mem, xy) : NULL) : goal_move(xy[0], xy[1]), 0, 0x1F40);
    }
    REPLY("ok: %d of %d units of P%d %s\n", n, nf, p, attack ? "attack-moving" : "moving");
}
