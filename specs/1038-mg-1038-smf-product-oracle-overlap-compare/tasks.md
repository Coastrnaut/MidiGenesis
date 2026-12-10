# Tasks: SMF product/oracle overlap compare and program-change rule (MG-1038)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/smf-contract-tool.md
**Tests**: required (test-first; expectations and planted values committed before code).
**Order**: Phase 1-2 may run now; Phase 3 onwards waits for the lead's word that MG-1025 (S12, `src/midi/smf.cpp` I/O)
has landed, then merges it before any edit of `src/midi/smf.cpp`.

## Phase 1: Setup

- [X] T001 Create `tests/export/smf_contract/` with `cases.txt` (case name, mode, input, expected file) and a README paragraph at the top of `tests/export/smf_contract/cases.txt` naming the rule sources (spec FR-001, FR-004)

## Phase 2: Foundational (expectations before code)

- [X] T002 [P] Write hand-computed overlap expectations from FR-001 in `tests/export/smf_contract/expected/overlap_basic.txt`, `overlap_unison.txt`, `overlap_none.txt` (abutting), `overlap_chain.txt`, `overlap_cross_track.txt` (two tracks, pitch 60 overlapping across tracks: no rewrite) (oracle note lines after export plus the report lines; unison 0-1 and 2-240)
- [X] T003 [P] Write channel/control expectations from FR-004/FR-005 in `tests/export/smf_contract/expected/channels.txt` (per track: channel, tick-0 program for Bass 33 and Keys 0, none for Drums, CC64 127@0 and 0@1920, bends 8191@0 -8192@480 0@960, program 5@1920 on Keys only) and round-trip lines in `tests/export/smf_contract/expected/channels_roundtrip.txt`
- [X] T004 [P] Write import expectations for MG-1037 fixtures in `tests/export/smf_contract/expected/import_*.txt` (ac02_vel0_off, ac02_unmatched_off, ac02_missing_off, t4, t5, g14_plain, g14_running, g09, g10a): note lines at 480 PPQ and warning lines
- [X] T005 [P] Write refusal expectations in `tests/export/smf_contract/expected/refusals.txt` (fixture, code, offset equal to the oracle's) and allowed differences with reasons in `tests/export/smf_contract/expected/offsets.txt`
- [X] T006 Write planted wrong expectations in `tests/export/smf_contract/planted/` (overlap new end 240, a missing report line, import velocity 100 for the 90 note, a drum program change, an offset off by one)
- [X] T007 Commit inputs (WIP) before code

## Phase 3: User Story 1 - overlaps (P1)

**Independent test**: `export.smf_contract` overlap rows pass; planted overlap rows are rejected.

- [X] T008 [US1] Add `smf_contract_tool` (`MG_TEST_MAIN_ARGS`, links mg_core only) with `export <case> OUT.mid` building the overlap cases in code and printing `SmfExportReport` lines or `no rewrites` in `tests/export/smf_contract/smf_contract_tool.cpp`
- [X] T009 [US1] Register `mg_test_program(mg_core_tests smf_contract_tool ...)` and CTest `export.smf_contract` (TIMEOUT 300, judged by exit code) in `tests/export/smf_contract/CMakeLists.txt`; add one include line in `tests/CMakeLists.txt`
- [X] T010 [US1] Write the driver `tests/export/smf_contract/SmfExportContract.cmake`: export each case, run `mg_oracle_smf --tuples`, turn the JSON into note lines, compare with expected and report lines; reject planted rows

## Phase 4: User Story 2 - import compare (P1)

**Independent test**: import rows equal oracle tuples and expected warnings.

- [X] T011 [US2] Add `import FILE` (sorted note lines at 480 PPQ by the exact rule, warning lines) in `tests/export/smf_contract/smf_contract_tool.cpp`
- [X] T012 [US2] Driver: compare product lines with oracle lines (multiset) and with the expectation files, flags mapped per FR-003, in `tests/export/smf_contract/SmfExportContract.cmake`

## Phase 5: User Story 3 - channels and programs (P1)

- [X] T013 [US3] Add the `channels` case and `roundtrip <case>` mode in `tests/export/smf_contract/smf_contract_tool.cpp`
- [X] T014 [US3] Driver: compare `mg_oracle_smf --dump` events per track with `expected/channels.txt` and the round trip with `expected/channels_roundtrip.txt` in `tests/export/smf_contract/SmfExportContract.cmake`

## Phase 6: User Story 4 - refusal offsets (P2, after MG-1025)

- [X] T015 [US4] Append ` at offset N` to every refusal message of `readSmf`/`readVlq` (codes unchanged; limit offsets per Clarifications) in `src/midi/smf.cpp`
- [X] T016 [US4] Add `read FILE` in `tests/export/smf_contract/smf_contract_tool.cpp` and the refusal comparison with `expected/refusals.txt` and `expected/offsets.txt` in `tests/export/smf_contract/SmfExportContract.cmake`

## Phase 7: Polish

- [X] T017 Build through the build token (agent-ninja-release, -j 8, below normal)
- [ ] T018 Run through the test token: `export.smf_contract`, `oracle.smf_contract`, SMF/golden/regression tests (`-R "smf|midi|golden|regression"`), `^(governance|docs)\.`; confirm no golden byte change (FR-009)
- [ ] T019 Record results in `specs/1038-mg-1038-smf-product-oracle-overlap-compare/quickstart.md` and commit

## Dependencies

T001 → T002..T005 (parallel) → T006 → T007 → US1 → US2 → US3 → US4 (needs MG-1025 merged) → T017..T019.
US1-US3 touch only tests/ and may start once the lead releases implement; US4 is the only product edit.

## Implementation strategy

MVP: US1 (overlap rule evidence for AC03). Then US2 (S-1 product side), US3 (AC06), US4 (offsets).

## Phase 8: Convergence

- [ ] T020 Print the overlap rule text (FR-001 sentence) once in the export.smf_contract log beside the before/after lists, in `tests/export/smf_contract/SmfExportContract.cmake`, per US1/AC4 (partial)
