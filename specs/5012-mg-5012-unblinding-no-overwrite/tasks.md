# Tasks: A second unblinding never replaces a listening result (MG-5012)

**Input**: specs/5012-mg-5012-unblinding-no-overwrite/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (lead brief: test and plant, made-up sheets only).

## Phase 1: Setup

- [ ] T001 Read the unblind block of tests/cli/studio/listen/listen_cli.cmake (PART=unblind) and cmdUnblind in src/cli/studio/studio_listen_sheet.cpp; note the made-up packet and sheet helpers to reuse.

## Phase 2: Foundational

- [ ] T002 In src/cli/studio/studio_listen_sheet.cpp cmdUnblind: read `save_as`; refuse `listen.usage` (exit 2) before anything is read unless it is absent or "1 to 40 characters of letters, digits, - and _, and not results or counts"; derive `results[-NAME].csv` and `counts[-NAME].json`.
- [ ] T003 In src/cli/studio/studio_core.cpp: pass `--save-as` as `save_as` for listen commands; in src/cli/studio/studio_listen.cpp unblindCatalog: add `save_as` (pattern `^[A-Za-z0-9_-]{1,40}$`) and output fields `written`, `results_file`, `counts_file`.

## Phase 3: User Story 1 - a different result is refused (P1)

**Independent test**: listen.cli_unblind, sheet 2 after sheet 1, and the half-pair folders.

- [ ] T004 [US1] In src/cli/studio/studio_listen_sheet.cpp replace the two writes at the end with keepResultPair(): read each existing target; if either differs refuse `listen.result_exists` (exit 7) naming the first differing file (results first) with the contract sentence; nothing written.
- [ ] T005 [US1] Test in tests/cli/studio/listen/listen_cli.cmake (PART=unblind): after the existing unblind, a made-up sheet 2 with a different rating is refused naming results.csv with "nothing was written" and "--save-as" in the message, both files byte-equal to before; a copy folder holding only counts.json is refused naming counts.json and has no results.csv; a folder with results.csv equal to sheet 2's and a different counts.json is refused naming counts.json.

## Phase 4: User Story 2 - the same result again (P1)

- [ ] T006 [US2] keepResultPair(): both equal → success, `written: false`, no write; one equal and one absent → write the absent one; after a write failure of the second remove the first written in this run and refuse `listen.io` naming both (research R3).
- [ ] T007 [US2] Test: the same sheet 1 again succeeds with the same counts_sha256/results_sha256, `"written": false`, `results_file` results.csv, `counts_file` counts.json, and both files byte-equal.

## Phase 5: User Story 3 - a new name only when asked (P2)

- [ ] T008 [US3] Test: sheet 2 with `--save-as second` writes results-second.csv and counts-second.json (sheet 2's counts) and leaves the plain files byte-equal, with `"written": true` and `results_file` results-second.csv in the output; sheet 1 with `--save-as second` is refused naming results-second.csv; `--save-as ../x`, `--save-as "a b"` and `--save-as results` are refused with listen.usage.

## Phase 6: Polish

- [ ] T009 Plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5012/ with README.txt: overwrite (the old truncating writes), counts-not-compared, no-noop (always rewrite and report written true), save-as-unchecked (any NAME accepted); each names the test that goes red.
- [ ] T010 Shared build of midigenesis_ws and midigenesis_studio_core; run `^listen\.cli_(unblind|inputs)$` and the CLI suites touched; agent-ninja-product after the join (tests/ changed).
- [ ] T011 Generated lists (command catalog, docs/cli/README.md) renewed by the build in a separate last commit; .specify/feature.json back to the base.

## Implementation status (speckit-implement, 2026-12-26; no box ticked: lead's brief "no ticks")

- Written, not compiled or run: T002-T004 and T006 in 94bbd3865c; T005, T007 and T008 in e4e83a3dc9 (listen.cli_unblind).
- T009: four plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5012/ with README.txt; `git apply --check` passed.
- T001 was the reading step (done, nothing to show). T010 and T011 wait for a shared build. Checklists left for the judge.
- The earlier named limitation (no test for a failing second write) is closed by T013.

## Phase 7: Merge with MG-4917 and the judge's finding (2026-12-26)

- [ ] T012 Merge check/g7-e3 (MG-4917) into the branch; in src/cli/studio/studio_listen_sheet.cpp keep MG-4917's own-input check and set of files, use the one code `studio.output.exists` for a different result, refuse `--overwrite` with `listen.usage` pointing to `--save-as`, refuse a folder in the way and an unanswered existence check, and put the pair in place with `writeFilesTogether` (remove keepResultPair).
- [ ] T013 Test-only switch `setUnblindWriteFaultForTest` (src/cli/studio/studio_core.h) and test tests/cli/studio/listen/unblind_write_check.cpp registered as `listen.unblind_write_together` in tests/core/CMakeLists.txt: the second file fails, the first fails, an earlier pair stays, a folder in the way.
- [ ] T014 tests/cli/studio/listen/listen_cli.cmake: the codes changed to studio.output.exists; MG-4917's `--overwrite` case now expects the refusal (exit 2, listen.usage, the edited results stay) and its own-input case runs without `--overwrite`.
- [ ] T015 Plants renewed for the merged code (six, README.txt) in C:/GIT/MidiGenesis-tmp/spec-handover/mg-5012/; docs/cli/README.md --overwrite passage and command summary name the exception.

## Dependencies

T002-T003 before T004; T004 before T006; tests T005, T007, T008 in the same file run in order; T009 after the code; T010-T011 need a shared build.

## Parallel

T003 can be written beside T002 (different files).

## Strategy

MVP: US1 (T002, T004, T005). Then US2, US3.
