# Family runbook: Recorded LLM plans

What this family measures: re-analyses of recorded Claude and Qwen plans and the parser-only route (no provider call; recorded data through the R6-220 corpus loader). Background on the studio commands the analyses use: the experiment
cookbook (docs/lab/reference/cli/cookbook-experiments.md); you do not run those commands yourself here.

Entries: E13, E56, E57, E58, E59, E63

| Entry | Title | Weight |
|---|---|---|
| E13 | Telemetry and stored-attempt mining | census |
| E56 | Descriptive re-analysis of the MG-286 recorded arms (P001..P030) | reanalysis |
| E57 | LLM plan plus engines vs the parser-only route on the tuning prompts (descriptive re-measurement) | reanalysis |
| E58 | Recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance | reanalysis |
| E59 | Trivial-generator controls for the headline metrics (per provider, one import path) | contrast |
| E63 | Parser-only route on held-out phrasings: non-inferiority of held-out coverage to the tuning rate (E57b) | contrast |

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
