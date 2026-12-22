# Tasks: Guided export on the command line (MG-1528)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/export-guided.md
**Tests**: requested by the spec (FR-006): `backlog.cap_0173.ac07_cli_guided_export_matches_studio`

## Phase 1: Foundational

- [X] T001 Add `struct AssistantQuestion { std::string key; std::string text; bool defaultYes; }`, `const std::vector<AssistantQuestion>& assistantQuestions()` and `bool setAssistantAnswer(AssistantChoice&, std::string_view key, bool yes)` to include/midigenesis/export/export_assistant.h and src/export/export_assistant.cpp; keys in order "songMidi, trackMidi, stemMetadata, audioPreviews, noProgramChanges, excludeMuted, sectionClips", texts equal to the dialog labels without '&', "programChanges = !noProgramChanges" (data-model.md)

## Phase 2: User Story 1 - Export by answering the questions in a terminal (P1)

**Independent test**: piping answers into the command writes the studio's files.

- [X] T002 [US1] Add the `export-guided` command to src/cli/main.cpp: option table entry ({"dir","name"} not taken: only `--dir`), usage block, dispatch, and `cmdExportGuided` per contracts/export-guided.md (question lines, 3 refusals exit 2, end of input = default, section clips without sections counts as no, `Name [<default>]:`, plan lines, `Replace <n> existing files? [y/N]`, `runAssistantExport` with the plan shown, `wrote` lines, exit codes 0/1/2)
- [X] T003 [US1] Document the command in docs/cli/README.md and map it in tests/cli/studio/audit/coverage-map.json (`"midigenesis export-guided": "studio:export"`)

## Phase 3: User Story 2 - A missing question is caught (P1)

- [X] T004 [US2] Write tests/gui/test_cli_guided_export.cpp: compare the dialog's check boxes (exportSongMidi..exportSectionClips; text without '&', default after `prepare()` with fresh settings, order) with `assistantQuestions()`; save a planted three-track song with one muted track as .mgproj; run the CLI (MG_CLI_EXE) with each answer set of SC-001 into folder A and the dialog with the same choices into folder B; compare relative file lists and bytes; check the transcript holds each question line once in order; planted contrast: the transcript with one question line removed fails with `missing question: <key>`
- [X] T005 [US2] Register the test in tests/qt/CMakeLists.txt (MG_CLI_EXE definition, dependency on midigenesis) and add `backlog.cap_0173.ac07_cli_guided_export_matches_studio` as a named test on mg_studio_tests (offscreen, TIMEOUT 300)

## Phase 4: Polish

- [X] T006 Regenerate catalogues (cmake/regen_generated.cmake) and the interface index; run `mg_repo_check test-honesty`; add the core-step row if the gate's core filter drops the test
- [X] T007 Build midigenesis and mg_studio_tests through the build token; run `^backlog\.cap_0173\.`, `^governance\.(interface_index|r6_test_honesty)$` and the CLI export tests; plant faults (CLI skips one question; CLI reads the no-program-changes answer the wrong way) and record that the test catches them

## Dependencies

T001 -> T002 -> T003; T001 -> T004 -> T005; T002 + T005 -> T006 -> T007. MVP: Phases 1-3.

## Implementation notes (2026-12-22)

- `^backlog\.cap_0173\.ac07_cli_guided_export_matches_studio$` passes; the other export tests (ac03..ac06,
  test_export_assistant, test_recovery_messages) still pass.
- Planted faults caught: the command skipping the "Leave out muted tracks" question (`missingQuestion` = excludeMuted);
  the command reading the no-program-changes answer backwards (Guided CLI.mid differs from the studio's).
- Regenerated: studio-action-audit.json/.md (export-guided -> studio:export) and interface-index.json. The command
  catalogue and CLI reference list studio commands only and did not change. No core-step row (studio test) and no
  honesty entry (no PASS_REGULAR_EXPRESSION) were needed.
