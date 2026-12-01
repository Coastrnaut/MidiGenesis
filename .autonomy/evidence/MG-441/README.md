# MG-441 Energy curve: evidence

This was a worktree agent run on 2026-11-30, on top of MG-440 (6ce0a88).

## Red phase and build

- `red-phase-build.log`: `energy_curve_check` failed to link with LNK2019 (`EnergyCurve::text`, `buildEnergyCurve`, `setEnergyTarget`). The header, the core test and the panel test were written first.
- `configure.log`, `build-release.log`, `build-release-fix.log` and `build-release-converge.log`: Release builds with /W4 /WX. There were 0 warnings and 0 errors.

## Release tests

`ctest-release-targeted.log`: 133/133 passed, on the final run after convergence.

`core.energy_curve` (Qt-free):
- Per-bar measured values equal the MG-276 evaluation view for bars that have material.
- The empty bar is shown as "no material", because MG-276 itself reports 0.0 there. The first test run caught this difference, and the spec and data model now state it.
- Per-bar targets come from the covering section. Section means and differences are computed only over bars with material.
- Overlapping sections: the first section in song order wins, and the bar is flagged.
- A song with no sections shows "no plan targets". A song with no notes shows "no material" everywhere and notes that the relative scale is undefined.
- The curve is read-only and deterministic.
- A target edit changes exactly one `Section::energy`: after restoring that one field, the JSON is identical, and undo is exact.
- Targets are rounded to two decimals. Edits are refused for a bad index, values below 0 or above 1, NaN, an unchanged value (including one that rounds to the current value) and a locked section. Other sections stay editable.
- Generation requests carry the section's bars, target and song fingerprint, leave the song unchanged, and are refused for a locked section.

`test_energy_curve_panel` (offscreen):
- The MG-529 naming scan reports no defects. The chart has a text equivalent and non-colour cues: a dashed line for the intended curve and a solid line with dots for the measured curve.
- A keyboard target edit (choose a section, type 0.85, Set target) produces exactly one undo step. Only the target changes, and no generation request is emitted. The curve rebuilds with the new target.
- An explicit request emits exactly one request (bars 3-4, target 0.85), leaves the song unchanged, and the status says nothing has been generated yet.
- A locked section is refused for both the target edit and the request, with no request emitted.

The first panel run failed because the test's undo-depth helper walked the history back to the empty song and forward again, which reset the section selection. The test now selects the chorus again before requesting. No product code changed.

Regression covered all `core.*` suites, `test_core_model`, `regression.*`, `oracle.*`, golden, project, `test_studio`, `test_edit`, the MG-437..440 panels, `test_evaluation*`, and all `ux.*` (including inventory drift), `docs.*` and research checks.

## Core preset

`core-configure.log`, `core-build-debug.log` and `ctest-core-debug.log`: the Qt-free core preset passed 11/11 after the convergence change.

## Other checks

- `arch-check.log`: clean.
- `research-check.log`: S310 (full text) and S062 (abstract) now also inform MG-441. No new source ID was needed. S062 is a Round 2 source, so it is not in the Round 3 review inventory. The research_check and research_review checks and round3 MG-304 are clean.
- `ux-capability-check.log`: 9 capability rows were added.

## Spec Kit

- Analyze found 0 critical and 0 high issues.
- Converge appended T016 (low: undefined relative scale with no material), which is done.
- The checklists are left unchecked for the lead: requirements.md 0/16, energy-curve.md 0/16.

## Limitations

- The measured energy is relative to the busiest bar and is an estimate.
- This feature does not perform generation. The request signal is the seam for the composer and regeneration features.
- The panel is not docked.
- No listening or user evidence is claimed.
