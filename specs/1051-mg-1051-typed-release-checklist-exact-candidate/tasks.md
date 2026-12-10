# Tasks: Typed release checklist and exact-candidate binding (MG-1051)

**Input**: specs/1051-mg-1051-typed-release-checklist-exact-candidate/ (plan, spec, research, data-model,
contracts/release-checklist.md, quickstart)

**Tests**: test-first; builds and ctest only through the token wrappers (below-normal, -j 8, --timeout 900).

## Phase 1: Setup

- [X] T001 Register `governance.r8_release_checklist_selftest` (`release-checklist --self-test`, PASS `release-checklist self-test: OK`), `governance.r8_release_checklist_data` (`release-checklist --validate`, PASS `release-checklist: valid areas=15`) and `governance.r8_release_candidate` (cmake -P tests/governance/r8/release_candidate.cmake with REPO_CHECK, SOURCE, WORK, GIT; PASS `release_candidate_fixture: OK`, SKIP `SKIPPED:`, TIMEOUT 600, LABELS governance) in tests/repo_check/batches/r8-g11.cmake
- [X] T002 Fixture skeleton tests/governance/r8/release_candidate.cmake failing while cmake/release_candidate.cmake is missing; configure and run the three tests through the tokens and record that they fail (test-first)

## Phase 2: Foundational

- [X] T003 Write tools/release/checklist.json (schema `midigenesis.release_checklist`, version 1, `kinds` with recorders, exactly the 15 §8 areas — authority, offline_first_song, scoped_safety, arrangement, inspector_presets, midi_daw, musician_tasks, starter_midi, native_kit, independent_science, tests_build, speed_readability, security_reliability, documentation, integration — each `blocking: true` with `requires`)
- [X] T004 Implement checklist loading and `--validate` (15 unique known area ids, every required kind defined, recorders from engineering|research|owner|pm|qa, no unknown keys) in tools/repo_check/checks/release_checklist.cpp, with self-test cases for a valid planted checklist, a missing area, an unknown kind and an unknown key

## Phase 3: User Story 1 - evidence bound to one exact candidate (P1)

- [X] T005 [US1] Implement record loading (schema `midigenesis.release_evidence` v1; candidate 40 hex; status in technical_pass|human_observed|not_run|unavailable|blocker; attempts >= 1; files relative with no `..`), staleness (other candidate, record tree dirty, evaluation tree dirty, file missing, digest differs) and passed_on_rerun in tools/repo_check/checks/release_checklist.cpp
- [X] T006 [US1] Self-test cases for every stale reason, rerun-only pass, unknown area/kind (exit 2) and path escape
- [X] T007 [US1] Write cmake/release_candidate.cmake: MODE bind (HEAD, `git status --porcelain`, refusal of technical_pass/human_observed from a dirty tree, copy FILES into `<EVIDENCE>/<area>-<kind>-<n>/`, `file(SHA256)`, write the record JSON) and MODE evaluate (HEAD, tree state, `git rev-parse --git-common-dir`, call the subcommand, pass the exit code); EVIDENCE required
- [X] T008 [US1] Fixture: planted repo; bind gate log (clean) -> tests_build technical_pass; new commit -> stale; dirty tree -> stale; changed copied log -> stale; dirty bind refused; rerun-only -> passed_on_rerun (tests/governance/r8/release_candidate.cmake)

## Phase 4: User Story 2 - typed statuses (P1)

- [X] T009 [US2] Implement area status (worst of required kinds; missing kind not_run), recorder rule (rejected with reason), verdict blocked|complete|incomplete, report lines and `release-checklist: verdict=.. decision=..` in tools/repo_check/checks/release_checklist.cpp
- [X] T010 [US2] Self-test cases: no evidence all not_run, unavailable, blocker -> blocked, human_task recorded by engineering rejected, full set -> complete, duplicate records worst wins

## Phase 5: User Story 3 - owner authorization and RR4 (P2)

- [X] T011 [US3] Implement authorization records (`midigenesis.release_authorization` v1, recorded_by owner, owner_words/time required), decision, `--action`, tag reading from `--git-dir` (refs/tags/**, packed-refs) and RR4 blocker in tools/repo_check/checks/release_checklist.cpp
- [X] T012 [US3] Self-test cases: complete + approved review without authorization -> HOLD and `--action merge` exit 1; authorization for another candidate ignored; matching authorization -> authorized: merge; tag without/with authorization; no git dir -> tags not checked
- [X] T013 [US3] Fixture: planted complete evidence set; HOLD and refused action; owner authorization -> authorized; planted tag RR4; refs (`git for-each-ref` + `git status --porcelain` + HEAD) identical before and after every evaluation

## Phase 6: Polish

- [X] T014 Build mg_repo_check and run `^governance\.r8_release_`, `^governance\.release_readiness` (MG-571 unchanged), `^(governance|docs|build)\.` through the test token; record results
- [X] T015 Tick tasks; update quickstart if commands changed

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T008) -> US2 (T009-T010) -> US3 (T011-T013) -> T014-T015. All C++ tasks share one
file, so they run in order.

## Results (2026-12-09)

- Test-first: with release_checklist.cpp absent, the three MG-1051 tests failed (3/3, log before1051.log in the group
  TEMP folder).
- After implementation, through the test token: governance.r8_release_checklist_selftest (34 cases),
  governance.r8_release_checklist_data (`valid areas=15 kinds=12`), governance.r8_release_candidate (AC01, AC03, AC05
  cases, refs/HEAD/work tree unchanged around every evaluation), governance.release_readiness and
  governance.release_readiness_negative (MG-571 unchanged), governance.r6_test_honesty and
  governance.r6_repo_check_batch_parity: 9/9 passed.
- Two group defects found by the targeted run and fixed: the group fixtures now pass on their exit code (no pass
  pattern; MG-835 honesty rule) and the group parity record tests/repo_check/parity/r8-g11.json lists the new checks.
