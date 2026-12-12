# Tasks: Recovery messages for invalid brief and export failure (MG-1077)

**Input**: `specs/1077-mg-1077-recovery-messages-invalid-brief-export/` (spec.md, plan.md, research.md, data-model.md, contracts/recovery-catalogue.md, quickstart.md)

**Tests**: requested (Constitution V; R8F23-AC05 evidence is a fault test); written before the code they check.

**Gate for implementation**: after MG-1076 is implemented and converged in this branch (shared Compose page and window files).

## Phase 1: Setup

- [x] T001 Add src/shell/recovery.cpp to the mg_core source list in src/CMakeLists.txt; register `core.shell_recovery` (program shell_recovery_check, tests/core_standalone/shell_recovery_check.cpp, PASS_REGULAR_EXPRESSION "shell_recovery_check: OK", TIMEOUT 300) in tests/shell.cmake; register test_recovery_messages (tests/gui glob) with RUN_SERIAL TRUE and TIMEOUT 300 in tests/qt/CMakeLists.txt

## Phase 2: Foundational (catalogue)

- [x] T002 Write tests/core_standalone/shell_recovery_check.cpp: every `knownRecoveryCodes()` entry (the FR-001 list: 7 shell.simple, 5 production, 7 bundle including bundle.injected with the bundle.io sentences, 5 wizard codes) has a cause and an action, each one sentence ending in ".", at most 160 characters, no '/' or '\', no code-like token (letters.letters); brief codes focus brief_field, export codes focus command; unknown "production.zzz" and "shell.simple.zzz" give generic=true with the contract's generic sentences; facts value/range/name are inserted and a name containing a path separator is reduced to its last component
- [x] T003 Implement include/midigenesis/shell/recovery.h and src/shell/recovery.cpp per contracts/recovery-catalogue.md (Qt-free)

## Phase 3: User Story 1 - Invalid brief (P1)

**Independent test**: each brief code on the Compose page and in the wizard shows the catalogue text, keeps the typed brief, focuses the brief field, and leaves the song unchanged.

- [x] T004 [US1] Write the brief part of tests/gui/test_recovery_messages.cpp (offscreen, Studio 2.0 shell): for each shell.simple code reachable from the page (empty, too long, tempo/length/key/style via settings, plan) and each wizard code (empty brief, title, limit), assert the visible status equals `recoveryText(recoveryMessage(code, facts))`, the tooltip/accessible description contains the code, the typed text and settings are unchanged, focus is on the brief field, and the song canonical hash and revision token are unchanged
- [x] T005 [US1] Route create refusals through the catalogue in src/gui/simple_compose_page.cpp (status line text, tooltip and accessible description with detail, focus the description) and wizard refusals in src/gui/quick_start_wizard.cpp (statusText(), focus the field named by the code)

## Phase 4: User Story 2 - Export failure (P1)

**Independent test**: four fault kinds through four routes; song unchanged, listing unchanged, staging absent, attempts = 1.

- [x] T006 [US2] Write the export part of tests/gui/test_recovery_messages.cpp: routes compose_export, file_production, file_bundle, assistant x faults missing_folder (nonexistent parent), existing_destination (pre-created folder of the song's name; bundle route answers Cancel on the MG-1041 question), write_failure (injected failAfterFile = the song MIDI file name), read_only_folder (POSIX chmod 0555 restored after; Windows recorded not_run with reason); each case asserts catalogue text, song hash and revision unchanged, destination listing (names and sizes) unchanged, no staging folder left, `exportAttempts()` +1 and still +1 after 2 s of event processing
- [x] T007 [US2] Add `ProductionOptions::failAfterFile` (empty = off; on match clean staging and return production.io) to include/midigenesis/export/production_midi.h and src/export/production_midi.cpp, passed through by the assistant export options; outputs byte-identical when empty (existing export golden tests)
- [x] T008 [US2] Add `int exportAttempts() const` and a test setter for the next export's injected failing file to src/gui/mainwindow.h/.cpp; count once at each route entry (exportBundleTo, exportProductionMidiTo, assistant run, Compose Export MIDI); route File export action failures through the catalogue in the status bar (detail in tooltip and log)
- [x] T009 [US2] Route export assistant plan and run failures through the catalogue in src/gui/export_assistant_dialog.cpp (replacing "Export failed: <message>"; audio-preview failure keeps MIDI reported written with its own message), and Compose Export MIDI failures in src/gui/simple_compose_page.cpp

## Phase 5: User Story 3 - One catalogue (P2)

- [x] T010 [US3] Add to tests/gui/test_recovery_messages.cpp an assertion that the same code shows the same visible text on every route that can raise it (production.no_parent through compose_export, file_production and assistant)

## Phase 6: Report and evidence

- [x] T011 Write `midigenesis.recovery_report/1` from tests/gui/test_recovery_messages.cpp to `MG_RECOVERY_REPORT` (fault cases per data-model.md, brief cases, `human_comprehension: "not evaluated"`) and re-read it to assert every field
- [x] T012 Build (token) and run targeted tests `^(core\.shell_recovery|core\.shell_simple|test_recovery_messages|test_simple_mode|test_quick_start_wizard|test_first_song_task_path|test_develop_idea_task_path|test_access_task_paths)$`, the export suites (`export` area tests touched by T007) and `^(governance|docs)\.`; save as build/logs/r8-ct-1077.log

## Dependencies

T001 -> T002 -> T003 -> US1 (T004..T005) -> US2 (T006..T009) -> US3 (T010) -> T011 -> T012.

## Parallel opportunities

- T002 (catalogue check) and T004/T006 (window test drafts) touch different files.
- T007 (export core hook) and T005 (brief routing) touch different files.

## Implementation strategy

MVP = catalogue + brief routes (US1); then export routes with fault injection (US2); then consistency and report.

## Phase 7: Convergence

- [x] T013 In src/gui/quick_start_wizard.cpp route through the recovery catalogue only the listed wizard codes and the internal ones (json, schema, stored, save, state, unknown, verify, which get the generic sentences); field issues such as composer.brief.prompt or composer.brief.field keep their own person-facing message, with the code in the tooltip per FR-001/FR-002 (contradicts)

## Follow-up from the converge audit (2026-12-12)

- [X] T014 Show that a refused redirect names the refused action and leaves the song unchanged: `refusedRedirectNamesTheActionAndKeepsTheSong` in `tests/qt/test_cloud_regression.cpp`, a role task on a real song, redirected on the first request or after a read tool (acceptance CX008-0242) - written, not run: run deferred to the final test run
