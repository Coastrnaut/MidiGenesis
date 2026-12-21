# Contract: studio baseline report v2 (MG-2561, extends MG-542)

Tool: `mg_studio_tests studio_baseline baseline --out FILE --revision TEXT [--warmup W --reps N] [--journeys a,b] [--growth-edits N --growth-step S]`
- Writes `schema: mg.studio.baseline.v2` (data-model.md). Exit codes unchanged (0, 1, 2 usage incl. bad growth options, 3 existing --out).
- Child: `studio_baseline run edit_growth EDITS STEP` prints one `RESULT {json}` line.

Checker: `mg_repo_check perf-baseline REPORT... [--baseline|--smoke]`
- v1: MG-542 rules unchanged.
- v2: v1 rules with journeys paint, edit, save, open, generate, playback, edit_growth; the timing rules do not apply to edit_growth; plus:
  - `journey edit_growth: samples must be (edits / step) + 1 at 0, step, ... edits` and related messages for edits/step/bytes;
  - `journey edit_growth: growth totals disagree with the samples`;
  - `claim missing or invalid`; `claim must be withheld on a loaded host`; `claim withheld but the host was not loaded`;
  - with `--baseline`: `a baseline record cannot come from a loaded host (claim withheld)`.
