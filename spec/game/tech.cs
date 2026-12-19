/// game.effects' records
unsafe struct ee_effect
{
    /// the tech tree code's reads (unchanged)
    [offset(0x14), found(v)]
    int32 type;

    /// the tech tree code's reads (unchanged)
    [offset(0x18), found(v)]
    int32 new_type;

    /// the tech tree code's reads (unchanged)
    [offset(0x20), found(v)]
    int32 kind;

    /// the tech tree code's reads (unchanged)
    [offset(0x2C), found(v)]
    int32 attr;
}

/// game.epoch_techs' records
unsafe struct ee_epoch_techs
{
    /// the tech tree code's reads (unchanged)
    [offset(0x4), found(v)]
    uint32* ids;

    /// the tech tree code's reads (unchanged)
    [offset(0x8), found(v)]
    uint32 count;
}

/// a tech, tech_tree_lookup
[c_type("ee_tech"), vtable((ee)0x0083085C, (aoc)0x00846150)]
unsafe struct EETechTreeNode
{
    /// (vf6 sets it)
    /// researched - EETechTreeNode::vf6 sets it (0x5BF335 / 0x5CFA53)
    [offset(0x4), found(c)]
    uint8 researched;

    /// (vf1, vf6 test it)
    /// available - vf1 and vf6 test it
    [offset(0x6), found(c)]
    uint8 available;

    /// the tech tree code's reads (unchanged)
    [offset(0x8), found(v)]
    ee_tech_data* data;

    /// its tree
    [offset(0xC), found(c)]
    EETechTree* tree;

    /// its button: the loader 0x5BD6A8 takes it from table 0x8CFA54 by the record's dbbuttons link (0x5BB037); the
    /// command panel (0x651A19, 0x6585BF) reads its +0x20 as the button slot (0..0x5F)
    [offset(0x10), found(c)]
    EEButton* button;

    /// the tech tree code's reads (unchanged)
    [offset(0x14), found(v)]
    int32 epoch;

    /// the last epoch the tech belongs to (the constructor 13, AoC 14); the build manager drops a queued building
    /// whose tech fell behind
    [offset(0x18), found(c)]
    int32 last_epoch;

    /// 1 by default; cleared when a building queues the tech (a tech is queued once)
    [offset((ee)0x1D, (aoc)0x21), found(c)]
    uint8 queueable;

    /// the tech is switched off (its data's +0x7F, the scenario's player technology); 0x5BF3B3 passes it on to the
    /// techs that require it
    [offset((ee)0x1E, (aoc)0x22), found(c)]
    uint8 disabled;

    /// its unit type's media are loaded for the player: ee_scen_effect::run 0x5AD29B loads them (0x558CB6(unit type,
    /// 0x7F) -> 0x627D0F, which loads the type's resources once, a mask bit per kind) for a tech that needs them
    /// (0x5BF041) and sets 1; the grant 0x5BF4C8 and the destructor 0x5BE7B3 unload them (0x55C0A2 -> 0x628285) and
    /// clear it (the AoC decompilation: mIsUnitMediaLoaded, SetUnitClassMedia / UnloadUnitClassMedia)
    [offset((ee)0x1F, (aoc)0x23), found(c)]
    uint8 unit_media_loaded;

    [offset(0x24), found(v)]
    uint8* kids_begin;

    /// EETechTreeNode::vf3, thiscall(node, resource 2 food .. 6 iron, maker, factor): what it costs its tree's player now,
    /// before the Cheat's percentage (EEPlayer.adjust_cost) - the data's costs (a maker in the data's own list of prices
    /// by maker: that list's), x the player's price factor of the type (a civilization's bonus), a Wonder's (category 4)
    /// x 1 + record 80 for every epoch since its own; AoC x the space mines' bonus of a space yard's. Every payment
    /// (EEPlayer::vf45) and can it pay (0x556FAA) asks it: a building site with maker 0x20, a queue with its building's
    /// type +0x4B8
    [slot(3), address((ee)0x005BE8B4, (aoc)0x005CEF26), vtable_site("tech_price")]
    extern int32 price(int32 resource, int32 maker, float32 factor);

    /// its research time, the data's (+0x58)
    [slot(4), address((ee)0x005BE76B, (aoc)0x005CEE02)]
    extern int32 research_time();

    /// AoC's takes an argument: called in the 2017 update only
    [address((ee)0x005BF335, (aoc)0x005CFA53)]
    extern int32 grant();

    /// thiscall(node, 1, 1): its effects applied without a price (+5 applied; the epoch techs, the civilization's
    /// bonuses, a re-grant)
    [address((ee)0x005BF4C8, (aoc)0x005CFBFE)]
    extern void apply(char8 a, char8 b);
}

/// a command panel button as loaded from dbbuttons.dat (the table 0x8CFA54, a tech's button; shared by every player's
/// tree and every game of the process)
[c_type("ee_button")]
unsafe struct EEButton
{
    /// its place in the command panel (dbbuttons' Position): the panel (EEUIFMGMainGroup 0x651A19) shows it in its
    /// control +0x1B8 + slot * 4, of 16 x 6 buttons - slot / 16 the row counted from the bottom, slot % 16 the column
    /// (tech.button_row; AoC's panel the same: the controls 110..205, ids 700..795, seen 2026-11-28); out of range 0x5F.
    /// The panel shows a unit's techs in the order of its list, a later one in the same slot over an earlier
    [offset(0x20), found(c)]
    int32 slot;
}

/// a tech's data, TECH +8 (costs, its building ...)
unsafe struct ee_tech_data
{
    /// the tech tree code's reads (unchanged)
    [offset(0x10), found(v)]
    int32* makers_begin;

    /// the end of makers_begin's vector: 0x48EB80 and 0x5BE7B3 count (it - makers_begin) >> 2
    [offset(0x14), found(c)]
    int32* makers_end;

    /// the tech tree code's reads (unchanged)
    [offset(0x24), found(v)]
    block costs;

    /// dbtechtree's "Calamity" (record +0xCC, both loaders): the status button (0x6573D3 / 0x657893) and the tooltip
    /// give it to the calamity manager 0x8CF8D0 for category 5 techs
    [offset(0x44), found(c)]
    int32 calamity;

    /// (7: a line upgrade)
    /// the tech tree code's reads (unchanged)
    [offset(0x48), found(v)]
    int32 category;

    /// the tech tree code's reads (unchanged)
    [offset(0x4C), found(v)]
    int32 id;

    /// its effect list (effect_list(i))
    /// the tech tree code's reads (unchanged)
    [offset(0x50), found(v)]
    int32 effects;

    /// the ids of up to four techs it requires
    [offset(0x5C), found(c)]
    fixed int32 requires[4];

    /// the unit type it makes (< 0: a tech)
    /// the tech tree code's reads (unchanged)
    [offset(0x6C), found(v)]
    int32 unit_type;

    /// dbtechtree's "Language ID" (record +0xB8): the portrait (EEUICPortrait::vf8 0x642496) and the tooltip pass it to
    /// resource_string as the name of a tech that is no object (an object's: its type's +0x560)
    [offset(0x74), found(c)]
    int32 name_string;

    /// dbtechtree's "Is object?" (record +0xB4): request_requirements 0x4860D6 researches a tech with 0, else builds or
    /// trains its unit type
    [offset(0x7C), found(c)]
    uint8 is_object;

    /// the tech tree code's reads (unchanged)
    [offset(0x7D), found(v)]
    uint8 counts;

    /// dbtechtree's "Only in scenario" (record +0xF5): 0x5BB959 disables every tech with it - the start of
    /// node.disabled
    [offset(0x7F), found(c)]
    uint8 scenario_only;

    /// AoC's epoch upgrades (standard only) grant only a tech with it set: dbtechtree byte 0xF7, clear on civ power and
    /// special unit upgrades (0 on all of the 2017 update's) - read in AoC only
    [offset(0x81), found(h, "AoC's epoch upgrades (standard only) grant only a tech with it set: dbtechtree byte 0xF7, clear on civ power and special unit upgrades (0 on all of the 2017 update's) - read in AoC only")]
    uint8 aoc_new;
}

/// a player's tech tree, player +0x9D4 (EETechTree)
unsafe struct EETechTree
{
    [offset(0x4), found(v)]
    int32 player_index;

    /// the epoch records, 0x54 apart (AoC: one more, its 0x4E4 one record on)
    /// port_check: 247 reads in the paired tech tree code, AoC the same
    [offset(0x8), found(c)]
    block epoch_recs;

    /// int32 tech ids: 0x5BB8C5 sets each one available and calls its vf 0x18; tree setup 0x5BC173 runs it when its
    /// second argument is set
    [offset((ee)0x4A4, (aoc)0x4F8), found(c), guess]
    vector enabled_techs;

    /// int32 tech ids: the same function 0x5BB8C5 calls 0x5BF4C8(1, 1) on each (node +5 set, the tech's effects
    /// applied) - a re-grant
    [offset((ee)0x4B4, (aoc)0x508), found(c), guess]
    vector granted_techs;

    /// int32 tech ids: 0x5BB959 adds every tech whose data's scenario_only is set, then disables each (0x5BF3B3(1, 1),
    /// passed on to the techs that need it)
    [offset((ee)0x4C4, (aoc)0x518), found(c), guess]
    vector disabled_techs;

    /// its player
    [offset((ee)0x4E0, (aoc)0x534), found(c)]
    EEPlayer* player;

    /// the current epoch (0 = Prehistoric)
    [offset((ee)0x4E4, (aoc)0x538), found(v)]
    int32 epoch;

    /// the game's start epoch (set_epochs)
    [offset((ee)0x4E8, (aoc)0x53C), found(c)]
    int32 start_epoch;

    /// the game's end epoch (set_epochs)
    [offset((ee)0x4EC, (aoc)0x540), found(c)]
    int32 end_epoch;

    /// thiscall(tech tree): the next epoch (to the game's end epoch) - 0x5BC893 sets it, sends the epoch event
    [address((ee)0x005BC15D, (aoc)0x005CCB34)]
    extern void epoch_next();

    /// thiscall(tech tree, player): its player (+0x4E0) set, then vf1(the player's index) - the game start's for each
    /// player (0x52F327)
    [address((ee)0x005BC93E, (aoc)0x005CD358)]
    extern void assign_player(EEPlayer* p);

    /// thiscall(tech tree, start epoch, end epoch): the game's epochs (+0x4E8, +0x4EC) - the game start's
    [address((ee)0x005BC8F6, (aoc)0x005CD30A)]
    extern void set_epochs(int32 start, int32 end);

    /// thiscall(tech tree, flag, enable): its set up - with enable its enabled_techs made available (0x5BB8C5) - the
    /// game start's (flag: the byte at 0x918E98)
    [address((ee)0x005BC173, (aoc)0x005CCB4A)]
    extern void setup(char8 flag, char8 enable);

    /// thiscall(tech tree, epoch): the epoch set, its techs up to it granted (the epoch cheat's path 0x520F3E)
    [address((ee)0x005BC893, (aoc)0x005CD2A7)]
    extern void reach_epoch(int32 epoch);

    [address((ee)0x004019A1, (aoc)0x004018A4)]
    extern EETechTreeNode* lookup(int32 id);

    /// thiscall(tech tree, timer): when it is this PC's player's, its screen marked to be drawn anew (timer: its epoch
    /// timer +0x4F8 set again too) - the game's switch of this PC's player (0x53153E) calls it on the new one's
    [address((ee)0x005BC95A, (aoc)0x005CD374)]
    extern void ui_refresh(uint8 timer);
}

/// the tech tree's epoch records, TT + 8 + epoch * 0x54: nodes of their own kind
[@base(typeof(EETechTreeNode)), c_type("ee_tt_epoch"), vtable((ee)0x00830838, (aoc)0x0084612C)]
unsafe struct EETechTreeEpoch
{
    /// an epoch's research time: the data's for a human player, half of it for a computer player
    [address((ee)0x005BD685, (aoc)0x005CE0EB), overrides(typeof(EETechTreeNode)), vtable_site("epoch_time")]
    extern int32 research_time();

    /// the tech tree code's reads (unchanged)
    [offset(0x8), found(v)]
    ee_tech_data* tech_data;

    /// the tech tree code's reads (unchanged)
    [offset(0x40), found(v)]
    int32 needed;

    /// the tech tree code's reads (unchanged)
    [offset(0x48), found(v)]
    int32 done;
}

/// the techs of the priests and the prophets: dbtechtree.dat's ids, the same in both builds (15022 on and the last three
/// of the priests' objects AoC's only: none in the 2017 update's tree). By their effects (dbeffects.dat): the unit's hit
/// points, speed, range, power and what it can convert; the Temple's are its area's, which keeps calamities out
[c_prefix("TECH")]
enum holy_tech : int32
{
    /// the Priest (unit type 1)
    priest = 1076,
    ceremonial_burial = 2052,
    mythology = 3070,
    polytheism = 3071,
    excommunication = 5061,
    inquisition = 6018,
    indulgences = 6060,
    printing_press = 7083,
    reformation = 8060,
    missionaries = 8085,
    religious_tolerance = 9061,
    radio_services = 10060,
    televangelism = 11061,
    religious_resurgence = 12060,
    virtual_services = 13060,
    mind_control = 14050,
    faith_healing = 15022,
    /// the priest of a civilization with the power Emissaries (unit type 724)
    emissary = 1040,
    /// the tower that converts, of one with the power Priest Tower (unit type 752)
    priest_tower = 1051,

    /// the Prophet (unit type 216)
    prophet = 1077,
    mysticism = 1078,
    sandals = 1079,
    shamanism = 2053,
    oracle = 4011,
    sainthood = 5013,
    prophecy = 5060,
    tarot = 7060,
    astrology = 7061,
    occultism = 8061,
    quantum_theology = 15023,

    /// the Temple's area
    ancestor_worship = 2051,
    monotheism = 4060,
    crusades = 6061,
    sunday_school = 9060,
}

/// tech's data of the game, places in its code and numbers
static unsafe class tech
{
    /// the call of tech.fn_epoch_upgrades
    [address((ee)0x0043D365, (aoc)0x0043C9FC)]
    static code call_epoch_upgrades;

    /// thiscall(node, category), AoC's (+ only new): econ.c
    [address((ee)0x005BDDBD, (aoc)0x005CE8C5)]
    static code fn_epoch_upgrades;

    /// EETechTreeNode: char thiscall(tech)
    [value(1)]
    static uint32 slot_tech_available;

    /// a row of the command panel's buttons: a button slot this many on is the one above (EEButton.slot)
    [value(16)]
    static uint32 button_row;

    /// AoC only: the Space Dock's object tech; its button's slot in the game's data (dbbuttons 1313) - the Dock's, which
    /// it covers where both can be built (a map with sea and space)
    [value((ee)none, (aoc)15000)]
    static uint32 space_dock;
    [value((ee)none, (aoc)6)]
    static uint32 space_dock_slot;

    /// AoC only: the Space Turret's object tech; its button's slot (dbbuttons 1339) - the Navy Yard's
    [value((ee)none, (aoc)15009)]
    static uint32 space_turret;
    [value((ee)none, (aoc)22)]
    static uint32 space_turret_slot;

    /// AoC only: the Orbital Space Station's object tech; its button's slot (dbbuttons 1359) - the Lighthouse of
    /// Alexandria's
    [value((ee)none, (aoc)15029)]
    static uint32 orbital_station;
    [value((ee)none, (aoc)28)]
    static uint32 orbital_station_slot;

    /// AoC only: the prophet's Meteor Storm (dbtechtree "Meteor Storm", calamity 32); its button's slot (dbbuttons
    /// 1510) - the Hurricane's (626), which it covers where both can be cast
    [value((ee)none, (aoc)1089)]
    static uint32 meteor_storm;
    [value((ee)none, (aoc)10)]
    static uint32 meteor_storm_slot;

    /// EETechTreeNode::vf6's vtable slot
    [address((ee)0x00830874, (aoc)0x00846168)]
    static vftable vts_tech_researched;
}

/// the game's functions tech.c wraps, by the names the C side gives them
[c_prefix("")]
static unsafe class tech_functions
{
}
