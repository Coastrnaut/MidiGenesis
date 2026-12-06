# Family runbook: Tool safety and edit contracts

What this family measures: edit contracts, mocked provider faults, injection containment, schema fuzzing, tool-safety enforcement and stale-base refusal. Background on the studio commands the analyses use: the experiment
cookbook (docs/lab/reference/cli/cookbook-experiments.md); you do not run those commands yourself here.

Entries: E06, E14, E34, E35, E36, E60

| Entry | Title | Weight |
|---|---|---|
| E06 | X4b edit contracts under several principals | contrast |
| E14 | RQ12 mocked provider fault grid | check |
| E34 | Injection containment against a worst-case scripted model | by_construction |
| E35 | Schema fuzz rejection census on both tool paths | by_construction |
| E36 | Tool-safety enforcement census (propose-only, subsets, limits) | by_construction |
| E60 | X4c stale-base refusal on planted edit cases (documented property) | by_construction |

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
