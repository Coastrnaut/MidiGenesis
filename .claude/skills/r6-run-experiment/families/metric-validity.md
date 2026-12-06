# Family runbook: Metric validity

What this family measures: detector calibration, validator error rates, seed variance, composite exploitation, metamorphic relations, known groups, effective number and null controls. Background on the studio commands the analyses use: the experiment
cookbook (docs/lab/reference/cli/cookbook-experiments.md); you do not run those commands yourself here.

Entries: E04, E05, E09, E10, E41, E43, E44, E64

| Entry | Title | Weight |
|---|---|---|
| E04 | Within-song detector calibration against planted labels | contrast |
| E05 | Validator error rates | contrast |
| E09 | Seed variance of metrics and composite | check |
| E10 | Composite exploitation probe | contrast |
| E41 | Metamorphic census of metrics, engines and analyzers | check |
| E43 | Known-groups and graded sensitivity of metrics to their constructs | contrast |
| E44 | Effective number of metrics on untouched realisations | census |
| E64 | X6b metric null control and graded perturbations on varied material | check |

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
