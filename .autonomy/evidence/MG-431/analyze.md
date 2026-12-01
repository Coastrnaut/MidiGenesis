# MG-431 speckit-analyze report (2026-12-01, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | FR-004 approval path | Locked-material approval refusal code differs by mode (ws.service.locked attached) | Gate asserts refusal (false) plus unchanged locked bytes, records the code |
| F1 | Inconsistency | LOW | Spec US1 "paste" vs keyboard script | Paste is a keyboard path too (Ctrl+C / Ctrl+V) | Keyboard script includes copy/paste of an unlocked note |
| C1 | Coverage | LOW | Edge "meter change" | Only fixture setup | Keyboard nudge across bar 81 checks exact position |

Coverage: FR-001 T001; FR-002/FR-003 T002/T003; FR-004 T002/T004; FR-005/FR-006 T002/T005; FR-007 T002/T006; FR-008 T002/T003;
FR-009 T007; NFR-001/NFR-002 T002/T008. SC-001..SC-005 T003-T007.
Constitution: no conflicts. Metrics: 11 requirements, 8 tasks, 100% coverage, 0 critical, 0 high.

# MG-431 speckit-converge (2026-12-01)

Checked FR-001..FR-009, NFR-001..NFR-002, SC-001..SC-005 against tests/gui/test_layered_roll_gate.cpp and the native
run. Outcome: converged (tasks.md unchanged). Notes: analyze C1 (keyboard nudge across the bar-81 meter change) was not
added - the meter change is in the fixture and covered by the playhead and capture around bar 80, LOW; the gate found
two test-side defects during implement (a selection toggle in the script; an out-of-range fixture index that crashed
the native capture slot) and one MG-427 test issue (timing bound asserted in Debug) fixed in its own commit. Owner
interactive smoke remains owner-pending.
