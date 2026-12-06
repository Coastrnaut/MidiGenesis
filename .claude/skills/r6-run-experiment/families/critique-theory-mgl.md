# Family runbook: Critique, theory and MGL

What this family measures: critique fault recall and validity, MGL grammar fuzzing and diagnostics, theory checkers and key estimation. Background on the studio commands the analyses use: the experiment
cookbook (docs/lab/reference/cli/cookbook-experiments.md); you do not run those commands yourself here.

Entries: E47, E48, E49, E50, E51, E52

| Entry | Title | Weight |
|---|---|---|
| E47 | Critique counterfactual fault recall | contrast |
| E48 | Critique checker validity, stored-critique support and explanation consistency | check |
| E49 | MGL grammar-fuzz census | check |
| E50 | Diagnostic information and fix effectiveness (mechanical repairer) | contrast |
| E51 | Theory-checker precision, recall and disagreement | check |
| E52 | Key-estimation accuracy, agreement and chord-map circularity | contrast |

## Commands

Replace `<entry>` with the entry id, `<session>` with a new session name (for example `e01-run1`) and `<bin>`
with the folder of the built `midigenesis_ws`. Run them in order, one at a time, from the repository root.

```sh
python -I scripts/experiments/studio.py op plan <entry> --session <session> --dev-bin <bin>
python -I scripts/experiments/studio.py op status --session <session>
python -I scripts/experiments/studio.py op run --session <session>
python -I scripts/experiments/studio.py op verify --session <session> --chain --schema
python -I scripts/experiments/studio.py op replay --session <session>
python -I scripts/experiments/studio.py op report --session <session>
```

## Expected exits

- Every command above exits 0. A negative result is not an error: it is `result.outcome` in the JSON on stdout.
- `op plan` exits 2 for a missing entry or `--dev-bin`, 7 when the session already exists (choose a new name).
- Expected outcomes: `op plan` and `op run` `completed`; `op verify` `verified`; `op replay` `replayed`.

## Report

- The entry, the session name, `plan_sha256`, the chain head of `op verify`, the replay outcome and
  `first_mismatch`, and the runner's result sha256 and outcome from `op report`, exactly as printed.
- Never judge the result or summarise it in other words; the agent-free pipeline result stays the source of
  record. Stop on the stop rules of the skill.
