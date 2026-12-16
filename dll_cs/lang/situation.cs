// THE SITUATION a text is worked out in (a personality's line, a system text, a prompt): the players of the line - me
// (the AI that speaks), them (the one it speaks to or about; in a system line the reader), enemy (a third), lord
// (mine) -, the speaker's relations with them, and what the reader of the line has (its language, the language
// model's keys). A file brings these in by name - using aoai.situation (the player 2026-12-10: "id like to
// express in the language where all the words like me and them come from"), the game's with using aoai.game
// (game.cs). A field is a name the C side fills (relations.c x_builtin), a property 'x => me.x(them)' a
// relation of me with them under its own name - C# checks that player has it, lang_read.py takes only that form.
namespace ageofai.lang;

class situation
{
    /// the AI that speaks - its name in a text; me.soldiers ...
    player me;
    /// the player it speaks to or about; in a system line you, the local player
    player them;
    /// a third player: the enemy in an alliance offer, the ally or lord in some lines
    player enemy;
    /// my lord (me.lord), the player I capitulated to - in every line; nothing when I have none
    player? lord;
    /// what I think of them
    float opinion => me.opinion(them);
    /// 1 when we are enemies, both of us
    bool at_war => me.at_war(them);
    /// 1 when we are allied, both of us
    bool allied => me.allied(them);
    /// whether I trust them: 1 trusted, -1 distrusted, 0 neither
    int? trust => me.trust(them);
    /// how I see them: protector, friend, ward, threat, rival, nobody, danger, enemy, prey
    text? role => me.role(them);
    /// the resource I claim a mine of theirs for: gold, iron, stone - "" without a claim
    text claim => me.claim(them);
    /// the game's language: de, en, fr, ... - nothing in a decision, alike on every PC
    text language;
    /// 1 when the language model is told nothing of who plays the computer ([llm] llm_equal; 0 in a multiplayer
    /// game's decision)
    bool llm_equal;
    /// 1 when the language model decides within the rules' limits ([llm] llm_constrained; 0 in a multiplayer
    /// game's decision)
    bool llm_constrained;
}
