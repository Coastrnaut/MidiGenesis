# Tasks: MG-450 Prompt history

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/prompt-history.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-450-prompt-history.md (S804, S805 new; S534 reused), register the sources and the review inventory rows; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.composer_history` (`composer_history_check: OK`) in tests/composer.cmake; add `mg_add_qtest(test_prompt_history_sqlite workspace_qt/test_prompt_history_sqlite.cpp)` next to the other workspace_qt tests; mark `test_prompt_history_panel` RUN_SERIAL

## Phase 2: Foundational

- [X] T003 Add src/workspace/schema/0008_prompt_history.sql per data-model.md ("source IN ('plan','quick_start','reuse')", "prompt_text <= 16384 bytes", "brief_json <= 65536 bytes", "erased rows have empty text"), embed it in cmake/MidiGenesisWorkspaceSchema.cmake, pin its SHA-256 in src/workspace/schema.cpp, add `prompt_history` to requiredTables, bump kSchemaVersion to 8 in include/midigenesis/workspace/schema.h; update existing schema expectations (tests/core_standalone/workspace_schema_check.cpp, tests/workspace_qt/test_workspace_sqlite.cpp, tests/scripts/test_workspace_schema.py, tests/scripts/test_workspace_sqlite_oracle.py)
- [X] T004 Declare PromptRecord and the four store-port virtuals (default ws.store.unsupported) in include/midigenesis/workspace/store.h; declare include/midigenesis/composer/prompt_history.h per the contract; stubs in src/composer/prompt_history.cpp
- [X] T005 Write tests/core_standalone/composer_history_check.cpp (memory store): record 3 briefs with sources plan/quick_start/reuse, entry branch/revision = head; reopen service and list newest first, equal briefs; search oracle table ("STRINGS", "piano", genre id, mood word, constraint word, empty query = all, no match, erased never matches, query 201 bytes and control char refused); reuse equals stored; erase: text/json empty and marker set, fingerprint of revisions, branches, checkpoints, sessions, tasks, proposals, decisions, transcripts and audit identical before/after; erase twice and unknown refused; agent actor refused; read-only refused; bound 5,000 refused (with a lowered test bound via the store); transcripts list unchanged; saveForDispatchAndRecord: entry exists when the dispatcher runs, a failing record (read-only after the brief save) gives no ticket
- [X] T006 [P] Write tests/workspace_qt/test_prompt_history_sqlite.cpp: real file: record, reopen, list equal; erase then TRUNCATE checkpoint fold; the erased description bytes are absent from workspace.sqlite; schema version 8; a schema-7 database (created by applying migrations 1..7 only) upgrades in place with its rows unchanged
- [X] T007 [P] Write tests/gui/test_prompt_history_panel.cpp: names; Plan song in a BriefPanel with a recorder adds one entry; search narrows; Reuse fills the brief with no transport activity; Delete with confirmation marks the entry deleted, head token unchanged; declined confirmation keeps it
- [X] T008 Build and record the failing run in .autonomy/evidence/MG-450/red-phase.log

## Phase 3: User Story 1 - remembered requests (P1)

- [X] T009 [US1] Implement insertPrompt/promptHistory/promptEntry in src/workspace/store.cpp (memory) and src/workspace_qt/sqlite_store.cpp; forward in include/midigenesis/workspace/health.h / src/workspace/health.cpp
- [X] T010 [US1] Implement recordPrompt, listPrompts, saveForDispatchAndRecord in src/composer/prompt_history.cpp; BriefPanel records on Plan song when a recorder is set (src/gui/brief_panel.{h,cpp})

## Phase 4: User Story 2 - search and reuse (P1)

- [X] T011 [US2] Implement promptMatches, searchPrompts, reusePrompt; src/gui/prompt_history_panel.{h,cpp}

## Phase 5: User Story 3 - delete without losing the song (P2)

- [X] T012 [US3] Implement erasePrompt in both stores (SQLite: overwrite with zero bytes, then empty strings and the marker) and in the composer layer (person only, notice text)

## Phase 6: Polish

- [X] T013 Release build, targeted ctest (core.composer_*, workspace schema/sqlite suites, test_prompt_history_*, test_brief_panel, governance., docs., research., ux.), core-only build and ctest; logs in .autonomy/evidence/MG-450/; capability rows and UX inventory
- [X] T014 Write .autonomy/evidence/MG-450/README.md

## Dependencies

T001-T002 -> T003 -> T004 -> T005/T006/T007 -> T008 -> T009-T012 -> T013-T014.

## Optional real validation

None (no provider contact).

## Phase 7: Convergence

- [X] T015 Assert in tests/gui/test_quick_start_wizard.cpp that the wizard records a quick_start history entry before planning is requested per FR-002 and Spec Assumptions (partial)
- [X] T016 Record that no forwarding is needed in HealthGuardedStore (it returns the inner transaction and reader unchanged), so the plan touch-point health.h/health.cpp is not edited per plan: storage port (unrequested)
