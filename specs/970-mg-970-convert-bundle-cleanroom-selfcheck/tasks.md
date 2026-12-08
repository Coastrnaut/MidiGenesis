# Tasks: Convert the bundle, clean-room, self-check and reproduce harnesses to C++/CTest (MG-970)

**Input**: Design documents from `specs/970-mg-970-convert-bundle-cleanroom-selfcheck/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/hb-common.md, contracts/converted-tests.md,
quickstart.md

**Tests**: the converted programs are the tests. Proof tasks (assertion map, mutation run, property comparison, fixture
hashes) are required by FR-005..FR-010 and are listed per file.

**Ordering rule (FR-007, FR-010)**: for every old file, the C++ program, its assertion map and its mutation log land
in the same commit that deletes the old file. Never delete an old file before its mutation run has passed.

**Gating**: US1 needs MG-966 on the branch and MG-908, MG-910 on main. US2 also needs MG-953 and MG-954 on main.

**Status note (2026-12-08, slot 3, group HB branch feat/mg-970-971-973-harnesses)**: the shared Phase 2 code landed with
MG-971/MG-973 on this branch: tests/r6/hb/hb_evidence.{h,cpp} (T005), hb_pipeline_root.{h,cpp} (T006), the
`hb_test_support` library in tests/r6/hb/hb.cmake (T008), built and used by 25 converted programs (T009); T001 is the
merge of main at 7c86ae47c (MG-954 part 2, cfa92d174, now on the branch). Open: T002-T004 (fixture hashes, props,
recount), T007 (hb_zip), US1 T010-T018 (bundle and self-check, six programs), US2 T019-T025 (clean-room and reproduce;
MG-954's reproduce --track, reproduce_track.h and equiv_classes.h are now on main, so nothing in US2 is gated any
more), US3 T026-T029 and Polish. tests/r6/pipeline/reproduce/test_reproduce.py stays (its importer test_release.py is
removed by MG-971 on this branch, so T025's keep condition is met once reproduce.cpp lands).

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Run `git merge main`, commit the merge, and confirm MG-966 is present: tests/harness/harness.cmake (`mg_r7_converted_test`, `mg_test_harness`), tests/harness/mutation_driver.cmake, tests/governance/r7/test_oracle_allowlist.cmake
- [x] T002 Record the sha256 of every pinned fixture (tests/r6/pipeline/bundle/golden-manifest.json, tests/r6/pipeline/cleanroom/compare-golden.json, tests/r6/pipeline/selfcheck/planted-report.json, tests/r6/pipeline/bundle/fixture-run/**) with `cmake -E sha256sum` into specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/fixtures-sha256.txt (section "before")
- [ ] T003 Take the main property snapshot of the twelve names with `cmake -DMODE=props-snapshot -DREGEX="^governance\.r6_(bundle|cleanroom|selfcheck|reproduce)_" -P tests/harness/mutation_driver.cmake` into specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/props-main.txt (chore C31: retake after every later `git merge main`)
- [x] T004 Recount the assertion sites of the nine old files with the MG-970 counting rule and write specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/inventory.txt; each map later declares max(recount, spec inventory)

## Phase 2: Foundational (HB shared test code, blocks every story and MG-971..973)

- [x] T005 Create tests/r6/hb/hb_evidence.h and tests/r6/hb/hb_evidence.cpp: `Bins parseBins(argc, argv)` and `EvidenceRun runEvidence(bins, args, root, cwd, timeout = 900 s)` running `mg_evidence <args> --root <root>` through `mgh::run`, parsing stdout with the HA JSON reader (`doc` empty when stdout is not JSON), and `contentRoot(runFolder)` per contracts/hb-common.md
- [x] T006 Create tests/r6/hb/hb_pipeline_root.h and tests/r6/hb/hb_pipeline_root.cpp: class `PipelineRoot(ids, deps, const Bins*, evidenceBuild, git)` building the planted root as pipeline_plant.py and runner/plant.py do (entries subset of fixtures/entries.md, fixture analyses, slot binaries under bin/release with the planted evidence-build record, registry, scratch git), frozen with the `mg_evidence freeze write` subprocess as setup only; destructor removes read-only files as tmpclean.py
- [x] T007 [P] Create tests/r6/hb/hb_zip.h and tests/r6/hb/hb_zip.cpp: test-only reader of stored zip entries (name bytes, flag bits incl. UTF-8, method, DOS date/time, external attributes, bytes; non-stored entries reported unsupported); no product zip code
- [x] T008 Add the `hb_test_support` static library (tests/r6/hb/*.cpp, linking only `mg_test_harness`, include path tests/harness and tests/r6/hb, no product target) in tests/r6/hb/hb.cmake included from tests/r6/experiments.cmake; converted programs link it only through `ALLOW_LINKS hb_test_support` so `governance.r7_test_oracle_allowlist` sees it
- [x] T009 Configure and build the Release slot through the build token (`cmake -P cmake/build_token.cmake -- ... cmake --build --preset agent-ninja-release`) and fix compile errors in tests/r6/hb/

**Checkpoint**: HB shared code builds; nothing registered yet.

## Phase 3: User Story 1 - bundle and self-check guards keep their verdicts (P1) MVP

**Goal**: the six bundle and self-check CTests run C++ programs that call `mg_evidence bundle|bundle verify|selfcheck` as subprocesses, with unchanged names, properties and verdicts.
**Independent Test**: `ctest -R "^governance\.r6_(bundle|selfcheck)_"` -> 6 pass, each with its OK line; mutation-bundle.log and mutation-selfcheck.log show every case failing on both sides.

- [x] T010 [P] [US1] Write tests/r6/pipeline/bundle/bundle_canonical.cpp (9 sites): canonical bundle assertions via hb_zip against golden-manifest.json content part; volatile-key, ISO and absolute-path constants pinned as `equivalent` rows; planted edited copy must fail
- [x] T011 [P] [US1] Write tests/r6/pipeline/bundle/bundle_verify.cpp (10 sites): changed, removed and added entry, wrong root, absent bundle, text file, no manifest, each with the old expected code
- [x] T012 [P] [US1] Write tests/r6/pipeline/bundle/bundle_volatile_split.cpp (7 sites): environment-part fields as hand-written constants; planted volatile key in the content part must fail
- [x] T013 [P] [US1] Write tests/r6/pipeline/selfcheck/selfcheck_planted.cpp (2 sites, loop over every defect of planted-report.json), selfcheck_postflight.cpp (6 sites) and selfcheck_preflight.cpp (11 sites; the outbound probe child stays the Python fixture run as a subprocess, T4)
- [x] T014 [US1] Switch the six registrations in tests/r6/experiments.cmake in place inside the same `if(Python3_FOUND)` block: `mg_r7_converted_test(...)` with subject, `ALLOW_INCLUDES` tests/harness and tests/r6/hb, `ALLOW_LINKS hb_test_support`, `OLD_HARNESS`, `FIXTURES`; `add_test` name and `set_tests_properties` copied from props-main.txt; command per contracts/converted-tests.md
- [x] T015 [US1] Write the six assertion maps specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_bundle_canonical.md, map-test_bundle_verify.md, map-test_bundle_volatile_split.md, map-test_selfcheck_planted.md, map-test_selfcheck_postflight.md, map-test_selfcheck_preflight.md (HA format, one row per site, kind exact|equivalent) and run `-DMODE=map-lint` on each
- [x] T016 [US1] Write specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/mutation-bundle.cases and mutation-selfcheck.cases (every planted case plus one inverted condition per assertion group, reached through inputs, a mirrored subtree in the work folder or a stand-in subject; research R7) and run `-DMODE=run` with old and new side into mutation-bundle.log and mutation-selfcheck.log; every case fails on both sides, baselines pass
- [x] T017 [US1] Build and run `ctest -R "^governance\.r6_(bundle|selfcheck)_"` through the build token; 6 pass
- [x] T018 [US1] In one commit per area delete tests/r6/pipeline/bundle/test_bundle_*.py and tests/r6/pipeline/selfcheck/test_selfcheck_*.py with their programs, maps and logs; keep selfcheck_common.py (imported by tests/evidence/registry/oracle.py); update tests/r6/end_user_paths/honesty-reasons.json (add the new program names, drop the deleted file names)

**Checkpoint**: US1 complete and independently green.

## Phase 4: User Story 2 - clean-room and reproduce guards keep their verdicts (P1)

**Goal**: the two clean-room and four reproduce CTests run C++ programs calling `mg_evidence cleanroom|reproduce`.
**Independent Test**: `ctest -R "^governance\.r6_(cleanroom|reproduce)_"` -> 6 pass; mutation logs show both sides failing every case.

- [x] T019 [P] [US2] Write tests/r6/pipeline/cleanroom/cleanroom_compare.cpp (11 sites, compare-golden.json via HA canonical JSON) and cleanroom_planted_diff.cpp (14 sites, each planted diff class)
- [x] T020 [P] [US2] Write tests/r6/pipeline/reproduce/reproduce.cpp (30 sites shared) with mode argument rebuilds|planted_difference|timing_tolerated|wrong_build; the rebuilds mode uses a stand-in reproduce printing `differs` as its planted failing case
- [x] T021 [US2] Switch the six registrations in tests/r6/experiments.cmake in place (same block, properties from props-main.txt, mode as first program argument for reproduce)
- [x] T022 [US2] Write evidence/map-test_cleanroom_compare.md, map-test_cleanroom_planted_diff.md, map-test_reproduce.md in specs/970-mg-970-convert-bundle-cleanroom-selfcheck/ and lint each
- [x] T023 [US2] Write and run evidence/mutation-cleanroom.cases and mutation-reproduce.cases into the matching .log files; every case fails on both sides
- [x] T024 [US2] Build and run `ctest -R "^governance\.r6_(cleanroom|reproduce)_"` through the build token; 6 pass
- [x] T025 [US2] Delete tests/r6/pipeline/cleanroom/test_cleanroom_*.py and cleanroom_common.py with the last clean-room program in one commit; keep tests/r6/pipeline/reproduce/test_reproduce.py until MG-971 converts test_release.py (its last importer) and record that in the map header; update honesty-reasons.json

## Phase 5: User Story 3 - provably equivalent, no gap (P1)

**Goal**: the proof set for all nine files is complete and the governance checks pass.
**Independent Test**: `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`, `governance.r6_test_honesty` pass; props-compare reports `properties: OK tests=12`.

- [ ] T026 [US3] After the last `git merge main`, retake evidence/props-main.txt from main (C31), take evidence/props-branch.txt on the branch and run `-DMODE=props-compare`; zero differences for the twelve names
- [x] T027 [US3] Record the "after" fixture hashes in evidence/fixtures-sha256.txt; identical to "before"
- [ ] T028 [US3] Run `ctest -R "^governance\.(r7_test_oracle_allowlist|r7_tests_no_holdout_names|r7_harness_mutation_driver|r6_test_honesty)$"` through the build token; all pass
- [x] T029 [US3] Confirm every map declares max(recount, inventory) sites and the total is at least 100 (SC-002); list it in evidence/inventory.txt

## Phase 6: Polish

- [x] T030 Grep the new sources for `tools/evidence`, `mg_evidence_lib`, holdout folder names and user home paths (prune out/r6-holdout first); none found
- [ ] T031 Run the full Release ctest through the build token after the final `git merge main` and keep the log under the slot (not committed); report per feature

## Dependencies

- Phase 1 -> Phase 2 -> US1 and US2 (independent of each other once Phase 2 is done; US2 also waits on MG-953/954) -> US3 -> Polish.
- MG-971, MG-972 and MG-973 depend on Phase 2 (tests/r6/hb).

## Parallel execution

- T007 beside T005/T006. US1: T010, T011, T012, T013 in parallel (different files). US2: T019 and T020 in parallel.

## Implementation strategy

MVP = Phase 1, Phase 2 and US1 (bundle and self-check, gated only by MG-908/910). US2 follows when MG-953/954 are on
main. US3 closes the proof for the whole feature.

Implementation notes (2026-12-08, slot-3, branch feat/mg-970-harnesses-2):
- T007: hb_zip also writes stored archives (the verify and planted-diff tests plant edited zips, which the old side wrote
  with zipfile); hb::pyDumps gained the ensure_ascii=False form for BCN-006.
- T010-T013 site counts follow the recount in evidence/inventory.txt (volatile split 9, clean-room compare 16, self-check
  planted 3); every map declares max(recount, spec inventory). The "planted edited copy must fail" cases of T010/T012 are
  the mutation cases (bundle-inv-1 golden edit, fixture-inv-1 planted pid).
- T013: selfcheck_planted loops over the rows of the pinned planted-report.json (defect, expected_check); the planting is
  hand-written per defect name. SPR-006 checks the observer record of the migrated subject (MG-908 FR-006 deliberate
  difference: samples taken, no observer error) instead of the old poller's interval_ms; recorded as `equivalent`.
- T019: the four C43 preset sites called evidence.py's cleanroom_presets in process; they are re-expressed as the
  hand-written C43 rule applied to the committed CMakePresets.json (`equivalent` rows); the MG-953 cross-tool byte
  comparison becomes a two-run byte comparison (CRC-016, `equivalent`).
- T014/T021: the registrations sit inside `if(TARGET mg_evidence)` in the same Python3_FOUND block (recorded guard change);
  the unused `_mg_r6x_evidence` list is gone with its last users.
- T018/T025 scope: tests/r6/r7/cleanroom_check.py imports cleanroom_common.py and test_cleanroom_planted_diff.py,
  tests/r6/r7/reproduce_check.py imports test_reproduce.py and tests/evidence/registry/oracle.py imports
  selfcheck_common.py, so those four files stay (no longer registered as CTests, dropped from honesty-reasons.json);
  the deleted harnesses are the three bundle, the three self-check and test_cleanroom_compare.py.

- T016/T023 (2026-12-08): logs are written as `mutation-<area>-log.txt` because `*.log` is gitignored; bundle 15, selfcheck 16, cleanroom 12, reproduce 14 cases, all agree.
- T018/T025 (2026-12-08): files kept because importers remain, removed when the last importer goes: selfcheck_common.py (tests/evidence/registry/oracle.py), cleanroom_common.py and test_cleanroom_planted_diff.py (tests/r6/r7/cleanroom_check.py), test_reproduce.py (tests/r6/r7/reproduce_check.py), test_release.py (tests/r6/r7/release_check.py), pipeline_plant.py (the kept files).
- T027: twelve fixtures re-hashed, identical. T029: total 108 (floor 100). T030: git grep of the new sources finds none of the banned literals.
