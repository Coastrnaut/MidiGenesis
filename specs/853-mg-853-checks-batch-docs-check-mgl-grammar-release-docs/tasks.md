# Tasks: Checks batch: docs check, MGL grammar, release docs and online-offer docs (MG-853, R6-277)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md in this folder
**Tests**: required (preamble S5): each planted case is written with its check and seen failing on a broken check.

## Phase 1: Setup

- [X] T001 Record the before list `ctest --preset windows-msvc-release -N` names in .autonomy/evidence/MG-853/ctest-names-before.txt (configure first with `cmake --preset windows-msvc`)
- [X] T002 Record baseline Python verdicts of the four scripts and the harness on the current tree in out/mg853/ (scratch, not committed)

## Phase 2: Foundational (job protocol)

- [X] T003 Write the job protocol header tools/repo_check/checks/r6_277_jobs.h (Job queue keyed by id `[A-Za-z0-9_.-]+`, results from `<work>/results/<id>.rc|.out|.err`, jobs file `<work>/round-<N>/jobs.json`, exit 3 = jobs pending, Python helpers: shlex split, Windows path order, ASCII strip)
- [X] T004 Write the driver tests/repo_check/drivers/r6-277-jobs.cmake (empties MG_RC_WORK, rounds 0..99, execute_process per job with WORKING_DIRECTORY, INPUT_FILE, OUTPUT_FILE, ERROR_FILE, TIMEOUT, `;` escaped as `\;`; exit 0 passes, any other exit than 3 fails)
- [X] T005 Write tests/repo_check/batches/r6-277.cmake with a batch-local function registering job-driver tests and appending to MG_REPO_CHECK_REGISTRATIONS

## Phase 3: User Story 1 + 2 - checks in C++ with unchanged verdicts and planted cases (P1)

Independent test: `ctest --preset windows-msvc-release -R "^(docs\.check|docs\.check_negative|docs\.mgl_grammar_complete|docs\.mgl_grammar_complete_negative|governance\.release_docs|governance\.release_docs_negative|docs\.online_offer_policy)$"`.

- [X] T006 [P] [US1] Port online-offer-docs to tools/repo_check/checks/online_offer_docs.cpp (same files, statements, regex and lines); parity cases: current tree, missing statement per file, outdated claim
- [X] T007 [P] [US2] Write the release-docs planted self-test (21 cases) first in tools/repo_check/checks/release_docs.cpp and see it fail against a stub check
- [X] T008 [US1] Port release-docs rules QT, OD, OWN, CLM, RDM, PRV in tools/repo_check/checks/release_docs.cpp (MG-865 cmake/owner/ version)
- [X] T009 [P] [US2] Write the mgl-grammar-doc planted cases (G1, G2 invented, G2 missing row, G3) first in tools/repo_check/checks/mgl_grammar_doc.cpp
- [X] T010 [US1] Port mgl-grammar-doc G1/G2 and G3 through jobs in tools/repo_check/checks/mgl_grammar_doc.cpp
- [X] T011 [P] [US2] Write the docs-check self-test (clean tree, 11 plants, missing tool; folds tests/scripts/test_docs_check.py) in tools/repo_check/checks/docs_check.cpp
- [X] T012 [US1] Port docs-check sections examples, counts, generated, models, links, samples and --write-samples in tools/repo_check/checks/docs_check.cpp
- [X] T013 [US1] Write the eight final registrations in tests/repo_check/batches/r6-277.cmake (same pass expressions, timeouts and docs.check environment) but keep them inactive until T016; parity runs call the driver and program directly (no temporary test names, so `ctest -N` never changes)
- [X] T014 [US2] Break each check on purpose once (skip a rule) and record that its negative test fails (red log .autonomy/evidence/MG-853/red-planted.log), then restore

## Phase 4: User Story 3 - parity before deletion (P1)

Independent test: `ctest --preset windows-msvc-release -R "^governance\.r6_repo_check_batch_parity$"`; `git ls-files` lists none of the five files.

- [X] T015 [US3] Write .autonomy/evidence/MG-853/parity_run.py (evidence tool) running old and new side by side on the current tree and every planted case under out/mg853/parity; include a `--write-samples` case on a copy (committed samples and manifest byte-identical, SC-003); write .autonomy/evidence/MG-853/parity.md and tests/repo_check/parity/r6-277.json
- [X] T016 [US3] In one commit: switch the eight registrations to their final names (remove the old blocks from tests/governance/CMakeLists.txt and tests/round4_online.cmake, pointer comments), delete scripts/docs_check.py, scripts/check_mgl_grammar_doc.py, scripts/release_docs_check.py, scripts/online_offer_docs_check.py and tests/scripts/test_docs_check.py
- [X] T017 [US3] Update README.md, docs/guides/tutorial.md, docs/mgl/grammar.md, docs/samples/README.md and .specify/memory/constitution.md to name the CTest and subcommand instead of the deleted scripts
- [X] T018 [US3] Record after list and diff: .autonomy/evidence/MG-853/ctest-names-after.txt and ctest-names.diff (empty)

## Phase 5: Polish

- [X] T019 Portability scan of the new files (no windows.h, Win32, COM, cmd, powershell): .autonomy/evidence/MG-853/portability.log
- [X] T020 Test-count check (`-N` with the section regex: 8 = 7 named + docs.check_negative), run the named tests: .autonomy/evidence/MG-853/named-tests.log
- [X] T021 Merge main (commit at once), Release build, full Release ctest (`-j 8`, below normal); rerun load timeouts alone: .autonomy/evidence/MG-853/full-release-ctest.log; core-release skipped (B6, gate covers)
- [X] T022 Evidence summary .autonomy/evidence/MG-853/summary.md (commands, exit codes, log sha256, revision; no home paths)
- [X] T023 Checklist count 0 for every file in checklists/, final P9 report

## Dependencies

Phase 1 -> Phase 2 -> Phase 3 (T006, T007/T008, T009/T010, T011/T012 parallel by file) -> T013 -> T014 -> Phase 4 -> Phase 5.

## Implementation strategy

Smallest first (online-offer, release-docs: no jobs), then the job protocol consumers (grammar, docs check). Parity
before deletion; deletion and switch in one commit.
