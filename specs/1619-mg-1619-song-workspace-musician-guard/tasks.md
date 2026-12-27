# Tasks: MG-1619 the section filter finds tempo, key and sustained changes

**CTest regex**: `^backlog\.cap_0225\.ac01_take_filter_finds_sustained_changes$`
**Area regex**: `^(backlog\.cap_0225|core\.workspace_history_search_standalone)` (the MG-387 check proves earlier results still hold, SC-002).

**Planted faults** (local, uncommitted, reverted before any commit; each must make the test fail):
- `planted-start-only` (ledger fail text): use the start tick only for notes again (drop the overlap rule) -> the sustained version is missed.
- `planted-no-tempo`: skip the "tempos" branch -> the tempo version is missed.
- `planted-no-key`: skip the "key_changes" and "key" branches -> the key and opening-key versions are missed.
- `planted-end-inclusive`: treat the span as `[start, end]` -> the intro note ending at the chorus start is counted and the control version
  is wrongly listed.

## Phase 1: Setup

- [ ] T001 Merge main into the slot branch; build Release with the build token

## Phase 2: User Story 1 - Find every take that changed the chorus (P1)

**Independent test**: in the planted history, the chorus filter returns exactly the tempo, key, opening-key, sustained and note-start versions.

- [ ] T002 [US1] src/workspace/history_search.cpp: add `sectionsOverlapping(const Composition&, Tick from, Tick to, std::vector<TouchedSection>&)` next to `sectionsAt` (168-176) using `[barToTick(startBar), barToTick(startBar + bars))` against `[from, to)`; make `sectionsAt` call it with `to = from + 1`
- [ ] T003 [US1] Same file, `historyFacts` (242-252): for each changed note use `sectionsOverlapping(older/newer, n.before->start, n.before->start + max<Tick>(n.before->duration, 1))` and the same for `n.after`, on both scores
- [ ] T004 [US1] Same file: when `d.song` contains "tempos", collect ticks of tempo changes present on one side only (compare `TempoChange.tick` and `microsPerQuarter` of `older.timeMap.tempos()` and `newer.timeMap.tempos()`); for each tick t on side X, add the sections of both scores containing t and the sections of side X starting in `[t, next tempo tick on side X)` (end of song when none)
- [ ] T005 [US1] Same file: when `d.song` contains "key_changes", do the same with `keyChanges` (tick `barToTick(bar)`); when it contains "key", add on each side every section that starts before the first key change bar (all sections when there is none)
- [ ] T006 [US1] Create tests/core_standalone/take_filter_check.cpp (header "MG-1619 backlog.cap_0225.ac01_take_filter_finds_sustained_changes"; helpers copied from tests/core_standalone/workspace_history_search_check.cpp:90-110 `apply`): a song with Intro bars 0-7 and Chorus bars 8-15, one track; versions on main: (1) tempo change 90 BPM at bar 9, (2) key change to G major at bar 8, (3) opening key changed to D minor, (4) a pad note from bar 6 lasting 4 bars, (5) a note at bar 10, (6) control: an intro note at bar 2 ending exactly at bar 8; `HistoryIndex::build`, query `section = "Chorus"` and `section = "bar:8"`: both return exactly versions 1-5 among the versions after the song's creating version (which adds the sections and is listed, as today, and
is left out of the comparison); `scanHistory` with the same queries equals the index; version 4 is also listed under `Intro`; print `take_filter_check: OK`
- [ ] T007 [US1] tests/workspace_alternatives.cmake after the MG-387 block (line 72): comment "# MG-1619 (CAP-0225 AC-1): ...", `mg_test_program(mg_core_tests take_filter_check core_standalone/take_filter_check.cpp)`, `target_link_libraries(take_filter_check PRIVATE mg_core)`, `mg_apply_flags(take_filter_check)`, `add_test(NAME backlog.cap_0225.ac01_take_filter_finds_sustained_changes COMMAND mg_core_tests take_filter_check)`, `set_tests_properties(... PROPERTIES TIMEOUT 300 PASS_REGULAR_EXPRESSION "take_filter_check: OK")`; add the name to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the gate's core filter drops it

## Phase 3: Polish

- [ ] T008 Run the CTest regex and the area regex through the test token; if `core.workspace_history_search_standalone` now differs, check each difference only adds sounding versions (SC-002) and update its expectation with a comment naming MG-1619; apply each planted fault, confirm the test fails, revert
- [ ] T009 Report

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009. T006 may be written beside T002-T005.

## Strategy

MVP is US1. About 2 h; no split. Qt-free; nothing stored; offline; no provider, spend or metric rows.
