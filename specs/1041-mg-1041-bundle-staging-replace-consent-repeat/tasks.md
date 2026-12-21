# Tasks: Bundle staging, replace consent and repeat-export byte identity (MG-1041)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/bundle-safety.md
**Tests**: required (test-first). **Order**: implement after MG-1025 (I/O helpers) and MG-1040 are on the branch;
S17 first writer of `src/export/package.cpp`; the lead releases implement.

## Phase 1: Setup

- [X] T001 Create `tests/export/bundle_safety/` with `CMakeLists.txt` (`mg_test_program(mg_core_tests bundle_safety_check bundle_safety_check.cpp)`, CTest `export.bundle_safety` TIMEOUT 300, exit code) and one include line in `tests/CMakeLists.txt`

## Phase 2: Foundational (expectations before code)

- [X] T002 Hand-type `tests/export/bundle_safety/expected.txt`: one line per case with the expected code and folder outcome: collision without replace (`bundle.exists`, old hashes unchanged), with replace (new bundle, no helper folders), user `song.partial`/`song.previous` untouched, failure after swap (`bundle.swap`, old restored), target is a file (`bundle.exists`), `CON`→`_CON`, `aux.txt`→`_aux.txt`, `Café Ünïcode` kept, `a:b*c?`→`a_b_c`, `AC/DC`→`AC_DC`, `..\..\escape`/`../escape`/`..`→`bundle.unsafe_name`, missing parent→`bundle.no_parent`, read-only parent→`bundle.io`, repeat identity (all .mid/.json/.musicxml equal), planted MIDI byte change detected
- [X] T003 Commit inputs (WIP) before code

## Phase 3: User Story 1 - consent and safe swap (P1)

- [X] T004 [US1] Add `bool replace = false;` (and the `failAfterSwap` test hook) to `BundleOptions` and document the codes of FR-008 in `include/midigenesis/export/package.h`
- [X] T005 [US1] Replace the fixed `.partial`/`.previous` handling with unique-token folders, refuse an existing target without replace, swap and restore per FR-003, clean only this call's staging, in `src/export/package.cpp`
- [X] T006 [US1] Add `--replace` to the CLI `export` command (option table and `exportOne`) in `src/cli/main.cpp`
- [X] T007 [US1] Ask before replacing in `MainWindow::exportBundleTo` (prompt text and buttons per Clarifications; Cancel writes nothing and shows a status message) in `src/gui/mainwindow.cpp`
- [X] T008 [US1] Set `replace = true` in test programs that intentionally re-export into one folder (check tests/cli/studio/parity/parity_check.cpp, studio_album_export_check.cpp, r6_export_drop_report_check.cpp, gate_reasons_check.cpp) and confirm the library batch and album export write fresh folders (src/qt/library.cpp, src/cli/studio_album_export.cpp)
- [X] T009 [US1] Implement the collision, user-folder, swap-failure and file-target cases in `tests/export/bundle_safety/bundle_safety_check.cpp`

## Phase 4: User Story 2 - names (P1)

- [X] T010 [US2] Refuse names with a `..` segment (`bundle.unsafe_name`) before any write and re-check the final path is a direct child of the parent, in `src/export/package.cpp`
- [X] T011 [US2] Implement the name cases, missing parent and read-only parent in `tests/export/bundle_safety/bundle_safety_check.cpp`

## Phase 5: User Story 3 - repeat identity (P2)

- [X] T012 [US3] Add the `identity` block (byte_identical, build_dependent, audio; Clarifications answer 5) to `manifest.json` in `src/export/package.cpp`; check readers of manifest.json (research R6)
- [X] T013 [US3] Implement the repeat-export case (two folders, hash every file, wav reported separately) and the planted byte change in `tests/export/bundle_safety/bundle_safety_check.cpp`

## Phase 6: Polish

- [X] T014 Build through the build token (agent-ninja-release, -j 8, below normal)
- [X] T015 Run through the test token: `export.bundle_safety`, `cli\.export.*`, bundle/album/parity/drop-report/gate-reasons core tests, Studio export tests, `^(governance|docs)\.`
- [X] T016 Record results and the behavior-change note in `specs/1041-mg-1041-bundle-staging-replace-consent-repeat/quickstart.md`; commit

## Dependencies

T001 → T002 → T003 → US1 (T004 → T005 → T006, T007, T008 → T009) → US2 → US3 → T014..T016.

## Implementation strategy

MVP: US1 (no replace without consent). Then US2 (names), US3 (identity).

## Phase 7: Convergence

- [X] T017 Return bundle.io for a failed file or manifest write in exportBundle (cause kept in the message, this call's staging removed, old bundle unchanged) and add a write-failure outcome line to tests/export/bundle_safety per FR-008 (partial)
- [X] T018 Add the process id to the helper-folder token in src/export/package.cpp per Clarifications answer 3 (partial)
- [X] T019 Record in quickstart.md the decisions that studio export --format package --overwrite passes replace and that cli.batch starts from a clean folder (cli.batch_clean) per Clarifications answer 2 (unrequested)

## Phase 8: Amendment 001 - interrupted replace and one revision (US1)

Expectations first (T020), then code. The tests of T020, T027, T028 and T029 are written, not run.

- [X] T020 [US1] Hand-type the amendment's outcome lines in `tests/export/bundle_safety/expected.txt`: a real stop at each of the three points, put back without and with a replace choice, several, incomplete, edited and foreign folders, a stopped first export, two exporters, one revision with a planted mix
- [X] T021 [US1] Declare `BundleResult::notes`, `BundleOptions::swapWaitMs` and `onSwapStep`, `BundleRecovery` and `recoverInterruptedBundle`, with the codes `bundle.interrupted` and `bundle.busy`, in `include/midigenesis/export/package.h`
- [X] T022 [US1] Implement the token form, search, completeness, lock and put-back (FR-009, FR-010, FR-011) in `src/export/bundle_recovery.cpp` and `src/export/bundle_recovery.h`
- [X] T023 [US1] Use them in `exportBundle`: look first, hold the lock over both moves and the removal of the old bundle, look again under the lock, accept a put-back by an exporter outside the lock, in `src/export/package.cpp`
- [X] T024 [US1] Show the notes: `bundle_note:` lines in `src/cli/main.cpp`, optional `notes` in `src/cli/studio/studio_album_export.cpp`
- [X] T025 [US1] Look for an interrupted replace before asking, and say so in the question and the status bar (FR-013), in `src/gui/mainwindow.cpp`
- [X] T026 [US1] Add sentences for `bundle.interrupted` and `bundle.busy` to `src/shell/recovery.cpp` and raise the exact counts in `tests/core_standalone/shell_recovery_check.cpp`
- [X] T027 [US1] Write the stop, put-back, ambiguous, foreign-folder and two-exporter cases with a child process in `tests/export/bundle_safety/bundle_interrupted_cases.cpp`
- [X] T028 [US1] Write the one-revision case (FR-012) with its planted mix in `tests/export/bundle_safety/bundle_interrupted_cases.cpp`; cite `collision_no_replace` and `target_file` for "existing file not replaced"
- [X] T029 [US3] Compare the sorted path lists as well as the hashes in the repeat case of `tests/export/bundle_safety/bundle_safety_check.cpp`
- [X] T030 Turn `amendments/001.md` from a draft into the applied text, history kept, with the MG-648 citation
- [X] T031 Compile the touched targets through the build token (agent-ninja-release): `mg_export`, `mg_core_shell`, `mg_studio_cli`, `mg_gui`, `midigenesis`, `bundle_safety_check`, `shell_recovery_check`
- [X] T032 Run through the test token the tests listed in `quickstart.md`, amendment section, and record the results there (run deferred to the final test run)

Dependencies: T020, T021 -> T022 -> T023 -> T024..T029 -> T031 -> T032. T026 and T030 are independent.

## Phase 9: Convergence

- [X] T033 State in `spec.md` that a parent folder written with a trailing separator is the same folder; the code accepts it and `name_parent_slash` covers it, per FR-005 (unrequested)

## Phase 10: Second reader's findings on amendment 001 (2026-12-12)

- [x] T034 [US1] Say "was put back and then replaced" after a replace, and name what is left when the replaced bundle cannot be fully removed (FR-009, FR-014), in `src/export/package.cpp` and `src/export/bundle_recovery.cpp`
- [x] T035 [US1] Keep the put-back sentence in every error of the export, in `src/export/package.cpp`
- [x] T036 [US1] Give `bundle.interrupted` both ways out and the folder names, and `bundle.cancelled` the renamed-back wording (FR-013), in `src/shell/recovery.cpp` and `src/gui/mainwindow.cpp`
- [x] T037 [US1] Limit the Studio's wait to 2 s, in `src/gui/mainwindow.cpp`
- [x] T038 [US1] Write the cases (written, not run): `export.bundle_safety`, `core.shell_recovery`, `test_recovery_messages`

## Phase 11: Amendment 002 - only a bundle may be replaced (US1)

- [x] T039 [US1] Hand-type the `replace_*` outcome lines and write their cases in `tests/export/bundle_safety/` (written, not run)
- [x] T040 [US1] Add `existingBundle` in `include/midigenesis/export/package.h` and `src/export/bundle_recovery.cpp`, and refuse anything else at both checks in `src/export/package.cpp` (FR-015)
- [x] T041 [US1] Use it for the hint in `src/cli/main.cpp` and the question in `src/gui/mainwindow.cpp`, with the wording in `src/shell/recovery.cpp`
- [x] T042 [US1] Plant a real bundle manifest in the Cancel case of `tests/gui/test_recovery_messages.cpp` and add the case of a folder that is not a bundle (written, not run)
- [x] T043 Compile the touched targets after merging the integration branch (2026-12-12 18:21 EST, revision 680735048: exit 0, no warnings; mg_core_tests, the Studio and midigenesis_ws not linked)
- [x] T044 [US1] Check the moved folder again before it is deleted (FR-016), in `src/export/package.cpp`, with its case in `tests/export/bundle_safety/` (written, not run)
- [x] T045 [US1] Refuse in the dry run of `studio export --format package` (FR-017), in `src/cli/studio/studio_album_export.cpp`, with its case in `tests/cli/studio/album_export/` (written, not run)
- [x] T046 [US1] Say in the Studio's question that own files go too, in `src/gui/mainwindow.cpp`
