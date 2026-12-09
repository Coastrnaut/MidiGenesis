# MG-978 equivalence notes

## T002 gaps reported to the lead

Checked at the merge-base (main cac9854ca); line corrections and the located "to cite" emitters are in
amendments/001.md. No reclassification.

1. E42 BRIEFS override: gap confirmed. `BRIEFS` is registered as not overridable (tools/evidence/entries/e42.cpp:62,
   third field `false`; the overridable constants of E42 are only RESAMPLES at 61). A test override naming it is refused
   with exit 5 `entry.validation.override_fixed` (tools/evidence/entries/entry.cpp:63-65). The step script
   scripts/experiments/e42/analysis.py has no BRIEFS of its own: it takes the brief list from `entry step --step set`,
   which reads the C++ constant (e42.cpp:121, 124). So the old dry run's BRIEFS bound has no replacement; the E42 dry
   run runs the 24 briefs on the mock provider with RESAMPLES overridden, as the spec says. Not added here.
2. E42 `entry step --entry E42 --step pair-fields` in registered mode: no refusal found. The shared `entry step`
   command (tools/evidence/entries/entry.cpp:193-220) accepts `--mode registered`; loadInput (entry.cpp:104-136) refuses
   only test overrides in registered mode (exit 7 `entry.refused.overrides_registered`, 113-115), not the mode itself.
   stepPairFields (e42.cpp:321-328) does not read the mode. A planted registered-mode pair-fields run without overrides
   therefore exits 0. Per the spec Clarification, the planted case keeps expecting exit 7, E42 is parked, and the
   missing refusal goes to the lead as a contract fix for the MG-941 step.
3. E47 class notes (no reclassification): pair `arms` is written on every pair (`{}` on a skipped pair,
   src/orchestration/critique_counterfactual.cpp:306 and 350), so the "absent = no arms" path never occurs on main; the
   optional class with its old default is harmless and kept. The arm keys `mentioned`, `baseline`, `persisted`,
   `points_away` are written only on a scored arm (331-336); a not_applicable guard arm (classes with no guard facts,
   321-326) carries only `status`, `label`, `cost_usd`. The old analysis indexes them only on arms whose status is
   `scored`, so the class reads "required in a scored arm"; the converted test should plant the missing-key case on a
   scored arm.
