/// a message players send each other through the server (EEMessage, the base of every message: EEMPayTribute,
/// EEMInGameChat, EEMSelectUnits ...). Sent (EEServer slot 6) it is exported - the 4-byte header, then its payload -
/// and on every PC, the sender's too, made again from those bytes: NEMessage::ConvertMemoryToMessage (Low-Level
/// Engine.dll) calls the factory its kind has in NEMessage::sConstructors (messages.iat_constructors; the game's
/// message_build for kinds 0x41 .. 0xFD), which makes the object and imports the bytes; executed at the step it is
/// scheduled for. A kind of the mod's own: a factory in a free kind's place (messages.kind_free_first ..
/// kind_free_last) and a vtable of its own (game/api/messages.c).
[c_type("ee_msg"), vtable((ee)0x00824B0C, (aoc)0x00838AE8)]
unsafe struct EEMessage
{
    /// NEMessage's (Low-Level Engine.dll, the base of EEMessage): every constructor sets 1 (the DLL's 0x1000848C, EE's
    /// copy 0x404B58), holding it again adds one (NESynchronousServer::SendToAllAndWait, EEServer::vf27 0x4C3839)
    [offset(0x4), found(c)]
    uint32 ref_count;

    /// the message's type id (0x4E select, 0x67 load ...)
    [offset(0x8), found(c)]
    uint8 kind;

    /// NEMessage's: the slot it is for, 0xFF all (the DLL's GetForSpecificSlot / SetForSpecificSlot 0x100084C3 /
    /// 0x100084CB; EEServer::vf27 also tests 0xFE); every EE message is built with 0xFF
    [offset(0x9), found(c)]
    uint8 for_slot;

    /// NEMessage's originating slot (GetOriginatingSlot / SetOriginatingSlot): the sender's - every constructor sets
    /// 0xFF, the network the sending PC's slot (a message can't name another sender: the chat shows the player of it)
    [offset(0xA), found(c)]
    int8 from;

    /// vf0: the scalar deleting destructor - thiscall(msg, flags 1: freed); EEMessage's (0x4C04FA) for every message
    /// that owns nothing, the chat's its own (its text)
    [slot(0)]
    extern void* destroy(uint8 flags);

    /// vf1 (NEMessage's GetIsAvailableToSend; EEMessage's 0x401A2E): sent while the local player is in the game, or
    /// when sendable_when_out
    [slot(1)]
    extern char8 available_to_send();

    /// vf2: NEMessage's GetCanSendWhilePaused (32 of the game's messages say 1: 0x4B129C)
    [slot(2)]
    extern char8 can_send_while_paused();

    /// vf3: NEMessage's GetCountsTowardsPlayerInputThrottle
    [slot(3)]
    extern char8 counts_toward_throttle();

    /// vf4 / vf5: NEMessage's Get / SetSendToAllAndWaitMessageID
    [slot(4)]
    extern char8 get_wait_id(uint32* id);

    [slot(5)]
    extern void set_wait_id(uint32 id);

    /// vf6: its export - thiscall(msg, uint8** buf, int32* size): a new buffer of size() bytes (the game's operator
    /// new 0x683640), the header (messages.iat_export_header: 4 bytes), its payload (EEMCheatCode's 0x4B4E9E)
    [slot(6)]
    extern void export(uint8** buf, int32* size);

    /// vf7: its exported size, the header's 4 bytes and its payload's (EEMCheatCode: 0xD)
    [slot(7)]
    extern int32 size();

    /// vf8: its import - thiscall(msg, uint8* mem): the header (messages.iat_import_header) and its payload from the
    /// bytes (EEMCheatCode's 0x4B4F35)
    [slot(8)]
    extern void import(uint8* mem);

    /// vf9: 1 when other is the same request - only EEMLoadOrSaveGame's says so (0x4B8754: kind 0x9A, the same id at
    /// +0x10), every other message's 0 (0x4B6F21)
    [slot(9), guess]
    extern char8 same_as(EEMessage* other);

    /// vf10: the message carried out (EEMPathTo's and EEMLoadTransport's both builds)
    [slot(10)]
    extern void execute();

    /// vf11: its name for the debug output ("Cheat Code": EEMCheatCode's 0x4B4F2F)
    [slot(11)]
    extern char8* name();

    /// EEMessage(kind, sendable_when_out): ref_count 1, for_slot and from 0xFF, header_flags 0, EEMessage's vtable -
    /// every message's constructor and the factory call it first (message_build 0x4B1B31: (0xFF, 0), then the class's
    /// vtable and its import)
    [address((ee)0x00404B58, (aoc)0x004032A6)]
    extern void construct(uint8 kind, char8 when_out);

    /// NEMessage's constructor's fourth byte, the first of the 4-byte wire header (ExportHeader 0x1004D025: +0xB, +8,
    /// +9, +0xA); every EE message passes 0 and nothing reads it
    [offset(0xB), found(c), guess]
    uint8 header_flags;

    /// the order counter, the first payload byte after the header (every message's export and import move it:
    /// EEMCheatCode 0x4B4E9E / 0x4B4F35, EEMSelectUnits 0x4BD386 ...): no constructor sets it - EEServer::vf24
    /// (0x4C3D90) stamps what this PC sends: a selection (kinds 0x48 .. 0x4B, 0x4E .. 0x50, 0x76, 0x82, 0x84, 0x96)
    /// with the PC's counter raised by one (EEServer.order_seq_host_now), any other with the counter as it is. A
    /// selection carried out sets its sender's expected counter to it (0x4B18C5); an order whose counter isn't the
    /// expected one is not carried out (0x4B1A29: player.unselect_all). A message handed to the server without
    /// vf24 (game/api/messages.c select_unit_msg_send) keeps what game_new left there
    [offset(0xC), found(c)]
    uint8 order_seq;

    /// EEMessage(type, flag)'s flag (0x404B58), not serialized: EEMessage::vf1 0x401A2E (NEMessage's
    /// GetIsAvailableToSend) sends it while the local player is in the game or this is set (chat, selections: 1)
    [offset(0xD), found(c)]
    uint8 sendable_when_out;
}

/// an improvement bought (EEMImproveUnit, kind 0x77, 0x18 bytes; EEUnitClassUpgrade): the button's action
/// (EEAUpgradeImprovement) sends it; its execute, on every PC, has the unit's owner queue it for the unit's type
/// (EEPlayer.queue_improvement) when can_buy_improvement holds, else the refusal's sound and reason on that PC
[@base(typeof(EEMessage)), c_type("ee_improve_msg"), vtable((ee)0x00825120, (aoc)0x00839118)]
unsafe struct EEMImproveUnit
{
    /// a unit of the type (its id)
    [offset(0x10), found(c)]
    uint32 unit;

    /// the attribute (enum improvement)
    [offset(0x14), found(c)]
    int32 attr;

    [address((ee)0x004BFC0D, (aoc)0x004C8AE4)]
    extern void execute();
}

/// a queued improvement taken back (EEMRemoveImprovement, kind 0x8B): the portrait's cancel (EEUICPortrait vf13
/// 0x642657) and EEAUpgradeImprovement with raise 0; its execute calls EEPlayer.remove_queued_improvement (refunded)
[@base(typeof(EEMessage)), c_type("ee_unimprove_msg"), vtable((ee)0x008250EC, (aoc)0x008390E4)]
unsafe struct EEMRemoveImprovement
{
    [offset(0x10), found(c)]
    uint32 unit;

    [offset(0x14), found(c)]
    int32 attr;

    [address((ee)0x004BBA03, (aoc)0x004C45B8)]
    extern void execute();
}

/// the resignation (EEMResign)
[@base(typeof(EEMessage)), c_type("ee_resign_msg")]
unsafe struct EEMResign
{
    [address((ee)0x004BB906, (aoc)0x004C44BB)]
    extern void execute();
}

/// a stop of the sender's selected group (EEMStopActiveGroup): its execute takes EEWorld::player(game_state, from)'s
/// selected group (EEPlayer +0x9BC) and gives each of its units a stand - an aircraft its way home or a hold where it
/// is (a location goal at its tile, state 8000), the rest their goals dropped
[@base(typeof(EEMessage)), c_type("ee_stop_msg")]
unsafe struct EEMStopActiveGroup
{
    [address((ee)0x004BF2D7, (aoc)0x004C818D)]
    extern void execute();
}

/// a halt of the sender's selected group (EEMHaltSelectedGroup): its execute sets each of its units idle (state
/// 5000) and calls its type's slot 29 (+0x74) on it
[@base(typeof(EEMessage)), c_type("ee_halt_msg")]
unsafe struct EEMHaltSelectedGroup
{
    [address((ee)0x004B73C9, (aoc)0x004BF8C8)]
    extern void execute();
}

/// the in-game chat message (EEMInGameChat): its execute shows a line of sender S to the local player L when L is S, or
/// S has a connection (msg_id not -1) and S's chat_to reaches L - 0 everyone, 1 S.stance[L] allied, 2 enemy, 3
/// S.chat_to_player[L] - and S is in the game or L is out; its prefix "(All)", "(Allies)", "(Enemies)", "(Custom)"
/// (strings 7174, 7171, 7172, 7173), "(Observers)" (7202) from a player out
[@base(typeof(EEMessage)), c_type("ee_chat_msg")]
unsafe struct EEMInGameChat
{
    [offset(0x10), found(c)]
    block text;

    [address((ee)0x004B78C7, (aoc)0x004BFDD2)]
    extern void execute();

    /// new 0x24; (UWideString *)
    [address((ee)0x005C2A2F, (aoc)0x005D3196)]
    extern void* init(void* wide_text);
}

/// the game speed message (EEMGameSpeed): the + and - keys' event (EEUIEMGChangeGameSpeed) is its only sender; 0x14 bytes,
/// the new speed at +0x10
[@base(typeof(EEMessage)), c_type("ee_speed_msg")]
unsafe struct EEMGameSpeed
{
    /// its constructor 0x64A631, its execute
    [offset(0x10), found(c)]
    float32 speed;

    [address((ee)0x004B6BD4, (aoc)0x004BEFB9)]
    extern void execute();
}

/// the select message (EEMSelectUnits; 0x138 bytes: the lasso's game_new). Its derived messages (the lasso's
/// constructor 0x40337D: this constructor with their kind, then their vtable) differ only in their Execute: kind 0x4E
/// replaces the sender's selection with the ids (EEPlayer.select), 0x4F (shift) adds them (add_selected), 0x50
/// (control) toggles each (toggle_selected) - all three take each id that is the player's, built and no path point
[@base(typeof(EEMessage)), c_type("ee_select_msg"), size((ee)0x138, (aoc)0x138), vtable((ee)0x00824D1C, (aoc)0x00838CF0)]
unsafe struct EEMSelectUnits
{
    [offset(0x10), found(b)]
    block selection;

    [offset(0x14), found(b)]
    uint32* ids_begin;

    /// the selection's rectangle
    [offset(0x20), found(c)]
    fixed float32 rect[4];

    /// the selection's kind (init's type)
    [offset(0x30), found(c)]
    int32 select_kind;

    /// the packed selection (sel_pack's output, its length the flag)
    [offset(0x34), found(c)]
    block packed;

    [offset(0x134), found(c)]
    uint8 flag;

    /// EEMSelectUnits: thiscall(msg, rect, type, 0x4E)
    [address((ee)0x004BD072, (aoc)0x004C5D7F)]
    extern void init(float32* rect, int32 type, int32 flags);

    /// Execute (vf10, by RTTI in both builds): select for the sender's player. Godview hooks it, and its two derived
    /// messages', to tell the PC's own deselect (engine/godmode.c)
    [address((ee)0x004BD35E, (aoc)0x004C606B), overrides(typeof(EEMessage))]
    [vtable_site("select_units_execute")]
    extern void execute();
}

/// the shift box's message (EEMAddUnitsToSelectedGroup, kind 0x4F): an EEMSelectUnits whose Execute (0x4B353E, AoC
/// 0x4BB44B) adds the ids to the sender's selection
[@base(typeof(EEMSelectUnits)), c_type("ee_add_select_msg"), vtable((ee)0x00824CB4, (aoc)0x00838C88)]
unsafe struct EEMAddUnitsToSelectedGroup
{
    [address((ee)0x004B353E, (aoc)0x004BB44B), overrides(typeof(EEMessage))]
    [vtable_site("add_selected_execute")]
    extern void execute();
}

/// the control box's message (EEMAddAndRemoveUnitsFromSelectedGroup, kind 0x50): an EEMSelectUnits whose Execute
/// (0x4B2EE6, AoC 0x4BADD0) toggles each id in the sender's selection
[@base(typeof(EEMSelectUnits)), c_type("ee_toggle_select_msg"), vtable((ee)0x00824CE8, (aoc)0x00838CBC)]
unsafe struct EEMAddAndRemoveUnitsFromSelectedGroup
{
    [address((ee)0x004B2EE6, (aoc)0x004BADD0), overrides(typeof(EEMessage))]
    [vtable_site("toggle_selected_execute")]
    extern void execute();
}

/// the deselect (EEMUnselectAllUnits, kind 0x4B): the UI's left click on nothing; its Execute (0x4BF9C7) clears the
/// sender's player's selection (0x55C618). Godview lets it through and goes back to this PC's own player on it
/// (engine/godmode.c)
[@base(typeof(EEMessage)), c_type("ee_unselect_msg"), vtable((ee)0x00825040, (aoc)0x00838EAC)]
unsafe struct EEMUnselectAllUnits
{
    [address((ee)0x004BF9C7, (aoc)0x004C889E), overrides(typeof(EEMessage))]
    [vtable_site("unselect_all_execute")]
    extern void execute();
}

/// the load-into-a-transport message (EEMLoadTransport)
[@base(typeof(EEMessage)), c_type("ee_load_msg")]
unsafe struct EEMLoadTransport
{
    /// its Execute's reads (both builds)
    [offset(0x10), found(c)]
    uint32 transport;

    /// its Execute's reads (both builds)
    [offset(0x14), found(c)]
    int32 unit;

    /// EEMLoadTransport's Execute
    [address((ee)0x004B9446, (aoc)0x004C1B79)]
    extern void execute();
}

/// the populate message (EEMLoadGarrison, kind 0x7B, 0x1C bytes): the populate button's click on a building of the
/// player's own that takes citizens in and isn't full (0x658FC2, AoC the same writes at 0x6705EF); its Execute gives the
/// building the garrison goal (EEUGLoadGarrison) - or adds to the one it has - with the citizens of the sender's selected
/// group to come, however many, and walks the others of the group to it (engine/work_places.c)
[@base(typeof(EEMessage)), c_type("ee_garrison_msg"), vtable((ee)0x00828B2C, (aoc)0x0083D828)]
unsafe struct EEMLoadGarrison
{
    /// the building's id (its Execute: EEWorld::unit_by_id, both builds)
    [offset(0x10), found(c)]
    uint32 holder;

    /// a selected unit's id (the button's click writes it, both builds); its Execute doesn't read it
    [offset(0x14), found(c)]
    uint32 unit;

    [address((ee)0x004B8FEF, (aoc)0x004C1722), overrides(typeof(EEMessage))]
    extern void execute();
}

/// the attack message (EEMAttackUnit, kind 0x4C, 0x18 bytes): the right-click's on an enemy it may attack
/// (EEAMouseClick::vf3 0x403CF1); its Execute hands the sender's selected group the attack on the target
[@base(typeof(EEMessage)), c_type("ee_attack_msg"), vtable((ee)0x00824ED4, (aoc)0x00838F18)]
unsafe struct EEMAttackUnit
{
    /// the target's id (its Execute: EEWorld::unit_by_id, both builds)
    [offset(0x10), found(c)]
    uint32 target;

    /// shift held: the goal queued after the units' others (its Execute copies it to the group's +0xB5, both builds)
    [offset(0x14), found(c)]
    uint8 queued;

    [address((ee)0x004B3958, (aoc)0x004BB869), overrides(typeof(EEMessage))]
    extern void execute();
}

/// the gather message (EEMGatherResource, kind 0x51, 0x18 bytes): the right-click's on a resource (a mine, a tree, a
/// forage or hunted animal with an amount left); its Execute hands the sender's selected group the gathering
[@base(typeof(EEMessage)), c_type("ee_gather_msg"), vtable((ee)0x00824F70, (aoc)0x00838FB4)]
unsafe struct EEMGatherResource
{
    /// the resource's id (its Execute: EEWorld::unit_by_id, both builds; nothing done when its amount is 0)
    [offset(0x10), found(c)]
    uint32 target;

    /// shift held: queued (the group's +0xB5, both builds)
    [offset(0x14), found(c)]
    uint8 queued;

    [address((ee)0x004B6CBE, (aoc)0x004BF0A3), overrides(typeof(EEMessage))]
    extern void execute();
}

/// the silo message (EEMSmartFarmers, kind 0x8F, 0x18 bytes): the right-click's on a granary of the player's own, or
/// with several citizens selected on a field beside just one; its Execute gives each citizen of the sender's selected
/// group a field of the granary's 8 (0x62FC5F: tiles 2 off, one without a gatherer at work or not built), leaves those
/// that farm one of them, and sends the rest to the granary, a load it takes unloaded (engine/work_places.c)
[@base(typeof(EEMessage)), c_type("ee_farmers_msg"), vtable((ee)0x00824F08, (aoc)0x00838F4C)]
unsafe struct EEMSmartFarmers
{
    /// the granary's id (its Execute: EEWorld::unit_by_id, both builds)
    [offset(0x10), found(c)]
    uint32 silo;

    /// shift held, as the others' - its Execute doesn't read it
    [offset(0x14), found(c)]
    uint8 queued;

    [address((ee)0x004BE8B4, (aoc)0x004C7739), overrides(typeof(EEMessage))]
    extern void execute();
}

/// the repair message (EEMRepairUnit, kind 0x57, 0x18 bytes): the right-click's on a damaged unit of the player's own
/// with citizens selected (a building, a ship, a siege weapon)
[@base(typeof(EEMessage)), c_type("ee_repair_msg"), vtable((ee)0x00824F3C, (aoc)0x00838F80)]
unsafe struct EEMRepairUnit
{
    /// the unit to repair's id (its Execute: EEWorld::unit_by_id, both builds)
    [offset(0x10), found(c)]
    uint32 target;

    /// shift held: queued (the right-click sets it as the others')
    [offset(0x14), found(c)]
    uint8 queued;

    [address((ee)0x004BB27C, (aoc)0x004C3E31), overrides(typeof(EEMessage))]
    extern void execute();
}

/// the return-to-base message (EEMReturnToBase, 0x18 bytes): the right-click's on an airport or carrier of the player's
/// own with aircraft selected. Its Execute (both builds read alike): every unit of the sender's selected group whose
/// type's category is 3 (an airplane) and whose flight time left (unit +0x28C) is above 0 - one in the air - gets the
/// target as its home (0x5F0755, referenced), and with keep 0 its flight time left set to 0: it flies there and lands.
/// One standing in its airport is not touched.
[@base(typeof(EEMessage)), c_type("ee_rebase_msg"), vtable((ee)0x00824E6C, (aoc)0x00838EE4)]
unsafe struct EEMReturnToBase
{
    /// the new home's id (its Execute: EEWorld::unit_by_id, then its physics)
    [offset(0x10), found(c)]
    uint32 target;

    /// 0: the flight time left is set to 0 (the plane turns for its new home at once), else kept
    [offset(0x14), found(c)]
    uint8 keep;

    [address((ee)0x004BC0F7, (aoc)0x004C4E02), overrides(typeof(EEMessage))]
    extern void execute();
}

/// a click's selection of one unit (EEMSelectUnit, kind 0x48, 0x14 bytes): the UI's click (0x644xxx) makes it as
/// construct does and sends it; its Execute (0x4BCF73) carries out EEPlayer.select_unit(id, 1, 1) for the sender's
/// player, then the server's executor fills the selection panel from that player's selection. Godmode sends one after its
/// switch, from the player switched to (engine/godmode.c)
[@base(typeof(EEMessage)), c_type("ee_select_unit_msg"), size(0x14), vtable((ee)0x0082500C, (aoc)0x00838E78)]
unsafe struct EEMSelectUnit
{
    /// the unit's id
    [offset(0x10), found(c)]
    uint32 id;

    /// thiscall(msg, id): the whole message - EEMessage's fields (kind 0x48, sendable when out), its vtable, the id
    [address((ee)0x00404C1F, (aoc)0x004032FF)]
    extern void construct(uint32 id);
}

/// a selection of the units of a list of ids (EEMSelectTheseUnits, kind 0x96, 0x20 bytes): the unit cards' (EEUICUnitIconBar)
/// control-click makes it of the selected units of the card's type (0x64449D), their shift-drag of the cards dragged
/// over (0x64480D), and sends it; the sender's selection becomes those units
[@base(typeof(EEMessage)), c_type("ee_select_these_msg"), size(0x20), vtable((ee)0x0082943C, (aoc)0x0083E18C)]
unsafe struct EEMSelectTheseUnits
{
    /// thiscall(msg, ids): the whole message - EEMessage's fields (kind 0x96), its vtable, the ids copied from the
    /// vector ids (a runtime-library vector: its first id at +4, the end at +8)
    [address((ee)0x00644BA5, (aoc)0x0065ADCD)]
    extern void construct(void* ids);
}

/// the move message (EEMPathTo)
[@base(typeof(EEMessage)), c_type("ee_path_msg"), vtable((ee)0x00824D84, (aoc)0x00838D5C)]
unsafe struct EEMPathTo
{
    /// the right-button drag's facing (the drag handler after 0x403542: atan2(-dx, dy) of the drag, 0 for a click),
    /// the move goal's +0x2C - the group's formation turned to it
    [offset(0x10), found(c)]
    float32 facing;

    /// its Execute's reads (both builds)
    [offset(0x14), found(c)]
    float32 x;

    /// its Execute's reads (both builds)
    [offset(0x18), found(c)]
    float32 y;

    /// its Execute's reads (both builds) - the move goal's +0x30
    [offset(0x1C), found(c)]
    uint8 goal_30;

    /// its Execute's reads (both builds) - the move goal's +0x31
    [offset(0x1D), found(c)]
    uint8 goal_31;

    /// its Execute's reads (both builds: the hand-out 0x5DD436 / AoC 0x5EDC93) - shift held: the goal queued after the
    /// unit's others
    [offset(0x1E), found(c)]
    uint8 queued;

    /// its Execute's reads (both builds) - the move goal's +0x33. The game's view sets it for a real right-button drag
    /// only: EEUICCommandUnits' right button up (0x641B53, AoC 0x658170) hands its handler the drag flag as it was
    /// before a click was given a facing, and EEAMouseClick's vf3 (0x403CF1, AoC 0x403350) puts that here for a move to
    /// the ground (0 for a move onto a unit, and from the minimap); on the wire (its read 0x4BA199)
    [offset(0x1F), found(c)]
    uint8 together;

    /// EEMPathTo's Execute: splits the selection into a group per kind and hands each the move (the formation's slots
    /// laid out within it)
    [address((ee)0x004B9D7B, (aoc)0x004C281C), overrides(typeof(EEMessage))]
    [vtable_site("path_msg_execute")]
    extern void execute();
}

/// the game start message (EEMStartLoading)
[@base(typeof(EEMessage)), c_type("ee_start_msg")]
unsafe struct EEMStartLoading
{
    /// the sender (0x5C7538's area) counts the start slots of kinds 1 and 2 into it; execute 0x4BEE57 copies it to
    /// server +0x2C and sets server +0x2E (multiplayer) when it is above 1; 1 byte on the wire
    /// (the AoC decompilation: mNumHumanPlayers)
    [offset(0x10), found(c), guess]
    uint8 humans;

    [offset(0x14), found(c)]
    uint32 seed;

    [address((ee)0x004BEE57, (aoc)0x004C7CDC)]
    extern void execute();
}

/// the tribute message (EEMPayTribute, kind 0x44, 0x28 bytes): the diplomacy screen's OK (EEUIEDSOKButton 0x5C5995)
/// sends one per player whose five boxes are not all 0. Its execute gives the amounts to `to` (its stock_add, vf18)
/// and counts them in both players' tribute_sent / tribute_received and statistics (0x4C00D8), then the line on the
/// sender's and the receiver's PC - it takes nothing from the sender: the screen's clicks did that already, each by
/// an EEMAddRemoveResources, and its Cancel gives those back (0x5C53A4). The sender is the message's from
[@base(typeof(EEMessage)), c_type("ee_tribute_msg"), size((ee)0x28, (aoc)0x28)]
unsafe struct EEMPayTribute
{
    /// thiscall(memory of game_new(0x28), to, food, wood, gold, stone, iron): ref_count 1, kind 0x44, for_slot and from
    /// 0xFF, the vtable (messages.vt_pay_tribute) - the screen's boxes in their order (food, wood, stone, gold, iron)
    /// passed in this one
    [address((ee)0x005C5E67, (aoc)0x005D6542)]
    extern void* init(uint8 to, int32 food, int32 wood, int32 gold, int32 stone, int32 iron);

    [offset(0x10), found(c)]
    int32 food;

    [offset(0x14), found(c)]
    int32 gold;

    [offset(0x18), found(c)]
    int32 iron;

    [offset(0x1C), found(c)]
    int32 stone;

    [offset(0x20), found(c)]
    int32 wood;

    [offset(0x24), found(v)]
    uint8 to;

    [address((ee)0x004BA6BE, (aoc)0x004C315B)]
    extern void execute();
}

/// a stance changed (EEMSetDiplomaticStance, kind 0x99, 0x18 bytes): the diplomacy screen's OK sends one per player
/// whose Allied box differs from the sender's stance towards it, none while game.teams_locked is set. Its execute
/// (every PC) calls EEWorld.set_stance(the sender's index - EEWorld.player(from) -, to, stance) and shows the line
/// "<sender> <string 0x7B71> <0x7349 allied / 0x734A enemy>" in the sender's colour. One-way: only the sender's
/// stance towards `to` changes (EEPlayer.stance)
[@base(typeof(EEMessage)), c_type("ee_stance_msg"), size((ee)0x18, (aoc)0x18), vtable((ee)0x00828618, (aoc)0x0083D2E0)]
unsafe struct EEMSetDiplomaticStance
{
    /// thiscall(memory of game_new(0x18), to, stance): ref_count 1, kind 0x99, for_slot and from 0xFF, its vtable
    [address((ee)0x005C5EE9, (aoc)0x005D65C4)]
    extern void* init(int32 to, int32 stance);

    /// the player index the stance is towards
    [offset(0x10), found(c)]
    int32 to;

    /// 0 allied, 1 enemy (EEPlayer.stance's values; the OK button sends Allied unticked as 1)
    [offset(0x14), found(c)]
    int32 stance;

    [address((ee)0x004BDDCC, (aoc)0x004C6B85)]
    extern void execute();
}

/// resources added to or taken from a player's stock (EEMAddRemoveResources, kind 0x9B, 0x20 bytes): the diplomacy
/// screen's tribute clicks (0x5C5672: thiscall(form, resource, delta) - the screen's stock display moved by delta, a
/// message for |delta|, add = delta > 0) take what goes into the boxes at once and its Cancel / Clear give it back
/// (0x5C53A4). Its execute (every PC): add - the player's stock_add (vf18); else stock_take (vf46) only when amount
/// is not 0 and the stock holds it (unsigned compare), nothing at all otherwise. The player is the message's own
/// field, not its sender: the game doesn't check that a PC changes only its own player's stock
[@base(typeof(EEMessage)), c_type("ee_stock_msg"), size((ee)0x20, (aoc)0x20), vtable((ee)0x00829180, (aoc)0x0083DEE4)]
unsafe struct EEMAddRemoveResources
{
    /// thiscall(memory of game_new(0x20), player, resource, amount, add): ref_count 1, kind 0x9B, for_slot and from
    /// 0xFF, its vtable
    [address((ee)0x005C5E25, (aoc)0x005D5F8F)]
    extern void* init(int32 player, int32 resource, uint32 amount, char8 add);

    [offset(0x10), found(c)]
    uint32 amount;

    /// the player's index
    [offset(0x14), found(c)]
    int32 player;

    /// the stock's index: 2 food, 3 wood, 4 stone, 5 gold, 6 iron (EEPlayer.stock)
    [offset(0x18), found(c)]
    int32 resource;

    /// 1 added, 0 taken
    [offset(0x1C), found(c)]
    uint8 add;

    [address((ee)0x004B3357, (aoc)0x004BB264)]
    extern void execute();
}

/// the sender's chat's recipients chosen (EEMSelectPlayerChatType, kind 0xA1): the chat form's radio buttons send it
/// (EEUIECEChangeSendMessageType 0x5C23B7: game_new(0x14), AoC's alike), 0x668783 with 0; its execute sets
/// EEWorld.player(from).chat_to
[@base(typeof(EEMessage)), c_type("ee_chat_type_msg"), size((ee)0x14, (aoc)0x14), vtable((ee)0x008286B4, (aoc)0x0083D37C)]
unsafe struct EEMSelectPlayerChatType
{
    /// thiscall(memory, type): ref_count 1, kind 0xA1, for_slot and from 0xFF, its vtable
    [address((ee)0x005C2A78, (aoc)0x005D2B36)]
    extern void* init(int32 type);

    /// EEPlayer.chat_to's values: 0 everyone, 1 the allies, 2 the enemies, 3 those ticked
    [offset(0x10), found(c)]
    int32 type;

    [address((ee)0x004BCC9F, (aoc)0x004C59AC)]
    extern void execute();
}

/// a player ticked or unticked as a recipient of the sender's chat (EEMSelectCustomPlayerForChat, kind 0xA2, 0x18
/// bytes): the diplomacy screen's OK sends one per player whose chat box differs from the sender's
/// EEPlayer.chat_to_player; its execute (every PC) sets EEWorld.player(from).chat_to_player[player] = on
[@base(typeof(EEMessage)), c_type("ee_chat_pick_msg"), size((ee)0x18, (aoc)0x18), vtable((ee)0x008286E8, (aoc)0x0083D3B0)]
unsafe struct EEMSelectCustomPlayerForChat
{
    /// thiscall(memory of game_new(0x18), player, on): ref_count 1, kind 0xA2, for_slot and from 0xFF, its vtable
    [address((ee)0x005C5EB5, (aoc)0x005D6590)]
    extern void* init(int32 player, char8 on);

    /// the player's index
    [offset(0x10), found(c)]
    int32 player;

    [offset(0x14), found(c)]
    uint8 on;

    [address((ee)0x004BCA48, (aoc)0x004C5755)]
    extern void execute();
}

/// the unload message (EEMUnloadTransport)
[@base(typeof(EEMessage)), c_type("ee_unload_msg")]
unsafe struct EEMUnloadTransport
{
    /// its Execute's reads (both builds)
    [offset(0x14), found(c)]
    int32 x;

    /// its Execute's reads (both builds)
    [offset(0x18), found(c)]
    int32 y;

    /// EEMUnloadTransport's Execute
    [address((ee)0x004BF756, (aoc)0x004C8615)]
    extern void execute();
}

/// the lockstep server or client, [game.server] (EEServer, EEClient)
unsafe struct EEServer
{
    /// / +0x190 sent / done
    [offset(0x10), found(b)]
    uint32 sent;

    /// the order counters on a client (is_host 0): by a player's index the counter its next order must carry (msg +0xC)
    /// to be carried out (the executor 0x4B1A29; else the sender's selection is dropped: player.unselect_all), set by
    /// each selection message carried out for it (0x4B18C5: its counter); order_seq_client_now (+0xF3) is this PC's,
    /// the one its orders are stamped with - the game's own change of the local player loads it from the table by
    /// the new player's index (game.local_player_switch, both builds the same offsets)
    [offset(0xE2), found(c)]
    fixed uint8 order_seq_client[17];

    [offset(0xF3), found(c)]
    uint8 order_seq_client_now;

    /// the same on the host (is_host 1: a single-player game's too)
    [offset(0x338), found(c)]
    fixed uint8 order_seq_host[17];

    [offset(0x349), found(c)]
    uint8 order_seq_host_now;

    /// messages waiting
    /// the next tick's messages, NESynchronousServer (port_dll.py)
    [offset(0x94), found(c)]
    block waiting;

    [offset(0x190), found(b)]
    uint32 done;

    /// NESynchronousServer::TuneForSlowCPU (port_dll.py)
    [offset(0x1B4), found(c)]
    uint32 rate_max;

    /// NESynchronousServer::TuneForSlowCPU (port_dll.py)
    [offset(0x1B8), found(c)]
    uint32 rate_min;

    /// NESynchronousServer::TuneForSlowCPU (port_dll.py)
    [offset(0x1FB), found(c)]
    uint8 rate;

    /// the players of a running game (NESynchronousServer::GetNumberOfPlayers; 0 in the lobby)
    [offset(0x1FD), found(c)]
    uint8 players;

    /// EEServer's players seated in the lobby, the host's own too: the count of its map from a player's index to its
    /// network slot (+0x214, the end node +0x218 - 0x4C37C4 looks one up; the connection handler 0x4C26FF adds them)
    [offset(0x21C), found(b)]
    uint32 seated;
}

/// the new-unit message, the cheat that makes a unit (EEMHackANewUnit)
[@base(typeof(EEMessage)), c_type("ee_new_unit_msg"), vtable((ee)0x00829338, (aoc)0x0083E088)]
unsafe struct EEMHackANewUnit
{
    /// EEMHackANewUnit: thiscall(int *type, float xy[2], char player)
    [address((ee)0x00650B3C, (aoc)0x00662C24)]
    extern void init(int32* type, float32* xy, char8 player);

    /// init 0x650B3C stores *type, export 0x4B6F2A moves 4 bytes
    [offset(0x10), found(c)]
    int32 unit_type;

    /// init stores xy[0] / xy[1] here, export moves 8 bytes, execute 0x4B7044 reads them as floats
    [offset(0x14), found(c)]
    fixed float32 pos[2];

    /// init's player byte, export / import 0x4B6F2A / 0x4B6FCC move 1 byte
    [offset(0x1C), found(c)]
    uint8 player;
}

/// a cheat code's message (EEMCheatCode)
[@base(typeof(EEMessage)), c_type("ee_cheat_msg"), vtable((ee)0x0082907C, (aoc)0x0083DDE0)]
unsafe struct EEMCheatCode
{
    /// new 0x18; (code, arg)
    [address((ee)0x005C29FB, (aoc)0x005D3162)]
    extern void* init(int32 code, int32 arg);

    /// init 0x5C29FB stores the cheat code, export / import 0x4B4E9E / 0x4B4F35 move it, execute 0x4B4E6A passes it to
    /// the cheat dispatcher 0x520339
    [offset(0x10), found(c)]
    int32 code;

    /// init's second argument, the dispatcher's third (execute 0x4B4E6A)
    [offset(0x14), found(c)]
    int32 arg;
}

/// messages's data of the game, places in its code and numbers
static unsafe class messages
{
    /// [game.server]'s class: EEServer on the PC that hosts (a single-player game's too), EEClient on one that joined
    [address((ee)0x00829718, (aoc)0x0083E384)]
    static vftable vt_server;

    [address((ee)0x008283C4, (aoc)0x0083D054)]
    static vftable vt_client;

    /// msg_cheat_init
    [value(24)]
    static uint32 size_cheat_msg;

    /// msg_chat_init
    [value(36)]
    static uint32 size_msg_chat;

    /// messages.vt_pay_tribute, messages.vt_ingame_chat, messages.vt_game_speed, messages.vt_resign, messages.vt_msg_load, messages.vt_msg_unload, messages.vt_stop_group, messages.vt_halt_group: the message's Execute
    [value(10)]
    static uint32 slot_msg_execute;

    /// [game.server] (EEServer, EEClient): thiscall(net, message, 0xFF)
    [value(6)]
    static uint32 slot_server_send;

    /// [game.server]: char thiscall(net) - 1 EEServer (0x4B129C), 0 EEClient (0x4B129F): which order counters it keeps
    /// (EEServer.order_seq_host or order_seq_client)
    [value(4)]
    static uint32 slot_server_is_host;

    [address((ee)0x008285D8, (aoc)0x0083D2A0)]
    static void* start_vtbl_exec;

    [address((ee)0x0082936C, (aoc)0x0083E0BC)]
    static vftable vt_ingame_chat;

    [address((ee)0x00828D9C, (aoc)0x0083DB00)]
    static vftable vt_game_speed;

    /// EEMLoadTransport
    [address((ee)0x00824E00, (aoc)0x00838DDC)]
    static vftable vt_msg_load;

    /// EEMUnloadTransport
    [address((ee)0x00828AC4, (aoc)0x0083D78C)]
    static vftable vt_msg_unload;

    [address((ee)0x008289C0, (aoc)0x0083D688)]
    static vftable vt_pay_tribute;

    [address((ee)0x00828820, (aoc)0x0083D4E8)]
    static vftable vt_resign;

    /// EEMStopActiveGroup (scripts/re/vtables.py in both exes)
    [address((ee)0x008294D8, (aoc)0x0083D210)]
    static vftable vt_stop_group;

    /// EEMHaltSelectedGroup
    [address((ee)0x00828D68, (aoc)0x0083DA98)]
    static vftable vt_halt_group;

    /// NEMessage::sConstructors's import slot (Low-Level Engine.dll): it holds the table's address - 256 factories,
    /// NEMessage *(*)(uint8 *mem) by kind (the header's second byte); the DLL's own kinds below 0x41, the game's
    /// message_build from 0x41 to 0xFD (messages_register)
    [import_slot("Low-Level Engine.dll", "?sConstructors@NEMessage@@2PAP6APAV1@PAE@ZA")]
    [address((ee)0x0082357C, (aoc)0x00837520)]
    static block iat_constructors;

    /// NEMessage::ExportHeader - thiscall(msg, uint8* buf): the 4-byte header (+0xB, kind, for_slot, from); its size
    [import_slot("Low-Level Engine.dll", "?ExportHeader@NEMessage@@QAEKPAE@Z")]
    [address((ee)0x00823580, (aoc)0x00837524)]
    static block iat_export_header;

    /// NEMessage::ImportHeader - thiscall(msg, uint8* mem): the header back; its size
    [import_slot("Low-Level Engine.dll", "?ImportHeader@NEMessage@@QAEKPAE@Z")]
    [address((ee)0x00823584, (aoc)0x00837528)]
    static block iat_import_header;

    /// the kinds no message of the game's has: its factory makes kinds 0x41 .. 0xAA (AoC .. 0xAE: message_build's
    /// cases) and says "Undefined message type" for the rest up to 0xFD
    [value(0xAF)]
    static uint32 kind_free_first;

    [value(0xFD)]
    static uint32 kind_free_last;
}

/// the game's functions messages.c wraps, by the names the C side gives them
[c_prefix("")]
static unsafe class messages_functions
{
    /// cdecl(uint8* mem): the game's factory - a new message of the kind mem[1] (its class's size, EEMessage.construct
    /// (0xFF, 0), its vtable, its import of mem); NULL and an assertion for a kind it has none of
    [address((ee)0x004B1B31, (aoc)0x004B8F8E), cdecl]
    static extern EEMessage* message_build(uint8* mem);

    /// cdecl(): message_build into sConstructors for kinds 0x41 .. 0xFD, once at the start (0x537FE5's set-up) - hooked:
    /// the mod's own kind after it (messages.c mod_msg_install), so a message of the mod's can come in the lobby too
    [address((ee)0x004B18A8, (aoc)0x004B8CDA), cdecl]
    [call_site("messages_register", (ee)0x0053807C, (aoc)0x00543273)]
    static extern void messages_register();

    [address((ee)0x004BD15A, (aoc)0x004C5E67), cdecl]
    [call_site("sel_pack", (ee)0x004BD133, (aoc)0x004C5E40)]
    static extern uint32 sel_pack(uint8* list, uint32 player_byte, uint8* @out);
}
