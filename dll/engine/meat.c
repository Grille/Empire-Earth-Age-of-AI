// MEAT KEPT (found 2026-12-24 in the hunting test, 12 citizens on one animal): a citizen about to walk to an animal's meat
// asks for one of the eight places round it (unit_functions.resource_place), each taken while any living unit stands on it.
// None free, the game lets the meat go for the citizen's next resource - and with no other animal in reach the citizen
// stops. The idle ones round the meat kept its places taken: a new order ended the same way, the meat rotted with a dozen
// citizens beside it. So one that would be left without a resource keeps the meat it had, while there is food in it, and
// walks to its middle: those at work let each other pass (collide.c), it works as soon as the meat is in its reach. Another
// animal in reach is still taken first, as the game does. Every player's citizens alike.
internal unsigned g_meat_kept;
internal int meat_has_food(ee_unit *site) {   // a dead animal with food left
    ee_unit_type *td = site ? unit_get_type_data(site) : NULL;
    return td && unit_type_get_family(td) == KIND_ANIMAL && !unit_alive(site) && unit_get_amount(site) > 0;
}
internal void __thiscall hook_gather_destination(eeug_gather *g, ee_unit *u, float *dest) {
    ee_unit *meat = goal_get_site((ee_goal *)g);
    if (!meat_has_food(meat)) meat = NULL;
    eeug_gather_destination(g, u, dest);
    if (!meat || goal_get_site((ee_goal *)g)) return;
    eeug_gather_gather_at(g, meat);
    resource_place(u, meat, dest);   // none free: the meat's middle
    g_meat_kept++;
}
internal void meat_install(void) {
    int ok = patch_gather_destination(hook_gather_destination);
    if (g_log) fprintf(g_log, "# meat kept: %s\n", ok ? "hooked" : "NOT hooked (exe differs)");
}
