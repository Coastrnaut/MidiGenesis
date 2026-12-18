# Data Model: MG-3518

## FullsongOptions (real_validation)
- `comparison: bool` (default false). Valid only with `variant == tool_use` and without GEN options.
- mock script `comparison_planted`: valid only with `mock` and `comparison`.

## Comparison tool set
- The `windowTools` entries whose `identity.sideEffect == "read"`: score_summary, score_sections, score_notes,
  score_harmony, score_motifs (offer order). Planted script: plus window_check_draft.

## Scoring tool (check rule)
- `identity.sideEffect != "read"` OR name starts with `evaluate_` OR name starts with `metrics_` OR name ==
  `window_check_draft` OR name contains `rank`.

## WindowAttempt (orchestration, Qt-free)
- new `stoppedAtToolLimit: bool` (default false).

## Window outcome row (`window_outcomes[]`)
- new `stopped_at_tool_limit: integer >= 0`, inserted after `tool_calls`.

## result.json
- new `comparison: bool` (every fullsong result); `offered_tools: [string]` in a comparison run.
