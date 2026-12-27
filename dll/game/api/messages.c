// THE MESSAGES (the commands players send each other) AND THE LOCKSTEP SERVER: fields, functions, hooks.

// FIELDS
internal inline LONG server_get_waiting(const ee_server *srv) { return FIELD(srv, of_server_waiting, LONG); }     // +0x94 messages waiting
// +0x1B4 / +0x1B8 the steps a second at most / at least, +0x1FB its current pace

// MESSAGES (the commands players send each other through the server): the sender's message id at +0xA (every
// message's: EEMessage's from, under each message's own name - load_msg_get_from)
// a tribute (EEMPayTribute): food +0x10, gold +0x14, iron +0x18, stone +0x1C, wood +0x20; to player +0x24
// a chat line (EEMInGameChat): its text, a UString at +0x10 (the characters at its +4)
internal inline const char *chat_msg_get_text(const ee_chat_msg *msg) { return FIELD(FIELD_AT(msg, of_chat_msg_text), 4, const char *); }
// a selection (EEMSelectUnits): the selection +0x10 (player_select), its unit ids +0x14 .. +0x18, +0x134 a flag
internal inline uint32_t *select_msg_get_ids_end(const ee_select_msg *msg) { return FIELD(msg, of_select_msg_ids_begin + 0x4, uint32_t *); }
// a load into a transport (EEMLoadTransport): the transport's id +0x10, a unit's +0x14 (-1: the player's selection)
// an unload (EEMUnloadTransport): the tile clicked +0x14, +0x18 (the selected transports' unload point)
// the two made by hand in zeroed memory, the fields their Executes read (transports.c's test: executed, never sent; from: msg_as_begin's)
internal inline void load_msg_make(ee_load_msg *msg, int from, unsigned transport, int unit) {
    load_msg_set_from(msg, (int8_t)from);
    FIELD(msg, of_load_msg_transport, unsigned) = transport;
    FIELD(msg, of_load_msg_unit, int) = unit;
}
internal inline void unload_msg_make(ee_unload_msg *msg, int from, int x, int y) {
    unload_msg_set_from(msg, (int8_t)from);
    FIELD(msg, of_unload_msg_x, int) = x;
    FIELD(msg, of_unload_msg_y, int) = y;
}
// a move (EEMPathTo, the right-click's; vtable 0x824D84, 0x20 bytes): the target +0x14, +0x18 (floats), +0x10 the
// facing of a drag, +0x1C / +0x1D the move goal's +0x30 / +0x31 (1, 1 for a plain click), +0x1E queued (shift),
// +0x1F together: the goal's +0x33, with it the group (EEActiveGroup +0xB6, set by its hand-out 0x5DD436) moves its
// members at the group's speed (+0x70: their average, at most the slowest one's x the settings table's 0x31) instead
// of each its type's - a plain click sends 0. The Execute splits the selection into a group per kind and hands each
// the move.
internal inline void path_msg_make(ee_path_msg *msg, int from, float x, float y, int together, int queued) {
    *(uintptr_t *)msg = vt_eem_path_to;   // carried out through it (msg_execute) as the game does: hooks of its slot see it
    path_msg_set_from(msg, (int8_t)from);
    FIELD(msg, of_path_msg_x, float) = x;
    FIELD(msg, of_path_msg_y, float) = y;
    FIELD(msg, of_path_msg_goal_30, uint8_t) = 1;
    FIELD(msg, of_path_msg_goal_31, uint8_t) = 1;
    FIELD(msg, of_path_msg_queued, uint8_t) = (uint8_t)queued;
    FIELD(msg, of_path_msg_together, uint8_t) = (uint8_t)together;
}
// the move forced (1, a plain move) or not (0: an attack-move - the goal's +0x30)
internal inline void path_msg_set_forced(ee_path_msg *msg, int forced) { FIELD(msg, of_path_msg_goal_30, uint8_t) = (uint8_t)forced; }
// is it a move (the server's send sees every kind of message)
internal inline int msg_is_path_to(const ee_msg *msg) { return msg && *(const uintptr_t *)msg == vt_eem_path_to; }
// the right-click's orders on a unit (0x18 bytes, made in zeroed memory as path_msg_make, carried out through their
// vtables: msg_execute): an attack (EEMAttackUnit), a gathering (EEMGatherResource), a repair (EEMRepairUnit) - the
// target's id, queued (shift); a load into a transport or a building (EEMLoadTransport: load_msg_make, unit -1)
internal inline void attack_msg_make(ee_attack_msg *msg, int from, unsigned target, int queued) {
    *(uintptr_t *)msg = vt_eem_attack_unit;
    attack_msg_set_from(msg, (int8_t)from);
    attack_msg_set_target(msg, target);
    attack_msg_set_queued(msg, (uint8_t)queued);
}
internal inline void gather_msg_make(ee_gather_msg *msg, int from, unsigned target, int queued) {
    *(uintptr_t *)msg = vt_eem_gather_resource;
    gather_msg_set_from(msg, (int8_t)from);
    gather_msg_set_target(msg, target);
    gather_msg_set_queued(msg, (uint8_t)queued);
}
internal inline void repair_msg_make(ee_repair_msg *msg, int from, unsigned target, int queued) {
    *(uintptr_t *)msg = vt_eem_repair_unit;
    repair_msg_set_from(msg, (int8_t)from);
    repair_msg_set_target(msg, target);
    repair_msg_set_queued(msg, (uint8_t)queued);
}
// the right-click's on an airport with aircraft selected (EEMReturnToBase): those of the selection in the air get
// the target as their home and turn for it (keep 0)
internal inline void rebase_msg_make(ee_rebase_msg *msg, int from, unsigned target) {
    *(uintptr_t *)msg = vt_eem_return_to_base;
    rebase_msg_set_from(msg, (int8_t)from);
    rebase_msg_set_target(msg, target);
    rebase_msg_set_keep(msg, 0);
}
internal inline void load_msg_set_vtable(ee_load_msg *msg) { *(uintptr_t *)msg = (uintptr_t)data_messages_vt_msg_load; }
// A message the mod makes and carries out for player pl itself, never sent (an AI army's move): the game carries a
// message out for EEWorld::player(its from), the first player whose msg_id is that one - and every computer player has
// 0xFF, so the second computer player's orders moved the first one's selection and its own units stood (pathtest.scn,
// 2026-11-11: P3's move went to a unit of P2's). Between msg_as_begin and msg_as_end pl has an id nobody else has, 0xE0 +
// its index (none is sent with it), which begin returns for the message's from; end gives its own back.
internal int8_t g_msg_as_was;
internal inline int msg_as_begin(ee_player *pl) {
    g_msg_as_was = player_get_msg_id(pl);
    player_set_msg_id(pl, (int8_t)(0xE0 + player_get_index(pl)));
    return player_get_msg_id(pl);
}
// THE PC'S SELECTION KEPT (the player 2026-11-17: "when selecting an unit from an unselected player, the unit often
// loses focus after a second or two (no health bar or details pannel) i stay in the players view"): such an order is
// the game's own on a selection of pl's, which msg_as_select puts in the place of pl's selection. Where pl is this PC's
// player - godview's or playas' switch, the AI played as deciding on - that selection is what the player clicked: kept
// there, given back at msg_as_end.
#define MSG_SEL_KEEP 1024
internal uint32_t g_msg_sel_kept[MSG_SEL_KEEP];
internal int g_msg_sel_n = -1;   // -1: none kept
internal ee_player *g_msg_sel_pl;
// THE PLAYER'S ORDERS FIRST (the player 2026-11-22: "giving commands rarely works, there is already a task priority
// system, there should be a player priority above all else where my commands go"): a unit this PC ordered while it
// plays as another player (godmode's switch: engine/godmode.c, god_srv_send) is the player's for PC_HOLD from its last
// order - none of the AI's orders reaches it: unit_goal (ai/attack.c), the claims (ai/claims.c: refused, held by "the
// player"), a free citizen (ai/econ.c citizen_free), the builders (ai/build.c), the group orders (msg_as_select below
// leaves it out of the selection). The order comes from the UI's thread, before the simulation carries it out on the
// sender's selection: the send only counts it (pc_ordered), the simulation's thread takes the units then - the PC
// player's selection at the first look after (pc_held), never while msg_as_select holds the AI's own selection there.
#define PC_N 2048
#define PC_HOLD 120000
struct pc_entry { ee_unit *u; int id; uint32_t until; };
internal struct pc_entry g_pc[PC_N];
internal volatile LONG g_pc_pend;   // orders sent from the UI's thread, their units not taken yet
internal unsigned g_pc_orders, g_pc_units, g_pc_kept;   // orders taken, units held by them, AI orders kept off
internal ee_player *g_pc_pl;   // whose selection the orders were carried out on
internal struct pc_entry *pc_find(ee_unit *u, int add) {
    int id = unit_get_serial(u);
    unsigned h = ((unsigned)id * 2654435761u) & (PC_N - 1);
    struct pc_entry *slot = NULL;
    for (int k = 0; k < 64; k++) {
        struct pc_entry *e = &g_pc[(h + (unsigned)k) & (PC_N - 1)];
        if (e->u == u && e->id == id) return e;
        if (!e->u && !slot) slot = e;
    }
    if (add && slot) { slot->u = u; slot->id = id; }
    return add ? slot : NULL;
}
internal int pc_live(const struct pc_entry *e, uint32_t now) {   // (until - now: a game before had a later clock)
    return e->u && unit_get_serial(e->u) == e->id && unit_get_hp(e->u) > 0 && now < e->until && e->until - now <= PC_HOLD;
}
// the UI's thread: an order of this PC's player sent (pl: the player it plays as)
internal void pc_ordered(ee_player *pl) { g_pc_pl = pl; os_atomic_inc(&g_pc_pend); }
internal void pc_take(void) {
    if (!g_pc_pend || g_msg_sel_n >= 0) return;   // (msg_as_select's own selection in place: the next look)
    os_atomic_xchg(&g_pc_pend, 0);
    ee_player *pl = g_pc_pl;
    void *grp = pl ? player_get_selected_group(pl) : NULL;
    if (!grp) return;
    uint32_t now = game_time();
    g_pc_orders++;
    for (unsigned i = 0, n = group_count(grp); i < n; i++) {
        ee_unit *u = group_get(grp, i);
        struct pc_entry *e = u ? pc_find(u, 1) : NULL;
        if (!e) continue;
        e->until = now + PC_HOLD;
        g_pc_units++;
    }
}
// 1: u is the player's (its order stands) - the AI orders it not
internal int pc_held(ee_unit *u) {
    pc_take();
    if (!u || !g_pc_units) return 0;
    struct pc_entry *e = pc_find(u, 0);
    if (!e) return 0;
    if (pc_live(e, game_time())) { g_pc_kept++; return 1; }
    memset(e, 0, sizeof *e);
    return 0;
}
internal void pc_reset(void) { memset(g_pc, 0, sizeof g_pc); g_pc_units = 0; os_atomic_xchg(&g_pc_pend, 0); }
// sel ({ -, first id, end }: the ids msg_as_select puts in place) without the player's units
internal void pc_unselect(void *sel) {
    uint32_t **s = (uint32_t **)sel;
    if (!g_pc_units || !s[1]) return;
    uint32_t *w = s[1];
    for (uint32_t *r = s[1]; r < s[2]; r++) {
        ee_unit *u = object_by_id(*r);
        if (!u || !pc_held(u)) *w++ = *r;
    }
    s[2] = w;
}
internal inline void msg_as_select(ee_player *pl, void *sel) {
    pc_unselect(sel);
    g_msg_sel_n = -1;
    void *grp = pl && pl == game_players()[local_player_index()] ? player_get_selected_group(pl) : NULL;
    if (grp) {
        g_msg_sel_n = 0; g_msg_sel_pl = pl;
        for (unsigned i = 0, n = group_count(grp); i < n && g_msg_sel_n < MSG_SEL_KEEP; i++) {
            ee_unit *u = group_get(grp, i);
            if (u) g_msg_sel_kept[g_msg_sel_n++] = (uint32_t)unit_get_serial(u);
        }
    }
    player_select(pl, sel);
}
// A COMPUTER PLAYER'S SELECTION EMPTIED: the game's placement test (can_place_game's per-tile test, AoC 0x64F264) asks
// of a player with something selected that the tile lie in an area its first selected unit reaches - a computer
// player's selection is emptied by the game only at its gatherers' drop-off check (dropoff_check's first act), and
// msg_as_select left the order's units selected there. A player without a gatherer kept them: the player's planetfall
// save (29 minutes, no town), P2's Space Transport selected - every tile of every land refused, a Town Center "no room"
// at every place the founding settled on and no other building either; and an AI's group order on one island made its
// next lay on another refused until a gatherer of its delivered. Emptied after the mod's orders (msg_as_end) and before
// every look of its (eeaimod.c: a save's selection too) - a computer player's alone, not the player's at this PC (kept:
// THE PC'S SELECTION KEPT)
internal inline void ai_selection_clear(ee_player *pl) {
    void *grp = pl && player_get_computer(pl) && pl != game_players()[local_player_index()] ? player_get_selected_group(pl) : NULL;
    if (!grp || !group_count(grp)) return;
    static uint32_t none;
    uint32_t *sel[3] = { NULL, &none, &none };
    player_select(pl, sel);
}
internal inline void msg_as_end(ee_player *pl) {
    player_set_msg_id(pl, g_msg_as_was);
    if (g_msg_sel_n < 0 || g_msg_sel_pl != pl) { ai_selection_clear(pl); return; }
    uint32_t *sel[3] = { NULL, g_msg_sel_kept, g_msg_sel_kept + g_msg_sel_n };
    g_msg_sel_n = -1;
    player_select(pl, sel);
}
// the game start (EEMStartLoading): +0x14 the game's seed

// FUNCTIONS
// the network messages: executed (the originals of diplo.c's hooks), a chat line built in mem, one sent to everyone
internal inline void server_send_all(ee_server *net, void *msg) {
    ((void (__thiscall *)(void *, void *, int))(*(void ***)net)[value_messages_slot_server_send])(net, msg, 0xFF);
}
// this PC's order counter moved by d (EEServer order_seq_host_now / order_seq_client_now: what its orders are stamped
// with, a selection it sends raising it by one first - EEMessage.order_seq)
internal inline void server_order_seq_add(ee_server *net, int d) {
    if (((char (__thiscall *)(void *))(*(void ***)net)[value_messages_slot_server_is_host])(net))
        server_set_order_seq_host_now(net, (uint8_t)(server_get_order_seq_host_now(net) + d));
    else server_set_order_seq_client_now(net, (uint8_t)(server_get_order_seq_client_now(net) + d));
}
// this PC's order counter as it is: a message stamped with it was sent after this PC's last selection
internal inline uint8_t server_order_seq_now(ee_server *net) {
    return ((char (__thiscall *)(void *))(*(void ***)net)[value_messages_slot_server_is_host])(net) ? server_get_order_seq_host_now(net) : server_get_order_seq_client_now(net);
}
// a cheat message built in mem (game_new(value_messages_size_cheat_msg))
internal inline void *msg_chat_alloc(void) { return game_new(value_messages_size_msg_chat); }
internal inline void *msg_cheat_alloc(void) { return game_new(value_messages_size_cheat_msg); }
// a chat line from the local player, as the chat box sends it: every PC shows it to those the sender's chat reaches
// (its EEPlayer.chat_to then: the recipients' messages sent before it are carried out before it)
internal inline void chat_send(const char *text) {
    ee_server *net = game_server();
    if (!net) return;
    __attribute__((aligned(8))) uint8_t u[GAME_STRING_ROOM];
    wstring_init(u);
    wstring_set(u, text);
    void *msg = msg_chat_alloc();
    if (msg) {
        chat_msg_init(msg, u);
        server_send_all(net, msg);
    }
    wstring_free(u);
}
// the local player's chat recipients, as the chat form's choice (type: 0 everyone, 1 the allies, 2 the enemies, 3 those
// ticked) and the diplomacy screen's ticks (a player ticked or not) send them - every PC sets the sender's
// EEPlayer.chat_to / chat_to_player when it carries them out
internal inline void chat_type_send(int type) {
    ee_server *net = game_server();
    ee_chat_type_msg *m = net ? game_new(size_eem_select_player_chat_type) : NULL;
    if (m && chat_type_msg_init(m, type)) server_send_all(net, m);
}
internal inline void chat_pick_send(int player, int on) {
    ee_server *net = game_server();
    ee_chat_pick_msg *m = net ? game_new(size_eem_select_custom_player_for_chat) : NULL;
    if (m && chat_pick_msg_init(m, player, (char)on)) server_send_all(net, m);
}
// the selection: its unit ids packed into a message (the original of select.c's hook), a double-click's message built,
// carried out on the player, the selected group's count (the group's vtable)
// a selection message made as the lasso makes one (game_new, init with its kind, the derived kind's vtable): kind 0x4F
// adds its ids to the sender's selection, 0x50 toggles them (select.c's messages after a big selection's first)
internal inline ee_select_msg *select_msg_new(const float *rect, int type, int kind) {
    ee_select_msg *m = (ee_select_msg *)game_new(size_eem_select_units);
    if (!m) return NULL;
    select_msg_init(m, (float *)rect, type, kind);
    if (kind == 0x4F) *(uintptr_t *)m = vt_eem_add_units_to_selected_group;
    else if (kind == 0x50) *(uintptr_t *)m = vt_eem_add_and_remove_units_from_selected_group;
    return m;
}

// a click's selection of the unit id sent from this PC, as the UI's click does (EEMSelectUnit; godmode.c); 0 not sent
internal inline int select_unit_msg_send(unsigned id) {
    ee_server *net = game_server();
    ee_select_unit_msg *m = net ? (ee_select_unit_msg *)game_new(size_eem_select_unit) : NULL;
    if (!m) return 0;
    select_unit_msg_construct(m, id);
    server_send_all(net, m);
    return 1;
}

// a selection of the units ids sent from this PC, as the unit cards' control-click sends one (EEMSelectTheseUnits: the
// constructor copies them from a runtime-library vector - here one over ids); 0 not sent
internal inline int select_these_send(const uint32_t *ids, unsigned n) {
    ee_server *net = game_server();
    ee_select_these_msg *m = net ? (ee_select_these_msg *)game_new(size_eem_select_these_units) : NULL;
    if (!m) return 0;
    const uint32_t *vec[4] = { NULL, ids, ids + n, ids + n };
    select_these_msg_construct(m, (void *)vec);
    server_send_all(net, m);
    return 1;
}

// the right-click's on a mine (target: its id) and on a silo, as the mouse makes them (the kinds and the 0x18 bytes of
// both builds' click handler), for server_send_all
internal inline ee_gather_msg *gather_msg_new(unsigned target) {
    ee_gather_msg *m = (ee_gather_msg *)game_new(0x18);
    if (!m) return NULL;
    msg_construct((ee_msg *)m, 0x51, 0);
    *(uintptr_t *)m = vt_eem_gather_resource;
    gather_msg_set_target(m, target);
    gather_msg_set_queued(m, 0);
    return m;
}
internal inline ee_farmers_msg *farmers_msg_new(unsigned silo) {
    ee_farmers_msg *m = (ee_farmers_msg *)game_new(0x18);
    if (!m) return NULL;
    msg_construct((ee_msg *)m, 0x8F, 0);
    *(uintptr_t *)m = vt_eem_smart_farmers;
    farmers_msg_set_silo(m, silo);
    farmers_msg_set_queued(m, 0);
    return m;
}

// the populate button's on a building (its id), as its click makes it (0x1C bytes, zeroed but for the ids)
internal inline ee_garrison_msg *garrison_msg_new(unsigned holder, unsigned unit) {
    ee_garrison_msg *m = (ee_garrison_msg *)game_new(0x1C);
    if (!m) return NULL;
    memset(m, 0, 0x1C);
    msg_construct((ee_msg *)m, 0x7B, 0);
    *(uintptr_t *)m = vt_eem_load_garrison;
    garrison_msg_set_holder(m, holder);
    garrison_msg_set_unit(m, unit);
    return m;
}

// the same made by hand in zeroed memory (0x1C bytes) for its Execute alone: executed, never sent (engine/work_places.c)
internal inline void garrison_msg_make(ee_garrison_msg *msg, int8_t from, unsigned holder, unsigned unit) {
    *(uintptr_t *)msg = vt_eem_load_garrison;
    garrison_msg_set_from(msg, from);
    garrison_msg_set_holder(msg, holder);
    garrison_msg_set_unit(msg, unit);
}

// a message that changes nothing of the game: a selection (a click's, a box's, shift's, control's, the deselect), a chat line, the
// speed - the only ones godview lets through from the UI (godmode.c god_srv_send)
internal inline int msg_changes_nothing(const ee_msg *m) {
    uintptr_t vt = *(const uintptr_t *)m;
    return vt == vt_eem_select_unit || vt == vt_eem_select_units || vt == vt_eem_add_units_to_selected_group ||
           vt == vt_eem_add_and_remove_units_from_selected_group || vt == vt_eem_unselect_all_units || vt == vt_eem_select_these_units ||
           vt == data_messages_vt_ingame_chat ||
           vt == data_messages_vt_game_speed;
}

// HOOKS
// the selection's packing into a message (select.c)
// the lockstep server's send (its vtable slot 6, on the live object: EEServer or EEClient) - the slot's previous
// function, NULL when not patched; two hooks chain (the second calls the first)
typedef void (__thiscall *server_send_fn)(ee_server *net, ee_msg *msg, int to);
// the send in the slot now: a hook's next, known before the hook is put in (another thread may send at once)
internal inline server_send_fn server_send_now(ee_server *net) { return (server_send_fn)((void **)*(void ***)net)[value_messages_slot_server_send]; }
internal inline server_send_fn patch_server_send(ee_server *net, server_send_fn h) {
    void **slot = &((void **)*(void ***)net)[value_messages_slot_server_send];
    DWORD old;
    if (!VirtualProtect(slot, 4, PAGE_READWRITE, &old)) return NULL;
    server_send_fn prev = (server_send_fn)*slot;
    *slot = (void *)h;
    VirtualProtect(slot, 4, old, &old);
    return prev;
}

// MESSAGES AND THE MENU (diplo.c)
internal inline int patch_msg_pay_tribute(tribute_msg_execute_fn h) { return patch_vtable(data_messages_vt_pay_tribute, value_messages_slot_msg_execute, (uintptr_t)fn_tribute_msg_execute, (void *)h); }
internal inline int patch_msg_ingame_chat(chat_msg_execute_fn h) { return patch_vtable(data_messages_vt_ingame_chat, value_messages_slot_msg_execute, (uintptr_t)fn_chat_msg_execute, (void *)h); }
internal inline int patch_speed_key(eeuiemg_change_game_speed_execute_fn h) { return patch_vtable(vt_eeuiemg_change_game_speed, slot_ui_event_execute, (uintptr_t)fn_eeuiemg_change_game_speed_execute, (void *)h); }
internal inline int patch_msg_game_speed(speed_msg_execute_fn h) { return patch_vtable(data_messages_vt_game_speed, value_messages_slot_msg_execute, (uintptr_t)fn_speed_msg_execute, (void *)h); }
internal inline int patch_msg_resign(resign_msg_execute_fn h) { return patch_vtable(data_messages_vt_resign, value_messages_slot_msg_execute, (uintptr_t)fn_resign_msg_execute, (void *)h); }
// the load and unload commands (transports.c)
internal inline int patch_msg_load(load_msg_execute_fn h) { return patch_vtable(data_messages_vt_msg_load, value_messages_slot_msg_execute, (uintptr_t)fn_load_msg_execute, (void *)h); }
internal inline int patch_msg_unload(unload_msg_execute_fn h) { return patch_vtable(data_messages_vt_msg_unload, value_messages_slot_msg_execute, (uintptr_t)fn_unload_msg_execute, (void *)h); }
// the gather, silo and populate commands (engine/work_places.c)
internal inline int patch_msg_garrison(garrison_msg_execute_fn h) { return patch_vtable(vt_eem_load_garrison, value_messages_slot_msg_execute, (uintptr_t)fn_garrison_msg_execute, (void *)h); }
internal inline int patch_msg_gather(gather_msg_execute_fn h) { return patch_vtable(vt_eem_gather_resource, value_messages_slot_msg_execute, (uintptr_t)fn_gather_msg_execute, (void *)h); }
internal inline int patch_msg_farmers(farmers_msg_execute_fn h) { return patch_vtable(vt_eem_smart_farmers, value_messages_slot_msg_execute, (uintptr_t)fn_farmers_msg_execute, (void *)h); }
// the stop and halt commands (groupmove.c: the stopped units leave their formations)
internal inline int patch_msg_stop(stop_msg_execute_fn h) { return patch_vtable(data_messages_vt_stop_group, value_messages_slot_msg_execute, (uintptr_t)fn_stop_msg_execute, (void *)h); }
// a stop of from's selected group made in mem (0x10 bytes) as the stop button's, for msg_execute (test/fleetmove.c
// fmove stop): its execute reads only the sender
internal inline ee_stop_msg *stop_msg_make(void *mem, int8_t from) {
    memset(mem, 0, 0x10);
    *(uintptr_t *)mem = data_messages_vt_stop_group;
    stop_msg_set_ref_count((ee_stop_msg *)mem, 1);
    stop_msg_set_for_slot((ee_stop_msg *)mem, 0xFF);
    stop_msg_set_from((ee_stop_msg *)mem, from);
    return (ee_stop_msg *)mem;
}
internal inline int patch_msg_halt(halt_msg_execute_fn h) { return patch_vtable(data_messages_vt_halt_group, value_messages_slot_msg_execute, (uintptr_t)fn_halt_msg_execute, (void *)h); }
// the game start message's execution (its vtable slot 10: it seeds the simulation's generator)
internal inline int patch_start_exec(start_msg_execute_fn h) { return patch_code32(data_messages_start_vtbl_exec, (uintptr_t)fn_start_msg_execute, (uint32_t)(uintptr_t)h); }

// THE MOD'S OWN MESSAGE (kind value_messages_kind_free_first, one the game's factory has none of): what one PC
// decides and every PC must carry out alike - the host's AI talk, the language model's decisions (in multiplayer the
// model runs on the host). A message of the game's in every respect but its class: EEMessage's construct, the game's
// operator new, the network's header (ExportHeader / ImportHeader), sent through the lockstep server like a player's
// command and executed on every PC, the sender's too, at the step it is scheduled for. Its vtable is the chat's (sent
// while paused, as talk is) with EEMessage's destructor (it owns nothing: its bytes are in it) and its own export,
// size, import, execute and name; its factory takes the kind's place in NEMessage::sConstructors (mod_msg_register:
// right after the game fills the table, once at the program's start - mod_msg_install -, so a message can come in a
// multiplayer lobby too; again at every game start). The payload: a subject (who handles it - each
// subject's handler, mod_msg_on), the bytes' count, the bytes. The sender is its originating slot (msg_get_from: the
// network sets it - a message can't name another; single player: 0xFE). About 512 bytes a turn leave one PC, the rest
// in later turns, in order (docs/engine-notes.md "Network messages").
#define MOD_MSG_MAX 480
// the subjects: test/testcmd.c `modmsg` (the message itself tested); a multiplayer host's Age of AI map options at
// its Start (engine/mapgen.c); a PC's fingerprint of its build and settings in a multiplayer lobby, the host's values
// for a PC whose differ (engine/mp_settings.c); a host's Age of AI game rules at its Start (engine/game_rules.c)
enum { MOD_MSG_TEST, MOD_MSG_MAP_OPTIONS, MOD_MSG_FINGERPRINT, MOD_MSG_HOST_VALUES, MOD_MSG_TREATY, MOD_MSG_GAME_RULES };
struct mod_msg { uint8_t base[0x10]; uint8_t subject, spare; uint16_t n; uint8_t data[MOD_MSG_MAX]; };
typedef void (*mod_msg_fn)(int from_slot, const uint8_t *data, int n);
internal mod_msg_fn g_mod_msg_on[16];
internal void *g_mod_msg_vt[13];   // [0] EEMessage's RTTI locator, then the 12 slots (the object points at [1])
internal unsigned g_mod_msg_bad;   // received with a subject nobody handles, or a count too large (corrupt)
internal inline uint32_t msg_export_header(void *m, uint8_t *buf) { return ((uint32_t (__thiscall *)(void *, uint8_t *))*(void **)messages_iat_export_header_at())(m, buf); }
internal inline uint32_t msg_import_header(void *m, uint8_t *mem) { return ((uint32_t (__thiscall *)(void *, uint8_t *))*(void **)messages_iat_import_header_at())(m, mem); }
internal int __thiscall mod_msg_size(struct mod_msg *m) { return 4 + 4 + m->n; }   // the header, subject, spare, count, bytes
internal void __thiscall mod_msg_export(struct mod_msg *m, uint8_t **buf, int *size) {   // as EEMCheatCode's 0x4B4E9E
    int n = mod_msg_size(m);
    uint8_t *b = game_new((uintptr_t)n);
    *buf = b;
    if (!b) return;
    uint32_t h = msg_export_header(m, b);
    b[h] = m->subject;
    b[h + 1] = 0;
    memcpy(b + h + 2, &m->n, 2);
    memcpy(b + h + 4, m->data, m->n);
    *size = n;
}
internal void __thiscall mod_msg_import(struct mod_msg *m, uint8_t *mem) {
    uint32_t h = msg_import_header(m, mem);
    uint16_t n;
    m->subject = mem[h];
    memcpy(&n, mem + h + 2, 2);
    if (n > MOD_MSG_MAX) { n = 0; m->subject = 0xFF; }   // (corrupt: not carried out)
    m->n = n;
    memcpy(m->data, mem + h + 4, n);
}
internal void __thiscall mod_msg_execute(struct mod_msg *m) {
    mod_msg_fn f = m->subject < 16 ? g_mod_msg_on[m->subject] : NULL;
    if (f) f((uint8_t)msg_get_from((ee_msg *)m), m->data, m->n);
    else g_mod_msg_bad++;
}
internal const char *__thiscall mod_msg_name(struct mod_msg *m) { (void)m; return "eeaimod"; }
internal ee_msg *mod_msg_build(uint8_t *mem) {   // the factory (cdecl, as the game's message_build)
    struct mod_msg *m = game_new(sizeof *m);
    if (!m) return NULL;
    msg_construct((ee_msg *)m, 0xFF, 0);
    *(void ***)m = &g_mod_msg_vt[1];
    mod_msg_import(m, mem);
    return (ee_msg *)m;
}
// its vtable made and its factory in the table: at every game start, on every PC (a message can come at any step)
internal void mod_msg_register(void) {
    void **chat = (void **)messages_vt_ingame_chat_at(), **base = (void **)(uintptr_t)vt_ee_message;
    void **table = *(void ***)messages_iat_constructors_at();
    g_mod_msg_vt[0] = base[-1];
    for (int i = 0; i < 12; i++) g_mod_msg_vt[1 + i] = chat[i];
    g_mod_msg_vt[1 + 0] = base[0];
    g_mod_msg_vt[1 + slot_msg_export] = (void *)mod_msg_export;
    g_mod_msg_vt[1 + slot_msg_size] = (void *)mod_msg_size;
    g_mod_msg_vt[1 + slot_msg_import] = (void *)mod_msg_import;
    g_mod_msg_vt[1 + slot_msg_execute] = (void *)mod_msg_execute;
    g_mod_msg_vt[1 + slot_msg_name] = (void *)mod_msg_name;
    if (table) table[value_messages_kind_free_first] = (void *)mod_msg_build;
}
// the game's table filled (messages_functions.messages_register, its one call at the program's start) and the mod's
// kind put in after it - and at once, in case the table was filled before the mod was loaded (the fill overwrites it
// then, the hook puts it back): 1 hooked
internal void __cdecl hook_messages_register(void) {
    messages_register();
    mod_msg_register();
}
internal int mod_msg_install(void) {
    mod_msg_register();
    return patch_messages_register(hook_messages_register);
}
// the subject's handler (once, at the start: who carries the message out on every PC)
internal inline void mod_msg_on(int subject, mod_msg_fn f) { if (subject >= 0 && subject < 16) g_mod_msg_on[subject] = f; }
// a message sent to every PC, the bytes (n at most MOD_MSG_MAX) for the subject's handler: 0 not sent
internal int mod_msg_send(int subject, const void *data, int n) {
    ee_server *net = game_server();
    if (!net || subject < 0 || subject >= 16 || n < 0 || n > MOD_MSG_MAX || !g_mod_msg_vt[1]) return 0;
    struct mod_msg *m = game_new(sizeof *m);
    if (!m) return 0;
    msg_construct((ee_msg *)m, (uint8_t)value_messages_kind_free_first, 1);   // (sent also by a player out of the game, as chat)
    *(void ***)m = &g_mod_msg_vt[1];
    m->subject = (uint8_t)subject;
    m->spare = 0;
    m->n = (uint16_t)n;
    memcpy(m->data, data, (size_t)n);
    server_send_all(net, m);
    return 1;
}
