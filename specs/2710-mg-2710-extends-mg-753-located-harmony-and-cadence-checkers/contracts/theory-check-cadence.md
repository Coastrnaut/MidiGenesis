# Contract: studio theory check, cadence options (additive)

Options (each needs `cad.type` among the rules, else `studio.usage.cadence_options`):
- `--cadence-definitions 1|2` (default 1). 2 runs the theory-definitions version 2 entry point.
- `--preprocessing pre/1` (needs `--cadence-definitions 2`).
- `--voice-separation none|sep/1` (default none).
- `--audition`: adds `families.cadence.cadence_audition` (data-model.md).
Errors: `theory.preprocessing_missing` (version 2, recorded input, no `pre/1`) as the cadence family error; other families
still report. Without any of these options the output is byte-identical to today's.
