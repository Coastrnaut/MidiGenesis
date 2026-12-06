# Family runbook: Plan and parameter adherence

What this family measures: whether realised songs follow the plan, the brief and the parameters. Background on the studio commands the analyses use: the experiment
cookbook (docs/lab/reference/cli/cookbook-experiments.md); you do not run those commands yourself here.

Entries: E02, E03, E17, E42, E65

| Entry | Title | Weight |
|---|---|---|
| E02 | Plan ablation suite: brief-level adherence and off-target effects (agent-written and recorded LLM plans) | contrast |
| E03 | X3b compiled-song parameter adherence | contrast |
| E17 | Seam baseline | contrast |
| E42 | Brief-paraphrase robustness of the offline parser | check |
| E65 | X2c adherence over the non-default genre presets | check |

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
