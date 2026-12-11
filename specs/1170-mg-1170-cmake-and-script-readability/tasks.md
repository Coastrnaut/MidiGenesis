# Tasks: CMake and script readability (MG-1170)

**Input**: specs/1170-mg-1170-cmake-and-script-readability/ (spec.md, plan.md, research.md R1-R5, data-model.md, contracts/script-headers-check.md, quickstart.md)

**Tests**: requested (FR-004, FR-006, FR-012): `governance.script_headers`, `governance.script_headers_negative`, the entry tests of the changed step scripts, the gate's existing tests.

**Start condition**: builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit a file named in any `*frozen.json`, the registration list, a running lane's binaries or scripts, or a dated record (FR-008). Re-locate every RP-226 line number on the current tree first.

## Phase 1: Setup

- [ ] T001 Add `script-headers` to tests/governance/r8/repo_check_subcommands.txt and tools/repo_check/checks/script_headers.cpp to the tool's source list
- [ ] T002 [P] Write tests/governance/script_headers/exempt.txt (`path<TAB>reason`, reason in {frozen, registration, lane, record}) from tracked `*frozen.json`, `mg_ledger registration-paths` and the lanes' driver lists; include `corpus.py` and `freeze.py` (FR-008)
- [ ] T003 [P] Create tests/governance/script_headers/planted/ with exactly three cases: a CMake file with no header, a 121-line step script, a gate.cmake with one function missing from its header list (FR-012)

## Phase 2: Foundational

- [ ] T004 Before any script edit, run the entry tests `research.r6_e02`, `_e10`, `_e11`, `_e13`, `_e29`, `_e31`, `_e48`, `_e52`, `_e57`, `_e63` on dev inputs and keep `steps.json` and result-file hashes as the old side in specs/1170-mg-1170-cmake-and-script-readability/evidence.md (FR-006)
- [ ] T005 Implement tools/repo_check/checks/script_headers.cpp: header rule (first non-blank lines after optional `#!`, `#` block or module docstring, one line not only the file name), step-script line limit 120, gate list vs `function(`/`macro(` definitions, exempt list (missing path fails), exit 0/1/2, no regex (FR-001..003, FR-010, FR-011)
- [ ] T006 Register both CTests in tests/governance/script_headers/script_headers.cmake (included from tests/governance/CMakeLists.txt); the negative test passes only when each planted file is named (FR-004)

## Phase 3: User Story 1 - Every tooling file says what it is for (P1)

**Independent test**: `governance.script_headers` passes on the tree; planted no-header file fails.

- [ ] T007 [P] [US1] Add a purpose comment (what, who calls it, how to run) to each non-exempt top-level cmake/*.cmake file missing one
- [ ] T008 [P] [US1] Add a purpose docstring to each non-exempt scripts/experiments/**/*.py missing one (kind F files under R2-R4 get a header only)

## Phase 4: User Story 2 - Step scripts stay short and plain (P1)

**Independent test**: entry outputs byte-identical with T004; no step script over 120 lines.

- [ ] T009 [US2] WP2: replace the 5 regex sites in scripts/experiments/e02/analysis.py, e31/analysis.py, e63/analysis.py with plain string steps; compare old and new on a planted-string table (normal, edge, malformed)
- [ ] T010 [US2] WP3: in scripts/experiments/e11/analysis.py, e13/analysis.py, e48/analysis.py replace optional untracked imports with explicit input data files named on the command line; name e48's expected errors; run entry tests with the input present and absent
- [ ] T011 [US2] WP4: split branchy functions or move counting to `mg_evidence entry analyze` in scripts/experiments/e10/analysis.py, e29/analysis.py, e52/analysis.py, e57/analysis.py, keeping e29 at 120 lines or fewer
- [ ] T012 [US2] Rerun the T004 entry tests and record new hashes beside the old ones in evidence.md (SC-004)

## Phase 5: User Story 3 - Remove dead code; defer the rest (P2)

**Independent test**: no importer of smf.py; deferred table present.

- [ ] T013 [US3] WP1: fixed-string search for `smf` importers under scripts/ and tools/; delete scripts/experiments/smf.py; re-point scripts/experiments/README.md and docs/cli/README.md (not dated records) (FR-005)
- [ ] T014 [US3] Write the `## Deferred work packets` table (WP5-WP10: files, retention rule R4-R10, trigger) in evidence.md (FR-007)

## Phase 6: User Story 4 - The gate script reads as a list of named steps (P2)

**Independent test**: gate header list equals its 33 definitions; gate tests and a planted-feature dry run unchanged.

- [ ] T015 [US4] Write the header list of all 28 functions and 5 macros with one-line purposes in cmake/gate.cmake (comment-only change)
- [ ] T016 [US4] Run the gate's existing tests and a planted-feature dry run before and after T015; record the same step list and logs in evidence.md (FR-003)

## Phase 7: Polish

- [ ] T017 Record SC-001..SC-005 in evidence.md: header coverage, max step-script lines, regex count by the RP-226 method (121 at f0f2188cb, down by at least 5 and the removed sites), byte-identical table, planted failures, check run time under 10 s
- [ ] T018 Targeted tests through the test pool: `^governance\.script_headers`, `^(governance|docs)\.`, the changed entries' `research.r6_eNN` tests and the gate tests

## Dependencies

T001-T003 -> T004 (old side before any edit) -> T005-T006 -> US1 (T007-T008) and US4 (T015-T016) in parallel; US2 (T009-T012) after T004; US3 (T013-T014) any time after T004 -> Polish.

## Parallel examples

- T002 and T003; T007 and T008; T009, T010 and T011 touch disjoint step scripts; T015 beside US2.

## Implementation strategy

MVP is the check plus US1 headers (T001-T008). US2 and US4 follow, each proven by its before/after evidence. US3 removes smf.py and records the deferred packets so the feature can pass without waiting on R4-R10.
