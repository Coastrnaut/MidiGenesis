# MG-617 Whole-melody metrics - evidence summary

- Red phase: red-phase.log (new tests fail to compile before the API/grammar existed); reference-before.txt (pre-change
  `analyze` vs lab melody.py on the 8 lab songs2 plans, seed 1: max difference 0.50; split-melody songs scored on the
  first lead only, cinematic H on VIOLINS_HI only).
- Oracle: reference-compare.txt - the 8 lab plans x seeds 1-3 (24 compiles with the slot's Release CLI, lab script run
  read-only with `python -I`, tracks = the plan's melody tracks as in build.py): stepwise, interval entropy and range
  match within 0.0005 (rounding of the lab's 3 decimals); cinematic H range is clamped to 1.0 by the product and its raw
  31 semitones (31/24 = 1.292) equals the lab value. melodySource: lead for 7 plans, theme (HORNS, VIOLINS, VIOLINS_HI)
  for cinematic H.
- Chorus-edit sensitivity: test_mgl_compiler overrideThemeChorusEditMovesMelody, test_analysis wholeMelodyFollowsChorusEdit,
  core.mgl_standalone (Qt-free).
- No-lead reporting: test_analysis wholeMelodyWithoutLeadUsesThemeTracks / FallbackSaysNoLead / NoMelodyIsUnknown;
  cli.analyze_melody_source.
- Grammar/format/JSON/schema round trips: test_mgl_compiler overrideThemeRoundTrips, overrideThemeErrors,
  overrideThemeCompiles; test_mgl_coverage (override.theme conformance case); test_mgl_transaction
  replaceMotifRetilesOverrideTheme.
- Runs: green-targeted.log (Release 234/234 before the last merge of main), release-suite.log (full Release 1068/1074;
  the 6 failures are the known Round 5 governance/research tests the lead is fixing), green-core-release.log (core
  release 475/477, the 2 known research.review_gate tests). Post-merge rerun: see post-merge.log.
- Fixture hash changes: hash-changes.md.
- Limitations: metrics are symbolic descriptors, not quality judgements; nobody listened. Per-section melody reports are a
  non-goal. MG-619's lint does not yet check override THEMEs (lint.theme.* look at track THEMEs only) - follow-up for the
  lint owner.
