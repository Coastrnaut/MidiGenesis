# Research: MG-1360

## R1 Where the setting travels
- Decision: `RealArmBudget::reasoning` to `StructuredRequest::reasoning`.
- Rationale: the local adapter already maps the field (MG-625, src/qt/llm.cpp:546-548), and the budget is the one place
  that is identical for every cell of a run.
- Alternatives: a new arm id per level (rejected: multiplies arms and breaks the registered arm list).

## R2 What "visible answer" means
- Decision: non-blank text or a tool call in the response that ended the cell; `response.truncated` (made by
  `normalizeResponse` only for blank text and no tool call) means no visible answer.
- Rationale: some servers report no visible-token count; text is always observable.
- Alternatives: visible tokens = output - reasoning > 0 (rejected: depends on a breakdown that may be missing).

## R3 Limit reason source
- Decision: the response that ended the cell, not any earlier repaired turn.
- Rationale: the pair compares outcomes; earlier truncations still show in `stop_reasons`.
- Alternatives: worst reason over all turns (rejected: hides a recovered cell).

## R4 Empty arrangement
- Decision: counted apart in the pair report, status unchanged.
- Rationale: matches MG-1982 counted-apart flags; does not alter arm summaries of existing reports.
- Alternatives: fail the cell (rejected: changes summary counts).

## R5 Command home
- Decision: a new studio row `bench reasoning-pair`.
- Rationale: `bench run` is the performance benchmark; the pair reads files only, so it belongs in the studio CLI and
  not in the developer tool that talks to providers.
