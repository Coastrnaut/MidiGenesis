# Tasks: CMake, presets and CI without rounds (MG-1192)

**Input**: specs/1192-mg-1192-cmake-presets-and-ci-without-rounds/ (spec.md, plan.md, research.md R1-R5, data-model.md, contracts/integration-review-schema.md, quickstart.md)

**Tests**: requested (US1/US2 Independent Tests, SC-004): `ctest -N` and regex comparisons, the integration review tests with a planted old-string file, `governance.no_round_wording`, three CIs.

**Start condition**: MG-1184 and MG-1185 merged; MG-1165's map merged for Phase 4 (otherwise Phase 4 waits, FR-008). Builds and tests only through the build token and test pool, `-j 8` below-normal, own PIDs only. Never edit registration paths, record paths (kind 4) or gated specs/ folders.

## Phase 1: Setup

- [X] T001 Configure Release; save `ctest -N`, `cmake --list-presets` and `mg_repo_check round-wording --inventory` rows for the four areas under specs/1192-mg-1192-cmake-presets-and-ci-without-rounds/evidence/ (before)
- [X] T002 Classify every inventory row of the four areas into kinds 1-5 (research R1-R5) in evidence/kinds.tsv (`path line kind action`)
- [X] T003 For every ctest regex, serial list and known-failure list in the four areas, save the selected names (`ctest -N -R "<regex>"` or the listed names) in evidence/selections-before/

## Phase 2: Foundational

- [X] T004 [P] Add `round_trip`, `[math]::round(` and `round like` to docs/lab/history-words/engineering-other-meanings.txt if absent (FR-005)

## Phase 3: User Story 1 - Build and CI files read without rounds (P1)

**Goal**: kind 1 and 4/5 rows resolved. **Independent test**: inventory shows 0 live kind 1 rows; kind 4/5 rows kept or other-meaning.

- [X] T005 [P] [US1] Reword kind 1 comments in cmake/*.cmake and cmake/owner/* per research R1 (keep MG and chore/fix ids; add an MG id only from `.autonomy/ledger.json`; example "MG-841 (R6-265): gate runner" -> "MG-841: gate runner")
- [X] T006 [P] [US1] Reword kind 1 comments and descriptions in CMakePresets.json (preset names unchanged) and the root CMakeLists.txt
- [X] T007 [P] [US1] Reword kind 1 comments in .github/workflows/windows-ci.yml, linux-ci.yml, macos-ci.yml and .github/macos/* (workflow file and job names unchanged)
- [X] T008 [US1] Schema: add cmake/integration_review_legacy_schema.txt holding the one line `mg.r8.integration/1`; make cmake/integration_review.cmake accept `mg.integration/2` or the string read from that file and refuse others with `review file schema must be mg.integration/2 (or the older mg.r8.integration/1)`; update its header comment (FR-003, contract)
- [X] T009 [US1] Switch the test writers in tests/governance/r8/integration_common.cmake and integration_allowed_paths.cmake (or their MG-1188 folder) to `mg.integration/2`, and add one case that writes the legacy string read from cmake/integration_review_legacy_schema.txt and must pass (SC-004)
- [X] T010 [US1] Add an engineering-allow-list.tsv `file` row for cmake/integration_review_legacy_schema.txt with reason `kept-name` in docs/lab/history-words/engineering-allow-list.tsv (FR-003)

## Phase 4: User Story 1 continued - names via MG-1165's map (P1, waits for MG-1165)

- [ ] T011 [US1] Apply MG-1165's `test` rows to the test names quoted in the four areas (comments, regexes, serial lists, `.github/macos/known-test-failures-core.txt`) (FR-002)
- [ ] T012 [US1] Apply MG-1165's `subcommand` rows in the four areas and confirm the owning test drivers keep the old sub-command as an alias (FR-002)

## Phase 5: User Story 2 - Same tests, same CI results (P1)

**Goal**: no behaviour change. **Independent test**: same `ctest -N` and presets; selections equal under the map; three CIs green.

- [X] T013 [US2] Re-configure; compare `ctest -N` (equal totals and sorted names) and `cmake --list-presets` (same names) with T001 (FR-006, SC-002)
- [X] T014 [US2] Re-save every selection of T003 into evidence/selections-after/ and compare: each equals the map's image of the before set (FR-002)
- [ ] T015 [US2] Push the branch and record windows-ci, linux-ci and macos-ci results on its head commit in evidence/ci.md (FR-007, SC-003)

## Phase 6: Polish

- [X] T016 `mg_repo_check round-wording --summary` and `--lower-ratchet` for the four areas in docs/lab/history-words/engineering-ratchet.tsv (FR-008)
- [ ] T017 Targeted tests through the test pool: the integration review tests, `^governance\.no_round_wording`, `^(governance|docs)\.`

## Dependencies

T001-T003 -> T004 -> T005-T010 -> (MG-1165) T011-T012 -> T013-T015 -> T016-T017. Without MG-1165, skip T011-T012, run T013-T017, and leave kind 2/3 lines on the ratchet.

## Parallel examples

- T005, T006, T007 (different files); T004 beside them.

## Implementation strategy

Ship kinds 1, 4 and 5 plus the schema first (one commit per area), then the name-map pass with MG-1165; CI must be green before each merge.
