# Converge MG-2417
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry points: (M) MCP tool `evaluate.metrics` registered src/mcp/tools/evaluation_tools.cpp:840 (input schema :839,
output schema :856) -> handler :316ff -> calibration_detail :342-344 -> distribution per item :409-428;
(S) `studio screen --record-reference-set` src/cli/studio/studio_screen.cpp:145 (schemas :192, :220) ->
originalityScreenJson -> src/analysis/originality_screen.cpp:730-750; (B) bundle export src/export/package.cpp:1773 copies
PackageOptions::screenRecordReferenceSet, which no product code sets.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | M: evaluation_tools.cpp:840 -> :342 -> :409-428 (copied from the profile, also in compact output) | backlog.r8_144.ac01 (tier_gate) Passed (field by field against calibrateMetrics(richCalibrationSet()), compact, no style refused, off byte-equal); test_mcp_evaluation (tier_gate) Passed | "calibration_detail needs a style: the distribution is the style's" :344 (code checked by ac01); schema description :839 (not checked) | - |
| FR-002 | S: studio_screen.cpp:145 -> originality_screen.cpp:730; B: package.cpp:1773 never set by a caller | backlog.r8_144.ac02 (tier_gate) Passed (engine only: stable, order-free, changes with a note, empty set, absent without the option); no CLI or bundle test | reference_set schema text studio_screen.cpp:220 (in the generated command catalogue; not checked) | missing: bundle option has no entry point; CLI flag untested |
| FR-003 | test-only by design | backlog.r8_144.ac03 (tier_gate) Passed (registry pairs, every weight profile, every style, catalogue sentence) | "Target ranges are advisory, genre-neutral documentation defaults" (checked by ac03) | - |
| FR-004 | defaults off (detail false; recordReferenceSet false) | backlog.r8_144.ac01 Passed (off equal); backlog.r8_144.ac02 Passed (no key without option); cli.r6_studio_screen (tier_gate) Passed; core.metric_baseline (tier_gate) Passed; governance.qt_free_core Passed | none | - |
| FR-005 | read-only copies; no calibration data or band change found | core.metric_baseline Passed | none | - |
| SC-001 | as FR-001 | backlog.r8_144.ac01 Passed (exact doubles) | none | - |
| SC-002 | as FR-002 (engine) | backlog.r8_144.ac02 Passed | none | partial: only the engine is tested |
| SC-003 | as FR-003 | backlog.r8_144.ac03 Passed | none | - |

## Gaps
1. FR-002 / US2 AC-1 (missing): the bundle's `originality_screen.json` can never carry reference_set: PackageOptions has
   screenRecordReferenceSet and package.cpp copies it, but no studio command, window action or MCP tool sets it.
   Convergence task T010.
2. FR-002 / SC-002 (partial, test): `studio screen --record-reference-set` is wired (studio_screen.cpp:145) but no
   registered test runs the CLI with it; backlog.r8_144.ac02 calls the engine. Task T011.
