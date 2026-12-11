# Research: Local Qwen and formats (RP-219)

- **D1 Scope.** Decision: N4 feasibility plus the two contrasts of rows 60 + 62. Row 63 (paraphrase LLM arm) and the
  R-12 offline half follow in the steer12-6 §5 item 11 order but are not in this feature. Rationale: the ledger title
  and steer §8 item 10 name "local Qwen and formats"; keeping one design of 96 calls bounds run time.
- **D2 Envelope.** Decision: LM Studio schema-constrained structured output wrapping the same MGL payload vs ordinary
  text (IDEA-23). Alternative: a prompt-only delimiter envelope (rejected: not "schema-constrained").
- **D3 Converters.** Decision: ABC and JSON are judged only through a native independent converter into notes; none
  known in the released binaries today (no ABC parser in `src/`), so those cells are expected `not_run` unless one
  ships. Rationale: steer row 62 "no unsupported converter claim". Alternative: a research script converter
  (rejected: research does not add tooling; Python is limited to `scripts/experiments/`, owned by engineering).
- **D4 Prompts and seeds.** Decision: 12 DEV prompt ids named before the run, seeds 11 and 12, 1 call per cell.
  Fallback: 12 new research briefs committed with the protocol. Never holdout, E63, R6-141 held-out or 400 USD briefs.
- **D5 Summaries.** Decision: per cell, admitted / 24 with a 95% Wilson interval; contrasts as paired differences over
  the same prompt and seed (count of pairs admitted in one cell and not the other, both ways); descriptive only.
  Rationale: 24 calls per cell cannot support a significance claim; a paired count keeps the design honest.
- **D6 N4 vs T1.** Decision: no comparison unless the bench options match T1's exactly (steer12-6 row 35); if they
  match, one labelled descriptive side table, never pooled.
- **D7 Settings.** Decision: model `qwen/qwen3.8-27b`, temperature and thinking setting as the product default for the
  local provider at release, recorded per call; output-token cap and timeout as the product default; no retries.
