# Family runbook: Pipeline and provenance

What this family measures: determinism, export round trips, recovery, egress, rerun reproducibility, the specification curve and performance. Background on the studio commands the analyses use: the experiment
cookbook (docs/lab/reference/cli/cookbook-experiments.md); you do not run those commands yourself here.

Entries: E01, E07, E08, E15, E26, E39, E46

| Entry | Title | Weight |
|---|---|---|
| E01 | X1b local determinism census and /fp ablation | check |
| E07 | X5b MIDI export roundtrip | check |
| E08 | X8 kill-and-recover over real histories | contrast |
| E15 | Canary egress test | check |
| E26 | End-to-end autonomous rerun reproducibility | check |
| E39 | Specification curve over the final confirmatory primaries | census |
| E46 | Performance scaling census of engines, analysis and the song pipeline | census |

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
