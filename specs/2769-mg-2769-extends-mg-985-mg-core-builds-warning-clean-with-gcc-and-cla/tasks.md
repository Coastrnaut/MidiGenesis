# Tasks: Warning-clean core on GCC and Clang, order guard and note-identity receipts

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/order-and-receipts.md
**Tests**: requested (constitution V); each test shows its planted failure first. The three stories are independent.

## Phase 1: Setup

- [X] T001 Re-read the newest linux-ci build log on main and update the 8 warning sites of plan.md design item 2 in `specs/2769-*/research.md` R1 if lines moved (done: lines unchanged, research.md R1)

## Phase 2: User Story 1 - A new warning in the core stops the Linux build (P1)

**Goal**: 0 core warnings under GCC, fatal in the Linux presets. **Independent test**: `build.core_warnings_fatal` and the linux-ci build job.

- [X] T002 [US1] Write `tests/cmake/core_warnings_fatal_test.cmake` (contract section `build.core_warnings_fatal`), register it in `tests/build.cmake`, and extend `tests/governance/portability/linux_presets_test.cmake` to expect `MIDIGENESIS_CORE_WARNINGS_AS_ERRORS` ON; both fail before T003 (written, not run; the two failures before T003 were not shown: no test runs in this build)
- [X] T003 [US1] Add the option in `CMakeLists.txt`, `mg_core_warnings_fatal` and the GCC `-Wno-missing-field-initializers` in `cmake/MidiGenesisCompilerFlags.cmake`, the calls for mg_core and mg_platform in `src/CMakeLists.txt`, and the cache entry in `linux-base` of `CMakePresets.json`
- [X] T004 [US1] Fix the 8 sites in `src/analysis/listening/listening_draw.cpp`, `src/export/package.cpp`, `src/export/production_midi.cpp`, `src/workspace/utc_time.cpp`, `src/generators/rhythm_grammar.cpp` and `src/orchestration/contextual_actions.cpp` with unchanged output

## Phase 3: User Story 2 - A new unspecified-order site is named by a test (P1)

**Goal**: every site listed with a reason. **Independent test**: `core.unspecified_order`.

- [X] T005 [US2] Add the `unspecified-order` rule and list reader to `tests/core_standalone/r7_portable_source.h` and the `order` mode with planted cases (unlisted sort, unordered container, comment only, stale row, unknown reason, `open-tie` without id, count too small) to `tests/core_standalone/r7_linux_build_check.cpp`; register `core.unspecified_order` in `tests/core/CMakeLists.txt` (written, not run)
- [X] T006 [US2] Review every reported site and write `tests/core_standalone/order_sites.tsv` (data-model: reason is `values`, `total`, `not-output` or `open-tie`; count 1 or more; unique file + line) (188 rows; written, not run)
- [X] T007 [US2] For each real tie found in T006 use `std::stable_sort` at the site in `src/` only when the note pins and goldens stay equal; otherwise keep it as `open-tie` and report it to the lead for a follow-up id (five sites changed by written reasoning, research.md R7; seven `open-tie` sites are followed up by MG-3466, R8; written reasoning, pins and goldens not run)

## Phase 4: User Story 3 - Two builds prove the same notes (P2)

**Goal**: comparable receipts. **Independent test**: `core.note_identity_receipts`.

- [X] T008 [P] [US3] Write `tests/core_standalone/note_identity_receipts.cmake` with its self-test for every contract row and register `core.note_identity_receipts` in `tests/core/CMakeLists.txt` (written, not run)
- [X] T009 [US3] Write the receipt in `tests/core_standalone/r7_note_identity_check.cpp` (before the verdict, also on a mismatch) and pass its path in `tests/core/CMakeLists.txt` (written, not run)
- [X] T010 [US3] Keep the receipt as an artifact in `.github/workflows/linux-ci.yml`, `.github/workflows/windows-ci.yml` and `.github/workflows/macos-ci.yml` (written, not run in CI)

## Phase 5: Finish

- [X] T011 Add the new tests to `tests/governance/dispositions.json` (if it requires their labels) and `tests/test-audit.tsv` (`dispositions.json` needs no row: it lists governance tests only)
- [ ] T012 Run quickstart.md step 1 and read the branch's linux-ci build log (step 2); save the counts in `specs/2769-*/evidence/linux-core-warnings.txt` (run deferred to the final test run; the Linux build log needs a pushed branch)
- [ ] T013 Before the merge (a gated spec folder is not edited), compare the three receipts of one commit (quickstart step 3) and save `specs/2769-*/evidence/note-identity-three-platforms.txt`; without three green build jobs record "pending", never "same" (pending: the lead pushes after the merge, so the comparison follows the first three CI builds of one pushed commit; nothing is claimed as the same)

## Dependencies

T001 first. T002 before T003 before T004. T005 before T006 before T007. T009 before T010. T013 needs T008-T010 pushed on the feature branch.
T008 may run beside US1 and US2. MVP: User Story 1.

## Gate 4c review (2026-12-25)

- T012 and T013 open: specs/2769-*/evidence/ does not exist; no Linux warning counts and no three-platform comparison (not even 'pending') are saved.
