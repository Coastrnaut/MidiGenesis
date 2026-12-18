# Contract: fullsong --comparison (MG-3518)

## Option
`--comparison yes|no` (default no). Usage errors (exit 2, nothing built, written or sent):
- `--comparison yes needs --variant tool_use`
- `--comparison yes cannot be used with the GEN route options (--tool-subset, --request-bytes, --tool-result-bytes,
  --guard-families, --guard-families-sha256)`
- `--mock-script comparison_planted needs --comparison yes`

## Requests
Every window request of a comparison run carries exactly the comparison tool set (data-model.md). With
`--check-draft yes` the system suffix carries the shared sentence only.

## Refusal
Code `comparison.scoring_tool`, kind policy_refused, before sending; message
`a comparison run offers no scoring or ranking tool; refused: <name>[, <name>...]`.

## Result fields
- `comparison`: bool (always).
- `offered_tools`: names in offer order (comparison runs; the existing rich-tools list otherwise).
- `window_outcomes[].stopped_at_tool_limit`: integer (always).
