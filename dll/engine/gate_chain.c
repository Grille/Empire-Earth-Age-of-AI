// A GATE'S CHAIN (the player 2026-12-05: a save of his game - P3 at 120.8 min - crashed at the first step after its
// load, every time, the installed build and the one before alike: c0000005 at 0x60383B reading +0x228 of nothing). A
// gate is five pieces in a chain (unit +0x1D0 the piece before, +0x1CC the next; the middle the last, its next none):
// the middle's update while the gate swings (EEUCGate::vf45 0x603790, its animation 0x3A9A / 0x3A9B) sets the opening
// (+0x228) on the first piece (0x60310E: back along +0x1D0 to the start) and on the one after it (0x6030EA: the start's
// +0x1CC) - with the chain cut short after its first piece that is nothing, and the game reads through it. His save
// held P2's gate dying (a piece of its five at no hit points, the chain whole): the step after the load took a dying
// piece away and the middle's update read through the gap. So before the steps of a loaded game and every GC_EVERY
// after, each gate of every player is walked from its first piece: a chain cut (a piece not on its first's chain, a
// back link that isn't the piece before, a loop, other than five pieces of a gate) - and in the first walk after a
// load a gate dying too - is taken apart (each piece its own: the game's take-down walks the chain)
// and down whole, as the game takes a gate down when one of its pieces dies (tests/probes/wall_mend.eeai: the five tiles empty at once) - the AI lays it again (ai/spentwalls.c MENDED, a
// ring's own gates) - and the notice says where, the chain as it was, to find what cut it.
#define GC_EVERY 5000
#define GC_PIECES 5
internal uint32_t g_gc_t;
internal unsigned g_gc_taken;
internal void gate_chains_new_game(void) { g_gc_t = 0; }   // a load or a new game: walked before the first step
internal void gate_chains_check(void) {
    uint32_t now = game_time();
    if (g_gc_t && now >= g_gc_t && now - g_gc_t < GC_EVERY) return;
    int first = !g_gc_t;   // the first walk of a loaded game: a gate dying when it was saved too
    g_gc_t = now ? now : 1;
    unsigned np = game_player_count();
    ee_player **pls = game_players();
    static ee_unit *bad[256], *heads[32];
    int nbad = 0, nheads = 0;
    for (unsigned p = 1; pls && p < np && p < PLAYER_SLOTS; p++) {
        FOR_PLAYER_UNITS(u, pls[p]) {
            if (nbad >= 256) break;
            ee_unit_type *td = unit_get_type_data(u);
            if (!td || unit_type_get_class_id(td) != CLS_GATE) continue;
            if (!unit_get_chain(u) && !unit_get_chained(u)) continue;   // a piece on its own: going down already, or never chained
            ee_unit *h = u;   // its chain's first piece: back along +0x1D0
            for (int k = 0; k < 8 && unit_get_chained(h); k++) h = unit_get_chained(h);
            int n = 0, cut = unit_get_chained(h) != NULL, dead = 0, met = 0;   // cut: a loop - no first piece
            for (ee_unit *c = h, *prev = NULL; c && n <= GC_PIECES; prev = c, c = unit_get_chain(c), n++) {
                ee_unit_type *ct = unit_get_type_data(c);
                cut |= !ct || unit_type_get_class_id(ct) != CLS_GATE || (c != h && unit_get_chained(c) != prev);
                dead |= !unit_alive(c);
                met |= c == u;
            }
            cut |= !met || n != GC_PIECES;   // the piece is not on its first's chain, or the chain too short or long
            if (!cut && !(first && dead)) continue;
            bad[nbad++] = u;   // each piece of the gate as the walk over the units meets it, the one not on the chain too
            int seen = 0;
            for (int k = 0; k < nheads && !seen; k++) seen = heads[k] == h;
            if (seen || nheads == 32) continue;
            heads[nheads++] = h;
            notice("a gate whose pieces don't hang together", "P%u's gate (type %d) at %d,%d: a chain of %d pieces from its first at %d,%d%s%s - taken down before the game's step read through it (engine/gate_chain.c)",
                   p, unit_type_get_id(td), unit_get_x(u), unit_get_y(u), n > GC_PIECES ? GC_PIECES + 1 : n, unit_get_x(h), unit_get_y(h), cut ? ", cut" : "", dead ? (first ? ", dying when it was saved" : ", a piece of it dead") : "");
        }
    }
    // its pieces apart first: the game takes a gate's other pieces down along the same chain (the cut one with them)
    for (int k = 0; k < nbad; k++) { unit_set_chain(bad[k], NULL); unit_set_chained(bad[k], NULL); }
    for (int k = 0; k < nbad; k++) unit_destroy(bad[k], 1, 0, 0);
    g_gc_taken += (unsigned)nbad;
}
