# Converge MG-2304
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry points: (D) `midigenesis_ws studio plan diff --melody-metrics` registered src/cli/studio/studio_plan.cpp:547-549 ->
cmdPlanDiff :365 -> :384-385 -> melodyMetricsJson :338-363 (computeSymbolicMetrics, melody category, registry order);
(S) `studio screen --tracks/--features` src/cli/studio/studio_screen.cpp:133 -> params :146-151 -> originalityScreenJson
src/analysis/originality_screen.cpp:756 (refusals :770-781, restricted_to :793; features :616);
(B) bundle export src/export/package.cpp:1771-1772 copies PackageOptions::screenTracks/screenFeatures, but no product code
sets those two fields.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | D: studio_plan.cpp:547 -> :365 -> :384 -> :338 | backlog.r8_031.ac01 (tier_gate) Passed (seed-7 zero deltas, registry rows in order, leaps stepwise after < before, no block without the flag); cli.r6_studio_plan (tier_gate) Passed | schema texts studio_plan.cpp:544,549 (not checked); docs/cli/README.md:3593 | - |
| FR-002 | test-only by design (no metric code change) | backlog.r8_031.ac02 (tier_gate) Passed (+5 semitones note for note, motif_recurrence equal to 6 decimals) | none | - |
| FR-003 | S: studio_screen.cpp:146-151 -> originality_screen.cpp:756-793; B: package.cpp:1771 reached only if a caller sets screenTracks/screenFeatures, and none does | backlog.r8_031.ac03 (tier_gate) Passed (CLI: hit, Lead clear, Bass contour hit, all refusal codes); backlog.r8_031.ac03_bundle (tier_gate) Passed but calls originalityScreenJson directly, not the bundle export | "[screen.features] unknown feature '...': use interval, contour or onset" studio_screen.cpp:150; "the song has no track '...'" originality_screen.cpp:778 (codes checked by ac03); restricted_to schema text studio_screen.cpp:219 (not checked) | missing: bundle restriction has no entry point; bundle path untested |
| FR-004 | defaults: no flag -> no block (studio_plan.cpp:384); empty restriction -> unchanged report (originality_screen.cpp:758) | backlog.r8_031.ac03 Passed (unrestricted all_voice equals golden_all_voice.json); backlog.r8_031.ac01 Passed (no block without the flag, rest equal); cli.r6_studio_screen (tier_gate) Passed; backlog.r8_031.ac03_bundle Passed | none | - |
| FR-005 | all in mg_core / studio CLI, no provider | governance.qt_free_core (tier_fast,tier_gate) Passed; tests are offline cmake -P and core programs | none | - |
| SC-001 | as FR-001 | backlog.r8_031.ac01 Passed | none | - |
| SC-002 | as FR-002 | backlog.r8_031.ac02 Passed | none | - |
| SC-003 | as FR-003 (S) | backlog.r8_031.ac03 Passed | none | - |

## Gaps
1. FR-003 / US3 AC-5 (missing): "the bundle export takes the same two settings" is only half built: PackageOptions has
   screenTracks/screenFeatures and package.cpp copies them, but no studio command, studio window action or MCP tool sets
   them, so no bundle's originality_screen.json can carry restricted_to. Convergence task T013.
2. FR-003 / US3 AC-5 (partial, test): backlog.r8_031.ac03_bundle tests originalityScreenJson, not the bundle export.
   Task T014.
