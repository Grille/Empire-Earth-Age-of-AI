// WHAT A TYPE IS, as the code asks it: the roles of unit_ids.h (by the game's family and class) and the army families.
// Walls and gates are no weak spot (no economy behind them, only a detour): the family walls (barbed wire too).
internal int is_wall(int type) { return ut_role(type, UTR_WALL); }
// a unit family of the army (soldiers, siege, ships, aircraft ... - not buildings, walls, towers, gates, resources):
// the families as in the statistics code 0x5EB000/0x55DD66
internal int is_army_family(int fam) { return !(class_is_structure(fam) || fam == CLS_LAND_CITIZEN || fam == 0x13 || fam == CLS_NAVAL_CITIZEN || fam == 0x18 || fam == CLS_AMBIENT || fam == CLS_RESOURCE); }   // a dock or a space building no army either (until 2026-12-05 only buildings, fortresses and gates were left out)
internal int is_ram(int type) { return ut_role(type, UTR_RAM); }
internal int is_siege(int type) { return ut_role(type, UTR_SIEGE); }
internal int is_tower_type(int t) { return ut_role(t, UTR_TOWER) || t == UT(B_TANK_OBSTACLE); }   // the tank barrier holds a front too
internal int is_citizen_type(int type) { return ut_role(type, UTR_CITIZEN); }
internal int is_transport(int t) { return ut_role(t, UTR_TRANSPORT); }   // a transport ship (its class)
internal int is_fishing_boat(int t) { return ut_role(t, UTR_FISHING_BOAT); }
// an aircraft by its class: airplanes, helicopters, and Art of Conquest's Space Fighter (class 34, EEUCPlanetSpaceship:
// the airplane's movement over land, water and space alike - docs/engine-notes.md "Movement"; the Planetary Fighter
// is an airplane that flies into space)
internal int is_air_class(int fam) { return fam == CLS_AIRPLANE || fam == CLS_HELICOPTER || fam == CLS_HELICOPTER_TRANSPORT || fam == CLS_PLANET_SPACESHIP; }
// THE FIELD LINE: a field a farmer works - its type has food to gather (the Farm). Art of Conquest's Robotic Farm has
// none: the game pays its food on a timer once it is finished (its building update, type 826: 2 food each period
// of the type), a farmer there has nothing to do and an empty one is no idle field (the player 2026-11-24)
internal int field_farmed(int t) { ee_unit_type *td = type_data(t); return is_field_type(t) && td && unit_type_get_resource_type(td) != 0; }
// the Canine Scout: a land unit of the army's class, but it has no attack and only looks round
internal int is_scout(int t) { return t == UT(DOMESTIC_WOLF); }
// a soldier: of an army family, no siege weapon, ram, citizen or Canine Scout (the player 2026-12-23: "i noticed the ai runs
// away from scout dogs" - a dog near its citizens sent them behind a tower, its scouts home, and counted as a raid)
internal int is_soldier(ee_unit_type *td) {
    int fam = unit_type_get_class_id(td), type = unit_type_get_id(td);
    if (!is_army_family(fam)) return 0;
    return !is_siege(type) && !is_ram(type) && !is_citizen_type(type) && !is_scout(type);
}
