# Analysis: MG-1320

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| C1 | Coverage | HIGH | spec Background/Assumptions, plan, tasks T002/T003 | The Claude Code (subscription) consent box (src/gui/cli_send_preview.cpp:176-188, recorded by src/qt/cli_studio_route.cpp:247 `recordConsent`) was not an entry point, and `recordConsent(` was not a marker, so the guard would have missed it | Added entry `gui.claude_code_consent`, marker `recordConsent(`, definitions src/qt/cli_studio_route.cpp and src/qt/claude_connect_service.cpp; 9 entries (fixed) |
| I1 | Inconsistency | HIGH | spec FR-004, clarification Q4, research R4 | The rule "decline no later than allow in focus order" would fail the correct Claude Code box: QMessageBox lays out Allow first by platform role, while deny is the default and focused button | Rule moved to the initial focus (never allow); focus order is recorded as laid out; new field `initial_focus` (fixed in spec, research, data model, contract, tasks T007/T008) |
| I2 | Conflict | HIGH | tasks T010 vs spec FR-007 | T010 required 0 reviewed entries in the committed register, so the person's later review would break the test | T010 now requires every reviewed entry to be complete (fixed) |
| U1 | Underspecification | MEDIUM | data model text_constant, FR-006 | The Claude Code box has no consent text version (its route stores a wording hash) | `text_constant` value `wording_hash`, FR-006 wording updated (fixed) |
| U2 | Ambiguity | MEDIUM | tasks T002 | "connect_claude_dialog.cpp or claude_connect_service.cpp" left the entry's sources open | Fixed source lists per entry in T002/T003 (fixed) |
| A1 | Ambiguity | LOW | spec SC-004 | "under one minute" was not measurable by the check | Reworded to one listing run covering 100% of entries (fixed) |

Coverage: 11 FR, 5 SC, 13 tasks; every FR and SC maps to at least one task (FR-001..002 T003; FR-003..004, FR-006 T007/T008;
FR-005 T005/T008; FR-007 T009/T010; FR-008 T006; FR-009 T008; FR-010 T003/T004; FR-011 T013 regression; SC-001 T005;
SC-002 T008; SC-003 T008/T010; SC-004 T006; SC-005 T013). Constitution: clean (Qt-free check, nothing sent, no product
change, roles not names). Critical: 0. After the fixes: 0 open findings.
