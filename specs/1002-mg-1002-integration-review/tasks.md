# Tasks: Integration review (MG-1002)

**Input**: specs/1002-mg-1002-integration-review/ (spec, plan, research, data-model, contracts/cli.md, quickstart)
**Tests**: required (FR-008); each driver's planted cases are written before the review logic they test.

## Phase 1: Setup

- [X] T001 Create tests/governance/r8/integration_common.cmake: disposable repo helpers under SCRATCH (`git init`, local `user.name`/`user.email`, commit a file, branch, merge, cherry-pick with and without `-x`), a review-file writer (`mg.r8.integration/1`), `_ir_run` (runs cmake/integration_review.cmake, sets rc/out), a snapshot of `git for-each-ref` + `git status --porcelain` + HEAD compared after every run (FR-001, FR-008, SC-002), and `_ir_finish` printing `<driver>.cmake: all N cases ok`
- [X] T002 Register governance.r8_integration_allowed_paths, governance.r8_integration_ref_drift, governance.r8_integration_cherry_picks (cmake -P drivers, pass expression `<driver>.cmake: all [0-9]+ cases ok`, TIMEOUT 600, labels governance) in tests/repo_check/batches/r8-g1.cmake

## Phase 2: Foundational

- [X] T003 Write the argument and review-file validation of cmake/integration_review.cmake: REPO, BASE, CANDIDATE, REVIEW required; schema `mg.r8.integration/1`; `allowed_paths` "non-empty array of strings"; optional `pin`, `restricted_ref`, `authorized_picks` items {`sha`, `note`: "non-empty string"}; any ref or pick sha that does not resolve -> `integration review: usage: <why>`, exit 2 (FR-001, edge cases)

## Phase 3: User Story 1 - allowed paths (P1)

- [X] T004 [US1] Write tests/governance/r8/integration_allowed_paths.cmake: allowed-only change exit 0 `allowed paths: OK (1 files)`; extra unrelated file exit 1 `OUTSIDE <path>` and `integration review: BLOCKED`; rename from allowed into disallowed path blocked; folder prefix `dir/` covers nested files; no-change candidate `OK (0 files)`; usage errors (missing review file, wrong schema, empty allowed_paths, pick without note) exit 2; refs and tree unchanged after every run
- [X] T005 [US1] Implement the allowed-paths check in cmake/integration_review.cmake (`git diff --name-status -M <merge-base> <candidate>`, both sides of a rename; FR-002) and the summary line and exit codes (FR-007)

## Phase 4: User Story 2 - ref drift (P1)

- [X] T006 [US2] Write tests/governance/r8/integration_ref_drift.cmake: base moves 2 commits after the pin -> `drift: base moved 2 commits since pin`; candidate without the base -> `base not merged`, exit 1; after an ordinary `git merge` -> `base preserved`, exit 0; a file changed on both sides -> `SEMANTIC <path>` without changing the exit code; pin not an ancestor of the base -> `REWRITTEN`, exit 1; no pin -> `drift: no pin given`
- [X] T007 [US2] Implement drift, base-merged, REWRITTEN and SEMANTIC in cmake/integration_review.cmake (FR-003, FR-004)

## Phase 5: User Story 3 - cherry-picks (P2)

- [X] T008 [US3] Write tests/governance/r8/integration_cherry_picks.cmake: restricted branch r1..r3, map authorizes r1, r2: picks of r1 (with `-x`) and r2 (without `-x`) -> `cherry-picks: OK (2 authorized)`, `UNPICKED` none; only r1 picked -> `UNPICKED <r2>` informational, exit 0; pick of r3 -> `UNAUTHORIZED <r3>`, exit 1; merge of the restricted branch -> `RESTRICTED`, exit 1; trailer naming a commit not on the restricted ref -> `UNAUTHORIZED`
- [X] T009 [US3] Implement RESTRICTED, UNAUTHORIZED and UNPICKED in cmake/integration_review.cmake (`git rev-list`, `git cherry`, `cherry picked from commit` lines; FR-005, FR-006)

## Phase 6: User Story 4 - runbook draft (P3)

- [X] T010 [US4] Write specs/1002-mg-1002-integration-review/runbook-draft.md: sections R8F04-AC02 (build isolation), AC04 (build token), AC06 (context reset), each with rule, adverse case and evidence (FR-009)

## Phase 7: Polish

- [X] T011 Reconfigure the slot build tree (new globbed registrations), run `ctest -R "^governance\.r8_integration_"` and `^(governance|docs)\.` through the test token (`-j 4 --timeout 900`); record results here (evidence per FR-010)
- [X] T012 Checklist count `grep -c "\- \[ \]" specs/1002-mg-1002-integration-review/checklists/*.md` is 0

## Dependencies

T001-T003 first; US1, US2, US3 each write their driver before the logic; all logic tasks edit one script, so T005,
T007, T009 run in order; T010 is independent; T011-T012 last.

## Parallel examples

T010 beside any story; drivers T004, T006, T008 are separate files.

## Implementation strategy

MVP is US1 (allowed paths block stray files), then US2 and US3 in the same script; one configure and one targeted run.

## Results

- 2026-12-09, direct `cmake -P` runs of the three drivers through the test token (log
  C:\GIT\MidiGenesis-tmp\mg-1000-1004-governance\ir1..3.log): integration_allowed_paths 27/27 ok,
  integration_ref_drift 17/17 ok, integration_cherry_picks 17/17 ok. The CTest run (T011) follows the slot reconfigure.
- 2026-12-09, after the slot reconfigure, CTest through the test token (`-j 4 --timeout 900`, logs t3.log, t4.log):
  governance.r8_integration_allowed_paths, governance.r8_integration_ref_drift and
  governance.r8_integration_cherry_picks passed. The `^(governance|docs)\.` run (t2.log) failed only the brief's known
  failures, governance.r6_evidence_build_record (build inputs changed after the MG-769 freeze on this Round 8 branch,
  reported to the lead), and group defects since fixed and passing in t4.log (cmake_script_policy, batch parity, test
  honesty). Checklists: 0 unticked.
