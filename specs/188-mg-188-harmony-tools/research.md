# Research: MG-188 Harmony tools

## D1 One tool per harmony operation
- **Decision**: five read-only tools (progression, voicing, modulation, substitute, cadence) + one candidate tool (apply).
- **Rationale**: each maps 1:1 to a theory-library operation with its own typed inputs and outputs; closed schemas stay small.
- **Alternatives**: one `harmony.query` with an `operation` enum (rejected: unions of unrelated inputs/outputs).

## D2 Known-example oracles
- **Decision**: oracles are textbook facts hard-coded in the test (diatonic spellings, pivot/direct choice, cadence shapes,
  voicing tone content), never the tool's own helper functions.
- **Rationale**: avoids circular tests; the facts are standard common-practice harmony (e.g. Aldwell & Schachter; Kostka & Payne).

## D3 Lock refusal in two layers
- **Decision**: `harmony.apply` refuses bars inside plan `LOCK BAR(S)` ranges before building the transaction
  (`mcp.harmony.locked_bar`); the transaction engine refuses changes to locked chord events (`mgl.tx.locked_chord`).
- **Rationale**: the plan states the user's intent directly; checking it in the tool does not depend on how compiled chord locks
  are represented. The engine check covers locks applied in the score (studio locks). The MGL engine is used unchanged; whether a
  compiled plan lock alone is refused by the engine is observed in a test and recorded.

## D4 Cadence planning
- **Decision**: `harmony.cadence` = progression of `bars` (2..16) with the requested end cadence in the chosen style; the result
  reports `requested` and `formed` (classification of the last two chords).
- **Rationale**: reuses the grammar's reachability planner; reporting the formed type makes the claim checkable.

## D5 Substitution determinism
- **Decision**: `theory::substitute` with `RandomStream(seed)`; locked positions passed as a boolean vector; output includes the
  final progression and records (index, from, to, rule), and a symbol spelling of the final chords in the key.
