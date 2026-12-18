# Research: MG-3478

## R1 Where the weight comes from
- Decision: the result file's own `weight` member.
- Rationale: the check already reads result.json; `mg_evidence results` (tools/evidence/results.cpp:83) refuses a
  result whose weight differs from the frozen entry, so the two agree on any valid run.
- Alternatives: parse the frozen experiments file in selfcheck (more coupling, no gain).

## R2 Which weights are exempt
- Decision: `census`, `check`, `by_construction`.
- Rationale: the claim-table rules name these as never changing a claim status; their primaries are counts or
  pass/fail with no inferential interval. `reanalysis` keeps the demand (it re-estimates an effect).
- Alternatives: exempt every non-contrast weight (would drop the demand for reanalysis too).

## R3 Equivalence with the Python oracle (evidence.r7_selfcheck)
- Finding: the planted root's entries E81/E82 are census entries (tests/r6/pipeline/orchestrator/fixtures/entries.md),
  and the oracle is the frozen pre-MG-964 evidence.py, which cannot change. After the fix the planted "result without
  MDE" case would pass in C++ and fail in Python.
- Decision: the planted case also sets the result's weight to `contrast` before removing the MDE. Both sides then fail
  `results_complete` with "E81: result without MDE"; the 9 planted documents stay equal. The new rule is tested by
  C++-only cases on the real E35 fixture (by_construction).
- Alternatives: record a known divergence in the equivalence test (weaker; hides a real difference).

## R4 Before/after verdicts on stored runs
- Decision: "before" is the stored `results_complete` line of each selfcheck.json; "after" is the new binary run with
  `--phase post` on a temporary copy of the run folder (the Release binary copied out of the slot build first).
