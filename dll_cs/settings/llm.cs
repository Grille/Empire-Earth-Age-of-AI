// [llm]: the AI voice - a language model speaks (and may decide) for the computer players (voice/llm*.c)
namespace ageofai.settings;

///
[section(60), title("Language model"), local]
class llm
{
    /// AI voice (optional): a language model on this PC speaks for the computer players - LM Studio, Ollama, llama.cpp or
    /// any server with the OpenAI chat API. Words only: what the AIs decide stays with the mod's rules. Start the server
    /// with a model loaded, then set enabled=1. Without an answer the AIs say their fixed lines.
    [vanilla(false)]
    bool llm_enabled = false;
    /// LM Studio: http://localhost:1234/v1/chat/completions   Ollama: http://localhost:11434/v1/chat/completions
    [length(256)]
    string llm_url = "http://localhost:1234/v1/chat/completions";
    /// the model's name as the server lists it (LM Studio: empty = the loaded one; Ollama needs it, e.g. gemma3:12b)
    [length(96)]
    string llm_model = "";
    /// the personalities' lines said in the AI's own words (1), and answers when you write to an AI in the chat (1) - name
    /// it ("Temur, ...") or answer the last one that spoke to you
    bool llm_lines = true;
    bool llm_chat = true;
    /// The model decides the AIs' diplomacy towards you itself (1; single player only): your peace offers, and in the
    /// chat it can make peace (accept yours or offer it), declare war (on an ally of 5+ minutes) or send you a tribute
    /// (at most a quarter of its stock) - the model must support tool calls. What isn't possible (fixed teams, its pride
    /// after your declaration, an ally's veto, a vassal - constrained) is never offered to it; no answer: fallback.
    /// 0 = words only, the rules decide everything
    /// with decide=1 the rules' own moves towards you - an alliance offer, a betrayal, a capitulation, a rebellion -
    /// are put to the model first: it makes them in its own words, or declines (you never learn of it); no answer: the
    /// rules go ahead; your treaty proposals on the mod's diplomacy screen too: it accepts or refuses in its own words,
    /// the rules' verdict as its advisers' (with constrained=1 what they call impossible stays refused), and in the chat
    /// it may propose a treaty of its own
    bool llm_decide = false;
    /// The AIs talk to each other (1; single player): a line one AI says to another (war, betrayal, an alliance offer, a
    /// capitulation) opens an exchange of up to llm_ai_talk_turns messages (4; any number - an AI may end it sooner with [end]),
    /// each pair with its own memory. Words only. At most
    /// one exchange every llm_ai_talk_gap seconds (10+); yours go first. llm_ai_talk_show=1: you read along ("<speaker> -> <name>: ..."),
    /// 0: only in the log
    bool llm_ai_talk = false;
    bool llm_ai_talk_show = true;
    [advanced, range(0, 1000000)]
    int llm_ai_talk_gap = 60;
    [advanced, range(0, 1000000)]
    int llm_ai_talk_turns = 4;
    /// The model decides between the AIs too (1; single player, not with fixed teams): an alliance offer or a capitulation
    /// from one AI to another is answered by the other's model, and in their talks an AI may offer peace, declare war on an
    /// ally (5+ minutes) or send a tribute. The rules say what is possible and decide when the model doesn't answer
    bool llm_ai_decide = false;
    /// What the model may do when it decides (llm_decide, llm_ai_decide): 1 = within the rules - no peace while its pride holds
    /// after a declaration of war or an ally vetoes it, war only on an ally of 5+ minutes and never on its lord, no
    /// diplomacy of its own as a vassal, a tribute every 3 minutes of at most a quarter of each resource. 0 = only the
    /// game limits it: peace and war whenever it likes (a vassal may rebel against its lord), a vassal answers peace
    /// offers itself, tributes of all it has - for capable models; expect surprises
    [advanced]
    bool llm_constrained = true;
    /// what each AI remembers of its talk with you, and each pair of AIs of theirs: the last <memory> chat lines, answers
    /// and events, in order (8; 0 = nothing; more = longer requests - small models get slower and lose track). Kept in
    /// saved games
    [advanced, range(0, 100000)]
    int llm_memory = 8;
    enum memory_mode_choice
    {
        /// a memory for the talk with you and one for each pair of AIs (each knows only what was said there)
        pair,
        /// one memory per AI: all it said and heard - with you and with every AI - and its events, in order
        /// (it knows what it told the others and may keep it or share it; longer requests - set memory higher,
        /// e.g. 64)
        player,
    }
    /// What a computer player remembers of the talk:
    [advanced]
    memory_mode_choice llm_memory_mode = memory_mode_choice.pair;
    /// the model isn't told who is human: you are "another leader in this game" like every AI (1), or the human player (0)
    [advanced]
    bool llm_equal = false;
    /// seconds a line may wait for the model (2..120), else the fixed line - an offer, threat or declaration of war to
    /// you waits with it (single player)
    [advanced, range(0, 1000000)]
    int llm_timeout = 20;
    enum fallback_choice
    {
        /// the computer players say their fixed lines and the rules decide
        rules,
        /// the game pauses until it answers (tried again every 5 s; resume the game yourself to play on - the
        /// answers still come)
        pause,
    }
    /// When the model can't be reached or hasn't answered within timeout (single player only):
    [advanced]
    fallback_choice llm_fallback = fallback_choice.rules;
    /// answer length (tokens, 16..8000; 300 is plenty for one or two sentences - more only with think=1) and temperature
    /// (80% = 0.8, up to 200%)
    [advanced, range(0, 1000000)]
    int llm_max_tokens = 300;
    [advanced, range(0, 2)]
    share llm_temperature = 0.8;
    /// Reasoning models think before they answer: 0 = asked not to ("reasoning_effort":"none" - answers in seconds; a server
    /// that doesn't know the field gets requests without it), 1 = let them think (much slower; needs more llm_max_tokens)
    [advanced]
    bool llm_think = false;
    /// extra JSON fields for the request (e.g. "top_p":0.9)
    [advanced, length(256)]
    string llm_extra = "";
    /// for a server that wants a key (a local one doesn't)
    [length(128)]
    string llm_api_key = "";
    /// prompts and answers into ageofai_log.csv (# llm:)
    [advanced]
    bool llm_log = true;
}
