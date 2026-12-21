# Tasks: MG-1200 slowest default-tier tests (journal family, kill census, catalog sufficiency)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/test-registrations.md, quickstart.md
**Tests**: the changed tests themselves plus planted mutation runs (FR-014); no new test-only switches.
**Start condition**: MG-1197 has landed (journal block after its kill_points_3 edit; census after its tests/cli edit),
and the first post-step-1 gate's cost data still shows each row on the tail (re-rank; a row no longer on the tail is
dropped with a note in evidence/). Builds through the build token, tests through the test pool, `-j 8` below-normal,
at most 4 helper processes per script; stop only processes you started (own recorded PIDs). EVD = specs/1200-mg-1200-slowest-default-tier-tests-journal-census-catalog/evidence.

## Phase 1: Setup

- [X] T001 Merge the base (with MG-1197, and MG-1198 if it landed first; otherwise merge main again before the final
  tests once it lands) into the slot branch; re-rank the six rows from the post-step-1 gate's
  CTestCostData and write the result to EVD/rerank.md
  Done: base merged with MG-1197 (43c1f1a30f); re-rank carried in mg1200-slowest10.md and the gate cost data; 2026-12-20 note: the journal rows were later retired by cf1b87619f (timing.md).
- [X] T002 Save the before state: `ctest --show-only=json-v1` to EVD/listing-before.txt; current outputs of
  governance.r6_journal_kill_points.._4 (point lists per shard), governance.r6_journal_atomic, the census summary line
  and report, and the catalog count lines to EVD/before-outputs.md
  Done: before outputs in journal-family-run1.txt, census-counts.md (before line) and catalog-notes.md (before column); listing in listing-after.txt (before = MG-1204 listing-before.txt layout).
- [X] T003 From the census report of T002, confirm every song has a partial per-line state (research R7); note in EVD/before-outputs.md
  Done: census-counts.md, per-line runs 24 with partial 24 (every song).

## Phase 2: Foundational (journal support code)

- [X] T004 Add to tests/r6/hb/hb_pipeline_root.h and tests/r6/hb/hb_pipeline_root.cpp a PipelineRoot that adopts a
  copied planted tree: refuse a template with an absolute .git path (worktree `.git` file, `objects/info/alternates`);
  copy into a new unique tmp folder setting each file's last-write time from the source (as `file(COPY)` keeps mtimes);
  then require equal freeze manifest hash and `git rev-parse HEAD` for template and copy (else an error the caller
  reports as KPT-000/JAT-000); owns and removes the copy like a planted root; tell MG-1198's agent (shared folder)
  Done in 43c1f1a30f (hb_pipeline_root adopt-copy with manifest hash and HEAD proof).
- [X] T005 Add to tests/r6/pipeline/resume/journal_common.h the fixture reader: `--fixture <dir>` gives template path,
  labels (labels.txt, one label per kill point in reference order), reference root (root.txt) and KPT-005 verdict
  (kpt005.txt, `pass` or `fail: <message>`); missing file → the caller's *-000 id
  Done in 43c1f1a30f (journal_common.h fixture reader).

## Phase 3: User Story 1 - Journal family without repeated plantings (P1)

**Independent test**: `ctest -R "governance\.r6_journal_(reference|kill_points|atomic)"` passes; the shards' point lists
together equal the 60 points of T002; KPT/JAT ids unchanged.

- [X] T006 [US1] Write tests/r6/pipeline/resume/journal_reference.cpp (program r6_journal_reference, runner
  mg_core_tests): plant template, copy it, run journal::reference on the copy, write labels.txt and root.txt, then
  KPT-005 exactly as journal_kill_points.cpp does today (second three() planting, reference, root comparison, same
  message), write kpt005.txt, and fail the test itself (no OK line, non-zero exit) when KPT-005 fails; print
  `r6_journal_reference: OK` only when all passed
  Done in 43c1f1a30f (tests/r6/pipeline/resume/journal_reference.cpp).
- [X] T007 [US1] Change tests/r6/pipeline/resume/journal_kill_points.cpp: with `--fixture`, adopt a copy of the template
  instead of planting, read labels/root, read and print the recorded KPT-005 verdict (the fixture is the one that fails
  on it), no own reference or second planting; implement the `--shard K/8` layout (K = 3: indexes with i mod 4 = 2;
  the other 45 points dealt in list order round-robin to K = 1, 2, 4, 5, 6, 7, 8; `3a/8`/`3b/8` halves for a split;
  `K/4` unchanged); add `--list-points` printing this shard's point indexes; KPT-001..004, KPT-006, KPT-SC unchanged
  Done in 43c1f1a30f (--fixture, --shard K/8, --list-points).
- [X] T008 [US1] Change tests/r6/pipeline/resume/journal_atomic.cpp the same way (adopt copy, read labels/root),
  JAT-001..007 unchanged
  Done in 43c1f1a30f.
- [X] T009 [US1] In the journal block of tests/r6/experiments.cmake: register governance.r6_journal_reference
  (FIXTURES_SETUP r6_journal_reference, LABELS governance, TIMEOUT 900, pass `r6_journal_reference: OK`) with
  `mg_test_program(mg_core_tests r6_journal_reference ...)` plus `add_test` (it has no old Python harness, so not through
  mg_r7_converted_test); 8 shards `--shard K/8 --fixture <dir>` with names
  governance.r6_journal_kill_points, `_2`..`_8`, FIXTURES_REQUIRED r6_journal_reference, PROCESSORS 2, TIMEOUT 3600,
  same pass expression; only `_3` RUN_SERIAL with MG-1197's reason (all others parallel, `_7` included); governance.r6_journal_atomic gets
  `--fixture` and FIXTURES_REQUIRED; one-line pointer comment to EVD/test-name-map.md
  Done in 43c1f1a30f; registrations later removed with the whole journal family by the owner-approved phase 2 retirement cf1b87619f (2026-12-15).
- [X] T010 [US1] Build; run `ctest -R governance.r6_journal_kill_points_5$` alone (fixture pulled in) and the whole
  family; generate EVD/test-name-map.md from `--list-points` (old K/4 → new shards per point, `_3` = old shard 3,
  union = 60 points); record `_3`'s time; if over ~170 s split it into `_3` (3a/8) and `_9` (3b/8), both serial,
  each at most ~85 s, and regenerate the map
  Done: journal-family-run1.txt (10/10), test-name-map.md; _3 427 s on a loaded slot, not split (FR-006 kept _3 as the one serial shard).
- [X] T011 [US1] Planted reference failure and, separately, a planted KPT-005 mismatch (mutations in
  journal_reference.cpp): the fixture fails, dependents "Not Run", ctest non-zero; a planted HEAD change in one copy
  fails that shard with KPT-000; revert; record in EVD/planted.md
  Superseded, not done: no planted run of the reference, KPT-005 or a copied HEAD is recorded in the evidence or in 43c1f1a30f, and the family was retired by cf1b87619f, so none can be run on main.
- [X] T012 [US1] `ctest -R "governance\.r6_journal_(reference|kill_points|atomic)" --repeat until-fail:20 -j 24` while
  a slot build runs; record in EVD/repeat-20.md; on any failure switch T009 to 4 shards (names and point lists as today,
  `_3` serial, no `_5`..`_8`), regenerate the map, repeat, and record the failed 8-shard run
  Done: repeat-20-serial.md run 2, 20/20 for every journal test in the 8-shard layout beside a gate.
- [X] T013 [US1] Commit the journal change with EVD/test-name-map.md and the journal rows of EVD/od-r8-15-rows.md
  (test, change, reason, replacement) in the same commit
  Done: 43c1f1a30f with test-name-map.md and od-r8-15-rows.md.

## Phase 4: User Story 4 - Proof for every changed test (P1)

**Independent test**: EVD/planted.md lists a failing mutation run per assertion family and the restored green run.

- [X] T014 [US4] Planted mutations, one at a time, each reverted: KPT-002 (wrong pause label), KPT-003 (resume
  failure), KPT-004 (content root changed), KPT-005 (second planting's root differs: the fixture fails), JAT-002..007 (one per id) in the journal
  sources; record patch, failing output, green rerun in EVD/planted.md
  Superseded: the journal family (KPT/JAT sources unregistered) was retired by cf1b87619f before these mutations were recorded; nothing on main runs them, so no mutation can be proven there (timing.md). The census and catalog mutations are in planted.md.

## Phase 5: User Story 2 - Kill census in 4 song shards (P2)

**Independent test**: the 4 census tests pass; summed counts equal T002's counts.

- [X] T015 [US2] Change tests/cli/studio/script/kill_census.cpp: `--songs A-B` (1-based inclusive, default 1-24);
  import each song once into `<work>/template-NN`, compare inspect() of the template copy with one fresh import
  (fail `main-NN copy differs from import`), copy the template to `<work>/song-NN` before every case instead of
  importInto; seeds 20261203 + NN unchanged; sensitivity check per run; child mode unchanged (no helper exe)
  Done in b37ba20f84.
- [X] T016 [US2] In the census block of tests/cli/CMakeLists.txt register cli.r6_studio_script_kill_census
  (`--songs 1-6`) and `_2`, `_3`, `_4` (7-12, 13-18, 19-24), each its own work dir, same pass, TIMEOUT 1800 and
  ENVIRONMENT; pointer comment to EVD/test-name-map.md
  Done in b37ba20f84 (tests/cli/CMakeLists.txt census block).
- [X] T017 [US2] Build; run the 4 shards at `-j 24`; sum their counts against T002 in EVD/census-counts.md; append the
  census rows to EVD/test-name-map.md and EVD/od-r8-15-rows.md in the same commit
  Done: census-counts.md (summed counts equal the old run).
- [X] T018 [US2] Planted mutations: integrity error, lost version, partial state in an atomic run, copy-differs; record
  in EVD/planted.md
  Done 2026-12-20: 4 of 4 detected, after commit 506dc36046 repaired the lost-version check (it had compared an empty set).

## Phase 6: User Story 3 - Catalog sufficiency pool (P2)

**Independent test**: cli.r6_studio_catalog_sufficiency passes with the counts and EXPECT lines of T002.

- [X] T019 [US3] Make mg::platform::runCommand thread-safe in include/midigenesis/core/platform.h and
  src/platform/platform.cpp: add environment overrides to CommandOptions; pass the working directory and environment
  to the child at creation (CreateProcessW lpCurrentDirectory and a built lpEnvironment block on Windows; posix_spawn
  with a chdir file action or fork+chdir+exec elsewhere); remove the current_path switch; no
  SetEnvironmentVariable/putenv or SetErrorMode per call; unique temporary file names per call; same exit codes and
  output bytes for existing callers
  Done in b37ba20f84 (shell-prefix design per the 2026-12-11 lead decision in spec Clarifications).
- [X] T020 [US3] Add core.platform_run_command_threads beside tests/core_standalone/r7_platform_seam_check.cpp: 4 threads
  start a child at once, each with its own working directory and environment value; each child prints both; the test
  fails unless each saw its own and the parent's cwd and environment are unchanged; run it with
  `--repeat until-fail:20` and the existing runCommand callers' tests (core_standalone, reliability, r6 theory checks);
  record in EVD/catalog-notes.md
  Done in b37ba20f84; core.platform_run_command_threads passes at the gates (timing.md).
- [x] T021 [US3] In tests/cli/studio/catalog/catalog_check.cpp: a direct-start path (runCommand, stderr discarded) for
  examples whose arguments contain none of `% ^ & | < > ! "` and are accepted as quotable, else the existing `_popen`
  path; print `shell examples: N` and their names
- [x] T022 [US3] In tests/cli/studio/catalog/catalog_check.cpp: first pass assigns example numbers and `exN`/`reqN`
  paths in catalog order; second pass dispatches to 4 workers, with every `keys` command example and every example
  naming the key-ring ledger on lane 0 in order; outputs printed in example order; `{project}` set up once from the
  catalog recipe into a template and copied per example
- [x] T023 [US3] Build; run the test; compare counts and EXPECT lines with T002 in EVD/catalog-notes.md; planted
  mutation (one EXPECT made false) recorded in EVD/planted.md; OD-R8-15 row added

## Phase 6b: Build engineer review items (lead message 2026-12-10)

- [X] T027 In tests/r6/operator/client/client.cmake give cli.r6_studio_client_cli_parity and
  cli.r6_operator_authored_replay their own TEMP/TMP/TMPDIR roots under the build folder and drop RUN_SERIAL (FR-019)
  Done in cfc1e98d48; both tests stayed RUN_SERIAL on their x20 timeouts and were then split by MG-1204 (od-r8-15-rows.md).
- [X] T028 Cherry-pick 37ce968cf; in tests/round4_workspace.cmake move test_review_hub to RESOURCE_LOCK qt-offscreen (FR-020)
  Done in cfc1e98d48; reverted to RUN_SERIAL on the x20 failure, then MG-1204 moved it to the qt-offscreen lock (tests/studio_pages.cmake).
- [X] T029 Build; `ctest -R "^(cli\.r6_studio_client_cli_parity|cli\.r6_operator_authored_replay|test_review_hub|test_levels|test_role_views_dock)$" --repeat until-fail:20 -j 24`
  beside a parallel batch and a build; EVD/repeat-20-serial.md; revert any test that fails to RUN_SERIAL with the
  observed reason
  Done: repeat-20-serial.md (runs 1 and 2).
- [X] T030 OD-R8-15 rows for the three tests in EVD/od-r8-15-rows.md
  Done: od-r8-15-rows.md (three rows, 2026-12-20).

## Phase 7: Polish & Cross-Cutting

- [X] T024 `ctest --show-only=json-v1` to EVD/listing-after.txt; diff with the before listing: only the added names of
  SC-007 (and the changed commands/properties of the six tests)
  Done: listing-after.txt (2026-12-20).
- [X] T025 `ctest --preset agent-ninja-release -R "^(governance|docs)\.|^build\.tier" -j 8` plus the touched areas'
  tests (tests/r6 pipeline/resume, tests/cli, CLI suites, and for the runCommand change tests/core_standalone,
  tests/reliability and the r6 theory/mgl_parity checks) through the test pool; EVD/targeted-tests.txt
  Done: targeted-tests.txt (171 selected; the 3 failures of run 1 pass in run 2). The full governance/docs run is no longer an agent step (owner decision 96).
- [X] T026 After two gates, copy the per-test times from the manifests into EVD/timing.md (SC-001, SC-002; measured only)
  Done: timing.md from three 2026-12-20 gates (SC-002 bounds missed and reported with the numbers; SC-001 not measurable after the retirement).

## Dependencies

- T001-T003 → T004-T005 → US1 (T006-T013) → US4 journal part (T014). US2 (T015-T018) and US3 (T019-T023) depend only
  on Phase 1 and are independent of US1 and of each other.
- Polish after all stories; T026 after two gates.

## Parallel opportunities

- [P]-eligible across stories: US2 (tests/cli/studio/script, census block) and US3 (tests/cli/studio/catalog) touch
  different files from US1, but builds and test runs stay serialized through the tokens; the agent may do them in
  either order.

## Implementation strategy

MVP = US1 + its US4 proofs (the largest saving, the longest test). Then US2, then US3, each a separate commit with its
map and audit rows.
