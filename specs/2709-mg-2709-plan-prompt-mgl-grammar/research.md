# Research: MG-2709

## R1 Where the block goes
- Decision: in `llmPlanRepairRequest`, after the lessons block, for versions other than 1.
- Rationale: both plan and repair requests pass there; the lessons option (MG-1975) set the pattern and its check pins "system == off + \n\n + block".
- Alternatives: a new plan.system version (rejected: changes the version table and every arm that names a version).

## R2 Which grammar form
- Decision: the EBNF text, byte-identical to `midigenesis mgl grammar` (`mgl::mglGrammarEbnf()`).
- Rationale: readable for a model and already a published artifact with parity tests (MG-751).
- Alternatives: the JSON grammar (larger, meant for tools).

## R3 Residual check
- T001 result: at 67aa3e046b~1, `grep -c mglGrammarEbnf src/orchestration/llm_song_plan.cpp` = 0 (and no other src/orchestration file names it).
