# Tasks: Cadence on the ensemble and previewed against the section harmony (MG-2362)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harmony-apply-cadence.md
**Feature CTest regex**: `^backlog\.r8_089\.ac0[12]$` (targeted with `^test_mcp_harmony$`, `^governance\.interface_index$`
and the MCP suite `^(test_mcp_|core\.mcp)`)
**Planted faults** (each must turn a test red):
- PF-1: ensemble reading taken from the chord track instead of the notes -> ac01 fails (HC expected, authentic seen).
- PF-2: preview stores a candidate -> ac02 fails (candidate count grows, `candidate_id` present).
- PF-3: `goal_met` compares the ensemble subtype instead of the planned cadence -> ac02 fails.
- PF-4: MG-188 behaviour (no `cadence` field) -> both fail.

## Phase 1: Setup

- [X] T001 Register `mg_add_backlog_qtest(backlog.r8_089.ac01 mg2362_harmony_cadence_check qt/mg2362_harmony_cadence_check.cpp)` in tests/qt/CMakeLists.txt with `target_link_libraries(mg2362_harmony_cadence_check PRIVATE mg_mcp)`, and `add_test(NAME backlog.r8_089.ac02 COMMAND mg_qt_tests mg2362_harmony_cadence_check previewAgainstGoal)` with the same environment and TIMEOUT 300 (ac01 runs `ensembleCadence`); create the program skeleton using tests/support/mcp_workspace_fixture.h. (reader tick00, 2026-12-24: tests/qt/CMakeLists.txt:138-146, tests/qt/mg2362_harmony_cadence_check.cpp:10; backlog.r8_089.ac01 and ac02 Passed in gate 2)

## Phase 2: Foundational

- [X] T002 Declare `struct HarmonyCadenceRow` (fields of data-model.md: "planned {before, after} (authentic | half | plagal | deceptive | none)", "ensemble ... (PAC | IAC | HC | DC | PC | none | unknown)", "goal ... | null", "At most 64 rows; `truncated` bool") and `harmonyCadenceRows(const mgl::Project& before, const mgl::Project& after, const std::string& harmony)` in include/midigenesis/analysis/harmony_cadence_rows.h (new, Qt-free). (reader tick00, 2026-12-24: include/midigenesis/analysis/harmony_cadence_rows.h:19, :32, :46)
- [X] T003 Implement section spans from `Document::sections` (order and `bars`), the touched set (sections whose `harmony` names the revised harmony), and `toJson` in src/analysis/harmony_cadence_rows.cpp (new). (reader tick00, 2026-12-24: src/analysis/harmony_cadence_rows.cpp:71-91, JSON :100-123)

## Phase 3: User Story 1 - the cadence the ensemble plays (P1)

- [X] T004 [US1] Write `ensembleCadence` in tests/qt/mg2362_harmony_cadence_check.cpp: planted project (chord track ends section A on V-I; bass and pad play IV then V over the last two beats, so the MG-1985 reading sees a change into V) -> row A planned.before authentic, ensemble.before HC, agrees.before false; revising bar 3 gives notes_changed false with the note "notes unchanged: regenerate to hear the revision"; a silent section end gives unknown with reason "silent" (PF-1, PF-4). (reader tick00, 2026-12-24: tests/qt/mg2362_harmony_cadence_check.cpp:62, :103-112; backlog.r8_089.ac01 Passed in gate 2)
- [X] T005 [US1] Fill planned (roman numerals of the last two `ChordEvent`s starting inside the section, `theory::classifyCadence` + `theory::cadenceName`; fewer than two -> none) and ensemble (`sectionCadences`, include/midigenesis/analysis/section_cadence.h; subtype and reason) for before and after, `agrees` by the mapping PAC/IAC->authentic, HC->half, PC->plagal, DC->deceptive, none->none, unknown never, and `notes_changed` in src/analysis/harmony_cadence_rows.cpp. (reader tick00, 2026-12-24: src/analysis/harmony_cadence_rows.cpp:31, :43-61, :74-75, :119)
- [X] T006 [US1] Call `harmonyCadenceRows(target project, candidate project, name)` in `apply` (src/mcp/tools/harmony_tools.cpp ~303) after `createCandidate`, add `cadence`, `truncated` and `cadence_note` ("cadence readings are descriptive (planned: chord numerals; ensemble: all pitched parts together), not a quality judgement") to the result and to the output schema (~455) as optional properties. (reader tick00, 2026-12-24: src/mcp/tools/harmony_tools.cpp:333-336, schema :492-496)

## Phase 4: User Story 2 - preview against the section harmony (P1)

- [X] T007 [US2] Write `previewAgainstGoal` in tests/qt/mg2362_harmony_cadence_check.cpp: harmony declares `CADENCE authentic`; previewing last bar I -> vi gives goal authentic, planned.after deceptive, goal_met {true,false}; `preview: true` leaves the session's candidate count unchanged and the result has no `candidate_id`; a harmony without a goal gives goal null and goal_met null; `CADENCE authentic AT 2` is read at bar 2; a locked bar is refused with `mcp.harmony.locked_bar` before any preview (PF-2, PF-3); a harmony with two goals uses the last one. (reader tick00, 2026-12-24: tests/qt/mg2362_harmony_cadence_check.cpp:63, :169, :181; backlog.r8_089.ac02 Passed in gate 2)
- [X] T008 [US2] Add `goal` and `goal_met` from `HarmonyStmt::cadences` (`CadenceGoal{type, bar}`, include/midigenesis/mgl/ast.h:122; the last goal of the harmony) in src/analysis/harmony_cadence_rows.cpp. (reader tick00, 2026-12-24: src/analysis/harmony_cadence_rows.cpp:54, :73, :117-118)
- [X] T009 [US2] Add the `preview` input (boolean, default false) to `harmony.apply` in src/mcp/tools/harmony_tools.cpp: copy the target project from `resolveTarget`, run `mgl::applyTransaction` on the copy (include/midigenesis/mgl/transaction.h:102), refuse a failed receipt as the candidate path would, never call `createCandidate`; return the preview fields of contracts/harmony-apply-cadence.md; move `candidate_id` and `revision` out of the output schema's required list and say "present unless preview" in their descriptions. (reader tick00, 2026-12-24: src/mcp/tools/harmony_tools.cpp:338-360, :489, :492-493)

## Phase 5: Polish

- [X] T010 Regenerate tests/resources/generated/reference/interfaces/interface-index.json (harmony.apply schema) and any MCP tool catalog golden that lists harmony.apply's schema. (reader tick00, 2026-12-24: governance.interface_index Passed in gate 2, suite 100% passed)
- [X] T011 Run the targeted tests through the test pool (quickstart.md) with the existing `test_mcp_harmony`; record that no metric value, registry row or CHART input changed and that the MG-753 checkers were not touched. (reader tick00, 2026-12-24: backlog.r8_089.ac01, ac02 and test_mcp_harmony Passed in gate 2 test-product.log; converge.md FR-005 records no metric or registry change)

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T006) -> US2 (T007-T009; T009 needs T006's result wiring) -> T010 -> T011.

## Parallel examples

T004 and T007 (two test functions in one file: write sequentially); T002 alongside T001.

## Implementation strategy

MVP = US1. No split (about 2.5 h). Nothing needs a research ruling.
