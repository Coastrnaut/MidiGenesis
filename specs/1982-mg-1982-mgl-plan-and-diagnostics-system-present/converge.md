# Converge (first look, the group 4 builder): MG-1982

Date: 2026-12-24. Commit: 5ae0ef074e (build-4.log; tests in group-logs/g4/test-all-1.log, 87 of 87 passed). Outcome: gaps (FR-003 command output through the binary, FR-005 text). The converge that counts is the outside reader's (5b), which must also
check that each command of FR-003 shows the flags (the tests below call the checks in process).

Tests: tests/mgl/plan_honesty_check.cpp, registered tests/mgl/CMakeLists.txt:357-364 (mgl.flagged_without_notes,
mgl.flagged_plan_is_stored, mgl.pitched_drum_bass_clash, ai.subtranslation_fidelity, ai.repair_dropped_material,
analysis.motif_operations, mgl.identical_output_ranges, analysis.theme_recurrence_mgl); window: test_ai_song_flow.

| Item | (b) Gate test (result) | Gap |
|---|---|---|
| FR-001 empty, empty section, single pitch flagged | mgl.flagged_without_notes pass | none |
| FR-002 flagged stays accepted, stored, exportable | mgl.flagged_plan_is_stored pass | none |
| FR-003 flags shown by mgl validate/compile, studio song create/status, window | mgl.flagged_without_notes (in process), test_ai_song_flow pass | command output through the binary not tested here |
| FR-004 benchmark counts flagged apart | mgl.flagged_plan_is_stored pass | none |
| FR-005 no flag is no proof (help, tool texts) | none named | text unchecked |
| FR-006 pitched drum on bass | mgl.pitched_drum_bass_clash pass | none |
| FR-007 brief parts list | ai.subtranslation_fidelity pass | none |
| FR-008 repair lists dropped statements | ai.repair_dropped_material pass | none |
| FR-009 theme operations | analysis.motif_operations, analysis.theme_recurrence_mgl pass | none |
| FR-010 value ranges | mgl.identical_output_ranges pass | none |
| FR-011 old records read | mgl.flagged_plan_is_stored pass | none |
| FR-012 no extra request | scripted answers only | none |
| FR-013 names bounded and cleaned | mgl.flagged_without_notes pass | none |
| SC-001..SC-004 | as above pass | none |
