// THE GAME: its time, the players, timers, the setup before the game starts and the players to be - a script's game,
// and a text's: game.minutes, or its members by their own names in a file with using aoai.game (minutes,
// player(3) - the player 2026-12-10). Its methods are called on it: game.player(3).
namespace ageofai.lang;

class game
{
    /// the game time in seconds (a script's time)
    float time;
    /// the game time in whole minutes
    int minutes;
    /// every player, in or out: game.players[3] is player 3
    player[] players;
    /// the players still in, me among them
    int players_in;
    /// the game's unit limit per player (its setting)
    int population_limit;
    /// the largest population of a player still in - kills > max_population / 2: many for this stage of the game
    int max_population;
    /// game.player(3)
    [method]
    extern player player(int number);
    /// game.timer(20s, () => ...): every 20 s from now on (expr.c TIMER)
    [method]
    extern trigger timer(float every, function run);
    /// game.setup(() => ...): before the game starts (relations.c SETUP)
    [method]
    extern void setup(function run);
    /// the unit of an id (u.id) while it is on the map - null once it is gone
    [method]
    extern unit? unit(int id);
    /// the players to be, by number: game.slots[2]
    slot[] slots;
    /// game.slot(2)
    [method]
    extern slot slot(int number);
}
