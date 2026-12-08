# Tasks: Convert the CLI checks and helpers (MG-969)

**Input**: `specs/969-mg-969-convert-cli-checks/` (spec, plan, research, data-model, contracts/conversions.md, quickstart)
**Base**: MG-966 on the same branch. **Can start before MG-966 is implemented**: T001-T004 (reading the old files,
assertion maps, mutation case designs, base merge and fixture pins; no build) and T005 (source search part of the
removal proof). **Wait on MG-966 T003-T018** (registration helper, harness library, mutation driver): T006 onward.

Evidence folder: `specs/969-mg-969-convert-cli-checks/evidence/`. One commit per conversion: new program + registration
+ evidence + deletion of the old .py + its pending-list line in tools/repo_check/checks/no_python_tooling.cpp + its
program key in tests/r6/end_user_paths/honesty-reasons.json (both files serialized with MG-967 and MG-968 on the branch). Each registration names SUBJECT_HEADERS and
SUBJECT_LIBS resolved to real paths and targets from the plan's subject column; T019 records them in
contracts/conversions.md.

## Phase 1: Setup (no MG-966 dependency)

- [X] T001 [P] Write evidence/<stem>.assertion-map.md for the eight converted files (exact count read from each old file; floors from spec FR-001: adherence 17, album 42, analyze_all 13, cli_option 10, compose 17, r6_export 13, r6_version_json 30, midi_info 1; `guard:` lines per contracts/conversions.md)
- [X] T002 [P] Write evidence/<stem>.mutation-cases.txt designs: every planted case of the old checks (the export report's golden-item removal), one planted output defect per check through `mg_cli_mutant` (research R8: wrong exit code, dropped OK-relevant line, JSON field removed, file changed after a refused option, metre byte changed, version JSON value holding a path), a truncated SMF for the metre reader, and one `<group>-inv-<n>` case per assertion group
- [X] T003 `git merge main` and commit at once; record the base sha in evidence/README-base.txt and the sha256 of tests/fixtures/r6_export/*, tests/fixtures/album/* and docs/metrics/metric-registry.json in evidence/fixture-pins.txt (`cmake -E sha256sum`)
- [X] T004 [P] Draft the honesty-reasons edits in evidence/honesty-reasons.plan.md: keys leaving `python-checks` per conversion, the `midi-info` entry rewritten as a `match` on `cli\.generate_profile_metre_.*_check` (research R6)
- [X] T005 Removal proof part (a): `git grep -n mg_unittest_parallel -- tests cmake tools scripts CMakeLists.txt CMakePresets.json` into evidence/mg_unittest_parallel.removal-proof.txt with each hit classified (comment only); note the research-owned docs/lab/eng-support/tools/rp172_*.py mentions for the research message

## Phase 2: Foundational (needs MG-966 T003-T018 and a Release build)

- [X] T006 Build Release through the build token; `props-snapshot` of the 13 converted names and cli.generate_profile_metre_{jazz_waltz,celtic_jig,synthwave} from main's build into evidence/properties-main.txt
- [X] T007 tests/scripts/standins/cli_mutant.cpp (forwarding stand-in per research R8: `MG_MUTANT_REAL`, `MG_MUTANT` modes exit/drop-line/replace/json-drop/truncate; own `add_executable(mg_cli_mutant ...)` in tests/cli/CMakeLists.txt (outside any Python guard), links only mg_test_harness, not a test); used only by mutation cases

## Phase 3: User Story 3 - helpers (P2, smallest; proves the honesty-entry change)

- [X] T008 [US3] tests/scripts/midi_info.cpp (program midi_info on mg_core_tests; test-only SMF reader per research R4; prints `timesig=<metre>` then the information line only after every track was read; unreadable file prints `error: <reason>`, exit 1); register in tests/cli/CMakeLists.txt keeping names, DEPENDS and pass regex, removing the Python guard of the whole metre block; rewrite the `midi-info` honesty entry; mutation run; map-lint; delete midi_info.py and its pending line
- [X] T009 [US3] Removal proof part (b): search `ctest --show-only=json-v1` of the configured build for `mg_unittest_parallel` (0 hits) into the proof file; reword the comments at tests/CMakeLists.txt (unittest speed-up note) and tests/journeys/r6/journeys.cmake (start-failure note, point to the MG-966 subprocess helper); delete tests/scripts/mg_unittest_parallel.py and its pending line

## Phase 4: User Story 1 - legacy CLI checks (P1)

- [X] T010 [US1] tests/scripts/analyze_all_check.cpp (default 39 metrics, `--all` one entry per registry metric with the same shape, ids equal, `metricCount` equal, same keys in the same order on a second run, flag-first form equal; prints `analyze_all_check: OK metrics=<n>`); register in tests/cli/CMakeLists.txt keeping FIXTURES_REQUIRED cli_song; evidence; delete the .py
- [X] T011 [US1] tests/scripts/r6_export_report_check.cpp (two exports with `--no-audio`; golden equality naming missing and extra items; byte-identical reports; manifest sha256 of the report via mgh::sha256File; musicxmlStructure checked; `export_report:` and sorted `export_drop:` lines; in-memory removal of each golden item detected; `--write-golden` developer mode); register keeping the pass regex; evidence; delete the .py
- [X] T012 [US1] tests/scripts/adherence_cli_check.cpp (offline song generation, JSON and MGL briefs, matching brief no hard violation, mismatches for tempo/key/excluded role with region, refusal exit codes 2/3/4/5, file sha256 unchanged; 240 s per call); register in tests/brief_adherence.cmake keeping TIMEOUT 300; evidence; delete the .py
- [X] T013 [US1] tests/scripts/cli_option_check.cpp (modes `legacy|ws` x `needs-value|unknown`; exit 2 naming the option, near-match hint, nothing written, workspace byte-identical, documented forms still work); register the two legacy names in tests/cli/CMakeLists.txt and the two ws names in tests/workspace_cli.cmake keeping TIMEOUT 600 and ENVIRONMENT; evidence; delete the .py
- [X] T014 [US1] tests/scripts/r6_version_json_check.cpp (research R7: field set, identical objects per tree, plain --version unchanged, extra-argument exit 2, no path separator or user name in values, provenance script outside git / clean / -dirty with `MG_GIT` or the search path and the same isolation variables, bundle manifest `build`); register in tests/playback/CMakeLists.txt keeping TIMEOUT 300 and both ENVIRONMENT additions; evidence; delete the .py

## Phase 5: User Story 2 - workspace CLI checks (P1)

- [X] T015 [US2] tests/scripts/compose_cli_check.cpp (refusals with nothing written, compose `--form A:8,B:8` one round, JSON report stages, review stop, zero provider calls, draft-branch proposal, main unchanged, `export --branch` MIDI, text form); register in tests/revision_route.cmake under `MIDIGENESIS_BUILD_QT` keeping TIMEOUT 600 and ENVIRONMENT; evidence; delete the .py
- [X] T016 [US2] tests/scripts/album_cli_check.cpp (every step of the old check; manifest SHA-256 via mgh::sha256File; reopen round trip with canonical album bytes unchanged; refusals); register in tests/workspace_cli.cmake keeping RUN_SERIAL and ENVIRONMENT; evidence; delete the .py

## Phase 6: Polish

- [X] T017 `props-snapshot` of the branch and `props-compare` (no ADDED names); recompute fixture hashes against evidence/fixture-pins.txt; commit both snapshots
- [X] T018 Run quickstart step 4 plus `governance.qt_free_core`; full Release ctest after the final `git merge main` (group-level). Outcome: targeted tests under cycle-time rule 2 (owner 2026-12-07) in place of the full Release run: own 75/75, governance/docs 326/333 then the 7 load failures 7/7 on rerun, touched areas 890/891 then core.r7_stats_validate 1/1 on rerun.
- [X] T019 Update quickstart.md / contracts/conversions.md where implemented command lines differ (before the gate only); send research the note about the rp172 tools mentioning the removed helper

## Dependencies

- T001-T005: no dependency (start now). T006+: MG-966 T003-T018; T007 before every mutation run (T008-T016).
- Conversions run sequentially (shared CMake files, pending list, honesty-reasons.json); T013 touches two CMake files.

## Parallel examples

- T001, T002 and T004 per file; T005 independent.

## Implementation strategy

MVP: T008 (smallest, proves the honesty edit) and T010; then the rest of US1, then US2; removal T009 any time after T006.
