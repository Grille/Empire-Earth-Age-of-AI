// ONLY AS MANY AS THERE IS WORK FOR ([general] gather_places, default 1; the player 2026-12-26: "right clicking citizens
// on a silo already spreads them to fields, but it sends all selected ones, whether they can do something or not", "when
// right-clicking a silo (or a mine) it takes from the selected citizens what can be used, deselects them, and in the
// selection stays who has no job"). The game's two commands: a silo's (EEMSmartFarmers, a click on the silo or with
// several citizens on one of its fields) gives each citizen a free field of its 8 and walks the rest to the silo; a
// mine's (EEMGatherResource) sends everyone, those beyond its 6 places stand beside it and wait - a forage patch's too
// (the same command and places; the player, the same day: "this doesn't include food fields yet?"). Here only the free
// places are filled, each by the selected citizen nearest to it, and those citizens leave the selection; who is at work
// there already keeps at it and leaves it too. The rest stay selected and keep what they did: the next click gives them
// the next silo or mine, and an empty selection says everyone has work.
// THE POPULATE BUTTON THE SAME (the player, the same day: "the same should also work for the population button, remove
// the citizens that can populate the building to the next tier, but no more"): the game's command (EEMLoadGarrison) sends
// every selected citizen into the building, those beyond its room walk there for nothing. Its room is its type's
// capacity - a Settlement 5, then it is a Town Center: 15 in all, then a Capitol: 50, for the mines' bonus only; a
// Granary its improvement's - less those inside and those on their way (its garrison order's list).
// A place is taken by whoever has the order for it, not only who stands at it: the game counts a gatherer once he works
// (site_gatherers), so a second click while the first ones still walked gave their places away again. A field not built
// yet is a place for its builder, who farms it after; a Robotic Farm is none (it farms itself).
// Several citizens on a field itself: one silo beside it - the silo's command, the game's choice; none or two - the
// field's one place. The game's own command stays: for one citizen on a field, a field to be built, a tree, animals; a
// mine's or a patch's queued with shift; a selection without citizens; the mod's own orders (msg_as_begin: the scenario
// editor's).
// Both commands are carried out in the simulation on every PC, on the sender's selection (kept in step by the select
// messages) - so is this, the settings being the same on every PC of a multiplayer game (engine/mp_settings.c).
// Test: tests/probes/gather_places.eeai (pipe `clickwork`); "# work places:" lines.
// THOSE WHO NEVER GOT IN, SENT AGAIN (the player 2026-12-27: "when sending citizens to populate some end up just
// standing before the building instead of going in" - the log of that game: 8 sent into a Granary, 97 s later it had
// room for 3 again and nobody on the way; the 3 sent then went in, so did the one each two more Granaries lacked, one
// of them 21 s after its 8 were sent). The game's movement script gives a walk up in more than one way (generic
// movement.tai: PrepareToMove goes Idle after the goal's tries when no way is found, RepathAroundObstacle on a way
// round a unit not found; a citizen dropped so leaves the building's list too) - the builders' case is
// engine/buildretry.c's. With every selected citizen sent the surplus hid it; with only as many as there is room for,
// each one lost is a place left empty. So the citizens a populate click sent are watched (the safe point,
// work_places_tick): one standing idle without an order, not inside, and not in its player's selection again (the
// player has taken it up: a stop, a new order) gets the game's command once more while the building has room for it,
// WP_WAY_TRIES times at most - one with no way at all (tests/probes/populate.eeai's map has a citizen enclosed by
// trees: each try given up after 8 s) is left after them. Which of the script's ways the player's three went is not
// known: a block of four farmed Granaries with 43 citizens marched up and the button on each in turn let all 32 in on
// 6 game seeds, so did a clump standing right beside the fields (scratch probes) - the "sent again" line says where
// one stood and its last state, for the next time. Not kept in a save: one dropped after a load stays where it is.
// Test: tests/probes/populate_again.eeai (`clickwork drop` halts them).
#define WP_FIELDS 8
#define WP_WAY_TRIES 5   // each a walk the script gave up: 4-7 s
internal unsigned g_wp_clicks, g_wp_sent, g_wp_again, g_wp_gave_up;   // tests
// the citizens a populate click sent, until they are in or have another order: the building, how often sent again,
// and how the last look found it (its state, the waypoints left)
internal struct wp_way { uint32_t unit, holder, at; int tries; unsigned state; int wps; } *g_wp_way;
internal int g_wp_way_n;

internal int wp_citizen(ee_player *pl, ee_unit *u) {
    return u && unit_get_owner(u) == pl && unit_alive(u) && unit_on_map(u) && !unit_get_holder(u) && is_citizen_type(unit_type_id(u));
}
// the serial of the place u has the order to work at: its gathering's site (also on the way there or unloading), the
// building it builds; -1 none
internal int wp_order_at(ee_unit *u) {
    ee_goal *g = unit_get_goal(u);
    ee_unit *at = !g ? NULL : goal_is_gather(g) ? goal_get_site(g) : goal_is_build(g) ? goal_get_building(g) : NULL;
    return at ? unit_get_serial(at) : -1;
}
internal int wp_selected(void *grp, unsigned n, ee_unit *u) {
    for (unsigned i = 0; i < n; i++) if (group_get(grp, i) == u) return 1;
    return 0;
}
// how many work at a site of the gather command: a mine (stone, gold, iron) or a forage patch the game's 6, a field one;
// 0 empty or none of these
internal int wp_site_room(ee_unit *s) {
    int r = s && unit_get_amount(s) > 0 ? unit_get_resource(s) : 0;
    if ((r >= 4 && r <= 6) || (r == 2 && unit_type_id(s) == UT(RES_FORAGE_BUSH))) return (int)table_value(0x16);
    return r && field_farmed(unit_type_id(s)) ? 1 : 0;
}
internal void wp_way_note(ee_unit *u, ee_unit *holder, int again) {
    uint32_t id = (uint32_t)unit_get_serial(u);
    int k = 0;
    while (k < g_wp_way_n && g_wp_way[k].unit != id) k++;
    if (k == g_wp_way_n) {
        struct wp_way e = { id, 0, 0, 0, 0, 0 };
        list_add(g_wp_way, g_wp_way_n, e);
        if (k == g_wp_way_n) return;   // no memory: not watched
    }
    if (!again) g_wp_way[k].tries = 0;
    g_wp_way[k].holder = (uint32_t)unit_get_serial(holder);
    g_wp_way[k].at = game_time();
    g_wp_way[k].state = 0; g_wp_way[k].wps = 0;
}
enum wp_kind { WP_SILO, WP_SITE, WP_POPULATE };
internal const char *wp_name(ee_unit *s, enum wp_kind kind) {
    return kind == WP_SILO ? "a silo" : kind == WP_POPULATE ? unit_type_get_name(unit_get_type_data(s)) : field_farmed(unit_type_id(s)) ? "a field" : unit_get_resource(s) == 2 ? "a forage patch" : "a mine";
}

// the selection changed by a click is brought to the screen (its own copy, ui_group: the unit cards, the health bars, the
// next click), as the game does after a selection message (0x4B18C5) - and like it not while a newer selection of this
// PC's is on its way (sent, not carried out: the click's order counter is older): the screen shows that one already
internal void wp_show(ee_player *pl, ee_msg *click) {
    ee_server *net = game_server();
    void *ui = player_get_ui_group(pl);
    if (ui && net && pl == local_player() && msg_get_order_seq(click) == server_order_seq_now(net)) group_copy(ui, player_get_selected_group(pl));
}

// the click of pl's selection on a silo, a site (wp_site_room) or a building to populate: 0 the game's command. A site's
// and a building's are carried out by the game for those they are for (their marks and the answering voice)
internal int wp_click(ee_player *pl, ee_unit *site, ee_msg *click, enum wp_kind kind) {
    static ee_unit **cit;   // the selected citizens; job[i]: 1 has or gets a place
    static uint8_t *job;
    void *grp = player_get_selected_group(pl);
    unsigned n = grp ? group_count(grp) : 0;
    int nc = 0, nj = 0;
    for (unsigned i = 0; i < n; i++) {
        ee_unit *u = group_get(grp, i);
        if (!wp_citizen(pl, u)) continue;
        list_add(cit, nc, u);
        list_add(job, nj, 0);
    }
    if (!nc || nj != nc || (kind == WP_SITE && nc == 1 && field_farmed(unit_type_id(site)))) return 0;

    ee_unit *place[WP_FIELDS] = { NULL };   // the silo's fields; a site is one place for several
    int room[WP_FIELDS] = { 0 }, id[WP_FIELDS], np = 0;
    ee_goal *hold = kind == WP_POPULATE ? unit_get_goal(site) : NULL;   // its order: who is on the way
    if (kind != WP_SILO) {
        place[0] = site; np = 1;
        room[0] = kind == WP_SITE ? wp_site_room(site) : unit_type_get_garrison_capacity(unit_get_type_data(site)) - unit_get_garrisoned(site);
    }
    else {
        ivec2 c = unit_get_tile(site);
        FOR_PLAYER_UNITS(f, pl) {
            if (np >= WP_FIELDS) break;
            if (!field_farmed(unit_type_id(f)) || !unit_alive(f) || !unit_on_map(f)) continue;
            ivec2 p = unit_get_tile(f);
            int dx = abs(p.x - c.x), dy = abs(p.y - c.y);
            if ((dx != 0 && dx != 2) || (dy != 0 && dy != 2) || !(dx + dy)) continue;   // the game's 8 (0x636C0E)
            place[np] = f; room[np++] = 1;
        }
    }
    for (int k = 0; k < np; k++) id[k] = unit_get_serial(place[k]);

    // who has the order already: the others first (every player's - a mine is anyone's), then the selected ones, who
    // keep it as far as there is room. Not those there by this player's leave (a vassal's at a mine lent to it): they go
    for (int i = 1; i < PLAYER_SLOTS; i++) {
        if (kind == WP_SITE && g_site_guest && g_site_guest(pl, i, site)) continue;
        FOR_PLAYER_UNITS(u, game_player(i)) {
            int at = !is_citizen_type(unit_type_id(u)) || !unit_alive(u) ? -1 : kind != WP_POPULATE ? wp_order_at(u) : goal_garrison_awaits(hold, u) ? id[0] : -1;
            for (int k = 0; at != -1 && k < np; k++) if (id[k] == at && !wp_selected(grp, n, u)) room[k]--;
        }
    }
    int kept = 0, sent = 0;
    for (int i = 0; i < nc; i++) {
        int at = kind != WP_POPULATE ? wp_order_at(cit[i]) : goal_garrison_awaits(hold, cit[i]) ? id[0] : -1;
        for (int k = 0; at != -1 && k < np; k++) if (id[k] == at && room[k] > 0) { room[k]--; job[i] = 1; kept++; break; }
    }

    // the free places, the nearest pair of a citizen and a place first
    static ee_unit **go;   // the site's or building's
    int ngo = 0;
    for (;;) {
        int bi = -1, bk = -1, bd = 0;
        for (int k = 0; k < np; k++) {
            if (room[k] <= 0) continue;
            for (int i = 0; i < nc; i++) {
                if (job[i]) continue;
                int d = ivec2_dist2(unit_get_tile(cit[i]), unit_get_tile(place[k]));
                if (bi < 0 || d < bd) { bi = i; bk = k; bd = d; }
            }
        }
        if (bi < 0) break;
        room[bk]--; job[bi] = 1; sent++;
        if (kind != WP_SILO) list_add(go, ngo, cit[bi]);
        else send_to_field(place[bk], cit[bi]);   // built: he farms it; else he builds it, then farms it
    }

    // who stays selected: all but the citizens with a place (a soldier too)
    static ee_unit **rest;
    int nr = 0, delivered = 0;
    for (unsigned i = 0; i < n; i++) {
        ee_unit *u = group_get(grp, i);
        int has = 0;
        for (int k = 0; k < nc && !has; k++) has = cit[k] == u && job[k];
        if (u && !has) list_add(rest, nr, u);
        // one standing about with food in his hands brings it to the silo clicked (the game's did that too)
        if (u && !has && kind == WP_SILO && wp_citizen(pl, u) && !unit_get_goal(u) && unit_get_amount(u) > 0 && unit_get_resource(u) == 2) delivered += unit_drop_off(u);
    }
    if (ngo) {   // the game's command for those it is for
        group_clear(grp);
        for (int i = 0; i < ngo; i++) group_add(grp, go[i]);
        if (kind == WP_SITE) gather_msg_execute((ee_gather_msg *)click);
        else {
            garrison_msg_execute((ee_garrison_msg *)click);
            for (int i = 0; i < ngo; i++) wp_way_note(go[i], site, 0);   // THOSE WHO NEVER GOT IN
        }
    } else if (sent) player_answer_order(pl, group_get(grp, 0));
    if (ngo || nr != (int)n) {
        group_clear(grp);
        for (int i = 0; i < nr; i++) group_add(grp, rest[i]);
        wp_show(pl, click);
    }
    g_wp_clicks++;
    g_wp_sent += (unsigned)sent;
    if (g_log) fprintf(g_log, "# work places: P%d at %.2f min: %s at %d,%d - %d citizens of %u selected: %d sent, %d there already, %d stay selected (%d bring food)\n",
                       player_get_index(pl), game_time() / 60000.0, wp_name(site, kind), unit_get_x(site), unit_get_y(site), nc, n, sent, kept, nr, delivered);
    return 1;
}
// the player whose click a message is, as the game finds it (EEWorld::player: the first whose msg_id is the sender's -
// a PC's slot, 0xFE in single player, not the player's index); NULL the mod's own order (msg_as_begin's ids 0xE0 + index:
// a player it chose the units of)
internal ee_player *wp_sender(int8_t from) {
    if ((uint8_t)from >= 0xE0 && (uint8_t)from < 0xE0 + PLAYER_SLOTS) return NULL;
    for (int i = 1; i < PLAYER_SLOTS; i++) {
        ee_player *pl = game_player(i);
        if (pl && player_get_msg_id(pl) == from) return pl;
    }
    return NULL;
}
internal void __thiscall hook_wp_gather(ee_gather_msg *msg) {
    ee_player *pl = wp_sender(gather_msg_get_from(msg));
    ee_unit *site = pl && !gather_msg_get_queued(msg) ? object_by_id(gather_msg_get_target(msg)) : NULL;
    if (!site || !wp_site_room(site) || !wp_click(pl, site, (ee_msg *)msg, WP_SITE)) gather_msg_execute(msg);
}
internal void __thiscall hook_wp_farmers(ee_farmers_msg *msg) {
    ee_player *pl = wp_sender(farmers_msg_get_from(msg));
    ee_unit *silo = pl ? object_by_id(farmers_msg_get_silo(msg)) : NULL;
    if (!silo || unit_get_owner(silo) != pl || !wp_click(pl, silo, (ee_msg *)msg, WP_SILO)) farmers_msg_execute(msg);
}
internal void __thiscall hook_wp_garrison(ee_garrison_msg *msg) {
    ee_player *pl = wp_sender(garrison_msg_get_from(msg));
    ee_unit *b = pl ? object_by_id(garrison_msg_get_holder(msg)) : NULL;
    if (!b || unit_get_owner(b) != pl || !unit_alive(b) || unit_type_get_garrison_capacity(unit_get_type_data(b)) <= 0 ||
        !wp_click(pl, b, (ee_msg *)msg, WP_POPULATE)) garrison_msg_execute(msg);
}

// THOSE WHO NEVER GOT IN, SENT AGAIN: the game's command for u alone - its player's selection as it was after it
internal void wp_send_again(ee_player *pl, ee_unit *u, ee_unit *b) {
    static ee_unit **was;
    void *grp = player_get_selected_group(pl);
    unsigned n = grp ? group_count(grp) : 0;
    int nw = 0;
    if (!grp) return;
    for (unsigned i = 0; i < n; i++) list_add(was, nw, group_get(grp, i));
    if (nw != (int)n) return;
    group_clear(grp);
    group_add(grp, u);
    uint8_t mem[0x1C] = { 0 };   // executed, never sent
    garrison_msg_make((ee_garrison_msg *)mem, player_get_msg_id(pl), (unsigned)unit_get_serial(b), (unsigned)unit_get_serial(u));
    garrison_msg_execute((ee_garrison_msg *)mem);
    group_clear(grp);
    for (int i = 0; i < nw; i++) if (was[i]) group_add(grp, was[i]);
}
// the safe point (control.c's safe_point): the watched citizens looked at
internal void work_places_tick(void) {
    for (int i = 0; i < g_wp_way_n; ) {
        struct wp_way *e = &g_wp_way[i];
        ee_unit *u = unit_by_id(e->unit);
        ee_goal *g = u ? unit_get_goal(u) : NULL;
        int done = !u || !unit_alive(u) || !unit_on_map(u) || unit_get_holder(u) || (g && !goal_is_garrison(g));   // in, dead, another order
        if (!done && g) { e->state = unit_ai_state_id(u); e->wps = unit_get_waypoints_left(u); }
        else if (!done && unit_ai_state_id(u) == STATE_IDLE) {   // buildretry.c's: Idle
            ee_player *pl = unit_get_owner(u);
            void *grp = pl ? player_get_selected_group(pl) : NULL;
            ee_unit *b = unit_by_id(e->holder);
            ee_goal *hold = b ? unit_get_goal(b) : NULL;
            int room = !pl || !b || !unit_alive(b) || unit_get_owner(b) != pl || wp_selected(grp, grp ? group_count(grp) : 0, u) ? 0 :
                       unit_type_get_garrison_capacity(unit_get_type_data(b)) - unit_get_garrisoned(b);
            if (room > 0 && hold && goal_is_garrison(hold))   // less those really on their way (one given up may still be listed)
                for (ee_unit **p = garrison_goal_get_pending_first((const ee_garrison_goal *)hold); p && p < garrison_goal_get_pending_last((const ee_garrison_goal *)hold); p++)
                    if (*p && *p != u && unit_alive(*p) && unit_get_goal(*p) && goal_is_garrison(unit_get_goal(*p))) room--;
            done = room <= 0 || e->tries >= WP_WAY_TRIES;
            if (room > 0) {
                vec3 q = unit_get_pos(u);
                if (g_log) fprintf(g_log, "# work places: P%d at %.2f min: a citizen at %.1f,%.1f gave up its way into %s at %d,%d, %.1f s after it was sent (its last state %u, %d waypoints left) - %s\n",
                                   player_get_index(pl), game_time() / 60000.0, q.x, q.y, wp_name(b, WP_POPULATE), unit_get_x(b), unit_get_y(b), (game_time() - e->at) / 1000.0, e->state, e->wps,
                                   done ? "left there after its tries" : "sent again");
                if (done) g_wp_gave_up++;
                else {
                    int tries = e->tries + 1;
                    g_wp_again++;
                    wp_send_again(pl, u, b);
                    wp_way_note(u, b, 1);   // the list may have moved: by its unit again
                    for (int k = 0; k < g_wp_way_n; k++) if (g_wp_way[k].unit == (uint32_t)unit_get_serial(u)) { g_wp_way[k].tries = tries; i = k; }
                }
            }
        }
        if (done) g_wp_way[i] = g_wp_way[--g_wp_way_n];
        else i++;
    }
}
internal void work_places_new_game(void) { g_wp_way_n = 0; g_wp_again = g_wp_gave_up = 0; }

// pipe `clickwork silo|field|mine|forage|populate <x> <y> [r]`: the local player's units within r tiles of x, y selected (r
// 0 or none: the selection as it is) and its nearest silo or field, or the nearest mine or forage patch, to x, y
// right-clicked - or its nearest building with room for citizens populated by the button - the click's own messages, sent
// as the mouse sends them (a field's: the one without a silo's choice); `clickwork`: how many are selected, in the
// simulation and for the screen, and the citizens on their way into a building; `clickwork drop <x> <y> <r>`: those of
// them within r tiles of x, y halted where they are (THOSE WHO NEVER GOT IN's test)
internal ee_unit *wp_nearest(ee_player *pl, char what, ivec2 c) {
    ee_unit *best = NULL;
    int bd = 0;
    if (what == 's' || what == 'f' || what == 'g') {
        FOR_PLAYER_UNITS(u, pl) {
            int t = unit_type_id(u), d = ivec2_dist2(unit_get_tile(u), c);
            if ((what == 'f' ? field_farmed(t) : what == 'g' ? unit_is_built(u) && unit_type_get_garrison_capacity(unit_get_type_data(u)) > unit_get_garrisoned(u) :
                 t == UT(B_GRANARY) || t == UT(B_GRANARY_IMPROVED)) && unit_alive(u) && (!best || d < bd)) { best = u; bd = d; }
        }
        return best;
    }
    ee_tile *tile = map_tile_at(c.x, c.y);   // the one on that very tile first: it may be in no zone's list
    for (void *node = tile ? tile_get_objects(tile) : NULL; node; node = tilenode_get_next(node)) {
        ee_unit *o = tilenode_get_object(node);
        if (o && wp_site_room(o) > 1 && (unit_get_resource(o) == 2) == (what == 'p')) return o;
    }
    for (int i = 1; i < PLAYER_SLOTS; i++) {   // the mines are in no unit list: the zones' sites, every player's (a human's may be empty)
        ee_player *p = game_player(i);
        ee_zone **b = p ? player_get_zones_begin(p) : NULL, **e = p ? player_get_zones_end(p) : NULL;
        for (; b && b < e; b++) {
            void **s = *b ? zone_get_sites_begin(*b) : NULL, **se = *b ? zone_get_sites_end(*b) : NULL;
            for (; s && s < se; s++) {
                int d = wp_site_room(*s) > 1 && (unit_get_resource(*s) == 2) == (what == 'p') ? ivec2_dist2(unit_get_tile(*s), c) : -1;
                if (d >= 0 && (!best || d < bd)) { best = *s; bd = d; }
            }
        }
    }
    return best;
}
internal void cmd_clickwork(char *out, const char *args) {
    char what[12] = "";
    int x = 0, y = 0, r = 0, got = sscanf(args, "%11s %d %d %d", what, &x, &y, &r), silo = !strcmp(what, "silo");
    char kind = silo ? 's' : !strcmp(what, "field") ? 'f' : !strcmp(what, "mine") ? 'm' : !strcmp(what, "forage") ? 'p' : !strcmp(what, "populate") ? 'g' : 0;
    ee_player *pl = game_map() ? local_player() : NULL;
    ee_server *net = game_server();
    if (!pl || !net) { REPLY("error: no game\n"); return; }
    if (got < 1) {
        void *g = player_get_selected_group(pl), *ui = player_get_ui_group(pl);
        REPLY("selected %u, on the screen %u; %u clicks, %u sent; into a building: %d on the way, %u sent again, %u left after their tries\n", g ? group_count(g) : 0, ui ? group_count(ui) : 0, g_wp_clicks, g_wp_sent,
              g_wp_way_n, g_wp_again, g_wp_gave_up);
        return;
    }
    if (!strcmp(what, "drop") && got == 4) {   // a test's: who walks into a building there halted, as the script leaves one that gives up
        int nd = 0;
        FOR_PLAYER_UNITS(u, pl) {
            ee_goal *g = unit_get_goal(u);
            if (!g || !goal_is_garrison(g) || !wp_citizen(pl, u) || ivec2_dist2(unit_get_tile(u), iv2(x, y)) > r * r) continue;
            unit_halt(u);
            nd++;
        }
        REPLY("%d citizens on their way into a building halted\n", nd);
        return;
    }
    if (got < 3 || !kind) { REPLY("error: clickwork silo|field|mine|forage|populate <x> <y> [r], clickwork drop <x> <y> <r>\n"); return; }
    static uint32_t *ids;
    int n = 0;
    ivec2 c = iv2(x, y);
    ee_unit *best = wp_nearest(pl, kind, c);
    if (!best) { REPLY("error: no %s\n", what); return; }
    FOR_PLAYER_UNITS(u, pl)
        if (r > 0 && unit_moves(u) && unit_alive(u) && unit_on_map(u) && ivec2_dist2(unit_get_tile(u), c) <= r * r) list_add(ids, n, (uint32_t)unit_get_serial(u));
    if (r > 0 && !select_these_send(ids, (unsigned)n)) { REPLY("error: not selected\n"); return; }
    void *m = kind == 'g' ? (void *)garrison_msg_new((unsigned)unit_get_serial(best), n ? ids[0] : 0) : silo ? (void *)farmers_msg_new((unsigned)unit_get_serial(best)) : (void *)gather_msg_new((unsigned)unit_get_serial(best));
    if (!m) { REPLY("error: no message\n"); return; }
    server_send_all(net, m);
    REPLY("%d units selected, %s at %d,%d clicked\n", n, wp_name(best, silo ? WP_SILO : kind == 'g' ? WP_POPULATE : WP_SITE), unit_get_x(best), unit_get_y(best));
}

internal void work_places_install(void) {
    int on = g_set.gather_places, ok = on ? patch_msg_gather(hook_wp_gather) + patch_msg_farmers(hook_wp_farmers) + patch_msg_garrison(hook_wp_garrison) : 0;
    if (g_log) fprintf(g_log, "# work places: gather_places=%d (hooks %s)\n", on, !on ? "-" : ok == 3 ? "ok" : "FAILED");
}
