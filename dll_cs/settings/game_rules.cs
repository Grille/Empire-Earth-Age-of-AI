// [game_rules]: the rules of the game variant "Age of AI" (engine/game_rules.c), the mod's own beside the game's
// Standard and Tournament on the game setup screen. Its Options button there opens a screen of them
// (screens/rule_options.c), which writes them back here; a multiplayer game plays the host's (its Start sends them to
// every PC), a saved game the ones it was started with. The first of them (the player 2026-12-19: "first include what
// differs betwen tunier and standard, like a epoch cost modifier"): everything the game's two variants do differently
// (spec/game/game.cs EEGameVariant). Every key here is a rule, a factor, a whole number up to 32767 or on/off (the host's
// message: 16 bits each): the section's rows are them (game_rules.c GR_FIRST .. GR_LAST); a group (a class) is a
// heading of the screen's over its keys, its word rule_group_<its name in snake_case> (language.eeai), a key's word
// the key.
namespace ageofai.settings;

///
/// The "Age of AI" game variant: your own rules for a random map game. Choose it in the game setup beside Standard
/// and Tournament; its Options button asks for these and keeps what you chose here. 100% is the Standard game, the
/// defaults are its rules; what Tournament has is said with each. In a multiplayer game every player gets the host's,
/// a saved game keeps its own.
[section(47), title("Age of AI game rules")]
class game_rules
{
    class Epochs
    {
        /// What every epoch costs, in percent of the Standard game's price (Tournament: 38%):
        [title("Epoch cost"), range(0.01, 100)]
        factor rule_epoch_cost = 1;
        /// The first new epoch of a game costs this share of its price (Tournament: 20%):
        [title("First epoch's share"), range(0.01, 100)]
        factor rule_first_epoch = 0.5;
        /// ... and the second one (Tournament: 50%):
        [title("Second epoch's share"), range(0.01, 100)]
        factor rule_second_epoch = 0.8;
    }
    class Economy
    {
        /// How fast citizens, fishing boats and farms bring in resources (Tournament: 166%):
        [title("Gathering speed"), range(0.1, 10)]
        factor rule_gathering_speed = 1;
        /// What a Wonder costs (Tournament: 50%):
        [title("Wonder cost"), range(0.01, 100)]
        factor rule_wonder_cost = 1;
        /// What a tower costs (Tournament: 120%):
        [title("Tower cost"), range(0.01, 100)]
        factor rule_tower_cost = 1;
        /// The Houses round a Town Center that raise its morale; a Capitol takes two more (Tournament: 2):
        [title("Houses per Town Center"), range(0, 20)]
        int rule_morale_houses = 4;
    }
    class Strength
    {
        /// The buildings' hit points, towers and walls apart (Tournament: 60%):
        [title("Building hit points"), range(0.1, 100)]
        factor rule_building_hp = 1;
        /// The towers' hit points (Tournament: 50%):
        [title("Tower hit points"), range(0.1, 100)]
        factor rule_tower_hp = 1;
        /// The walls' and gates' hit points (Tournament: 30%):
        [title("Wall hit points"), range(0.1, 100)]
        factor rule_wall_hp = 1;
        /// What an earthquake does to buildings (Tournament: 35%):
        [title("Earthquake damage"), range(0, 100)]
        factor rule_earthquake_damage = 1;
    }
    class Units
    {
        /// Priests, and everything researched for them at the Temple (in Art of Conquest also Emissaries and the Priest
        /// Tower). Off: nobody can have them:
        [title("Priests")]
        bool rule_priests = true;
        /// Prophets with their calamities, and everything researched for them at the Temple - its own larger area too,
        /// which only keeps calamities out. Off: nobody can have them:
        [title("Prophets")]
        bool rule_prophets = true;
    }
}
