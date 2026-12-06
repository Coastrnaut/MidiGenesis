# Family runbook: Production and album

What this family measures: selection, the autonomous loop and album coherence. Background on the studio commands the analyses use: the experiment
cookbook (docs/lab/reference/cli/cookbook-experiments.md); you do not run those commands yourself here.

Entries: E11, E29, E31, E32

| Entry | Title | Weight |
|---|---|---|
| E11 | X7b selection comparison and missingness audit | census |
| E29 | Autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries) | contrast |
| E31 | Album coherence: album loop vs shared bible vs independent songs | contrast |
| E32 | Near-duplicate guard calibration and album duplicate rate | contrast |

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
