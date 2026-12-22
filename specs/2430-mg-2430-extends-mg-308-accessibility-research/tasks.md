# Tasks: MG-2430 AI changes announced on the accessibility tree

**Input**: Design documents from `specs/2430-mg-2430-extends-mg-308-accessibility-research/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/ai-change-announcement.md
**Tests**: requested by the spec (FR-008, test backlog.r8_157.ac01 with a planted variant).

## Phase 1: Setup

- [X] T001 Keep RESUME.md in specs/2430-mg-2430-extends-mg-308-accessibility-research/ while the id is in progress

## Phase 2: Foundational (Qt-free wording rule)

- [X] T002 Declare AiChangeFacts, aiChangeFacts, aiChangeAppliedText and aiChangeRefusedText per contracts/ai-change-announcement.md in include/midigenesis/shell/ai_change_announcement.h and implement them in src/shell/ai_change_announcement.cpp (tracks whose notes differ, by stable track id; bar range of added, removed or changed notes, "1-based"; "at most three track names, then \"and N more\""; "no notes changed: \"song settings\""; "0 = unknown: the version part is left out"; mock author "<provider> <model> (mock)"; no prompt, response, key, token or path)
- [X] T003 Write tests/core_standalone/ai_change_announcement_check.cpp (mode wording: five parts present, three-name limit, bar and bars forms, song settings, unknown version, mock label, refused text; mode wording-planted: the MG-308 count-only text "No changes wait for your approval." is reported as missing the five parts) and register backlog.r8_157.wording and backlog.r8_157.wording_planted in tests/accessibility_gate_ext.cmake; add sorted dropped-list rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 3: User Story 1 - A screen reader user hears that an AI change landed (Priority: P1)

**Goal**: one polite "AI change applied" announcement per approved AI change; "not applied" on a refusal; none for the person's edits.
**Independent Test**: backlog.r8_157.ac01 on the offscreen platform with the offline engines.

- [X] T004 [US1] Add AlertKind::AiChange to src/gui/accessible_alerts.h/.cpp (polite or assertive as posted; its last text is cleared before each post so each decision is announced; history and status text as for other kinds)
- [X] T005 [US1] In src/gui/composer_session.h/.cpp emit aiChangeDecided(bool applied, QString text) once per approveRow of a proposal whose author kind is Provider or OfflineEngine: applied after the version is stored (facts from the song before and after, author from ProposalAuthor with the (mock) mark, version from the document), refused with the reason code and short reason; nothing for Person-authored proposals
- [X] T006 [US1] In src/gui/mainwindow.h/.cpp connect aiChangeDecided to the alert centre (AlertKind::AiChange, polite) unless the test-only setAiChangeAnnouncements(false) restores the MG-308 passed wiring
- [X] T007 [US1] Write tests/gui/test_ai_change_announcement.cpp (class TestAiChangeAnnouncement; slots announced: Studio 2.0 window on a song workspace, offline composer session, approve one staged change, record events with QAccessible::installUpdateHandler: 1 "AI change applied" announcement with the five parts, focus unchanged, 0 new windows; refusedAndManual: a stale-song refusal gives 1 "AI change not applied" and 0 applied, a manual edit gives 0; announcedPlanted: with setAiChangeAnnouncements(false) the same check reports 0 AI change announcements) and register backlog.r8_157.ac01 and backlog.r8_157.ac01_planted in tests/qt/CMakeLists.txt (offscreen, RESOURCE_LOCK qt-offscreen, TIMEOUT 600)

## Phase 4: Polish & Cross-Cutting

- [X] T008 Reconfigure, build mg_core_tests and mg_studio_tests through the token, run `^backlog\.r8_157\.`, test_accessible_alerts, test_composer_session, test_composer_accessibility, test_composer_save_status and governance interface_index, r6_test_honesty and gate_core_step_dropped_list; record results here

## Dependencies

T001 -> T002 -> T003; T004..T006 need T002; T007 after T004..T006; T008 last.

## Parallel Example

T003 (core check) and T004 (alert kind) touch different files and can run together after T002.

## Implementation Strategy

MVP is the whole of User Story 1 (the only story): wording rule first, then wiring, then the Qt test and its planted variant.

## Phase 5: Convergence

- [X] T009 Emit `aiChangeDecided` from `ComposerSessionService::approveRestored` in src/gui/composer_session.cpp (applied with facts from the song before and after, author from the record's provider mode; refused with the error code) per FR-001, FR-004 (partial)
- [X] T010 Add slot `restoredApproval` to tests/gui/test_ai_change_announcement.cpp (a staged session reopened in a second document; one applied decision with all five parts) and run it under backlog.r8_157.ac01 per FR-005, SC-001 (partial)
