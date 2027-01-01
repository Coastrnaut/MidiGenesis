# Tasks: Kept Claude Code answers are listed after a restart

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/kept-replies.md](contracts/kept-replies.md)

A box is ticked only from a build or test log. Patches with the planted faults: `C:/GIT/MidiGenesis-tmp/w-4903/planted/`.

## Phase 1: Setup

- [ ] T001 Merge MG-4610 first; this branch stands on feat/mg-4610-cli-intent at d8fcbb18d9

## Phase 2: Foundational

- [ ] T002 Write include/midigenesis/ai/cli_kept_replies.h and src/ai/provider/cli_kept_replies.cpp after contracts/kept-replies.md (FR-002, FR-003, FR-005 to FR-008)

## Phase 3: User Story 1 - Find an answer again after a restart (P1)

**Goal**: the answer of an earlier studio is found, read and copied. **Independent test**: send, end, start, open the list, copy.

- [ ] T003 [US1] The window in src/gui/cli_kept_replies_dialog.h and src/gui/cli_kept_replies_dialog.cpp (US1-1 to US1-4, FR-003, FR-004, FR-009)
- [ ] T004 [US1] Tools > Claude Code replies... in src/gui/mainwindow.cpp (FR-001)
- [ ] T005 [US1] The command and the window in resources/ux/ia-catalogue.json, resources/MANIFEST.json, src/shell/levels.cpp, src/shell/palette.cpp, tests/cli/studio/parity/parity-map.json and tests/cli/studio/audit/coverage-map.json (FR-001)
- [ ] T006 [US1] User path tests/gui/test_cli_kept_replies.cpp with the stand-in program and a studio that starts again; other song, no song, empty list, files unchanged, exact copy (US1-1 to US1-5, SC-001, SC-003, SC-004)

## Phase 4: User Story 2 - The list says what each entry is (P1)

**Goal**: no part looks like a whole answer. **Independent test**: one file of each kind.

- [ ] T007 [US2] Core check tests/core_standalone/cli_kept_replies_check.cpp, registered in tests/core/CMakeLists.txt: kinds, raw output, two files of one call, same number twice, no record, order (US2-1 to US2-5, SC-002)

## Phase 5: User Story 3 - Trouble is named (P2)

**Goal**: an unreadable thing is never an empty list. **Independent test**: a broken record; a file that disappears.

- [ ] T008 [US3] Broken record line, folder that can't be read, record that points elsewhere in tests/core_standalone/cli_kept_replies_check.cpp (US3-1, US3-2, FR-007)
- [ ] T009 [US3] File gone while the list is open in tests/gui/test_cli_kept_replies.cpp (US3-3, FR-008)

## Phase 6: Polish

- [ ] T010 [P] One sentence in docs/guides/privacy-security.md (FR-010)
- [ ] T011 One patch per planted fault of the spec's table; each turns its named test red
- [ ] T012 Build, run the tests of quickstart.md, renew the generated lists in a last commit

## Dependencies

T002 → T003 → T004 → T006; T005 needs T004; T007 and T008 need T002; T009 needs T003. T007 and T010 can run beside the others.
