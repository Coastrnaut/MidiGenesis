# Converge: MG-3111 (a notes-per-bar range for a regeneration)
Date: 2026-12-24. Commit: 9cae07d6ba on feat/group-16-midi-export (group 16, part B). Outcome: converged for the core and
offline preview; the studio dialog control is not in scope here.
Deviation: the plan names the check steering_range_check.cpp; that file and target belong to MG-4148, so this feature's
check is tests/core_standalone/steering_per_bar_check.cpp with the same cases and test names.
Logs: C:/GIT/MidiGenesis-tmp/group-logs/g16/t2.log, final.log; planted run
C:/GIT/MidiGenesis-tmp/spec-handover/red-g16-plants.log with planted-3111-range-step-skipped.patch.

| Item | Caller from a product entry point | Registered gate test (ctest name) | Result |
|---|---|---|---|
| FR-001 | ContextActionService::preview -> validateContextRequest; steeringFromJson (stored requests) | backlog.mg_3111.ac01_refusals; backlog.mg_3111.ac01_unchanged | Passed |
| FR-002 | edit.cpp -> applySteering range step (steering.cpp) | backlog.mg_3111.ac01 (busy and sparse fixtures) | Passed; red under the plant |
| FR-003 | measureSteering line "X.XX notes per bar (asked L-H): met/not met" in the preview | backlog.mg_3111.ac01; backlog.mg_3111.ac01_planted | Passed |
| FR-004 | requests without a range: no notes_per_bar key | backlog.mg_3111.ac01_unchanged; core.contextual_actions; core.variant_jobs; backlog.mg_4148.* | Passed |
| FR-005 | validateContextRequest ctx.steering refusals | backlog.mg_3111.ac01_refusals | Passed |
| FR-006 | provider payload carries the range only through steeringToJson when set; tests use the offline route only | backlog.mg_3111.ac01_unchanged | Passed |
| SC-001..SC-003 | as above | as above | Passed |
