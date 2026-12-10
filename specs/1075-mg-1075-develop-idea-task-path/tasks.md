# Tasks: Develop-idea task path (MG-1075)

**Input**: `specs/1075-mg-1075-develop-idea-task-path/` (spec.md, plan.md, research.md, data-model.md, contracts/develop-idea.md, quickstart.md)

**Tests**: requested (Constitution V); written before the code they check.

**Gate for implementation**: starts after MG-1074 is implemented and converged in this branch (shared files
simple_compose_page/studio_shell).

## Phase 1: Setup

- [X] T001 Add src/shell/develop_idea.cpp to the mg_core source list and src/gui/develop_idea_panel.cpp to the mg_gui list in src/CMakeLists.txt; register `core.develop_idea` (program develop_idea_check in tests/core_standalone/develop_idea_check.cpp, PASS_REGULAR_EXPRESSION "develop_idea_check: OK", TIMEOUT 300) in tests/shell.cmake

## Phase 2: Foundational (Qt-free helper)

- [X] T002 Write tests/core_standalone/develop_idea_check.cpp: `hookBars` (locked tracks with notes, else the first track with notes; whole bars; `shell.develop.no_hook` for an empty song), `ensureAccompanimentTracks` (adds only missing Bass and Drums, Drums on channel 9; returns the added ids; a song with a bass track gets only Drums), `scopeDisplay`/`undoScopeText` exact lines of research R4, a two-track import with one track locked lists the locked track as protected and the other as not protected, `staleMessage` (nullopt when equal; message names both versions, "Nothing was changed" and "Make a new proposal on the current version")
- [X] T003 Implement include/midigenesis/shell/develop_idea.h and src/shell/develop_idea.cpp per contracts/develop-idea.md (Qt-free; uses edit::RegenScope, regenScopeText inputs and ResolvedStrategy::text())

## Phase 3: User Story 1 - Import, lock, add bass and drums, hook exact (P1)

**Goal**: the panel path up to accept and reject.
**Independent test**: `test_develop_idea_task_path` imports a synthetic 4-bar hook written by the test, locks it, adds bass and drums, accepts; every hook note equals the independent readSmf reading.

- [X] T004 [US1] Write tests/gui/test_develop_idea_task_path.cpp (offscreen, key events only, pointer count 0, outbound count 0, fresh settings, no provider): writes the hook fixture (16 notes, 4 bars, lead channel 0) with the existing SMF writer to a temp folder; import via the injected path provider; refusal cases not-MIDI and empty file leave the song unchanged; unsaved-changes Cancel leaves the song unchanged; lock hook; Add bass and drums before locking shows the "Not protected" line and the Lock hook control; after locking it shows the scope lines; Reject leaves revision token and canonical event hash unchanged; Accept adds bass and drums in the hook bars and keeps every hook note (start, duration, pitch, velocity, channel) equal to the independent reading
- [X] T005 [US1] Register test_develop_idea_task_path in tests/qt/CMakeLists.txt with RUN_SERIAL TRUE and TIMEOUT 300
- [X] T006 [US1] Add `actionImportMidi` ("Im&port MIDI..." (access key P; &M is taken by Export production &MIDI) in File), `Status importMidiFile(const QString&)` and `setImportPathProvider(std::function<QString()>)` to src/gui/mainwindow.h/.cpp: readFileBytes -> readSmf -> smfToComposition, title from the base name, Save/Discard/Cancel question when unsaved, `setComposition(c, "Import MIDI")`, status "Imported <file>: <n> tracks, <m> notes, <w> import warnings." (file name only); refusals import.not_midi, import.empty, import.cancelled
- [X] T007 [US1] Write src/gui/develop_idea_panel.h/.cpp (objectName developIdeaPanel; controls and objectNames of contracts/develop-idea.md; ProposalSet in memory; Add bass and drums = ensureAccompanimentTracks on a copy + edit::proposeRegeneration for the added tracks over hookBars with the base token `doc->revisionToken()`; refused while a job runs; scope label from scopeDisplay; Reject = ProposalSet::reject)
- [X] T008 [US1] Host the panel under the Compose page in src/gui/studio_shell.cpp (Compose workspace, both levels) and expose `StudioShell::developIdeaPanel()`

## Phase 4: User Story 2 - Undo exact with scope shown (P1)

**Independent test**: after accept, Undo restores canonical event hash and lock state of the pre-proposal song.

- [X] T009 [US2] Extend tests/gui/test_develop_idea_task_path.cpp: after accept the panel shows Undo with undoScopeText; Undo (panel button = window Undo command) restores the pre-proposal canonical event hash, track list and locks
- [X] T010 [US2] Implement Accept (base check via staleMessage, then `doc->setComposition(result, "Add bass and drums")`, `markAccepted`) and the Undo button (visible only while the accepted revision token is current; triggers the window's Undo action) in src/gui/develop_idea_panel.cpp

## Phase 5: User Story 3 - Stale refusal (P2)

**Independent test**: proposal, unrelated document edit, accept refused; song unchanged; message cause and action.

- [X] T011 [US3] Extend tests/gui/test_develop_idea_task_path.cpp: stale case (edit a non-hook note through the document after the proposal), Accept refused, revision token and canonical hash unchanged, status equals staleMessage text, `developRepropose` visible, no second commit attempted
- [X] T012 [US3] Implement out-of-date state and Make a new proposal (new proposal on the current version, new seed) in src/gui/develop_idea_panel.cpp; nothing resent, retried or merged

## Phase 6: User Story 4 - Task log (P3)

- [X] T013 [US4] Write the `midigenesis.develop_idea_task/1` log from tests/gui/test_develop_idea_task_path.cpp to `MG_DEVELOP_IDEA_REPORT` (fields of data-model.md; human task_time, scope_clarity, friction "not evaluated") and re-read it to assert every field
- [X] T014 [US4] Accessibility check in the same test: every panel control reachable with Tab, accessible name equals visible text, the track list named "Tracks of the idea" (FR-010)

## Phase 7: Polish & evidence

- [ ] T015 Build (token) and run targeted tests `^(core\.develop_idea|core\.shell_simple|test_develop_idea_task_path|test_first_song_task_path|test_simple_mode|test_accessible_naming|test_focus_traversal|test_keyboard_action_map)$` and `^(governance|docs)\.`; save as build/logs/r8-ct-1075.log; fix any registry/menu snapshot test that lists File menu actions (actionImportMidi added)

## Dependencies

T001 -> T002 -> T003 -> US1 (T004..T008) -> US2 (T009..T010) -> US3 (T011..T012) -> US4 (T013..T014) -> T015.

## Parallel opportunities

- T002 (core test) and T004 (GUI test draft) touch different files.
- T006 (window import) and T007 (panel) touch different files once T003 is done.

## Implementation strategy

MVP = US1 (import, lock, propose, accept/reject). Then undo, stale, log.

## Phase 8: Convergence

- [ ] T016 Make the Develop idea scope and status texts keyboard-reachable (Tab focus, selectable by keyboard) and check in tests/gui/test_develop_idea_task_path.cpp that every panel control of FR-010 (Import MIDI idea, track list, Lock hook, Add bass and drums, scope, Accept, Reject, Undo, Make a new proposal, status) is reached with Tab and named after its visible text per FR-010 (partial)
- [ ] T017 Drive the stale case's Accept and Make a new proposal with Tab and Space instead of direct calls in tests/gui/test_develop_idea_task_path.cpp per FR-009 (partial)
- [ ] T018 Assert the imported mark after File > Import MIDI (status words name the file, tracks, notes and import warnings; the undo step is "Import MIDI") in tests/gui/test_develop_idea_task_path.cpp per FR-001 (partial)
