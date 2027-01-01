# Tasks: Keep the Claude key for this session only when no keyring is available (MG-1302)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/session-key.md. The list of 2026-12-22 (a memory store and a
commit helper without a caller) is replaced; see research R5.

- [ ] T001 Research's sentences in spec.md; the checklists judged again by a reader
- [x] T002 [US1] Custody and `offersSession` in the connector; commit steps in src/qt/claude_connect_service.cpp; messages name the file (FR-001, FR-002, FR-003)
- [x] T003 [US1] `SessionOnlyKey`, the record and `readClaudeKey` in src/qt/credentials.cpp (FR-004, FR-008)
- [x] T004 (outside reader, closeout/reads-night-2.md section 26) [US1] The three choices in src/gui/connect_claude_dialog.cpp (FR-009); one store object for the window in src/gui/mainwindow.cpp
- [x] T005 (outside reader, closeout/reads-night-2.md section 26) [US1] The state and "Use the stored key" in the AI settings, the state in the Models panel (FR-005, FR-008)
- [x] T006 [US1] Forgetting on close, on "Remove key" and when the permission is revoked (FR-004)
- [x] T007 [US1] tests/qt/session_key_check.cpp (its two keyring cases prove the guard of the test run, not a missing or locked keyring) and the window tests named in contracts/session-key.md
- [ ] T008 Build and run quickstart.md; test_claude_connect, test_ai_account, the MG-1300, MG-1320 and MG-4379 tests stay green (logs of 2026-12-31: closeout/group-1-logs/t9-area-406.log and the run t40 of closeout/reads-night-2.md section 35; both before the last mends)
- [ ] T009 Planted faults (not run; they wait for the owner's yes): a window with two choices; the key written into a file; a stored key used without the person's yes
- [x] T011 [US1] Mends of the outside read (2026-12-31): the record before consent and settings (src/qt/claude_connect_service.cpp); the key forgotten whichever provider is chosen (src/gui/ai_connection.cpp); `aStopAfterAnyStepNeedsTheYes`, `aFailedAttemptPutsTheRecordBack`, `withdrawnClaudeForgetsTheSessionKey`; written while builds were paused, not run yet
- [ ] T010 The owner's yes to the new words; generated lists in the last commit
