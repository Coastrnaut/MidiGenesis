# Tasks: Named test groups instead of regex selection (MG-1164)

**Input**: specs/1164-mg-1164-named-test-groups-instead-of-regex-selection/ (spec.md incl. "Draft CLAUDE.md wording", plan.md, research.md R1-R6, data-model.md, contracts/, quickstart.md)

**Tests**: requested (FR-002, FR-012, FR-017): `governance.no_regex_test_selection` and its negative companion; before/after `-N` lists.

**Start condition**: builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit CLAUDE.md (the lead commits the drafted text after owner confirmation), research docs under docs/lab outside the RP-227 engineering list, or dated records.

## Phase 1: Setup

- [ ] T001 Capture the "before" lists into specs/1164-mg-1164-named-test-groups-instead-of-regex-selection/evidence/: `ctest --preset <p> -N` sorted for each Windows preset of FR-001 and for `windows-msvc-release -N -R "^(governance|docs)\."`; record the Linux/macOS presets' lists from their CI jobs (FR-002, FR-017)
- [ ] T002 [P] Add `test-selection` to tests/governance/r8/repo_check_subcommands.txt and tools/repo_check/checks/test_selection.cpp to the tool's source list
- [ ] T003 [P] Write tests/governance/test_selection/maintained-engineering-docs.txt with the 10 RP-227 engineering-owned docs/lab paths (FR-016)

## Phase 2: Foundational

- [ ] T004 Add the `governance_docs` label to every test whose name starts with `governance.` or `docs.` in tests/CMakeLists.txt after all registrations, using `string(FIND)` equal to 0 (research R2, FR-013)

## Phase 3: User Story 1 - Run a test group by its name (P1)

**Independent test**: each after list equals its before list.

- [ ] T005 [US1] In CMakePresets.json: 9 core presets `exclude.name` -> `exclude.label: "governance_docs"`; 12 tier presets `"^tier_X$"` -> `"tier_X"`; add `<configure-preset>-governance-docs` test presets for each Release configure preset (FR-001, FR-003, FR-013)
- [ ] T006 [US1] cmake/gate.cmake: replace `GATE_TEST_REGEX` with `GATE_TEST_LIST` (file of exact names, blank and `#` lines ignored) and `GATE_TEST_LABEL` (one plain label); `GATE_TEST_REGEX` stops the gate naming both; waiver `-E` stays tool-built from exact names (FR-005, FR-015)
- [ ] T007 [US1] .github/workflows/macos-ci.yml: core job `-E '^(governance|docs)\.'` -> `-LE governance_docs`; name listing `grep -vE` -> `ctest -N -LE governance_docs`; review linux-ci.yml and windows-ci.yml for any pattern selection (FR-006)
- [ ] T008 [US1] Capture "after" lists and write evidence/diff-counts.tsv (`preset<TAB>added<TAB>removed`, all 0) (SC-002)

## Phase 4: User Story 2 - A guard that keeps patterns out (P1)

**Independent test**: clean tree passes; each planted file fails with file and line.

- [ ] T009 [US2] Implement tools/repo_check/checks/test_selection.cpp: scan scope of FR-016 (CLAUDE.md minus "Research lead", never `specs/`); findings for `-R`/`-E` values and `-L`/`-LE` values outside the FR-003 characters (FR-007 pattern argument), preset filter values outside `a-z 0-9 _ -`, `grep -E`/`-P` commands; label containment (FR-004); `--build-dir` label set comparison (FR-014); exception and excluded paths listed by rule (FR-008); exit 0/1/2, under 10 s (FR-018); no regex in the check
- [ ] T010 [US2] Create tests/governance/test_selection/planted/ (preset, CMake script, workflow, doc, label-containment case) and register both CTests in tests/governance/test_selection/test_selection.cmake (FR-012)

## Phase 5: User Story 3 - Docs use the named commands (P2)

**Independent test**: guard passes on maintained docs; old-to-new list has 16 rows.

- [ ] T011 [P] [US3] Rewrite the 12 RP-227 lines in the 10 files of maintained-engineering-docs.txt to named commands (or record the doc as retired) and write the old-to-new list in evidence/doc-rewrites.tsv (FR-009)
- [ ] T012 [P] [US3] Write docs/reference/test-groups.md: each group's name, what it selects in plain words, the command (FR-011)
- [ ] T013 [US3] Hand the spec's "Draft CLAUDE.md wording" table to the lead for owner confirmation; add its 4 rows to doc-rewrites.tsv marked "lead commits after owner confirmation" (FR-010, SC-003)

## Phase 6: Polish

- [ ] T014 Run the check on the tree (0 findings) and the planted set; record in evidence/README.md with SC-001..SC-005
- [ ] T015 Targeted tests through the test pool: `^governance\.no_regex_test_selection`, the governance-docs group, and a gate dry run with `-DGATE_TEST_REGEX=x` (stops) and `-DGATE_TEST_LIST=<file>`

## Dependencies

T001 (before lists) -> T004 -> US1 (T005-T008) -> US2 (T009-T010) -> US3 (T011-T013) -> Polish. T002-T003 any time before T009.

## Parallel examples

- T002 and T003; T011 and T012.

## Implementation strategy

MVP is US1 with the diff-0 proof, since that is what everyone types. US2 locks it in; US3 updates the docs and hands the CLAUDE.md text to the lead.
