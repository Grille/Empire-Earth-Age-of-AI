// COLLISION (`ship_collide`, `land_collide`; docs/engine-notes.md "Collision"): the game keeps units apart only by a
// contact list rebuilt on a tile change, from the tiles within the unit's own size, and tests each contact as two
// lines along the headings without width (ships) or as circles: ships side by side or at a shallow angle pass through
// each other, a small unit next to a big one never sees it; a hit halves the speed of the smaller (per contact, every
// step) and pushes it back in one jump after its step. Here, in the models' collision step (slot 18: after the step,
// before the push is applied), every unit is a hull - a ship a capsule along its heading, the game's size (+0x244) its
// length, UC_WIDTH of it its width; a land unit a circle of that diameter, as the game's circle test has it - and
// each unit near (the unit grid, not the contact list) of the same kind of movement (model_kind: ships, submarines -
// the game lets them meet only submarines, so they pass under ships -, land units with hovercraft) whose hull overlaps
// is pushed off along the line between their nearest points: UC_RELAX of the overlap a step, shared by size when the
// other moves too (it does its own part in its own step), all of it against one standing - but a standing friendly one
// (same owner or allied) steps aside by its part; friendly hulls count at friendly_collision of their size. A unit heading into another veers off to the right. A
// unit at work (gathering, building: UNIT_AT_WORK on a kind 6 or 4 goal, on its way to it too) passes everyone and is
// passed by everyone. The game's test stops two at the same work: here, where every overlap counts, the hunters at a
// carcass were a wall to those still on their way to it; the ones held up longest found no way round and dropped the
// whole order, idle beside the meat until clicked again (GitHub issue 13; the player 2026-12-22: "hunters of the human
// player sometimes just stop and stand around"). 12 citizens hunting 20 minutes: 81 such stops in 6 games, Art of
// Conquest 51 in 4; with those at work passed 0 and 2 (two more in 2 other games), the last ones held off by an animal
// of the herd or by hunters still fighting beside the meat; passing both ways none in 12 games. The
// push goes through the game's own (value_movement_slot_pm_push: terrain and buildings tested, no faster than the top speed); the
// speed is left alone, so a unit pressing on another slides along it. A unit at rest (not at work) moves its share off
// other units at rest every UC_REST_EVERY steps - else a crowd that stopped on one spot stays one blob - in movement
// mode 0 for the push, so it doesn't play its walk; overlaps under UC_REST_SLOP are left, so the crowd settles.
// Gatherers and builders standing at their work part too (uc_work_apart). Only + - * / and sqrtf: the same on every PC.

#define UC_WIDTH 0.35f   // a ship's width, a share of its length
#define UC_RELAX 0.5f    // the share of an overlap undone a step
#define UC_SIDESTEP 0.5f   // heading into another: the push turned this much (x how straight) to the side, starboard unless the other lies clearly to port
#define UC_REST_SLOP 0.05f // tiles: at rest a lighter overlap is left - the positions settle instead of trading shoves
#define UC_REST_EVERY 4   // a unit at rest looks for overlaps every this many steps (its share of each, the other does its own)

internal int g_uc_on[4];                  // by model_kind
internal float g_uc_biggest[4];           // the largest size met of the kind: how far to look for an overlap
internal unsigned g_uc_rest;                 // pushes of units at rest off each other
#define UC_REST_LOCK 3          // pushes at rest back against the one before, since it last moved on its own: then it
                                // stays put - units pressed between others and something the push can't move shuffled
                                // for ever; pushes on the same way are progress and don't count
#define UC_TOUCH 0.1f           // tiles: a gap this narrow counts as touching (uc_weight_against)
#define UC_BEHIND 0.5f          // a neighbour within 60 degrees of the push's direction is in its way
#define UC_MEM 16384
struct uc_rest { uint32_t id; int n, looks; vec2 last; vec2 slide; uint32_t slide_ms; };   // a unit's reversals at rest and its last push; at work its looks with an overlap since it walked; the way off the hulls it last pressed into and when (collide_slide)
internal struct uc_rest g_uc_mem[UC_MEM];

internal struct uc_rest *uc_rest_of(ee_unit *u) {
    uint32_t id = (uint32_t)unit_get_serial(u), h = (id * 2654435761u) % UC_MEM, i = h;
    for (int k = 0; k < 8; k++, i = (h + (uint32_t)k) % UC_MEM)
        if (g_uc_mem[i].id == id || !g_uc_mem[i].id) break;
    if (g_uc_mem[i].id != id) { memset(&g_uc_mem[i], 0, sizeof g_uc_mem[i]); g_uc_mem[i].id = id; }
    return &g_uc_mem[i];
}

// SLIDING (`collide_slide`; the player, 2026-11-11: a fleet of battleships sailing one way, some of them turned
// sideways): a moving unit steers at its point - its place in the formation, a point on its route -, and one whose
// point lies beyond a neighbour presses into it, is pushed back off it and so moves the way the others do while it
// points at its point: tests/probes/fleet_heading.eeai, 24 dreadnoughts, a ship heading 175 degrees and moving 152 for
// seconds, nothing turning. Here the hull it pressed into (uc_separate: the way off it, summed over those it heads
// into) bends its aim: the part of the way to its point that goes into that hull is taken out (shiproute.c's turn
// hook), so it steers along the hull - the way it is actually moving - and turns back to its point once nothing is in
// the way. Kept UC_SLIDE_MS of game time after the last press, else the aim flicked between the two each step it
// parted. Head-on (little left of the way) the aim stays: the sidestep takes it past. 24 dreadnoughts (game_seed 1-4),
// off / on: sailing straight (the heading turning 8 degrees a second or less) off their way by more than 20 degrees
// 4.2% / 1.0% of the time (90% within 10 / 1.8 degrees), turning p90 17-23 / 9-10 degrees; the median ship in 1 s
// later, the paths 3% longer. Ships only: land units (march_gap.eeai, 51 through a 3-tile gap, game_seed 1-3) stood
// short of the goal 637-870 s together against 236-332, 1-2 never arrived - a crowd sliding along itself stops
// pushing through.
#define UC_SLIDE_MS 1000
#define UC_SLIDE_LEFT 0.3f      // less than this share of the way to the point left along the hull: head-on, the aim stays
internal int g_uc_slide;
internal unsigned g_uc_slid;   // turns whose aim was bent

// u's aim from pos at to, bent along the hull it last pressed into (into out): 1, else 0 (the aim as it is)
internal int uc_slide_aim(ee_unit *u, const float *pos, const float *to, float *out) {
    if (!g_uc_slide || !u) return 0;
    struct uc_rest *r = NULL;   // looked up, not taken: every unit's turn comes here, land units' too
    uint32_t id = (uint32_t)unit_get_serial(u), h = (id * 2654435761u) % UC_MEM;
    for (int k = 0; k < 8 && !r; k++)
        if (g_uc_mem[(h + (uint32_t)k) % UC_MEM].id == id) r = &g_uc_mem[(h + (uint32_t)k) % UC_MEM];
    if (!r || !r->slide_ms || game_time() - r->slide_ms > UC_SLIDE_MS) return 0;
    vec2 d = v2(to[0] - pos[0], to[1] - pos[1]);
    float into = vec2_dot(d, r->slide), len = vec2_len(d);
    if (into >= 0 || len < 0.01f) return 0;
    vec2 s = vec2_sub(d, vec2_scale(r->slide, into));
    if (vec2_len(s) < UC_SLIDE_LEFT * len) return 0;
    s = vec2_scale(s, len / vec2_len(s));   // as far ahead as the point was: the turn's distance stays
    out[0] = pos[0] + s.x; out[1] = pos[1] + s.y; out[2] = to[2];
    g_uc_slid++;
    return 1;
}
// a and b friendly: one owner, or two players allied both ways (not nature's: its animals stay strangers)
internal int uc_friendly(ee_unit *a, ee_unit *b) {
    ee_player *pa = unit_get_owner(a), *pb = unit_get_owner(b);
    if (pa == pb) return 1;
    return pa && pb && player_get_not_gaia(pa) && player_get_not_gaia(pb) && !is_enemy(pa, pb) && !is_enemy(pb, pa);
}
internal unsigned g_uc_steps, g_uc_hits;   // collision steps taken over, overlaps pushed off
internal float g_uc_deepest;               // the deepest overlap met (tiles)

struct uc_hull { vec2 a, b, dir; float r, len; };   // a capsule: the segment a-b, its radius; the heading, the unit's length

internal struct uc_hull uc_hull_of(ee_unit *u, int kind) {
    struct uc_hull h;
    vec3 p = unit_get_pos(u), f = unit_get_facing(u);
    vec2 c = v2(p.x, p.y), d = v2(f.x, f.y);
    float n = vec2_len(d);
    d = n > 0.0001f ? vec2_scale(d, 1.0f / n) : v2(0, 1);
    h.dir = d;
    h.len = unit_get_size(u);
    h.r = h.len * (kind == MODEL_LAND ? 1.0f : UC_WIDTH) * 0.5f;
    float half = h.len * 0.5f - h.r;
    if (half < 0) half = 0;
    h.a = vec2_sub(c, vec2_scale(d, half));
    h.b = vec2_add(c, vec2_scale(d, half));
    return h;
}


// the nearest points of segments p1-q1 and p2-q2 (Ericson, Real-Time Collision Detection 5.1.9): into *c1, *c2
internal void uc_nearest(vec2 p1, vec2 q1, vec2 p2, vec2 q2, vec2 *c1, vec2 *c2) {
    vec2 d1 = vec2_sub(q1, p1), d2 = vec2_sub(q2, p2), r = vec2_sub(p1, p2);
    float a = vec2_dot(d1, d1), e = vec2_dot(d2, d2), f = vec2_dot(d2, r), s = 0, t = 0;
    if (a <= 1e-6f && e <= 1e-6f) s = t = 0;
    else if (a <= 1e-6f) t = clamp01(f / e);
    else {
        float c = vec2_dot(d1, r);
        if (e <= 1e-6f) s = clamp01(-c / a);
        else {
            float b = vec2_dot(d1, d2), den = a * e - b * b;
            s = den > 1e-9f ? clamp01((b * f - c * e) / den) : 0;
            t = (b * s + f) / e;
            if (t < 0) { t = 0; s = clamp01(-c / a); }
            else if (t > 1) { t = 1; s = clamp01((b - c) / a); }
        }
    }
    *c1 = vec2_add(p1, vec2_scale(d1, s));
    *c2 = vec2_add(p2, vec2_scale(d2, t));
}

// a unit's kind of movement (model_kind), 0 for one the collision leaves alone: gone, inside a transport or building,
// a resource (fish move on the ships' model)
internal int uc_kind(ee_unit *c) {
    ee_unit_type *td = unit_get_type_data(c);
    if (!td || !unit_get_valid(c) || !unit_alive(c) || unit_get_holder(c)) return 0;
    int cat = unit_type_get_family(td);
    return cat == KIND_RESOURCE || cat == KIND_FISH ? 0 : model_kind(unit_type_get_model(td));
}

// THE WALKS BY TYPE (the player 2026-12-09: "the simulation slows down noticably at 1000+ units"; his save of 217
// minutes: the collision's walks two thirds of the unit grid's visits, 44 million in 23 game seconds): a unit whose
// type moves otherwise than `kind` (a building, a tree, a resource, a ship among land units) is left out as the walk
// meets it - by its type alone, before its place and size are read. uc_kind would refuse it a few tests later, and
// nothing between does anything: the same units met in the same order, the same game.
internal int uc_type_kind(ee_unit_type *td, int kind) {
    int cat = unit_type_get_family(td);
    return cat != KIND_RESOURCE && cat != KIND_FISH && model_kind(unit_type_get_model(td)) == kind;
}
internal struct grid_it uc_walk(ee_unit *u, int reach, int kind) {
    struct grid_it it = grid_it_box(unit_get_x(u), unit_get_y(u), reach, 1);
    it.keep = uc_type_kind;
    it.keep_arg = kind;
    return it;
}

// u's work (a kind 6 or 4 goal it is at: gathering, building), else 0 - the flag alone stays set on an idle citizen
internal int uc_work(ee_unit *u) {
    ee_goal *g = unit_get_goal_object(u);
    int k = g && unit_get_at_work(u) ? goal_get_state(g) : 0;
    return k == 6 || k == 4 ? k : 0;
}

// a standing unit's push applied in movement mode 0: it moves without the pushed walk (the game's state 13)
internal void uc_push_quiet(void *model, ee_unit *u) {
    int mode = unit_get_move_mode(u);
    unit_set_move_mode(u, 0);
    model_push(model, u);
    unit_set_move_mode(u, mode);
}

internal int uc_moves(ee_unit *u) { return unit_get_speed(u) > 0.05f || unit_get_turn_rate(u) != 0; }

// a standing land unit's weight against a mover pushing it along dir: its size squared x (1 + 8^n) for the n standing
// units it touches on that side (within UC_BEHIND of dir; none: x 1) - a unit steps aside freely, but not into the
// others: they had been pressed into each other, sprang back after the mover or slid round one another. A count of
// every neighbour weighed the crowd's edge light, which then was pushed into the heavy middle; 1 + 2^n of the units
// behind still let a truck press citizens together (their size squared 0.09 against its 0.49)
internal float uc_weight_against(int kind, ee_unit *c, float len, vec2 dir) {
    vec3 p = unit_get_pos(c);
    int n = 0, reach = (int)((len + g_uc_biggest[kind]) * 0.5f + UC_TOUCH) + 1;
    for (struct grid_it it = uc_walk(c, reach, kind); grid_it_next(&it); ) {   // THE WALKS BY TYPE
        ee_unit *b = it.u;
        if (b == c) continue;
        vec3 q = unit_get_pos(b);
        vec2 rel = v2(q.x - p.x, q.y - p.y);
        float lim = (len + unit_get_size(b)) * 0.5f + UC_TOUCH, d2 = vec2_len2(rel);
        if (d2 >= lim * lim || d2 < 1e-8f || vec2_dot(rel, dir) < UC_BEHIND * sqrtf(d2)) continue;
        if (uc_kind(b) != kind || uc_moves(b)) continue;
        n++;
    }
    return len * len * (n ? 1.0f + (float)(1 << (n < 4 ? 3 * n : 12)) : 1.0f);
}

// the push off every overlapping hull near u, added to its push velocity; a standing ship of u's owner gets its part
// at once (its own collision step doesn't run while it stands)
internal int uc_separate(int kind, ee_unit *u, int resting) {
    ee_physics *ph = game_physics();
    float dt = ph ? physics_get_step_s(ph) * (float)phys_substeps() : 0;
    if (dt <= 0 || uc_work(u)) return 0;   // one at work, on its way to it too, passes everyone as it is passed
    struct uc_hull h = uc_hull_of(u, kind);
    float mu = h.len * h.len;
    vec2 corr = v2(0, 0), slide = v2(0, 0);
    vec3 p = unit_get_pos(u);
    if (h.len > g_uc_biggest[kind]) g_uc_biggest[kind] = h.len;
    int reach = (int)((h.len + g_uc_biggest[kind]) * 0.5f) + 1;   // the farthest centre an overlap can have
    for (struct grid_it it = uc_walk(u, reach, kind); grid_it_next(&it); ) {   // THE WALKS BY TYPE
        ee_unit *c = it.u;
        if (c == u) continue;
        vec3 q = unit_get_pos(c);   // the near test first: most units in the box are far, and uc_kind costs
        float cl = unit_get_size(c), lim = (h.len + cl) * 0.5f;
        if (fabsf(q.x - p.x) > lim || fabsf(q.y - p.y) > lim) continue;
        if (uc_kind(c) != kind || uc_work(c)) continue;   // one at work is passed
        struct uc_hull o = uc_hull_of(c, kind);
        vec2 n1, n2;
        uc_nearest(h.a, h.b, o.a, o.b, &n1, &n2);
        vec2 d = vec2_sub(n1, n2);
        float d2 = vec2_len2(d), rr = h.r + o.r;
        // two friendly units (own or allied) collide at friendly_collision of their radii: they slip past each other
        // (the player: allies' units got stuck on each other; it was for one formation's units alone before), a
        // formation's places stay as far apart. Every pair, moving or not, so nothing switches and shoves them apart
        int friendly = uc_friendly(u, c);
        if (friendly && d2 < rr * rr) rr *= g_set.friendly_collision;
        if (d2 >= rr * rr) continue;
        float dist = sqrtf(d2);
        if (dist > 0.0001f) d = vec2_scale(d, 1.0f / dist);
        else {   // the axes cross: off sideways from the other's heading, to the side u's centre is on
            // - level with it (one line) along the line between the centres, on one point by the serials, one each way:
            // to the side "u's centre is on" was the same side for both, and two ships on one spot with one heading went
            // off together (the player 2026-11-30, zz_stuck_fleet.ees: six Copper battleships at exactly 71.000, 90.000,
            // parting a moment and falling back onto it - "units shouldt be able to collapse like that")
            vec2 side = v2(o.b.y - o.a.y, o.a.x - o.b.x), rel = v2(p.x - q.x, p.y - q.y);
            float sl = vec2_len(side), across, rl = vec2_len(rel);
            if (sl <= 0.0001f) side = v2(1, 0), sl = 1;
            across = vec2_dot(side, rel) / sl;
            if (fabsf(across) > 0.0001f) d = vec2_scale(side, (across < 0 ? -1.0f : 1.0f) / sl);
            else if (rl > 0.0001f) d = vec2_scale(rel, 1.0f / rl);
            else d = vec2_scale(side, ((uint32_t)unit_get_serial(u) < (uint32_t)unit_get_serial(c) ? -1.0f : 1.0f) / sl);
        }
        float k = -vec2_dot(h.dir, d);
        if (k > 0 && !resting && kind != MODEL_LAND) slide = vec2_add(slide, d);   // it heads into this one: its aim slides along it (collide_slide; ships only)
        if (k > 0 && unit_get_speed(u) > 0.05f) {   // u heads into it: off to a side as well, so it slides past
            vec2 right = v2(h.dir.y, -h.dir.x);
            float side = vec2_dot(d, right) < -0.05f ? -1.0f : 1.0f;
            d = vec2_add(d, vec2_scale(right, side * k * UC_SIDESTEP));
            d = vec2_scale(d, 1.0f / vec2_len(d));
        }
        int moves = uc_moves(c), nudge = !resting && !moves && friendly && !unit_get_frozen(c);   // an ally's too (the player)
        float over = rr - dist, oc = nudge && kind == MODEL_LAND ? uc_weight_against(kind, c, o.len, v2(-d.x, -d.y)) : o.len * o.len;
        float share = oc / (mu + oc);
        if (resting && moves) continue;   // a moving one does it in its own step
        if (!resting && !moves && !nudge) share = 1.0f;
        if (over > g_uc_deepest) g_uc_deepest = over;
        if (resting && over < UC_REST_SLOP) continue;
        over *= UC_RELAX;
        corr = vec2_add(corr, vec2_scale(d, over * share));
        if (nudge) {   // the standing one steps aside by its part, and may part from the others again (its lock undone)
            uc_rest_of(c)->n = 0;
            unit_set_push(c, vec2_add(unit_get_push(c), vec2_scale(d, -over * (1.0f - share) / dt)));
            uc_push_quiet(unit_type_get_model(unit_get_type_data(c)), c);
        }
        g_uc_hits++;
    }
    float sl = vec2_len(slide);
    if (g_uc_slide && sl > 0.0001f) {
        struct uc_rest *r = uc_rest_of(u);
        r->slide = vec2_scale(slide, 1.0f / sl);
        r->slide_ms = game_time() | 1u;   // never 0: none
    }
    if (corr.x == 0 && corr.y == 0) return 0;
    unit_set_push(u, vec2_add(unit_get_push(u), vec2_scale(corr, 1.0f / dt)));
    return 1;
}

// GATHERERS APART (the player 2026-12-24: "citezens stand in each other while collecting resources"): since those at work
// pass each other (above: hunters, GitHub issue 13), all sent to one spot at a tree, a mine or a carcass stopped on it.
// On the way they still pass; one standing at its work now steps off the others standing at theirs, UC_RELAX of its
// half of the overlap a look - no nearer to its resource, no farther than the game lets it work (UC_WORK_REACH of it:
// beyond, the script walks it back), at a field on its own tile (the game asks for a field by the tile). UC_REST_LOCK
// looks without an overlap and it is settled until it walks again or another comes to stand in it, after UC_WORK_LOOKS
// for good: a carcass with more round it than find room keeps still, thousands at work cost no walks of the unit grid.
// Builders and repairers alike (the player 2026-12-25: "reparing and building citezens can clip into eachother"),
// each on its own tile: the game wants a builder on a tile of the building's ring (RepairSiteInRange, 0x60BC54, by
// the unit's tile), so two sent to one tile part within it, round the building.
#define UC_WORK_LOOKS 60
#define UC_WORK_REACH 0.9f
#define UC_TILE_EDGE 0.02f   // tiles: a builder stays this far inside its tile
internal int uc_work_apart(ee_unit *u) {
    ee_goal *g = unit_get_goal(u);
    int build = g && goal_is_build(g);
    ee_unit *site = !g ? NULL : build ? goal_get_building(g) : goal_is_gather(g) ? goal_get_site(g) : NULL;
    ee_unit_type *std = site ? unit_get_type_data(site) : NULL;
    ee_physics *ph = game_physics();
    float dt = ph ? physics_get_step_s(ph) * (float)phys_substeps() : 0;
    if (dt <= 0 || !std) return 0;
    struct uc_rest *r = uc_rest_of(u);
    vec3 p = unit_get_pos(u), s = unit_spot(site);   // a tree, a mine: its tile's middle; a building its position
    vec2 off = v2(0, 0);
    float len = unit_get_size(u);
    if (len > g_uc_biggest[MODEL_LAND]) g_uc_biggest[MODEL_LAND] = len;
    int reach = (int)((len + g_uc_biggest[MODEL_LAND]) * 0.5f) + 1;
    for (struct grid_it it = uc_walk(u, reach, MODEL_LAND); grid_it_next(&it); ) {
        ee_unit *c = it.u;
        if (c == u) continue;
        vec3 q = unit_get_pos(c);
        vec2 d = v2(p.x - q.x, p.y - q.y);
        float rr = (len + unit_get_size(c)) * 0.5f, d2 = vec2_len2(d);
        if (d2 >= rr * rr || uc_kind(c) != MODEL_LAND || !uc_work(c) || uc_moves(c)) continue;
        float dist = sqrtf(d2), over = rr - dist;
        if (over < UC_REST_SLOP) continue;
        if (dist > 0.01f) d = vec2_scale(d, 1.0f / dist);
        else {   // on one spot: round the resource, one each way by the serials
            float a = (uint32_t)unit_get_serial(u) < (uint32_t)unit_get_serial(c) ? -1.0f : 1.0f;
            d = v2(s.y - p.y, p.x - s.x);
            float l = vec2_len(d);
            d = l > 0.01f ? vec2_scale(d, a / l) : v2(a, 0);
        }
        off = vec2_add(off, vec2_scale(d, over * 0.5f * UC_RELAX));
        struct uc_rest *o = uc_rest_of(c);
        if (o->looks < UC_WORK_LOOKS) o->n = 0;   // settled before: it makes room too
    }
    if (off.x == 0 && off.y == 0) { r->n++; return 0; }
    r->n = 0;
    if (++r->looks >= UC_WORK_LOOKS) r->n = UC_REST_LOCK;
    vec2 at = v2(p.x - s.x, p.y - s.y), to = vec2_add(at, off);
    if (build) {   // up to its tile's edge: a step beyond it dropped whole left the builders at the edge in each other
        float tx = (float)(int)p.x, ty = (float)(int)p.y, x = s.x + to.x, y = s.y + to.y;
        x = x < tx + UC_TILE_EDGE ? tx + UC_TILE_EDGE : x > tx + 1 - UC_TILE_EDGE ? tx + 1 - UC_TILE_EDGE : x;
        y = y < ty + UC_TILE_EDGE ? ty + UC_TILE_EDGE : y > ty + 1 - UC_TILE_EDGE ? ty + 1 - UC_TILE_EDGE : y;
        to = v2(x - s.x, y - s.y);
    } else if (is_field_type(unit_type_get_id(std))) {
        if ((int)(s.x + to.x) != (int)p.x || (int)(s.y + to.y) != (int)p.y) return 0;
    } else {   // the game's reach (EEUGGather's ResourceInRange, 0x6315B7): 0.71 x (0.071 + the larger size, a
        // tree's 1, + its own)
        float size = unit_type_get_is_tree(std) ? 1.0f : unit_type_get_size(std), away = vec2_len(at), now = vec2_len(to);
        float most = UC_WORK_REACH * 0.71f * (0.071f + (size > len ? size : len) + len);
        if (most < away) most = away;
        if (now > 0.01f && (now < away || now > most)) to = vec2_scale(to, (now < away ? away : most) / now);
    }
    unit_set_push(u, vec2_scale(vec2_sub(to, at), 1.0f / dt));
    return 1;
}

internal int ff_drift(ee_unit *u, vec2 *v);   // groupmove.c
internal int st_settling(ee_unit *u, float *fwd, vec2 *push);   // shiproute.c
internal void __thiscall hook_collide(void *model, ee_unit *u) {
    int kind = model_kind(model);
    if (!u || !g_uc_on[kind]) { eepm_land_collide(model, u); return; }
    if (!unit_get_moving(u) || (unit_get_speed(u) == 0 && unit_get_turn_rate(u) == 0)) {
        // at rest: the game's step (its blocked time, the idle states), then, every UC_REST_EVERY steps, off the other
        // units at rest it overlaps - else units that stop on one spot (a rally point, a crowd) stay one blob; a
        // gatherer or a builder off the others at work (uc_work_apart). A push the game's contact test gave it (its circle test pushes the partner too) is
        // dropped: the units around a pair that couldn't part shuffled for ever
        unit_set_push(u, v2(0, 0));
        eepm_land_collide(model, u);
        ee_physics *ph = game_physics();
        struct uc_rest *r = NULL;
        if (ph && !unit_get_frozen(u) && unit_alive(u) && !unit_get_holder(u)
            && ((unsigned)unit_get_serial(u) + physics_get_steps(ph)) % UC_REST_EVERY == 0
            && (r = uc_rest_of(u))->n < UC_REST_LOCK) {
            int work = uc_work(u);
            if (work ? kind == MODEL_LAND && uc_work_apart(u) : uc_separate(kind, u, 1)) {
                if (!work) {
                    vec2 p = unit_get_push(u);
                    if (vec2_dot(p, r->last) < 0) r->n++;
                    r->last = p;
                }
                g_uc_rest++;
                uc_push_quiet(model, u);
            }
        }
        vec2 slide;
        if (kind != MODEL_LAND && st_settling(u, NULL, &slide)) {   // ship_drift: sliding to its spot with no way on
            unit_set_push(u, vec2_add(unit_get_push(u), slide));
            uc_push_quiet(model, u);
        }
        return;
    }
    g_uc_steps++;
    struct uc_rest *m = uc_rest_of(u);
    m->n = m->looks = 0;   // it moves: free to be pushed at rest again
    uc_separate(kind, u, 0);
    vec2 drift;
    if (kind != MODEL_LAND && ff_drift(u, &drift)) unit_set_push(u, vec2_add(unit_get_push(u), drift));   // ship_drift: sideways into its place in its fleet
    else if (kind != MODEL_LAND && st_settling(u, NULL, &drift)) unit_set_push(u, vec2_add(unit_get_push(u), drift));   // ... or sliding to its spot
    model_push(model, u);
}

internal void collide_new_game(void) { g_uc_steps = g_uc_hits = g_uc_rest = g_uc_slid = 0; g_uc_deepest = 0; memset(g_uc_biggest, 0, sizeof g_uc_biggest); memset(g_uc_mem, 0, sizeof g_uc_mem); }

internal void collide_install(void) {
    g_uc_on[MODEL_SHIPS] = g_uc_on[MODEL_SUBS] = g_set.ship_collide;
    g_uc_on[MODEL_LAND] = g_set.land_collide;
    g_uc_slide = g_set.collide_slide && g_set.ship_collide;
    int n[4] = { 0 };
    for (int k = MODEL_SHIPS; k <= MODEL_LAND; k++) n[k] = g_uc_on[k] ? patch_collide(k, hook_collide) : 0;
    if (g_uc_on[MODEL_SHIPS] && has_spaceships() && !patch_spaceship(NULL, NULL, NULL, hook_collide) && g_log) fprintf(g_log, "# collide: the spaceships' hook FAILED%c", 10);   // Art of Conquest's spaceships: as ships
    if (g_log) fprintf(g_log, "# collide: ship_collide=%d land_collide=%d collide_slide=%d (hooks: ships %d, submarines %d, land %d/2)\n", g_set.ship_collide, g_set.land_collide, g_uc_slide,
                       n[MODEL_SHIPS], n[MODEL_SUBS], n[MODEL_LAND]);
}
