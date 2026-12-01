# Tasks: MG-466 Composer journey gate

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Tests**: the gate is a test; red phase = the gate run before its last step is wired (export + report), recorded.

## Phase 1: Setup

- [X] T001 Mark `test_composer_journey` RUN_SERIAL with a 600 s timeout in tests/composer_controls.cmake

## Phase 2: Foundational

- [X] T002 Write tests/gui/test_composer_journey.cpp scaffolding: studio2 MainWindow on a workspace folder, helpers for the fingerprint (data-model.md fields) and the JSON report writer (MG_ARTIFACT_DIR/composer-journey/report.json)

## Phase 3: User Story 1 - journey offline and with mocks (P1)

- [X] T003 [US1] Step 1: save the brief for dispatch, run the offline full-song workflow (critique off); assert 7 tracks, 160 bars, main unchanged, brief reloads (Brief tab text) (FR-001)
- [X] T004 [US1] Step 2: diffVersions main vs the final draft reports changes; a stale approval is refused; the person's approval makes main equal the draft; one more decision (FR-001)
- [X] T005 [US1] Step 3: guided session on main; two remote tasks fail with scripted ledger rows; applyHandoff to profile B with consent confirmed; chooseOffline for the other; 0 provider audit rows (FR-001, FR-002)
- [X] T006 [US1] Step 4: region instruction on main; scripted candidate for a session task covering the region; approve; notes outside the region unchanged (FR-001)
- [X] T007 [US1] Step 5: fingerprint, close the window, reopen on the same folder, fingerprint equal; resume overview has no unresolved item; 0 provider audit rows (FR-003, FR-004)
- [X] T008 [US1] Step 6: export MIDI and parse back (note count equal to main); export the portable archive and verify; exporting again to the same name is refused (FR-005)
- [X] T009 [US1] Window parts: offline-fallback tab lists the remaining failed remote task (profile B); cost tab shows the two scripted attempts with "unknown" where unpriced; approvals tab panel constructs (FR-007)

## Phase 4: User Story 2 - real checks separate (P1)

- [X] T010 [US2] Write report.json with steps, fingerprint, mock statement, real API and listening owner-pending, network_requests 0 and the divergence list; assert its content (FR-006)

## Phase 5: Polish

- [X] T011 Record the red run (before T008/T010) and the passing run in .autonomy/evidence/MG-466/; copy report.json
- [X] T012 Release build, targeted ctest (journey plus composer suites), core Release build; logs
- [X] T013 Commit (scoped, no attribution)

## Dependencies

T001-T002 -> T003..T009 in order (each step builds on the previous state) -> T010 -> Polish.

## Real validation (optional, separate)

Real Claude/Qwen journey and listening are owner-pending; not run here.
