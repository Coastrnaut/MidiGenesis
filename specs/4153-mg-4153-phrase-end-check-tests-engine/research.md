# Research: MG-4153

## R1 Fault (read on main ddf6e82066)
- phrase_architecture.cpp:532-548: each phrase_* engine moves the last note in each cue chord to a target and holds it to
  the cue end.
- compiler.cpp:888-894: for every declared cadence inside the section, applyCadence (directives.cpp:566-590) does the
  same for Lead, Winds and Brass parts, without condition. So compiled notes close whatever the engine does.
- position_response_check.cpp: `told` and `response` read compiled notes; the planted cases remove the CADENCE, which
  also removes the compiler's closing.

## R2 How the facts are captured
- Decision: a wrapper strategy per engine (info copied, id `mg4153_<engine>`), which records `in` per section index and
  returns `GeneratorRegistry::builtin().run(<engine>, in, rng)`. Rationale: the facts are exactly the compiler's.
- Alternative: build StrategyInput by hand (rejected by the spec: facts must come from a real compile).

## R3 Reading the engine's notes
- The direct run goes through `GeneratorRegistry::run`, which octave-folds into the register; folding keeps the pitch
  class, so a target stays a target. Duration is cut only at the call end, which is a section end and a cue end.

## R4 No user's way
- No command, studio window or MCP tool sets FormCue (no use in src/cli, src/mcp, src/studio); lead ruling 2026-12-22.
