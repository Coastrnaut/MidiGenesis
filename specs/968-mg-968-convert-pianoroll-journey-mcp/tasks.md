# Tasks: Convert the piano-roll and journey oracles and the MCP checks (MG-968)

**Input**: `specs/968-mg-968-convert-pianoroll-journey-mcp/` (spec, plan, research, data-model, contracts/conversions.md, quickstart)
**Base**: MG-966 on the same branch. **Can start before MG-966 is implemented**: T001-T003 (reading the old files,
assertion maps, mutation case designs; no build). **Wait on MG-966 T003-T018** (helper, harness library with the
interactive Session, mutation driver): T004 onward.

Evidence folder: `specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/`. One commit per conversion: new test +
registration + evidence + deletion of the old .py + its pending-list line in tools/repo_check/checks/no_python_tooling.cpp
+ its program key removed from the `python-checks` entry of tests/r6/end_user_paths/honesty-reasons.json
(`governance.r6_test_honesty` treats a key with no test as a defect); T007 adds `mcp_adversarial_fixture.cmake` to the
`cmake-scripts` entry (new pass-pattern test) (all serialized with MG-967 and MG-969 on the branch).

## Phase 1: Setup (no MG-966 dependency)

- [X] T001 [P] Write evidence/<stem>.assertion-map.md for the six test files and the generator (exact count by reading each file; floors from spec FR-001: drums 8, keyboard 7, journey checker 12, process journey 8, end-to-end 6, interactive 4; `guard:` lines: old `Python3_EXECUTABLE`/`Python3_FOUND`/`MIDIGENESIS_BUILD_QT AND Python3_FOUND AND TARGET midigenesis_ws`, new without the Python part)
- [X] T002 [P] Write evidence/<stem>.mutation-cases.txt designs: planted dumps (one wrong lane label, one wrong gm name, one wrong channel flag; one wrong keyboard label, one wrong black flag per convention), every defect class of the journey self-test, a changed oracle byte for the process journey, the buffering stand-in for the interactive check, a failing step and a missing `MThd` for the end-to-end check, a one-byte fixture change for the freshness test; plus one `<group>-inv-<n>` case per assertion group of each map (inverted condition, FR-004)
- [X] T003 `git merge main` and commit at once; record the base sha in evidence/README-base.txt and the sha256 of every pinned fixture (tests/fixtures/round5_journeys/oracles/*, tests/fixtures/mcp/fuzz/adversarial.jsonl, tests/fixtures/pianoroll/*) in evidence/fixture-pins.txt (FR-003, FR-007)

## Phase 2: Foundational (needs MG-966 T003-T018 and a Release build)

- [X] T004 Build Release through the build token; `props-snapshot` of the seven names from main's build into evidence/properties-main.txt

## Phase 3: User Story 1 - piano-roll oracles (P1)

- [X] T005 [US1] tests/scripts/pianoroll_drums_oracle.cpp (program pianoroll_drums_oracle; GM1 47-name table copied verbatim, notes 35..81, others "Note N", percussion flag rule; input from `<runner> --program pianoroll_drums_check --dump` or `--dump-file`; prints `drums oracle: <n> values compared, <m> mismatches`, exit 1 when m > 0 or n != 384); register in tests/pianoroll.cmake (same name, pass line, TIMEOUT 300; ALLOW_LINKS none; SUBJECT include/midigenesis/pianoroll/*); mutation run with the .py present; map-lint; delete the .py
- [X] T006 [US1] tests/scripts/pianoroll_keyboard_oracle.cpp (NAMES table, black pitch classes {1,3,6,8,10}, octave label `p / 12 + (m - 5)` for m in {3,4,5}; 768 values); same registration and evidence steps; delete the .py

## Phase 4: User Story 3 - MCP checks and fixture generator (P1)

- [X] T007 [US3] tests/scripts/mcp_adversarial_fixture.cmake (writes the fixture lines from the same templates; `-DOUT=` developer mode; `-DWORK=` freshness mode comparing with tests/fixtures/mcp/fuzz/adversarial.jsonl byte for byte and printing `adversarial fixture fresh: OK lines=<n>`); confirm old and new generator outputs are identical; add `mcp.adversarial_fixture_fresh` to tests/mcp/CMakeLists.txt (TIMEOUT 60) with a planted one-byte change in its mutation set; delete mcp_adversarial_fixture.py
- [X] T008 [US3] tests/scripts/standins/mcp_buffering_standin.cpp (program on mg_core_tests: reads all stdin to EOF, then answers) for mutation cases only
- [X] T009 [US3] tests/scripts/mcp_interactive_check.cpp (mgh::Session; initialize then tools/list with stdin open, 15 s per reply; prints `mcp_interactive: OK`); register in tests/mcp/CMakeLists.txt keeping name and pass line; evidence; delete the .py
- [X] T010 [US3] tests/scripts/mcp_end_to_end.cpp (both eras' steps as in the old docstring; 30 s per reply; export.midi checks `MThd` and SHA-256 with mgh::sha256Hex; optional transcript argument; stdin closed then exit 0 promptly; prints `mcp_end_to_end: OK (...)`); register keeping TIMEOUT 300; evidence; delete the .py

## Phase 5: User Story 2 - journey oracles (P1)

- [X] T011 [US2] tests/scripts/round5_journey_oracles.cpp (all rules of check_record/check_set; Python canonical text per research R1; `--self-test` planting each old defect class on records built at run time; prints the two old pass lines); register both names in tests/round5_journeys.cmake (TIMEOUT 120 each; fixture folder argument); evidence; delete the .py
- [X] T012 [US2] tests/scripts/round5_cli_journey.cpp (create, album set, add-track x4 shuffled, sequence preview, stale apply exit 7, apply, arc check, metrics, export with file hashes and manifest hashes; record per mg.round5.journey/1 with the same redaction; text compare with oracles/cli_album_process.json; `--write-oracles DIR`); register keeping RUN_SERIAL, TIMEOUT 300, ENVIRONMENT; evidence; delete the .py

## Phase 6: Polish

- [X] T013 `props-snapshot` of the branch and `props-compare` with ADDED=`mcp.adversarial_fixture_fresh`; commit both snapshots; recompute the pinned-fixture hashes and require them equal to evidence/fixture-pins.txt (FR-007)
- [X] T014 Run quickstart step 4 plus `governance.qt_free_core`; full Release ctest after the final `git merge main` (group-level). Outcome: targeted tests under cycle-time rule 2 (owner 2026-12-07) in place of the full Release run: own 75/75, governance/docs 326/333 then the 7 load failures 7/7 on rerun, touched areas 890/891 then core.r7_stats_validate 1/1 on rerun.
- [X] T015 Update quickstart.md / contracts/conversions.md where implemented command lines differ (before the gate only)

## Dependencies

- T001-T003: no dependency (start now). T004+: MG-966 T003-T018 (T009/T010 need the Session helper).
- Conversions sequential on the shared CMake files and pending list; T008 before T009's mutation run.

## Parallel examples

- T001 and T002 per file; T005 and T006 touch the same CMake file, so run them one after the other.

## Implementation strategy

MVP: T005-T006 (no Qt, no interactive I/O) prove the flow; then the generator and MCP checks; journey checker last.
