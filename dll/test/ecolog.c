// ECONOMY AND CITIZEN-LOSS LOG (autotest only; scripts/results/eco_timeline.py, docs/testing.md "Against the base-game AI"):
// the same lines for the mod's AIs and the vanilla players, so their economies can be laid side by side. Nothing
// here acts on the game - it only reads.
// "# eco: P<i> at <m> min: k=v ..." every game minute: citizens on the map by what they do (their goal +0x1EC:
// gather - by the resource of the site's list -, build/repair, walk, attack, load a transport, other, none), soldiers,
// population (0x556E11 with production) and cap (vf31), units in production (unit manager +0x13C), citizens killed
// so far (cdead) - at the town (cd_town: within 6 tiles of a drop site), near it (cd_near: 7-15), far out (cd_far) -
// and by what (cd_army soldiers, cd_bld towers / buildings, cd_ship ships, cd_air aircraft, cd_cit citizens, cd_unk
// unknown), the dangerous sites the searches refused so far (refused, sites.c; mod only).
// "# death: P<v> citizen ..." for every citizen killed (both sides): where (tiles from the nearest drop site), what it
// was doing, the killer (player, type, class), the victim's own soldiers within 10 tiles, the killer side's soldiers
// within 8 and its citizens within ED_CIT_R.
// The killer itself is not known at the kill statistics call (0x617780: vf28's attacker argument and its register are
// reused by then) - the line names the likeliest unit of the killer's player within 12 tiles: the nearest soldier,
// ship or aircraft, else a citizen of its within ED_CIT_R (they fight as militia), else the nearest building that
// shoots (defence_stats: a tower, a fortress - not a Town Center, whose attack is 0), else any other armed unit - none
// with no attack (a transport), none aboard. Citizens
// and buildings that can't shoot were candidates once, the citizens never and every building always: on planetfall
// 26 builders killed by another AI's citizens fighting as militia were put down to its Town Center (2026-12-06).
#define ED_CIT_R 3
// Mines (in the # eco line): the stone / gold / iron sites the AI knows (its towns' site lists, player +0xB50, as
// navy.c navy_nodes) - m<R>n mines within 12 tiles of a drop site (not granaries), m<R>slots their worker slots (table
// value 0x16 a mine), m<R>g their gatherers (0x52E5F7), m<R>far gatherers at mines farther out, m<R>nd known mines
// (active zone, explored) on the base's continent with no drop site within 12 tiles. The zones are the map's, shared
// by all players, and 0x52E5F7 counts every player's gatherers: m<R>far is mostly the other side's miners at its own
// mines, m<R>g at mines near one's own drop sites nearly all one's own.
// Spending (in the # eco line): every unit of the player in the minute's scan that wasn't there at the last one (by
// the unit's id, +0x60 - by address until 2026-10-22, and a unit new in a dead one's memory went uncounted, as the heap
// happened to reuse it: two runs of the same game differed by one now and then) - trained citizens (tc) and soldiers (ts, army families) and their prices (unit_cost, econ.c): citizens' food
// (tcF), soldiers' food (tsF) and other resources (tsX). Units trained and killed within the same minute are missed.
// "# soldier costs:" once a game: every land soldier type with an attack and its price F/W/S/G/I (the food-free ones
// are what an early army could be made of without taking the citizens' food).
internal struct eco_dead { unsigned n, town, near_, far_, army, bld, ship, air, cit, unk; } g_eco_dead[PLAYER_SLOTS];
internal uint32_t g_eco_t[PLAYER_SLOTS];

#define ECO_IDS 8192
internal uint32_t g_eco_ids[PLAYER_SLOTS][2][ECO_IDS];   // the units of the last scan and of this one (ids, open addressing)
internal unsigned g_eco_nids[PLAYER_SLOTS], g_eco_cur[PLAYER_SLOTS];
internal struct eco_spend { unsigned tc, ts, tcF, tsF, tsX; } g_eco_sp[PLAYER_SLOTS];
internal int g_eco_costs_logged;

internal void gather_new_game(void);   // GATHERERS' TIME, below
internal void ecolog_new_game(void) {
    memset(g_eco_dead, 0, sizeof g_eco_dead); memset(g_eco_t, 0, sizeof g_eco_t);
    memset(g_eco_ids, 0, sizeof g_eco_ids); memset(g_eco_nids, 0, sizeof g_eco_nids); memset(g_eco_sp, 0, sizeof g_eco_sp);
    g_eco_costs_logged = 0;
    gather_new_game();
}
internal int eco_in(uint32_t *t, uint32_t id, int add) {   // 1 when id is in t (add: put it there)
    for (unsigned k = 0, h = (id * 2654435761u) % ECO_IDS; k < ECO_IDS; k++, h = (h + 1) % ECO_IDS) {
        if (t[h] == id) return 1;
        if (!t[h]) { if (add) t[h] = id; return 0; }
    }
    return 0;
}
internal int eco_new_id(unsigned pi, uint32_t id) {   // 1 when id wasn't in the last scan; this scan remembers it
    uint32_t *cur = g_eco_ids[pi][g_eco_cur[pi]], *last = g_eco_ids[pi][g_eco_cur[pi] ^ 1];
    if (!id || g_eco_nids[pi] >= ECO_IDS * 3 / 4) return 0;
    if (!eco_in(cur, id, 1)) g_eco_nids[pi]++;
    return !eco_in(last, id, 0);
}
internal void eco_soldier_costs(ee_player *pl) {   // once a game: the land soldiers' prices
    if (g_eco_costs_logged) return;
    g_eco_costs_logged = 1;
    os_lock_enter(&g_lock);
    fprintf(g_log, "# soldier costs: type F/W/S/G/I:");
    for (int t = 0; t < G_TYPES_N; t++) {
        if (!land_soldier(t) || soldier_score(t) <= 0) continue;
        fprintf(g_log, " %d %d/%d/%d/%d/%d", t, unit_cost(pl, t, 2), unit_cost(pl, t, 3), unit_cost(pl, t, 4), unit_cost(pl, t, 5), unit_cost(pl, t, 6));
    }
    fputc('\n', g_log);
    os_lock_leave(&g_lock);
}
struct eco_mines { int n[7], slots[7], g[7], far_[7], nd[7]; };
internal void eco_mines(ee_player *pl, struct eco_mines *c) {
    memset(c, 0, sizeof *c);
    static ee_unit *seen[1024];
    int ns = 0;
    unsigned cap = table_value(0x16);
    drops_cached(pl);
    unsigned pi = (unsigned)pidx(pl);
    int base_reg = -1;   // the base's continent
    {   ee_civ_mgr *cm = player_get_civ_mgr(pl); ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
        ivec2 b = bm ? build_mgr_get_base(bm) : iv2(-10000, -10000);
        if (b.x != -10000 && b.y != -10000) base_reg = (short)map_area(b, 2); }
    ee_zone **tb = player_get_zones_begin(pl); ee_zone **te = player_get_zones_end(pl);
    for (int t = 0; tb && tb + t < te && t < 256; t++) {
        ee_zone *town = tb[t];
        void **sb = town ? zone_get_sites_begin(town) : NULL, **se = town ? zone_get_sites_end(town) : NULL;
        for (int k = 0; sb && sb + k < se && k < 4096; k++) {
            ee_unit *st = sb[k];
            int r = st ? unit_get_resource(st) : 0, j;
            if (r < 4 || r > 6 || unit_get_amount(st) <= 0) continue;   // stone, gold, iron with something left
            for (j = 0; j < ns && seen[j] != st; j++) ;
            if (j < ns) continue;
            if (ns < 1024) seen[ns++] = st;
            ivec2 pos = unit_get_tile(st);
            unsigned g = site_gatherers(st);
            int dd = drop_nearest(pi, pos, 0, NULL);
            if (dd <= 144) { c->n[r]++; c->slots[r] += (int)cap; c->g[r] += (int)g; }
            else c->far_[r] += (int)g;
            if (dd > 144 && zone_get_active(town) && explored_by(st, pl)) {
                // known, explored, no drop site within 12 tiles, on the base's continent
                if (base_reg < 0 || (short)map_area(pos, 2) == base_reg) c->nd[r]++;
            }
        }
    }
}

// Food sources (in the # eco line): the food list's gatherers by what they gather - fo forage (berry bushes, res_forage_bush),
// fh hunt (animals: food units of class +0x4C4 0x11 - Deer, Goat, Ostrich, Elephant ...; the carcass too), ff fields
// (b_farm), fb fishing boats (CLS_NAVAL_CITIZEN), fx anything else. The hunt list (rm +0x88: built once at the AI's start
// (0x48D263 -> 0x48B778) from the world's food units of class 0x11, sorted by distance, pruned of the dead every 15 s;
// fish, class 0x12, go to rm +0x98): hl its entries with food left, hlF their food, hl15 / hl30 those within 15 / 30
// tiles of a drop site (not granaries). Animals on the map (grid, class 0x11, food left): an all, an30 within 30 tiles
// of a drop site, anF30 their food, anNew30 those within 30 that are not in the hunt list (born or come later - the
// game never adds them). Forage (the sites of every zone, res_forage_bush, food left): fsN / fsF within 30 tiles, fsN20 / fsF20
// within site_max_distance of the base (what wild_food counts). Fish: fish / fishF in rm +0x98. Fields: fld all,
// fldOK finished.
internal const char *eco_goal(ee_unit *u, int *res);
struct eco_food { int fo, fh, ff, fb, fx, hl, hlF, hl15, hl30, an, an30, anF30, anNew30, fsN, fsF, fsN20, fsF20, fish, fishF, fld, fldOK; };
internal int eco_drop_d2(ee_player *pl, int x, int y) {   // squared tiles to the nearest drop site for everything
    return drop_nearest((unsigned)pidx(pl), iv2(x, y), 0, NULL);
}
internal void eco_food(ee_player *pl, ee_resource_mgr *rm, struct eco_food *f) {
    memset(f, 0, sizeof *f);
    if (!rm) return;
    drops_cached(pl);
    uint8_t *list = resource_mgr_list_at(rm, 2);
    for (unsigned k = 0, first = deque_front(list), n = deque_count(list); k < n && k < 1024; k++) {
        ee_unit *u = deque_at(list, first + k);
        ee_unit_type *td = u ? unit_get_type_data(u) : NULL;
        if (!td || !unit_alive(u)) continue;
        int res;
        if (strcmp(eco_goal(u, &res), "gather")) continue;
        if (unit_type_get_class_id(td) == CLS_NAVAL_CITIZEN) f->fb++;
        else if (res == UT(RES_FORAGE_BUSH)) f->fo++;
        else if (is_field_type(res)) f->ff++;
        else {
            ee_goal *g = unit_get_goal(u);
            ee_unit *s = goal_get_site(g);
            ee_unit_type *st = s ? unit_get_type_data(s) : NULL;
            if (st && unit_type_get_family(st) == 0x11) f->fh++; else f->fx++;
        }
    }
    void **hb = resource_mgr_get_hunt_begin(rm), **he = resource_mgr_get_hunt_end(rm);
    for (void **h = hb; hb && h < he && h - hb < 4096; h++) {
        ee_unit *a = *h;
        if (!a || !unit_get_valid(a) || unit_get_amount(a) <= 0) continue;
        f->hl++; f->hlF += unit_get_amount(a);
        int d2 = eco_drop_d2(pl, unit_get_x(a), unit_get_y(a));
        if (d2 <= 225) f->hl15++;
        if (d2 <= 900) f->hl30++;
    }
    void **qb = resource_mgr_get_fish_begin(rm), **qe = resource_mgr_get_fish_end(rm);
    for (void **h = qb; qb && h < qe && h - qb < 4096; h++)
        if (*h && unit_get_amount(*h) > 0) { f->fish++; f->fishF += unit_get_amount(*h); }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (!td || unit_get_resource(u) != 2 || unit_get_amount(u) <= 0 || unit_type_get_family(td) != 0x11) continue;
        f->an++;
        if (eco_drop_d2(pl, unit_get_x(u), unit_get_y(u)) > 900) continue;
        f->an30++; f->anF30 += unit_get_amount(u);
        void **h = hb;
        while (hb && h < he && *h != u) h++;
        if (!hb || h >= he) f->anNew30++;
    }
    ee_civ_mgr *cm = player_get_civ_mgr(pl); ee_build_mgr *bm = cm ? civ_mgr_get_build_mgr(cm) : NULL;
    int bx = bm ? build_mgr_get_base_x(bm) : -10000, by = bm ? build_mgr_get_base_y(bm) : -10000;
    ee_zone **zb = player_get_zones_begin(pl); ee_zone **ze = player_get_zones_end(pl);
    for (int z = 0; zb && zb + z < ze && z < 256; z++) {
        ee_zone *zone = zb[z];
        void **sb = zone ? zone_get_sites_begin(zone) : NULL, **se = zone ? zone_get_sites_end(zone) : NULL;
        for (int k = 0; sb && sb + k < se && k < 4096; k++) {
            ee_unit *st = sb[k]; ee_unit_type *td = st ? unit_get_type_data(st) : NULL;
            if (!td || unit_get_resource(st) != 2 || unit_type_get_id(td) != UT(RES_FORAGE_BUSH) || unit_get_amount(st) <= 0) continue;
            int x = unit_get_x(st), y = unit_get_y(st);
            if (eco_drop_d2(pl, x, y) <= 900) { f->fsN++; f->fsF += unit_get_amount(st); }
            if (bx != -10000 && ivec2_dist2(iv2(x, y), iv2(bx, by)) < g_site_max_dist * g_site_max_dist) { f->fsN20++; f->fsF20 += unit_get_amount(st); }
        }
    }
    void *um = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    for (int fk = 0; fk < UT_FIELDS_N; fk++) {   // THE FIELD LINE
    uint8_t *fq = type_list(um, field_type(fk));
    for (unsigned k = 0, first = fq ? deque_front(fq) : 0, n = fq ? deque_count(fq) : 0; k < n && k < 512; k++) {
        ee_unit *fl = deque_at(fq, first + k);
        if (!fl) continue;
        f->fld++;
        if (unit_is_built(fl)) f->fldOK++;
    }
    }
}

internal const char *eco_goal(ee_unit *u, int *res) {   // what a citizen does; res: the gather site's type id (or -1)
    ee_goal *g = unit_get_goal(u);
    *res = -1;
    if (!g) return "none";
    if (goal_is_location(g)) return "walk";
    if (goal_is_attack(g)) return "attack";
    const char *n = rtti_name(g);
    if (!strcmp(n, "EEUGGather@@")) {
        ee_unit *s = goal_get_site(g);
        ee_unit_type *td = s ? unit_get_type_data(s) : NULL;
        if (td) *res = unit_type_get_id(td);
        return "gather";
    }
    if (!strcmp(n, "EEUGBuildRepair@@")) return "build";
    if (!strcmp(n, "EEUGLoadTransport@@")) return "load";
    return "other";
}

// GATHERERS' TIME: what a citizen brings and where its minute goes, humans and computer players alike ("# gather:" every
// GT_LOG a line per player and resource). Every GT_LOOK each citizen (and fishing boat) with a gather goal is one of:
// work (at its resource, standing), out (on its way there again from the drop site), trip (on its way to a site it has
// not worked at yet: sent there), back (carrying, on its way to the drop site), wait (standing with its goal's waiting
// flag: no free place - the flag alone says nothing, the game sets it on whoever is over 6 tiles off and has its waiting
// area to walk to first, 0x610BB6), held (carrying but standing: at the drop site, or stuck). n the gatherers on
// average, dug a minute of one (its load's growth), rate the same of its working time alone, brought what arrived in the
// stock a minute of one (the game's own bonus for citizens inside the Settlement, Town Center, Capitol or Granary in it),
// bonus brought over dug, load the mean load delivered, dist the tiles from the resource to its nearest drop site.
// "fish" are the fishing boats (their catch arrives as food: brought and bonus are the food line's, both together).
// "# gather wait:" a line per player and resource with waiting ones: the share of the waiting looks at a site whose
// places (table value 0x16) its own gatherers fill (full), others' and its own together (shared), with places left
// (room - the citizen finds no way to them), at a field (field: one place); near those within 2 tiles of the site, far
// beyond 6; long those waiting for over a minute, and one of them as an example.
// "# gather sent:" the new sites given in that time: how many, the mean tiles to them, and by where the citizen came from
// (number / mean tiles): alive (it worked at another site of the same resource that has some left), gone (that one is
// used up), other (another resource's site), fresh (building, idle, just trained, sent home by its safety ...).
#define GT_LOOK 500
#define GT_LOG 300000
#define GT_MEM 65536   // a hash by serial of the last look: GT_PROBE places tried, the longest unseen one given up
#define GT_PROBE 16
internal struct gt_unit { int id, amount, res; uint32_t wait_t, t; int site, worked; ivec2 at; float x, y; } g_gt_mem[GT_MEM];
internal struct gt_sum { int looks, work, out, trip, sent[4], sent_d[4], back, wait, held, dug, loads, load_sum; float dist; int w_full, w_shared, w_room, w_field, w_near, w_far, w_long, w_n; char ex[96]; } g_gt[PLAYER_SLOTS][7];
internal int g_gt_got[PLAYER_SLOTS][7];
internal uint32_t g_gt_t, g_gt_log, g_gt_n;
internal void gather_new_game(void) {
    memset(g_gt_mem, 0, sizeof g_gt_mem); memset(g_gt, 0, sizeof g_gt);
    memcpy(g_gt_got, g_gathered, sizeof g_gt_got);
    g_gt_t = g_gt_log = g_gt_n = 0;
}
internal void gather_write(uint32_t now) {
    static const char *nm[7] = { "", "fish", "food", "wood", "stone", "gold", "iron" };
    float min = (float)(now - g_gt_log) / 60000.0f;
    os_lock_enter(&g_lock);
    for (int i = 1; i <= PLAYERS_MAX; i++) {
        ee_player *pl = game_player(i);
        for (int r = 1; pl && r < 7; r++) {
            struct gt_sum *s = &g_gt[i][r];
            int got = g_gathered[i][r] - g_gt_got[i][r];
            if (!s->looks) continue;
            float n = (float)s->looks / (float)(g_gt_n ? g_gt_n : 1), k = 100.0f / (float)s->looks, cm = n * min;
            fprintf(g_log, "# gather: P%d %s at %.1f min: %s n=%.1f dug=%.1f rate=%.1f brought=%.1f bonus=%.2f work=%.0f out=%.0f trip=%.0f back=%.0f "
                    "wait=%.0f held=%.0f load=%.1f dist=%.1f epoch=%d\n", i, player_is_human(pl) ? "human" : "computer", now / 60000.0, nm[r],
                    (double)n, (double)((float)s->dug / cm), s->work ? (double)((float)s->dug / (cm * (float)s->work / (float)s->looks)) : 0.0,
                    (double)((float)got / cm), s->load_sum ? (double)got / (double)s->load_sum : 0.0, (double)(k * (float)s->work),
                    (double)(k * (float)s->out), (double)(k * (float)s->trip), (double)(k * (float)s->back), (double)(k * (float)s->wait), (double)(k * (float)s->held),
                    s->loads ? (double)s->load_sum / (double)s->loads : 0.0, (double)(s->dist / (float)s->looks), current_epoch(pl));
            int sn = s->sent[0] + s->sent[1] + s->sent[2] + s->sent[3], sd = s->sent_d[0] + s->sent_d[1] + s->sent_d[2] + s->sent_d[3];
            if (sn) {
                fprintf(g_log, "# gather sent: P%d %s at %.1f min: %s sent=%d tiles=%.1f", i, player_is_human(pl) ? "human" : "computer", now / 60000.0, nm[r], sn, (double)sd / sn);
                static const char *from[4] = { "alive", "gone", "other", "fresh" };
                for (int j = 0; j < 4; j++) fprintf(g_log, " %s=%d/%.1f", from[j], s->sent[j], s->sent[j] ? (double)s->sent_d[j] / s->sent[j] : 0.0);
                fputc('\n', g_log);
            }
            if (!s->w_n) continue;
            float wk = 100.0f / (float)s->w_n;
            fprintf(g_log, "# gather wait: P%d %s at %.1f min: %s full=%.0f shared=%.0f room=%.0f field=%.0f near=%.0f far=%.0f long=%.0f | %s\n",
                    i, player_is_human(pl) ? "human" : "computer", now / 60000.0, nm[r], (double)(wk * (float)s->w_full), (double)(wk * (float)s->w_shared),
                    (double)(wk * (float)s->w_room), (double)(wk * (float)s->w_field), (double)(wk * (float)s->w_near), (double)(wk * (float)s->w_far),
                    (double)(wk * (float)s->w_long), s->ex);
        }
    }
    os_lock_leave(&g_lock);
    memset(g_gt, 0, sizeof g_gt); memcpy(g_gt_got, g_gathered, sizeof g_gt_got);
    g_gt_log = now; g_gt_n = 0;
}
internal struct gt_unit *gather_unit(int id) {
    uint32_t h = (uint32_t)id * 2654435761u >> 16;
    struct gt_unit *old = NULL;
    for (uint32_t k = 0; k < GT_PROBE; k++) {
        struct gt_unit *m = &g_gt_mem[(h + k) % GT_MEM];
        if (m->id == id) return m;
        if (!old || m->t < old->t) old = m;
    }
    return old;
}
internal void gather_look(uint32_t now) {
    if (g_gt_t && now >= g_gt_t && now - g_gt_t < GT_LOOK) return;
    if (!g_gt_t || now < g_gt_t) { gather_new_game(); g_gt_log = now; }
    g_gt_t = now ? now : 1;
    g_gt_n++;
    static struct drop d[PLAYER_SLOTS][512];   // its own list: drops_cached would renew the AIs' at other times than they do
    static int dn[PLAYER_SLOTS];
    if (g_gt_n % 20 == 1) for (int i = 1; i <= PLAYERS_MAX; i++) dn[i] = game_player(i) ? drop_sites(game_player(i), d[i], 512) : 0;
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        int t = unit_type_get_id(it.td), pi = unit_owner_index(u);
        if (pi < 1 || pi > PLAYERS_MAX || !unit_alive(u) || (!is_citizen_type(t) && !is_fishing_boat(t))) continue;
        ee_goal *g = unit_get_goal(u);
        if (!g || !goal_is_gather(g)) continue;
        int id = unit_get_serial(u), amount = unit_get_amount(u);
        struct gt_unit *m = gather_unit(id);
        ee_unit *site = goal_get_site(g);
        vec3 p = unit_get_pos(u);
        int res = is_fishing_boat(t) ? 1 : site ? unit_get_resource(site) : m->id == id ? m->res : 0;
        uint32_t wait_t = 0;
        int sid = site ? unit_get_serial(site) : m->id == id ? m->site : 0, worked = m->id == id && m->site == sid && m->worked;
        ivec2 at = site ? unit_get_tile(site) : m->at;
        if (site && res >= 1 && res < 7 && now - g_gt_log > 2 * GT_LOOK && (m->id != id || m->site != sid)) {   // sent to a site
            int why = m->id != id || now - m->t > 5000 ? 3 : m->res != res ? 2 : 1, d2 = ivec2_dist2(at, unit_get_tile(u));
            if (why == 1) {
                ee_map *map = game_map();
                ee_unit *old = map ? unit_by_id(m->site) : NULL;
                if (old && unit_alive(old) && unit_get_amount(old) > 0) why = 0;
            }
            g_gt[pi][res].sent[why]++; g_gt[pi][res].sent_d[why] += (int)(sqrtf((float)d2) + 0.5f);
        }
        if (res >= 1 && res < 7 && m->id == id && m->res == res) {
            struct gt_sum *s = &g_gt[pi][res];
            const eeug_gather *eg = (const eeug_gather *)g;
            float dx = p.x - m->x, dy = p.y - m->y;
            int moved = dx * dx + dy * dy > 0.0025f;
            s->looks++;
            if (eeug_gather_get_waiting(eg) && !moved) {
                s->wait++;
                wait_t = m->wait_t ? m->wait_t : now;
                if (site) {
                    int all = (int)site_gatherers(site), own = 0, cap = (int)table_value(0x16), st = unit_type_id(site);
                    ivec2 sp = unit_get_tile(site), up = unit_get_tile(u);
                    int d2 = ivec2_dist2(sp, up);
                    for (struct grid_it b = grid_it_box(sp.x, sp.y, 8, 1); grid_it_next(&b); )   // its own at work there
                        if (unit_owner_index(b.u) == pi && unit_get_goal(b.u) && goal_is_gather(unit_get_goal(b.u)) && goal_get_site(unit_get_goal(b.u)) == site
                            && !eeug_gather_get_waiting((const eeug_gather *)unit_get_goal(b.u))) own++;
                    s->w_n++;
                    if (is_field_type(st)) s->w_field++;
                    else if (own >= cap) s->w_full++;
                    else if (all >= cap) s->w_shared++;
                    else s->w_room++;
                    if (d2 <= 4) s->w_near++;
                    if (d2 > 36) s->w_far++;
                    if (now - wait_t > 60000) s->w_long++;
                    if ((s->w_n & 63) == 1) _snprintf(s->ex, sizeof s->ex - 1, "type %d at %d,%d: %d there, %d own; one at %d,%d since %u s", st, sp.x, sp.y, all, own, up.x, up.y, (now - wait_t) / 1000);
                }
            }
            else if (eeug_gather_get_waiting(eg) || eeug_gather_get_gathering(eg)) { if (!moved) { s->work++; worked = 1; } else if (worked) s->out++; else s->trip++; }
            else if (moved) s->back++;
            else s->held++;
            if (amount > m->amount) s->dug += amount - m->amount;
            else if (amount < m->amount) { s->loads++; s->load_sum += m->amount; }
            int d2 = 0x7FFFFFFF;
            for (int k = 0; res > 1 && k < dn[pi]; k++) if (!d[pi][k].food || res == 2) { int q = ivec2_dist2(d[pi][k].p, at); if (q < d2) d2 = q; }
            if (d2 < 40000) s->dist += sqrtf((float)d2);
        }
        *m = (struct gt_unit){ id, amount, res, wait_t, now, sid, worked, at, p.x, p.y };
    }
    if (now - g_gt_log >= GT_LOG) gather_write(now);
}
internal void ecolog_tick(ee_player *pl, uint32_t now) {
    if (!g_autotest || !g_log || !pl) return;
    gather_look(now);
    unsigned idx = (unsigned)pidx(pl);
    if (now >= g_eco_t[idx] && now / 60000 == g_eco_t[idx] / 60000 && g_eco_t[idx]) return;
    g_eco_t[idx] = now ? now : 1;
    void *cm = player_get_civ_mgr(pl), *ump = cm ? civ_mgr_get_unit_mgr(cm) : NULL;
    ee_resource_mgr *rm = cm ? civ_mgr_get_resource_mgr(cm) : NULL;
    int cit = 0, gat[7] = { 0 }, build = 0, walk = 0, att = 0, load = 0, other = 0, none = 0, idle0 = 0;
    for (int r = 0; rm && r < 7; r++) {   // the resource lists (deques): who gathers for which resource, list 0 idle
        uint8_t *list = resource_mgr_list_at(rm, r);
        for (unsigned k = 0, first = deque_front(list), n = deque_count(list); k < n && k < 1024; k++) {
            ee_unit *u = deque_at(list, first + k);
            if (!u || !unit_alive(u)) continue;
            int res;
            const char *g = eco_goal(u, &res);
            if (!strcmp(g, "gather")) gat[r]++;
            else if (r == 0 && !strcmp(g, "none")) idle0++;
        }
    }
    for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {   // every citizen on the map
        ee_unit *u = it.u;
        ee_unit_type *td = it.td;
        if (unit_get_owner(u) != pl || !unit_alive(u) || !is_citizen_type(unit_type_get_id(td))) continue;
        cit++;
        int res;
        const char *g = eco_goal(u, &res);
        if (!strcmp(g, "build")) build++;
        else if (!strcmp(g, "walk")) walk++;
        else if (!strcmp(g, "attack")) att++;
        else if (!strcmp(g, "load")) load++;
        else if (!strcmp(g, "other")) other++;
        else if (!strcmp(g, "none")) none++;
    }
    {   // units new since the last look: trained citizens and soldiers and what they cost
        int first = !g_eco_t[idx] || now < 30000;   // the first look: the starting units
        g_eco_cur[idx] ^= 1;
        memset(g_eco_ids[idx][g_eco_cur[idx]], 0, sizeof g_eco_ids[idx][0]);
        g_eco_nids[idx] = 0;
        struct eco_spend *sp = &g_eco_sp[idx];
        for (struct grid_it it = grid_it_all(1); grid_it_next(&it); ) {
            ee_unit *u = it.u;
            ee_unit_type *td = it.td;
            if (unit_get_owner(u) != pl || !unit_alive(u)) continue;
            int t = unit_type_get_id(td), fam = unit_type_get_class_id(td), is_cit = is_citizen_type(t);
            if (!is_cit && !is_army_family(fam)) continue;
            if (!eco_new_id(idx, ((uint32_t)unit_get_serial(u))) || first) continue;
            if (is_cit) { sp->tc++; sp->tcF += (unsigned)unit_cost(pl, t, 2); }
            else {
                sp->ts++; sp->tsF += (unsigned)unit_cost(pl, t, 2);
                for (int r = 3; r < 7; r++) sp->tsX += (unsigned)unit_cost(pl, t, r);
            }
        }
    }
    eco_soldier_costs(pl);
    struct eco_mines mn;
    eco_mines(pl, &mn);
    struct eco_food fd;
    eco_food(pl, rm, &fd);
    struct eco_spend *sp = &g_eco_sp[idx];
    struct eco_dead *d = &g_eco_dead[idx];
    os_lock_enter(&g_lock);
    fprintf(g_log, "# eco: P%u at %u min: cit=%d gF=%d gW=%d gS=%d gG=%d gI=%d g0=%d build=%d walk=%d attack=%d load=%d other=%d none=%d "
            "idle0=%d soldiers=%d pop=%d cap=%d inprod=%d cdead=%u cd_town=%u cd_near=%u cd_far=%u cd_army=%u cd_bld=%u "
            "cd_ship=%u cd_air=%u cd_cit=%u cd_unk=%u refused=%u tc=%u tcF=%u ts=%u tsF=%u tsX=%u mSn=%d mSslots=%d mSg=%d mSfar=%d "
            "mGn=%d mGslots=%d mGg=%d mGfar=%d mIn=%d mIslots=%d mIg=%d mIfar=%d mSnd=%d mGnd=%d mInd=%d "
            "fo=%d fh=%d ff=%d fb=%d fx=%d hl=%d hlF=%d hl15=%d hl30=%d an=%d an30=%d anF30=%d anNew30=%d fsN=%d fsF=%d fsN20=%d fsF20=%d fish=%d fishF=%d fld=%d fldOK=%d refR=%u refH=%u refW=%u\n",
            idx, now / 60000, cit, gat[2], gat[3], gat[4], gat[5], gat[6], gat[0], build, walk, att, load, other, none, idle0,
            army_size(pl), player_population(pl, 1, 0),
            unit_limit(pl), ump ? unit_mgr_get_in_production(ump) : -1,
            d->n, d->town, d->near_, d->far_, d->army, d->bld, d->ship, d->air, d->cit, d->unk, is_vanilla(pl) ? 0u : g_site_refused[idx],
            sp->tc, sp->tcF, sp->ts, sp->tsF, sp->tsX, mn.n[4], mn.slots[4], mn.g[4], mn.far_[4], mn.n[5], mn.slots[5], mn.g[5],
            mn.far_[5], mn.n[6], mn.slots[6], mn.g[6], mn.far_[6], mn.nd[4], mn.nd[5], mn.nd[6],
            fd.fo, fd.fh, fd.ff, fd.fb, fd.fx, fd.hl, fd.hlF, fd.hl15, fd.hl30, fd.an, fd.an30, fd.anF30, fd.anNew30, fd.fsN, fd.fsF, fd.fsN20, fd.fsF20, fd.fish, fd.fishF, fd.fld, fd.fldOK, g_site_why[idx][0], g_site_why[idx][1], g_site_why[idx][2]);
    os_lock_leave(&g_lock);
}

// a unit of v killed by k (diplo.c hook_kill_stat, n 3 = a unit): citizens only
// "# boat death: P<v> ..." for every fishing boat sunk: what sank it, and how far the cover was - the owner's nearest
// tower and dock, the nearest land, its warships and the killer's near (the player: "without navy or strong coastal
// defences the fishing will be impossible")
internal void eco_boat_death(ee_unit *dead, int k, int v, const char *what) {
    ee_player *pl = unit_get_owner(dead);
    void *kp = player_at(k);
    int x = unit_get_x(dead), y = unit_get_y(dead), tower = -1, dock = -1, hosp = -1, land = -1, own = 0, foe = 0, best = 0x7FFFFFFF;
    ee_unit *att = NULL;
    for (struct grid_it it = grid_it_box(x, y, 15, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *t = it.td;
        if (!t || !unit_alive(u) || !unit_on_map(u)) continue;
        ee_player *o = unit_get_owner(u);
        int ux = unit_get_x(u) - x, uy = unit_get_y(u) - y, d2 = ux * ux + uy * uy, d = (int)sqrtf((float)d2);
        int fam = unit_type_get_class_id(t), id = unit_type_get_id(t);
        if (o == pl && is_tower_type(id) && (tower < 0 || d < tower)) tower = d;
        if (o == pl && id == UT(B_DOCK) && (dock < 0 || d < dock)) dock = d;
        if (o == pl && id == UT(B_HOSPITAL) && (hosp < 0 || d < hosp)) hosp = d;
        if (o == kp && d2 < best && d2 <= 225 && fam != CLS_NAVAL_CITIZEN && fam != CLS_LAND_CITIZEN && fam != CLS_AMBIENT && fam != CLS_RESOURCE) { best = d2; att = u; }
        if (fam != CLS_NAVAL && fam != CLS_SUBMERGED_NAVAL) continue;
        if (o == pl && d2 <= 100) own++;
        else if (o == kp && d2 <= 64) foe++;
    }
    for (int r = 1; r <= 12 && land < 0; r++)
        for (int dx = -r; dx <= r && land < 0; dx++)
            for (int dy = -r; dy <= r && land < 0; dy += (abs(dx) == r ? 1 : 2 * r))
                if (area_id(iv2(x + dx, y + dy), 2) && !area_id(iv2(x + dx, y + dy), 1)) land = r;
    os_lock_enter(&g_lock);
    fprintf(g_log, "# %s death: P%d at %.1f min at %d,%d by P%d (nearest: type %d class %d at %d tiles); own tower %d, dock %d, land %d tiles; "
            "own warships within 10: %d, the killer's within 8: %d; Hospital %d\n", what, v, game_time() / 60000.0, x, y, k,
            unit_type_id(att), att ? unit_type_get_class_id(unit_get_type_data(att)) : -1,
            att ? (int)sqrtf((float)best) : -1, tower, dock, land, own, foe, hosp);
    os_lock_leave(&g_lock);
}
internal void eco_death(ee_unit *dead, int k, int v) {
    if (!g_autotest || !g_log || !dead) return;
    ee_unit_type *td = unit_get_type_data(dead);
    ee_player *pl = unit_get_owner(dead);
    if (td && pl && is_fishing_boat(unit_type_get_id(td))) { eco_boat_death(dead, k, v, "boat"); return; }
    if (!td || !pl || !is_citizen_type(unit_type_get_id(td))) return;
    int x = unit_get_x(dead), y = unit_get_y(dead), dist = -1;
    ivec2 dd;
    if (nearest_drop(pl, iv2(x, y), 1, &dd)) dist = (int)sqrtf((float)ivec2_dist2(dd, iv2(x, y)));
    int res;
    const char *goal = eco_goal(dead, &res);
    int own = 0, foe = 0, fcit = 0, best = 0x7FFFFFFF, best_d2 = 0;
    ee_unit *att = NULL;   // the killer's likeliest unit
    void *kp = player_at(k);
    for (struct grid_it it = grid_it_box(x, y, 12, 1); grid_it_next(&it); ) {
        ee_unit *u = it.u;
        ee_unit_type *t = it.td;
        if (!t || !unit_alive(u)) continue;
        ee_player *o = unit_get_owner(u);
        int ux = unit_get_x(u) - x, uy = unit_get_y(u) - y, d2 = ux * ux + uy * uy;
        int fam = unit_type_get_class_id(t), cit = fam == CLS_LAND_CITIZEN || is_citizen_type(unit_type_get_id(t));
        if (o == kp && cit && d2 <= ED_CIT_R * ED_CIT_R && unit_on_map(u)) fcit++;   // (not aboard: a transport's)
        if (o == kp && d2 <= 144 && fam != CLS_NAVAL_CITIZEN && fam != CLS_AMBIENT && fam != CLS_RESOURCE && unit_on_map(u)) {
            float r, a;
            // soldiers, ships, aircraft first; then a citizen beside it; then a building that shoots; then the rest -
            // what has an attack (the Space Transport beside the place it landed on was named before)
            int armed = unit_type_get_attack(t) > 0;
            int sc = cit ? (d2 <= ED_CIT_R * ED_CIT_R ? 500 + d2 : -1) : class_is_building(fam) ? (defence_stats(u, &r, &a) ? 1000 + d2 : -1) :
                     !armed ? -1 : is_army_family(fam) ? d2 : 2000 + d2;
            if (sc >= 0 && sc < best) { best = sc; best_d2 = d2; att = u; }
        }
        if (!is_army_family(fam)) continue;
        if (o == pl && d2 <= 100) own++;
        else if (o == kp && d2 <= 64) foe++;
    }
    int atype = unit_type_id(att), acls = att ? unit_type_get_class_id(unit_get_type_data(att)) : -1;
    struct eco_dead *d = &g_eco_dead[pslot(v)];
    d->n++;
    if (dist >= 0 && dist <= 6) d->town++; else if (dist >= 0 && dist <= 15) d->near_++; else d->far_++;
    // the killer's class (+0x4B4): 2 / 19 / 24 / 25 buildings and towers (as the kill statistics count them), ships
    // 4 / 10 / 18 / 21, aircraft 3 / 7 / 17
    if (!att) d->unk++;
    else if (acls == CLS_LAND_CITIZEN || is_citizen_type(atype)) d->cit++;
    else if (acls == 2 || acls == 19 || acls == 24 || acls == 25 || acls == 29) d->bld++;
    else if (acls == 4 || acls == 10 || acls == 18 || acls == 21) d->ship++;
    else if (acls == 3 || acls == 7 || acls == 17) d->air++;
    else d->army++;
    os_lock_enter(&g_lock);
    fprintf(g_log, "# death: P%d citizen at %.1f min at %d,%d, %d tiles from a drop site, %s (site type %d), by P%d (nearest: type %d class %d at %d tiles); "
            "own soldiers within 10: %d, the killer's within 8: %d, the killer's citizens within %d: %d\n", v, game_time() / 60000.0, x, y, dist, goal,
            res, k, atype, acls, att ? (int)sqrtf((float)best_d2) : -1, own, foe, ED_CIT_R, fcit);
    os_lock_leave(&g_lock);
}
