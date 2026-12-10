# Tasks: Dead-code removal and round-name renames of the repository checks (MG-1028)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/checks.md, quickstart.md in
`specs/1028-mg-1028-dead-code-removal-round-name/`

**Tests**: requested by the spec (FR-009, FR-010, FR-012); the two new checks come before the renames.

**Gate for implementation**: nothing below starts until the lead names the G6 commit
(`round8/mg-1023-1027-errors-helpers`) and it is merged into `round8/mg-1028-1030-split` in one commit.
Builds and tests run only through `cmake/build_token.cmake` (tests with `-DPOOL=test`), below-normal, `-j 8`,
`ctest -j 4 --timeout 900`; every search prunes `out/`.

## Phase 1: Setup

- [x] T001 Merge the lead-named G6 commit into the branch, resolve and commit at once; reconfigure the slot (`cmake --preset windows-msvc-ninja` through the build token) and build `mg_repo_check` (agent-ninja-release)
- [x] T002 Save the baseline into `specs/1028-mg-1028-dead-code-removal-round-name/evidence/`: `ninja -t commands` of build/windows-msvc-ninja (commands-before.txt), `mg_repo_check self-test` summary with case counts (selftest-before.txt), `mg_repo_check list` output (list-before.txt)

## Phase 2: Foundational (new checks first)

- [x] T003 Write `tests/governance/r8/repo_check_subcommands.txt` from list-before.txt: two `#` header lines naming MG-1028 and the base commit (the T001 merge commit, the same base as T020), then one subcommand name per line, sorted byte order, LF endings, excluding `list` and `self-test`
- [x] T004 [P] Write `tests/governance/r8/round_names.cmake` per contracts/checks.md (file rule `^(r[0-9]+_|round[0-9]+_)` case-insensitive; namespace and namespace-alias rule `rN`, `rN_N`, `roundN`; `MG_REPO_CHECK(` first argument starting with `r[0-9]` or `round[0-9]`; output `round names: OK files=<n>`; self-test with 4 planted cases printing `round names self-test: OK (4 cases)`)
- [x] T005 [P] Write `tests/governance/r8/repo_check_list.cmake` per contracts/checks.md (`<exe> list` vs EXPECTED; `MISSING`/`EXTRA` lines; self-test with planted `zz-planted-missing` and one removed name printing `repo_check list self-test: OK (2 cases)`)
- [x] T006 Register `governance.r8_repo_check_round_names`, `governance.r8_repo_check_round_names_selftest`, `governance.r8_repo_check_subcommands`, `governance.r8_repo_check_subcommands_selftest` in new `tests/repo_check/batches/r8-g7.cmake` (LABELS governance, TIMEOUT 300, judged by exit code; no parity record per research R4); reconfigure
- [x] T007 Run the four tests: both self-tests and the list check pass; the real-tree name check fails listing the 14 files (expected red, log saved as evidence/round-names-red.txt); T008..T013 follow in the same session so the branch is never reported with this test red

## Phase 3: User Story 1 - Checker files named by capability (P1)

**Goal**: no round label in checker file names, namespaces or registration identifiers; public ids unchanged.
**Independent test**: `governance.r8_repo_check_round_names` and `governance.r8_repo_check_subcommands` pass.

- [x] T008 [US1] Pure move commit: `git mv` the 14 files in `tools/repo_check/checks/` to the new names of data-model.md (note_text.h, doc_jobs.h, register_util.h, py_values.h, gate_text.h, golden_util.h, user_guides.cpp, human_factors_notes.cpp, accessibility_gate_report.cpp, scripted_journeys.cpp, onboarding_research.cpp, handoff_record.cpp, song_craft_register.cpp, migration_audit.cpp); no content change in this commit
- [x] T009 [US1] Update every `#include` of the six renamed headers in `tools/repo_check/` and the comment naming `checks/round6_migration.cpp` in `tools/repo_check/CMakeLists.txt` (S1, comment only)
- [x] T010 [US1] Rename namespaces `r274`->`notetext`, `r277`->`docjobs`, `r278`->`regutil`, `r6_280`->`pyvalues`, `r6_283`->`gatetext`, `r284`->`goldenutil` with every qualified use, `using namespace` and namespace alias in `tools/repo_check/` (one mechanical commit; record the substitution list in evidence/namespace-substitutions.txt)
- [x] T011 [US1] Rename the eight `MG_REPO_CHECK` first arguments per data-model.md (round3_guides->user_guides, ..., round6_migration->migration_audit) in the renamed .cpp files; subcommand name strings unchanged
- [x] T012 [US1] Rewrite the header comments of the 14 files to say what each checks or provides, keeping at most one provenance reference (FR-003); printed lines, defect text and read paths unchanged
- [x] T013 [US1] Build `mg_repo_check`; run `governance.r8_repo_check_.*` (4 pass) and save the log
- [x] T014 [US1] Write `specs/1028-mg-1028-dead-code-removal-round-name/evidence/name-map.tsv` (columns `kind	old	new	stable_id_kept`, the 28 rows of data-model.md plus namespace aliases found in T010) and check every old path at the base and every new path at the head (`git cat-file -e`)

## Phase 4: User Story 2 - Dead code removed with a caller proof (P1)

**Goal**: every candidate has a caller-map row; deletions only with zero remaining callers.
**Independent test**: caller-map.tsv complete; build passes; self-test case counts equal the baseline.

- [x] T015 [US2] List candidates per research R2 after the G6 merge (forwards: goldenutil::sha, shot_util.cpp and ux_inventory.cpp SHA-256/CRC-32 forwards, helpers/py_json.h py::floatRepr, ux_json.cpp floatRepr, helpers/paths.cpp findRoot; duplicates of `mg::text` helpers in `tools/repo_check/`; unused functions in the 14 renamed files: `inline` functions of the six renamed headers and non-static functions, found by name search, since unused static and anonymous-namespace functions already fail the build through C4505/C5245 as errors) into evidence/candidates.txt
- [x] T016 [US2] For each candidate run the static, dynamic and external searches of research R3 (`git grep -n -w <name> -- . ':!out'`, `mg_repo_check list`, `build/windows-msvc-ninja/repo_check/registrations.txt`, `.github/workflows`, docs) and save outputs under evidence/searches/<candidate>.txt
- [x] T017 [US2] Write `evidence/caller-map.tsv` (columns `candidate	kind	static_callers	dynamic_registration	external_use	successor	decision	reason`; kind one of forward/duplicate/unused; decision deleted/kept; a row with a remaining caller and no successor is `kept`; a `deleted` row cites the G6 contract line proving identical results)
- [x] T018 [US2] Apply the `deleted` rows: move callers to the successor and delete the candidate in `tools/repo_check/` (one commit per candidate family: hash, float spelling, root finder, text helpers, unused functions)
- [x] T019 [US2] Build `mg_repo_check`; rerun the T016 search for each deleted name (0 hits in `tools/`, `tests/`, `src/`, `include/`, `cmake/`, `.github/`) and record the counts in caller-map.tsv; save `mg_repo_check self-test` summary as evidence/selftest-after.txt and compare case counts with selftest-before.txt (equal)

## Phase 5: User Story 3 - History stays readable (P2)

**Goal**: no edit in excluded areas.
**Independent test**: file list of the feature diff has no excluded path.

- [x] T020 [US3] Save `git diff --name-only <base>..HEAD` (base = the T001 merge commit) as evidence/changed-files.txt and confirm no path under `.autonomy/`, `docs/lab/`, `tools/ledger/`, `src/`, `include/`, `specs/` other than this feature, or earlier `tests/repo_check/batches/`/`parity/` files (FR-013, SC-007)
- [x] T021 [US3] If `tests/governance/r8/regex-purposes.tsv` has a row for an old path, update it to the new path (research R6); otherwise record "no row" in evidence

## Phase 6: Polish and validation

- [x] T022 Save `ninja -t commands` after the change as evidence/commands-after.txt and record that only mg_repo_check compile/link lines differ (no product command changes)
- [ ] T023 Targeted tests (cycle-time rule 2, test token): `ctest --preset agent-ninja-release -R "^(governance|docs|research)\." -j 4 --timeout 900`; only the four known round8/integ failures allowed; log saved as evidence/targeted.txt
- [ ] T024 Run quickstart.md steps 1-4 and tick the tasks; commit "MG-1028 implement: ..." with the evidence folder

## Dependencies

- T001 -> T002 -> T003..T007 -> US1 (T008..T014) -> US2 (T015..T019) -> US3 (T020, T021) -> T022..T024.
- US2 follows US1 so the caller map names the final file names; US3 is a check over the finished diff.

## Parallel opportunities

- T004 and T005 (different new files).
- Within US2, search outputs (T016) per candidate are independent; edits (T018) are serialized per family.

## Implementation strategy

MVP is US1 (renames with both checks green). US2 follows on the same branch before the report; US3 and polish close
the feature. One commit per task group; WIP commits allowed.
