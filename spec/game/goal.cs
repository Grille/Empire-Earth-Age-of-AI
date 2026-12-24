/// a unit's goal, its +0x1EC (EEUnitGoal, EEUG*)
[c_type("ee_goal")]
unsafe struct EEUnitGoal
{
    /// (aim.c: 2 while it attacks)
    [offset(0x5), found(b)]
    uint8 state;

    /// 0 from the base constructor 0x6283AB: +1 per path request for the goal (EEUnitClass::vf52 0x6222A8), +8 per
    /// detour waypoint pair (vf53 0x6225E7) (the AoC decompilation: mPathAttempts)
    [offset(0x18), found(c), guess]
    int32 path_tries;

    /// 1 for a goal from an order (commands, the AI), 0 for the unit's own (its target search); the guard return skips
    /// an ordered one
    [offset(0x1C), found(c)]
    uint8 ordered;

    /// 0 from the base constructor; the group dispatch 0x5DB641 (and 0x5E94C1, 0x5EF6A7) sets 1 on each member's goal:
    /// vf52 asks EEPathManager::request for a sector route only without it
    [offset(0x1D), found(c), guess]
    uint8 no_sectors;

    [offset(0x20), found(c)]
    float32 dest_x;

    /// the destination's y
    [offset(0x24), found(c)]
    float32 dest_y;

    /// the destination's z
    [offset(0x28), found(c)]
    float32 dest_z;

    /// a kind 6 goal's target
    /// a kind 6 goal's target - the contact test (EEPhysicsModel::vf14, AoC vf15) lets two units at work on kind 6 meet
    /// only when it is the same
    [offset(0x38), found(c)]
    void* _0x38;

    /// a kind 4 goal's target
    /// a kind 4 goal's target - the same for kind 4
    [offset(0x3C), found(c)]
    void* _0x3c;

    [offset(0x50), found(c)]
    EEUnit* holder;

    /// vf25: a condition of the unit's script (the .tai's names: RepairSiteInRange 0xFAE ...) as the goal's kind
    /// answers it, the base's (0x6283xx) for the rest; thiscall(goal, unit, condition id)
    [slot(25)]
    extern char8 condition(EEUnit* u, uint32 cond);

    /// vf2, GetDestination: where the goal sends the unit, into dest[3] (PrepareToMove 0x6222A8 asks it)
    [slot(2)]
    extern void destination(EEUnit* u, float32* dest);

    /// vf22: the goal into a save - thiscall(goal, 2 not looked at, the stream): its fields one by one through the
    /// stream's writes (vf 0x94 a dword, 0x74 a byte, 0x90 ...), the first that fails ends it; 0 written
    [slot(22), address((ee)0x006286AF, (aoc)0x0063C7BD)]
    extern int32 save(uint32 p1, uint32 p2, void* stream);

    /// vf27: a building the goal works on is replaced by another (wall pieces joining up): thiscall(goal, old unit, the
    /// new one's reference, 0 - the caller's; it returns with ret 0xC)
    [slot(27)]
    extern void replaced(EEUnit* old, void* repl, int32 arg);

    /// vf29: the goal's work at a step - thiscall(goal, unit); the heal goal's adds the healer's heal to its target
    /// every 1000 ms counted (0x612EF8)
    [slot(29)]
    extern void work(EEUnit* u);

    /// thiscall(goal 0xFBA object, unit) (0x5ED24B)
    [address((ee)0x0060FE7E, (aoc)0x006226CF)]
    // in 0x5ED24B: goal_fits on a dynamic_cast, unchecked
    [call_site("goal_fits", (ee)0x005ED9BF, (aoc)0x005FBA9C)]
    extern char8 fits(void* unit);

    /// the same goal's other constructor: thiscall(goal, float pt[3], 6 dwords - a float among them), the group's
    /// dispatch gives each unit its slot with it
    [address((ee)0x00614D47, (aoc)0x00627742)]
    // the group's dispatch (0x5DB641): each unit's location goal at its slot, goal_move_at_game
    [call_site("slot_goal", (ee)0x005DC902, (aoc)0x005ED231)]
    extern void* move_at_game(float32* p2, uint32 p3, uint32 p4, uint32 p5, uint32 p6, uint32 p7, uint32 p8);

    /// EEUGUnloadTransport: new 0x40
    [address((ee)0x00615A1F, (aoc)0x006283FF)]
    // the calls of goal_unload_init (landing.c; the last, 0x615AE6, the unload goal's copy)
    [call_site("unload_ctor", (ee)0x00445AAD, (aoc)0x00444CCD)]
    [call_site("unload_ctor", (ee)0x00483E4D, (aoc)0x004884B9)]
    [call_site("unload_ctor", (ee)0x0048CC5D, (aoc)0x00491733)]
    [call_site("unload_ctor", (ee)0x0048D022, (aoc)0x00491AF8)]
    [call_site("unload_ctor", (ee)0x004BF82A, (aoc)0x004C86E9)]
    [call_site("unload_ctor", (ee)0x005B3E23, (aoc)0x005C4E31)]
    [call_site("unload_ctor", (ee)0x005DC81B, (aoc)0x005ED156)]
    [call_site("unload_ctor", (ee)0x00615AE6, (aoc)0x006284E2)]
    extern EEUnitGoal* unload_init(EEUnit* holder, int32 x, int32 y, int32 flag);

    /// thiscall(load goal, unit): the unit into its pending passengers (if not there), as EEMLoadTransport adds to a
    /// load under way
    [address((ee)0x0061321D, (aoc)0x00625AB4)]
    extern void add_passenger(EEUnit* u);
}

/// the build-or-repair goal (EEUGBuildRepair)
[@base(typeof(EEUnitGoal)), c_type("ee_build_goal"), vtable((ee)0x008319F0, (aoc)0x0084740C)]
unsafe struct EEUGBuildRepair
{
    /// its dump's Target Center
    [offset(0x2C), found(c)]
    vec3 center;

    /// the building's type data (its dump's Target Class)
    [offset(0x40), found(c)]
    EEUnitClass* target_class;

    /// the player's tech tree node of the type's tech
    [offset(0x44), found(c)]
    EETechTreeNode* tech_node;

    /// the type's tech (type +0x4E0; 100000 none)
    [offset(0x48), found(c)]
    int32 tech_id;

    /// the building's type (its dump's Target Type)
    [offset(0x4C), found(c)]
    int32 type_id;

    /// EEUGBuildRepair constructor: thiscall(goal, player, building, 1)
    [address((ee)0x0060BAD0, (aoc)0x0061E164)]
    extern EEUnitGoal* init(EEPlayer* pl, EEUnit* building, int32 flag);

    /// the citizen script's BuildSiteValid (condition 0xFB7): 1 while no unit on the building's ground is in the way
    /// (unit.site_blocker 2 for none) and no other started building stands there - false turns a human player's build
    /// order into a move there (citizen.tai's CheckOwner -> ConvertToLocationGoal), a computer's waits
    [address((ee)0x0060D12A, (aoc)0x0061F85E)]
    extern char8 site_valid();

    /// its script conditions: RepairSiteInRange (0xFAE, 0x60BC54) only on a tile of the building's ring (its type's
    /// vf 0x44 lists them), BuildSiteValid (0xFB7, site_valid), BuildSiteClear (0xFB5) ... - citizen.tai's
    /// CheckRepairSiteAccessibility goes idle on a false RepairSiteInRange at the walk's end, no second try
    [address((ee)0x0060D4FD, (aoc)0x0061FC4B), overrides(typeof(EEUnitGoal))]
    [vtable_site("build_condition")]
    extern char8 condition(EEUnit* u, uint32 cond);

    /// its replacement: the new reference counted and kept - read without a check. A citizen's work on a building of
    /// the walls family (0x60C0F5) asks for the piece replacing it (0x6311A8) and passes what it gets: none for a gate
    [address((ee)0x0060D759, (aoc)0x0061FEB2), overrides(typeof(EEUnitGoal))]
    [vtable_site("build_replaced")]
    extern void replaced(EEUnit* old, void* repl, int32 arg);

    /// its save: the base's, then its building's id (_0x3c's +0x24) read without a check - the goal's own functions
    /// (vf2, vf6, vf8) allow for no building, and its load's fixup (vf20, 0x60CC3A) reads an id of -1 as none
    [address((ee)0x0060CD59, (aoc)0x0061F47F), overrides(typeof(EEUnitGoal))]
    [vtable_site("build_save")]
    extern int32 save(uint32 p1, uint32 p2, void* stream);
}

/// the load-into-a-transport goal (EEUGLoadTransport)
[@base(typeof(EEUnitGoal)), c_type("ee_load_goal"), vtable((ee)0x00831DC0, (aoc)0x008477F8)]
unsafe struct EEUGLoadTransport
{
    /// EEUGLoadTransport: new 0x68
    [address((ee)0x0061487F, (aoc)0x00627286)]
    extern void* init(void* p2, void* p3, int32 p4);
}

/// the garrison goal (EEUGLoadGarrison): citizens into a Settlement, Town Center, Capitol or Improved Granary for good -
/// each one entering (0x5E8830) adds its transport size to the holder's garrisoned and is removed (no death); a
/// Settlement full (5) becomes a Town Center, a Town Center full (15) a Capitol (0x6147B0 -> unit_convert 0x62F192: a
/// new unit, the hit points' fraction kept), each step only once its build tech (type +0x4E0) is open; a Capitol fills
/// to 50 for the bonus only. The bonus: stone, gold and iron dropped there from a mine within 4.5 tiles of it count
/// 5% more per citizen inside up to 5, 2.5% up to 15, 1.5% beyond (0x62F4D3, type +0x450). The player's right-click is
/// EEMLoadGarrison::vf10 (0x4B8FEF): flag 0; the game's own AI (0x46CA7E) passes 1
[@base(typeof(EEUnitGoal)), c_type("ee_garrison_goal"), vtable((ee)0x00831D20, (aoc)0x00847754)]
unsafe struct EEUGLoadGarrison
{
    /// the units still to come in, a std::vector at +0x24 (the load goal's base, as EEUGLoadTransport's: add_passenger
    /// 0x61321D pushes there, AoC 0x625AB4 the same) - its first; the holder's order stays when the last is in, unless
    /// that fills it (the player's game of 2026-11-15: 28 of P4's 30 orders with none to come, for good)
    [offset(0x28), found(c)]
    EEUnit** pending_first;

    /// the end of the units still to come in (pending_first)
    [offset(0x2C), found(c)]
    EEUnit** pending_last;

    /// new 0x74: thiscall(goal, holder, vector of the units {_, begin, end, cap}, flag) - the load goal's base
    /// (0x613080) as EEUGLoadTransport's
    [address((ee)0x00614120, (aoc)0x00626B0E)]
    extern void* init(void* p2, void* p3, int32 p4);
}

/// the go-to-a-location goal (EEUGLocation)
[@base(typeof(EEUnitGoal)), c_type("ee_location_goal"), vtable((ee)0x00831E64, (aoc)0x008478A0)]
unsafe struct EEUGLocation
{
    /// the heading to face on arrival (its dump's Yaw)
    [offset(0x2C), found(c)]
    float32 yaw;

    /// a forced move; 0 an attack-move (vf8's AttackMove, vf21 zeroes the unit's scan_ms)
    [offset(0x30), found(c)]
    uint8 forced;

    /// Should Face: on arrival it turns to yaw (state 0x232E) instead of idling (5000)
    [offset(0x31), found(c)]
    uint8 face;

    /// Is Auto Waypoint: assign_goal doesn't make it the current goal
    [offset(0x32), found(c)]
    uint8 auto_waypoint;

    /// Use Group Movement (the copy vf4 carries it)
    [offset(0x33), found(c)]
    uint8 group_move;

    /// its dump's Group Path State
    [offset(0x34), found(c)]
    uint8 group_path_state;

    /// new 0x38
    [address((ee)0x00614CE6, (aoc)0x006276E1)]
    extern void* init(float32* p2, int32 p3, char8 p4, char8 p5, float32 p6, char8 p7, char8 p8);
}

/// the cast-a-power goal (EEUGCastCalamity, new 0x34; its constructor goal.fn_goal_cast_ctor(caster, target unit or
/// 0, the tile x, y as ints - the AI's earthquake analyser 0x40A48E converts them to floats + 0.5 for its own test -, the
/// power's tech, 1) - EEMCastCalamity::vf10 0x4B455D (the right-click with a power button) gives it to
/// the first unit of the selection whose power is the calamity's cost or more, the game's own AI's prophet analysers
/// (AoC 0x40B9C9) the same, then the state 8000)
[@base(typeof(EEUnitGoal)), c_type("ee_cast_goal"), vtable((ee)0x00831A6C, (aoc)0x0084748C)]
unsafe struct EEUGCastCalamity
{
    /// the caster, referenced (the constructor's first argument)
    [offset(0x20), found(c)]
    EEUnit* caster;

    /// the power's tech (dbtechtree: the prophets' 1013 fire, 1016 malaria, 1017 volcano, 1018 earthquake, 1019
    /// plague, 1022 hurricane), the constructor's fifth argument
    [offset(0x30), found(c)]
    int32 tech;
}

/// the heal-a-unit goal (EEUGHealUnit): a healer's heal search (a priest's, a strategist hero's: its type's heal
/// delay, unit.heal_search_s counted down) finds a hurt unit in sight and puts this goal in front of a move it has,
/// else in place of its goal (the AoC decompilation's EEUnitAI kActionLookForHealee) - a heal is a goal of its own
[@base(typeof(EEUnitGoal)), c_type("ee_heal_goal"), vtable((ee)0x00831C04, (aoc)0x00847630)]
unsafe struct EEUGHealUnit
{
    /// its work: the target healed while it is alive, its own or its owner allied towards the healer's
    [address((ee)0x00612EF8, (aoc)0x00625789), overrides(typeof(EEUnitGoal))]
    [vtable_site("heal_work")]
    extern void work(EEUnit* u);
}

/// a power (a calamity: dbcalamity.dat's record; the manager's list by the tech's calamity, tech data +0x44)
[c_type("ee_calamity"), vtable((ee)0x00827EA8, (aoc)0x0083C6C4)]
unsafe struct EECalamityClass
{
    /// the power it costs the caster (vf4 0x4A8A22, AoC 0x4ADCEB: EEMCastCalamity::vf10 casts when the caster's power
    /// is this or more); the 2017 update's prophets: earthquake 50, volcano 60, fire 75, hurricane, plague, malaria 100
    [offset(0x20), found(c)]
    int32 cost;
}

/// the powers ([goal.calamities], made at the first use: 0x40CEBD, AoC 0x40C44D)
[c_type("ee_calamity_mgr"), vtable((ee)0x00827EF8, (aoc)0x0083C714)]
unsafe struct EECalamityManager
{
    /// the powers by calamity number, a vector (0x4A8FB7, AoC 0x4AE749: begin +0x18, end +0x1C)
    [offset(0x18), found(c)]
    EECalamityClass** begin;

    [offset(0x1C), found(c)]
    EECalamityClass** end;
}

/// goal's data of the game, places in its code and numbers
static unsafe class goal
{
    /// EEUGCastCalamity(caster, target or 0, int tile x, int tile y, tech, 1), thiscall on new goal.size_goal_cast
    [address((ee)0x0060E2FF, (aoc)0x006209C9)]
    static code fn_goal_cast_ctor;

    /// EEMCastCalamity::vf10's new (AoC 0x4BC8C2 and the AI's 0x40B9C9: 0x34 too)
    [value(0x34)]
    static uint32 size_goal_cast;

    /// EECalamityClass: thiscall(power, caster, float pos[3], tile x, tile y, 1, the unit clicked or 0) - 0 when it may
    /// be cast there (EEMCastCalamity::vf10's second loop passes its target, +0x14)
    /// (the base 0x4A8952: 1 the caster's power short of the cost or the tile unexplored, 2 under an enemy Temple's
    /// protection; EEMCastCalamity::vf10 0x4B46A4 asks it before it gives the goal, the AI's analysers before they pick
    /// a place; the powers' own classes override it)
    [value(15)]
    static uint32 slot_calamity_check;

    /// makes [goal.calamities] when 0 (EEMCastCalamity::vf10's first call; void(void))
    [address((ee)0x0040CEBD, (aoc)0x0040C44D)]
    static code fn_calamities_make;

    /// the powers, 0 until the first use made them
    [address((ee)0x008CF8D0, (aoc)0x008E5FB0)]
    static EECalamityManager* calamities;

    [address((ee)0x005F0634, (aoc)0x005FE8DA)]
    static code at_goal_set_read;

    /// EEUGAttack(unit, target, 1); AoC + a byte: attack.c
    [address((ee)0x0060AD45, (aoc)0x0061D337)]
    static code fn_goal_attack_ctor;

    /// goal.fn_goal_attack_ctor
    [value((ee)64, (aoc)68)]
    static uint32 size_goal_attack;

    /// goal_build_init
    [value(92)]
    static uint32 size_goal_build;

    /// goal_load_ctor
    [value(0x68)]
    static uint32 size_goal_load;

    /// EEUGLoadGarrison (EEMLoadGarrison::vf10 0x4B8FEF, AoC 0x4C1722: new 0x74 in both)
    [value(0x74)]
    static uint32 size_goal_garrison;

    /// goal_move_ctor
    [value(56)]
    static uint32 size_goal_move;

    /// goal_unload_init
    [value(64)]
    static uint32 size_goal_unload;

    /// EEUGLoadContainer: thiscall(goal, unit) - the unit out of its holder's load goal's pending passengers
    /// (0x613992; AoC 0x626229, the same code)
    [value(19)]
    static uint32 slot_goal_drop;

    /// EEUGLoadTransport: a unit's part of the load goal
    [value(4)]
    static uint32 slot_goal_part;

    /// EEUGoal: thiscall(goal, unit, float out[3]) - where the goal sends the unit (PrepareToMove 0x6222A8)
    [value(2)]
    static uint32 slot_goal_target;

    [address((ee)0x00831968, (aoc)0x00847380)]
    static vftable vt_goal_attack;

    [address((ee)0x008319F0, (aoc)0x0084740C)]
    static vftable vt_goal_build;

    /// EEUGLoadTransport: the holder's goal and each unit's part (0x614833), the holder at +0x50
    [address((ee)0x00831DC0, (aoc)0x008477F8)]
    static vftable vt_goal_load;

    [address((ee)0x00831E64, (aoc)0x008478A0)]
    static vftable vt_goal_location;

    /// EEUGUnloadTransport (new 0x40, ctor 0x615A1F(transport, x, y, flag))
    [address((ee)0x00831F5C, (aoc)0x008479A0)]
    static vftable vt_goal_unload;
}

/// the attack-a-unit goal (EEUGAttackUnit, 0x40 bytes; its constructor 0x60AD45 sets the attacker +0x2C, the target
/// +0x30 and the target's tile +0x34 / +0x38)
[@base(typeof(EEUnitGoal)), c_type("ee_attack_goal"), vtable((ee)0x00831968, (aoc)0x00847380)]
unsafe struct EEUGAttackUnit
{
    /// the unit it attacks, referenced (the constructor 0x60AD45); its readers take the target's hp, type and stats
    /// (0x5F1214, EEUCMissile / EEUCProjectile::vf39, 0x61B677)
    [offset(0x30), found(c)]
    EEUnit* target;

    /// vf16: the attacker's tick in its attack states - AttackEnemyUnit (2001): its attack animation set (restarted
    /// at the first frame), the blow if the frame is the strike frame, else its reload to wait (AoC: reload_wait);
    /// FaceEnemyUnit (2012): turned towards the target (the walk animation 0xD while not facing it)
    [slot(16), address((ee)0x0060B26F, (aoc)0x0061D8DC)]
    [vtable_site("attack_unit_tick")]
    extern void tick(EEUnit* u);
}

/// the unload-a-transport goal (EEUGUnloadTransport, new 0x40; its constructor 0x615A1F(transport, x, y, flag) -
/// goal.vt_goal_unload; its out-of-synch dump 0x615AF3 names its fields)
[@base(typeof(EEUnitGoal)), vtable((ee)0x00831F5C, (aoc)0x008479A0)]
unsafe struct EEUGUnloadTransport
{
    /// its dump's "First Cargo Tile" (0x615AF3); unload_init 0x615A1F zeroes it
    [offset(0x2C), found(c)]
    ivec2 first_cargo_tile;

    /// its dump's "Unload Tile", x (y at +0x38: the base's _0x38): unload_init stores x, y, 0x483D97 tries shore
    /// tiles into it, 0x48CE8F copies it into a new unload goal
    [offset(0x34), found(c)]
    int32 unload_tile_x;

    /// its dump's "Unload Range Squared": unload_init sets the transport type's +0x4AC squared (AoC type +0x1B0)
    [offset(0x3C), found(c)]
    float32 unload_range_sq;
}

/// the explore goal (EEUGExplore; its dump vf5 0x60ECF6)
[@base(typeof(EEUnitGoal)), vtable((ee)0x00831AE8, (aoc)0x0084750C)]
unsafe struct EEUGExplore
{
    /// its dump's "Tile Location X" (vf5 0x60ECF6): vf31 0x60F318 returns it + 0.5; the dispatch 0x5DD463 sets the
    /// unit's x
    [offset(0x3C), found(c)]
    int32 tile_x;

    /// its dump's "Tile Location Y" (the dispatch 0x5DD463 after a cast to EEUGExplore)
    [offset(0x40), found(c)]
    int32 tile_y;
}

/// the gather goal (EEUGGather)
[@base(typeof(EEUnitGoal)), vtable((ee)0x00831B80, (aoc)0x008475A8)]
unsafe struct EEUGGather
{
    /// its out-of-sync dump's "Gathering Flag" (vf5 0x60FB62 prints it): 1 while it works the resource, 0 while it
    /// carries to the drop-off (the debug texts vf7 0x6103EF / vf8 0x6104A4: "gather" / "Gathering" while set,
    /// "dropoff" / "Dropping Off" while 0); 0x6106F9 sets 1 when it starts on a resource, 0x610A3D (a settlement to
    /// build instead) and 0x610BB6 (the resource full) clear it, vf20 too; the script condition 0x138F returns it (the
    /// AoC decompilation: mGathering)
    [offset(0x40), found(c)]
    uint8 gathering;

    /// its out-of-sync dump's "Waiting Flag" (vf5 0x60FB62): 0x610BB6 sets 1 (gathering 0) when the resource has no
    /// room for it and it is far off - it then waits at its waiting area (its dump's "Waiting Area", where vf18
    /// measures the distance instead of the reach); 0x6106F9 clears it when it starts; the script condition 0x139B
    /// returns it (the AoC decompilation: mWaiting)
    [offset(0x41), found(c)]
    uint8 waiting;

    /// its storage, where its citizen unloads (+0x3C: the old one's reference released, the new one's taken; the AoC
    /// decompilation: SetStorage) - the AI's assignment (0x48C81C) makes the goal with none, the citizen's FindStorage
    /// state sets it once it is full; the player's drop-off order sets its building
    [address((ee)0x0061135D, (aoc)0x00623C5E)]
    extern void store_at(EEUnit* storage);

    /// its resource (+0x38: the old one's reference released, the new one's taken; NULL none)
    [address((ee)0x0061133C, (aoc)0x00623C3D)]
    extern void gather_at(EEUnit* resource);

    /// vf2, GetDestination: where the citizen walks for its work, into dest[3] - the resource's free place beside it
    /// (resource_place), the waiting area while it waits, the storage while it carries. An animal (living or its meat)
    /// or a tree without a free place is let go for the citizen's next resource (citizen_next_resource) until one has a
    /// place or none is left: then its site is NULL and the citizen stops
    [address((ee)0x0060F76D, (aoc)0x00621FB5), overrides(typeof(EEUnitGoal))]
    [vtable_site("gather_destination")]
    extern void destination(EEUnit* u, float32* dest);
}
