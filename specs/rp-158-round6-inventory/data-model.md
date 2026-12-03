# Data model: RP-158 inventory

## Claim block
- `id` (C01..C20), `pillar` (P1..P5), `revised_claim` (paraphrase), `rows` (exactly 4 Reason rows),
  `claim_level_gaps` (list), `candidate_work` (list of Candidate).

## Reason row
- `reason` (R1..R4); `paper_says`; `code_does` with >=1 `path:line` or "not found (search: ...)"; `gap`;
  `unmeasured` with source file (e.g. `lit/redteam-C17.json reasons[1]`) or "none named";
  `type` in {software-missing, experiment-missing, both, none, literature-only};
  `round5` = "MG-NNN planned full|partial: ..." or "-".
- Validation: no empty cell; `type` from the enum; cited paths exist at 089194fa.

## Cross-cutting gap
- `description`, `claims` (list of Cxx), `type`.

## Candidate
- `kind` (software | experiment), `claims`, `idea`, `falsifying_result`.

## Roll-up
- per pillar: counts by `type`; must equal the recount from rows.
