---
description: "Task list for MG-2585 Panel help and empty states, second pass"
---

# Tasks: MG-2585 Panel help and empty states, second pass

**Input**: specs/2585-mg-2585-extends-mg-599-panel-help-and-empty-states/ (spec.md, plan.md, research.md, data-model.md, contracts/help-and-empty-texts.md)
**Tests**: required; written first. Offscreen Qt, no provider.

**Feature CTest regex**: `^(backlog\.r8_312\..*|test_panel_help|core\.shell_simple)$`

Tests (slots of tests/gui/test_panel_help.cpp, run as `mg_studio_tests test_panel_help <slot>`):
- `backlog.r8_312.ac01_empty_section_vs_song` (slot emptySectionVsSong)
- `backlog.r8_312.ac01_help_view_fields_escape` (slot helpViewFieldsAndEscape)
- `backlog.r8_312.ac01_session_tab_guidance` (slot sessionTabGuidance)
- `backlog.r8_312.ac02_jobs_never_rendered` (slot jobsNeverRendered)
- `backlog.r8_312.ac03_empty_library_rendered` (slot emptyLibraryRendered)
- `core.shell_simple` (extended with sectionHasContent cases)

**Planted faults** (each must fail a named test):
- PF-1: the Section inspector with an empty section in a song with notes shows "The song has no notes yet." (ac01_empty_section_vs_song).
- PF-2: the help view lacks the Keys line, or shows an empty field instead of "not listed" (ac01_help_view_fields_escape).
- PF-3: after Escape, focus stays on a widget inside the closed view (ac01_help_view_fields_escape).
- PF-4: the Session tab guidance is still shown after an offline session ran (ac01_session_tab_guidance).
- PF-5: the empty Library rendered without the New song button (ac03_empty_library_rendered).
- PF-6: dockJobs rule changed from Never (ac02_jobs_never_rendered).

## Phase 1: Setup

- [x] T001 Read src/gui/panel_help.h, src/gui/panel_help.cpp (95, 147-153, 195-260, 290-360), include/midigenesis/shell/ia_catalogue.h, include/midigenesis/shell/song_content.h, src/shell/song_content.cpp, src/gui/section_edit_panel.cpp:20-40, src/gui/composer_session.h:170-190 and 280-330, src/gui/mainwindow.h:115, tests/gui/test_panel_help.cpp, tests/core_standalone/shell_simple_check.cpp, tests/shell.cmake:24-30 and 195-199, the tests/qt/CMakeLists.txt registration pattern near line 479; no change

## Phase 2: Foundational (Qt-free)

- [x] T002 Extend tests/core_standalone/shell_simple_check.cpp: a three-section song (notes in sections 0 and 1, none in 2): sectionHasContent(song, 0) true, (2) false; a chord inside section 2 makes it true; index -1 and 3 return songHasContent(song); an empty song returns false for every index
- [x] T003 Add `bool sectionHasContent(const Composition& song, int sectionIndex);` to include/midigenesis/shell/song_content.h and src/shell/song_content.cpp: true when a note starts inside the section's bar span or a chord lies in it; out-of-range index returns songHasContent(song)

## Phase 3: User Story 1 - Empty section vs empty song (P1) - split 2585a

**Independent test**: `backlog.r8_312.ac01_empty_section_vs_song`

- [x] T004 [US1] Write slot emptySectionVsSong in tests/gui/test_panel_help.cpp: main window offscreen with the three-section song; show dockSectionEdit and set its combo `sectionEditSection` to 2: emptyReason() == "Section <label> has no notes yet; other sections do." (label, else "Section 3"); set to 0: no empty state; clear the song: "The song has no notes yet." (PF-1). Register `add_test(NAME backlog.r8_312.ac01_empty_section_vs_song COMMAND mg_studio_tests test_panel_help emptySectionVsSong)` in tests/shell.cmake inside the `if(MIDIGENESIS_BUILD_QT AND TARGET test_panel_help)` block, with the offscreen ENVIRONMENT copied from test_panel_help and TIMEOUT 300
- [x] T005 [US1] In src/gui/panel_help.h add `NoSectionNotes, NoSession` to EmptyKind (line 93); in src/gui/panel_help.cpp change `{"dock:dockSectionEdit", K::NoNotes, nullptr}` to `K::NoSectionNotes`, handle it in the refresh switch (song empty -> the NoNotes state; else the combo's current index and sectionHasContent -> the section state with the Compose action), and connect the combo's currentIndexChanged to refresh

## Phase 4: User Story 2 - Help view (P1) - split 2585b

**Independent test**: `backlog.r8_312.ac01_help_view_fields_escape`

- [x] T006 [US2] Write slot helpViewFieldsAndEscape in tests/gui/test_panel_help.cpp: focus a control in dockTracks, click its help button: one popup with accessible name "Help: Tracks" and the five lines of contracts/help-and-empty-texts.md (values from the catalogue file at MG_SOURCE_DIR); a catalogue item with no keys shows "Keys: not listed" (PF-2); press Escape: popup hidden and focus on the help button (opened with it) (PF-3); open from the keyboard (Tab to the help button, Space) and Escape returns focus to the button; for dockComposer with a tab shown, the tab lines follow; opening twice leaves one popup; then loop over every QDockWidget of the window that has a PanelHelpHeader: its view shows exactly the five labelled panel lines (SC-002). Escape is checked on Tracks, Library and Composer. Register as backlog.r8_312.ac01_help_view_fields_escape (same block as T004)
- [x] T007 [US2] In src/gui/panel_help.cpp replace QWhatsThis in PanelHelpHeader::showHelp with a private PanelHelpView (QFrame, Qt::Popup, accessible name "Help: <name>", one QLabel per line, home text = IaItem::current else the home-type words of data-model.md, Panels group = the group name from IaCatalogue::panelsGroups else "not listed"); store QApplication::focusWidget() on open and restore it in keyPressEvent(Escape); reuse one view per header; keep emitting helpRequested(id); drop the QWhatsThis include if unused

## Phase 5: User Story 3 - Session tab guidance (P2) - split 2585a

**Independent test**: `backlog.r8_312.ac01_session_tab_guidance`

- [x] T008 [US3] Write slot sessionTabGuidance in tests/gui/test_panel_help.cpp: new song, show the composer Session tab: the guidance text of the contract is shown with no primary button; start an offline session from a one-section MGL plan (no provider): guidance gone (PF-4); a song with a restored session record: no guidance. Register as backlog.r8_312.ac01_session_tab_guidance
- [x] T009 [US3] In src/gui/panel_help.cpp change `{"tab:dockComposer/session", K::Never, kEditor}` to `K::NoSession` (no reason text; Never rules keep theirs); handle NoSession in the refresh (empty when `!w_.composerSession() || !w_.composerSession()->service()->hasSession()`, reason from the contract, empty actionId) and connect the service's updated signal to refresh

## Phase 6: User Story 4 - Jobs and Library proofs (P2) - split 2585a

**Independent test**: `backlog.r8_312.ac02_jobs_never_rendered`, `backlog.r8_312.ac03_empty_library_rendered`

- [x] T010 [P] [US4] Write slot jobsNeverRendered (rule for dock:dockJobs is EmptyKind::Never with the status-list reason (PF-6); show the Jobs panel with 0 jobs: emptyStateShown() false) and slot emptyLibraryRendered (library folder pointed at an empty temporary folder removed after the test; show dockLibrary: its QTableWidget has 0 rows, emptyReason() == "No songs are stored on this computer yet.", primaryButton() visible with "New song...", clicking it triggers actionNewSong (PF-5)) in tests/gui/test_panel_help.cpp; register as backlog.r8_312.ac02_jobs_never_rendered and backlog.r8_312.ac03_empty_library_rendered

## Phase 7: Polish

- [x] T011 Update the empty-state rule list in specs/599-mg-599-panel-help-and-empty-states only through a new amendments file if a reader requires it (that feature has passed; never edit its spec files); otherwise none
- [x] T012 Add rows for new tests dropped by the gate core filter to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted), if the filter drops them
- [x] T013 Keep the existing slots of tests/gui/test_panel_help.cpp passing unchanged (everyCataloguePanelHasOneEmptyRule needs no reason for the two new kinds; emptyStatesGuideAndClear's empty-song text for dockSectionEdit is still produced) (FR-007). Run the feature CTest regex plus `^(test_studio_pages|test_panels_tab|gui\.menu_letters_free)$` through the test token; record results in quickstart.md (the results are not copied into quickstart.md: all passed in C:/GIT/MidiGenesis-tmp/handover/wf-final.log, sha256 0f2a88a667551733, 2027-01-02 00:21 EST)

## Dependencies

- T002-T003 before T005; each story's test before its change; T005 and T009 both edit the refresh switch in panel_help.cpp (sequential).
- 2585a (US1, US3, US4) and 2585b (US2) both edit panel_help.cpp in different functions; land 2585a first.

## Parallel examples

- T002 beside T006 (different test files); T010 beside T004.

## Implementation strategy

MVP = US1 (wrong empty text), then US4 proofs, US3, US2. About 3.5 h; split as proposed.
