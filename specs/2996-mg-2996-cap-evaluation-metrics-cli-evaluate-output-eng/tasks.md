---
description: "Task list for MG-2996 evaluation output repetition"
---

# Tasks: MG-2996 Evaluation output: marked repeats and loop-filled length

**Input**: `specs/2996-mg-2996-cap-evaluation-metrics-cli-evaluate-output-eng/` (plan.md, spec.md, data-model.md, contracts/analyze-trace.md)

**Tests**: requested. **Feature CTest regex**: `^backlog\.mg_2996\.(ac01_marked_repeat_not_penalised|ac03_loop_filled_flagged|ac01_planted)$` | **Regression regex**: `^(cli\.studio_analyze_reports|core\.lead_repetition|core\.r6_studio_catalog_|governance\.interface_index)`

**Planted faults** (check program mode `planted`): (1) marked copies counted toward the looping run; (2) the developed variant flagged loop-filled; (3) the loop-filled song not flagged. Each must be rejected.

**Not planned (needs research or owner ruling)**: discounting marked repeats in CHART-read repetition metrics (`form.repeated_block_coverage`, `form.section_exact_repeat_share`, `development.repetition_balance`, `longform.repetition_balance`, `interval.longest_repeat`, `pitch.repeated_ratio`).

## Phase 1: Setup

- [x] T001 Add `rootEventsByMidiId(const Json& sidecar)` to `include/midigenesis/mgl/occurrences.h` and `src/mgl/occurrences.cpp`: `occurrence` key text before `@` ("" for untraced rows); refusal `occurrences.schema` when the schema is not `mg.export.occurrences/1`
- [x] T002 Add the `leadRepetition(const Composition&, const std::map<std::pair<int,std::size_t>, std::string>& rootEvents)` overload and the fields `markedBarCopies`, `distinctBars`, `loopFilled`, `traced` to `include/midigenesis/analysis/lead_repetition.h` (one-argument function unchanged)

## Phase 2: User Story 1 - written repeats are not called looping (P1, MG-2996a)

- [x] T003 [US1] In `src/analysis/lead_repetition.cpp`: one helper `markedCopyOf(bar, earlierBar)`: the bars are equal (MG-1264 key) and their notes' root events are equal pairwise and none is ""; a bar equal to the bar before is a marked copy when `markedCopyOf(bar, bar-1)`; marked copies break the looping run; `leadRepetitionJson` writes `traced`, `marked_bar_copies` only when traced
- [x] T004 [US1] `--trace FILE` in `src/cli/studio/studio_album_export.cpp` (analyze, lines 640-666): refuse `studio.usage.trace` without `--all`, on `midi_sha256` mismatch, or when any input note lacks a row (`positionNotes` of the input bytes -> midi_id -> (lane, onset, pitch) -> Composition track and note index); catalog entry at line 1432 and the params schema
- [x] T005 [US1] Write `tests/cli/studio_analyze_trace.cmake`: chart song with a one-bar pattern as 8 written passes (with trace: 0 `melody.looping`, 7 marked; without: 1 finding, output equal to the current analyze output); the same bar written out 8 times (1 finding with trace); refusals for each case of T004
- [x] T006 [US1] Register `backlog.mg_2996.ac01_marked_repeat_not_penalised` in `tests/cli/CMakeLists.txt` after line 1972 (PASS "studio_analyze_trace: OK marked"), TIMEOUT 300, Qt PATH environment as `cli.studio_analyze_reports`

## Phase 3: User Story 2 - loop-filled length flagged (P1, MG-2996b)

- [x] T007 [US2] In `src/analysis/lead_repetition.cpp`: `distinctBars = bars - unmarked copies` (a bar exactly equal to an earlier bar of the lead with `markedCopyOf` false for every earlier bar it equals); `loopFilled = bars >= 16 && distinctBars * 2 < bars`; finding `melody.loop_filled` after the `melody.looping` findings; JSON `distinct_bars` and, when flagged, `loop_filled: {distinct_bars, sounding_bars}` (traced only)
- [ ] T008 [US2] Extend `tests/cli/studio_analyze_trace.cmake` mode `loop`: 64-bar lead of one 8-bar block written out 8 times -> flagged (distinct 8, sounding 64); each return transposed or one note per bar changed -> not flagged; 8 passes of a marked block -> not flagged; 200-bar song `--trace` adds under 50 ms (partial: the three songs are checked and pass at 27d358b1c5; the 200-bar timing case is not written)
- [x] T009 [US2] Register `backlog.mg_2996.ac03_loop_filled_flagged` in `tests/cli/CMakeLists.txt` (PASS "studio_analyze_trace: OK loop")
- [x] T010 [US2] Create `tests/core_standalone/lead_repetition_trace_check.cpp` (modes `planted`) and register `backlog.mg_2996.ac01_planted` in `tests/core/CMakeLists.txt` beside the `lead_repetition` loop at line 168 (PASS "lead_repetition_trace_check: OK planted \\(3 rejected\\)")

## Phase 4: Polish

- [x] T011 Regenerate `tests/resources/generated/reference/cli/command-catalog.md`, `cli-reference.md`, `parity-report.md` (and `tests/cli/studio/parity/parity-map.json` if a parity row is needed) with `cmake -DCLASS=catalogs "-DREASON=MG-2996 --trace" -P cmake/goldens_update.cmake`, and the interface index (`MODE=write`) (gate 4c review 2026-12-25: command-catalog.md:7445 and cli-reference.md:521 carry --trace; governance.r6_studio_catalog_docs, governance.r6_cli_reference_complete, governance.r6_cli_parity and governance.interface_index passed in gate 4c)
- [x] T012 Run the feature and regression regexes and `ctest --preset agent-ninja-product`; record results in `specs/2996-mg-2996-cap-evaluation-metrics-cli-evaluate-output-eng/evidence/results.md` (gate 4c review 2026-12-25: every feature and regression test passed in gate 4c's product run (the agent-ninja-product scope); written to evidence/results.md)

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006; T007 after T003; T008 after T007 and T005; T009, T010 after T008; T011 after T004; T012 last. MG-2996b (T007-T010) builds on MG-2996a (T001-T006).

## Parallel examples

T001 [occurrences] beside T002 [lead_repetition header]; T010 (planted program) beside T008.

## Implementation strategy

MVP = MG-2996a (US1). Then MG-2996b. The CHART metric part waits for a research or owner ruling; the studio analysis view display is a studio window split.

## Gate 4c review (2026-12-25)

- T008 open: the 200-bar --trace timing case (under 50 ms) is still not written in tests/cli/studio_analyze_trace.cmake.

As built (2026-12-31, branch fix/night-small-1), for the reader of T008: the 200-bar case is mode `timing` of
tests/core_standalone/lead_repetition_trace_check.cpp (backlog.mg_2996.sc005_trace_time), not a mode of
studio_analyze_trace.cmake. Two whole runs of the program (1.6 s each) differed by -74 to +157 ms with an older build, so a
limit of 50 ms can't be judged from outside. The check times the added steps in one process. It joins the notes to their
rows with the program's own function (FR-007). The ledger says not to record this feature (research, 2026-12-26).

## Research's conditions for recording (2026-12-30; branch fix/mg-2996-trace)

- [ ] T013 [US2] `distinct_bars` = number of different bars, new `unmarked_copies`, flag and finding text from it (FR-003, SC-006), in src/analysis/lead_repetition.cpp; the four expected cases in tests/cli/studio_analyze_trace.cmake (which asserted 64 for the marked case) and lead_repetition_trace_check planted
- [ ] T014 One join for the program and the timing test (FR-007), and SC-005 timed in one process (closes the open part of T008)
- [ ] T015 Lead, ledger: "Recorded for the advisory lead report only. No registry metric and no CHART value reads the trace." and "AC-3 covers bars written out again. Length reached with marked repeats is not flagged; `distinct_bars` beside `bars` shows it."; record only after backlog.mg_2996.sc005_trace_time was green in a gate
