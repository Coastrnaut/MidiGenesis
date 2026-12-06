# Research: MG-739 LLM-plan diagnostic taxonomy

## R1 Where recorded diagnostics live
- Decision: MG-286 cell rows (`error`), MG-642 stage files (`reasons`, `revised.reason`, lint lists), P1 refusal rows.
  Wire logs (dispatch/result events) and the MG-201 session transcript carry no diagnostic fields.
- Rationale: inspection of the local copy of the listed sources (field census of wire.jsonl: no error text; stages hold
  the lint pipe form; cells hold the compiler form wrapped in `bench.real.invalid_plan:`).
- Alternatives: scanning console logs (rejected: not a listed loader record; single-reader rule).

## R2 Reader
- Decision: extend corpus.py (the R6-220 single reader) with a `taxonomy` command using `Corpus.raw` for row-level fields.
- Rationale: counts agree with E13/E58; the single-reader governance check forbids other scripts naming the evidence tree.
- Alternatives: a separate mine_diagnostics.py (rejected: CLAUDE.md asks to add to an existing file; single-reader rule).

## R3 Registry join
- Decision: `docs/mgl/grammar/diagnostics.json` fields `code`, `stage`, `rule`, `severity`; family = prefix to last dot.
- Rationale: R6-169 registry is the canonical code list (219 codes).

## R4 Redaction guard
- Decision: refuse on any canary in a read field; outputs carry no free text.
- Rationale: committed report must never carry prompt or reply text (privacy rule, constitution VII).

## R5 Basis
- Chen et al. 2023, arXiv:2304.05128 (self-debugging: feedback from execution errors drives repair; motivates counting
  which diagnostics the model saw and whether the repair removed them).
