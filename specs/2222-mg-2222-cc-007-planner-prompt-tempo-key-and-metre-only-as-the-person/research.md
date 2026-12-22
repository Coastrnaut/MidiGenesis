# Research: MG-2222

## R1 What already exists

- Decision: reuse `PlanDefaults` (MG-1982) as the source of the tempo and metre marks; stated = not a default.
- Rationale: `composer::planDraftFromBrief` already sets `defaults.tempo/metre` from the structured field or the prose
  (`tempoFromText`, `meterFromText`), and `planBriefText` already decides the Tempo and Metre lines from them
  (src/orchestration/plan_editing.cpp, MG-1288). A second rule would drift from the one that decides the bytes.
- Alternatives: a new stored field on `SongBrief` (rejected: changes stored briefs and their hashes).

## R2 Key

- Decision: key stated = the draft carries a key, or `ai::statedKeysInPrompt(prompt)` (current grammar) finds one.
- Rationale: `SongBrief` has no key field; the prose is sent unchanged, so the planner sees the key exactly as written.
- Alternatives: add a Key line from the prose (rejected: changes request bytes, needs a new prompt version).

## R3 Request bytes

- Decision: no change to request text; the marks are a value next to the request.
- Rationale: MG-3836: never change a frozen version's bytes; existing plan request goldens stay byte-identical.

## R4 Override

- Decision: prove with `checkLlmPlanReply` on a mock reply (TEMPO 120, METER 4/4) that a stated 96 in 7/8 stays.
- Rationale: MG-1280 compares and reports; the test pins it for the stated case.
