// THE PLAYERS' NUMBERS: how many a game holds, and the size of a table by player (included after lang.h - eeaimod.c)
//
// A player's number is its index in the game's player list: 0 is nature (gaia), 1 .. PLAYERS_MAX the players. The
// game's own tables by player hold PLAYERS_MAX + 1 (spec/game/player.cs: stance[17], damage_by[17]), and the mod's
// are as many: PLAYER_SLOTS, a table's size, every player's own entry and nature's. A number from elsewhere (the
// game's, a pipe argument, a save) goes through pslot() before it indexes a table: one out of range is nature's,
// the entry no AI plays from - not another player's.
//
// More players than the game's 16 would need the game patched (its tables, its setup screen's 16 rows); the mod's
// side is this one number. A changed PLAYERS_MAX changes every saved table's size: scripts/build/persist_layout.py
// ERAS gets the old value, so the saves made before still load (persist.c: a block of an earlier era converted).
#define PLAYERS_MAX 16
#define PLAYER_SLOTS (PLAYERS_MAX + 1)

// a table's index for player number i: i itself, nature's (0) for a number out of range
internal inline unsigned pslot(int i) { return (unsigned)i < PLAYER_SLOTS ? (unsigned)i : 0u; }

// a set of players by number, bit 1 << i: one word holds them all
typedef uint32_t player_set;
_Static_assert(PLAYER_SLOTS <= 32, "a player_set holds every player's number");

// a list of players in a test's ini (variant_players=2+4, vanilla_players=10+16): numbers joined by + (the ini
// line's keys are apart by commas) -> their set; *bad the first word that is no player number (0: none), else NULL.
// Until 2026-12-18 a digit each ("24": P2 and P4), which can't name the players from 10 on
internal inline player_set player_list(const char *s, const char **bad) {
    player_set set = 0;
    if (bad) *bad = NULL;
    while (s && *s) {
        if (*s == '+' || *s == ' ') { s++; continue; }
        const char *w = s;
        int n = 0, digits = 0;
        while (*s >= '0' && *s <= '9' && n <= PLAYERS_MAX) n = n * 10 + (*s++ - '0'), digits++;
        if (!digits || n > PLAYERS_MAX || (*s && *s != '+' && *s != ' ')) {
            if (bad && !*bad) *bad = w;
            while (*s && *s != '+' && *s != ' ') s++;
            continue;
        }
        set |= (player_set)1 << n;
    }
    return set;
}
