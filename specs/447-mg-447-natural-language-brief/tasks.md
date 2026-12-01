# Tasks: MG-447 Natural-language brief

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/brief.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-447-natural-language-brief.md (S800 new; S327, S641 reused), register S800 in docs/research/sources.json and docs/research/source-register.md, add the row to docs/round3/research/research-review.md; run `python -I scripts/research_check.py`
- [X] T002 Add module `composer` to MG_CORE_MODULES in src/CMakeLists.txt and `src/composer`, `include/midigenesis/composer` to the core layer paths of docs/architecture/dependency-rules.json; create tests/composer.cmake (CTest `core.composer_brief`, PASS_REGULAR_EXPRESSION `composer_brief_check: OK`) included from tests/CMakeLists.txt; mark `test_brief_panel` RUN_SERIAL

## Phase 2: Foundational

- [X] T003 Declare include/midigenesis/composer/brief.h per contracts/brief.md (SongBrief, Meter, BriefIssue, BriefTicket, kBriefSchema "mg.composer.brief/1", kBriefDraftKey "composer.brief", limits: prompt <= 16384 bytes, mood <= 128, genre <= 64, instruments <= 16 x 64 bytes, constraints <= 32 x 300 bytes); stub src/composer/brief.cpp
- [X] T004 Write tests/core_standalone/composer_brief_check.cpp: (FR-001/002) round trip of a full and an empty brief, canonical text stable and sorted, refusal table (bad JSON, schema missing/unknown, unknown key, wrong types, prompt 16385 bytes, invalid UTF-8, 17 instruments, 33 constraints); (FR-002/US3) validation table: tempo 19/20/300/301, meter 0/4 7/3 4/4 32/32, duration 1/2/1200/1201, unknown genre, genre case-insensitive, control characters, key-shaped token "sk-ant-fake..." refused; (FR-002a) empty brief refused at start; (FR-007) conversion oracle into orch::CompositionBrief (set fields equal, unset stay unset); artist reference refused at start; (FR-003, SC-001) 1,000 CheckpointScheduler::setDraft edits with a counting dispatcher: 0 dispatches and 0 checkpoints; (FR-005, SC-002) saveForDispatch on MemoryWorkspaceStore: ticket hash == sha256 of the stored draft re-read inside the dispatcher callback; ticket checkpoint == latest checkpoint; (FR-006, SC-003) read-only store, failing saver, mismatching re-read, invalid and empty briefs produce no ticket and 0 dispatches; (FR-004, SC-004) loadBriefDraft after reopening the store returns the same brief; malformed stored draft gives composer.brief.stored and leaves bytes unchanged
- [X] T005 [P] Write tests/gui/test_brief_panel.cpp (offscreen, SQLite workspace in a QTemporaryDir via StudioDocument::attachWorkspace): accessible names on every control; QTest::keyClicks 200 characters into the prompt and field edits give 0 planRequested and unchanged mg::qt::transportCounters(); the draft is marked dirty; Plan song: slot connected to planRequested re-reads ws::latestDrafts and finds the identical text with hash == ticket.hash; legacy document refuses (no signal, message); tempo out of range refuses; reattach restores every field
- [X] T006 Build and record the failing run in .autonomy/evidence/MG-447/red-phase.log

## Phase 3: User Story 1 - describe and keep (P1)

- [X] T007 [US1] Implement briefToJson/canonicalBriefText/parseBrief/briefHash/loadBriefDraft in src/composer/brief.cpp
- [X] T008 [US1] Implement src/gui/brief_panel.{h,cpp}: prompt QPlainTextEdit, genre QComboBox (blank + gen::genrePresets ids), mood QLineEdit, tempo/meter/duration spin boxes with "not set" special values, instruments and constraints as one-per-line QPlainTextEdit, status label; edits call StudioDocument::setDraftDirty(kBriefDraftKey, canonical text); load from StudioDocument::draft on construction/attach

## Phase 4: User Story 2 - save before dispatch, nothing on typing (P1)

- [X] T009 [US2] Implement briefIssues/validateBrief/briefArtistReference and both saveForDispatch overloads (validate -> artist -> save -> re-read compare -> ticket) in src/composer/brief.cpp
- [X] T010 [US2] Panel "Plan song" button: saveForDispatch with saver = StudioDocument::saveDraft(key, text, stage=true) and reader = ws::latestDrafts on the attached service; emit planRequested(ticket) only on success; disable while `setDispatchBusy(true)`; show the error sentence otherwise

## Phase 5: User Story 3 - structured fields validated and used (P2)

- [X] T011 [US3] Implement toCompositionBrief in src/composer/brief.cpp; panel shows per-field issues inline

## Phase 6: Polish

- [X] T012 Run Release build, targeted ctest (core.composer_brief, test_brief_panel, core.workspace*, governance.architecture, docs., research., ux.), core-only build and core ctest; save logs to .autonomy/evidence/MG-447/; regenerate the UX inventory if ux.inventory_drift fails (`python -I scripts/ux_inventory.py generate`) and add capability-map rows
- [X] T013 Write .autonomy/evidence/MG-447/README.md (red phase, builds, tests with counts, limitations: no provider dispatch exists yet; panel undocked)

## Dependencies

T001-T002 -> T003 -> T004/T005 -> T006 -> US1 (T007-T008) -> US2 (T009-T010) -> US3 (T011) -> T012-T013.
Parallel: T004 and T005; T001 with T003.

## Optional real validation

None: the feature contacts no provider. Owner walkthrough of the panel is optional and separate from automated evidence.

## Phase 7: Convergence

- [X] T014 Show the artist/work imitation warning in the brief panel while editing (issue list) so the stored-as-typed text is flagged before Plan song per Spec Clarifications Q4 (partial)
