# Outside converge: MG-3941

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **gaps**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Only product inspector: Models > Provider studio > inspect payload -> `PayloadInspectorDialog dlg(this)` at
src/gui/provider_studio.cpp:1406. No product code calls `setExcludedBarsSource` (grep over src/: none outside
src/gui/payload_inspector.cpp), so the new section never appears for a person (FR-008: "without a source ... exactly as before").

| Item | (a) Product caller | (b) Gate test, labels, result | (c) Promise text checked |
|---|---|---|---|
| FR-001 section with rows | **not reached** (no source set in any product route) | test_payload_inspector_excluded (tier_gate) Passed (rowsMatchTheCore) | "Bars left out of this request" checked in test only |
| FR-002 row wording | not reached | same, Passed | "<bars>: outside the selection" etc. checked in test only |
| FR-003 core summary line | not reached | same, Passed | - |
| FR-004 "No bars are left out of this request." | not reached | same, Passed (nothingLeftOut) | test only |
| FR-005 re-read on toggle | not reached | same, Passed (sharingToggleReReads) | - |
| FR-006 cross-check, Send disabled on mismatch | not reached | same, Passed (mismatchAndFailureDisableSend) | "... nothing can be sent from this preview." test only |
| FR-007 listing failure text | not reached | same, Passed | test only |
| FR-008 no source = unchanged | provider_studio.cpp:1406 (no source) | test_payload_inspector_excluded withoutSourceUnchanged; test_payload_inspector_dialog (tier_gate) Passed | - |
| FR-009 no notes/names beyond request | not reached | same, Passed | - |
| FR-010 sends nothing itself | inspector has no send of its own | same, Passed (no socket in the test file) | - |
| FR-011 keyboard + accessible name | not reached | same, Passed | - |
| FR-012 separate from payload text | not reached | same, Passed | - |
| SC-001..SC-003, SC-005, SC-006 | not reached | test_payload_inspector_excluded Passed | - |
| SC-004 old checks pass | provider_studio.cpp:1406 | test_payload_inspector_dialog Passed | - |

Gaps: 1 (medium, privacy-facing): the "bars left out" disclosure FR-001..FR-007, FR-009, FR-011, FR-012 is built and
tested but not reached from any studio window action. Already recorded as the unticked Phase 7 Convergence task T013
(window route owned by MG-4550); no duplicate task appended. Privacy: nothing is sent wrongly because of this (the
inspector still shows the full payload text), but the promised per-bar disclosure is not shown to a person.
