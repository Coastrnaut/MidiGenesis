# Tasks: MG-3000 Accents per role, local key and metre map with coverage

**Input**: spec.md, plan.md, data-model.md, contracts/song-context.md, research.md, quickstart.md
**Tests**: requested by the ledger (planted run must be rejected), so test tasks are included.

**Feature CTest regex**: `^(analysis\.song_context_(accents|keys|metres|planted)|cli\.analyze_context)$`

**Planted faults (each must be rejected by `analysis.song_context_planted`)**:
- PF-1 role coverage written as 100% for a lead that starts notes in 8 of 32 bars (true 25%).
- PF-2 key coverage written as 100% for a 16-bar song with sections A (bars 1-8) and B (bars 9-16) whose section B has no notes (true 50%).
- PF-3 metre map with the 3/4 run from bar 9 dropped (one run instead of two).
- PF-4 accents counted in a part whose notes all have velocity 90 (true 0).

The test builds the correct report, applies each fault to a copy of its JSON, and requires a checker (written in the test, comparing the JSON with counts recomputed from the planted song) to reject all 4 and accept the unchanged report.

## Phase 1: Setup

- [x] T001 (build-2.log rc 0) Create the header `include/midigenesis/analysis/song_context.h` with `RoleAccents`, `KeyStretch`, `MetreRun`, `SongContext` (fields exactly as data-model.md), `SongContext songContext(const Composition&)` and `Json songContextToJson(const SongContext&)`; no Qt, no I/O (pattern: `include/midigenesis/analysis/playing_report.h`)

## Phase 2: Foundational

- [x] T002 (build-2.log rc 0; test-a1.log analysis.song_context_* passed) In new `src/analysis/song_context.cpp` (globbed by src/CMakeLists.txt, no CMake edit), compute the song length in bars per FR-010: bar index of `max(last note end, last section end) - 1` via `TimeMap::tickToBar`, plus 1; 0 when there is neither
- [x] T003 (test-a1.log, four tests registered and passed) Register the test program in `tests/analysis/CMakeLists.txt`: `mg_test_program(mg_core_tests song_context_check ...)`, link mg_core, `mg_apply_flags`, and the four entries `analysis.song_context_accents|keys|metres|planted` with `PASS_REGULAR_EXPRESSION "song_context_check <case>: OK"` and `TIMEOUT 300` (pattern lines 3-10)
- [x] T004 (test-final3.log: governance.r6_test_honesty passed with entry g15-song-context-mg3000, a name pattern, since mg_core_tests already has the test-runners entry) Add one reviewed entry (id MG-3000, program song_context_check, reason "planted songs with known counts; prints OK only after every check") to `tests/r6/end_user_paths/honesty-reasons.json`

## Phase 3: User Story 1 - accents per role (P1)

**Independent test**: `analysis.song_context_accents`

- [x] T005 (test-a1.log: analysis.song_context_accents passed) [US1] In `tests/analysis/song_context_check.cpp` case `accents`: 32-bar 4/4 song; bass every quarter, every fourth note velocity 110, others 90 → bass 25% accented, 32 bars covered, coverage 1.0; lead in bars 25-32 only → 8 bars, 0.25; an equal-velocity pad → 0 accented; two tracks of role Guitar read as one role with both names; a note held from bar 2 into bar 3 does not cover bar 3
- [x] T006 (test-a1.log: analysis.song_context_accents passed) [US1] In `src/analysis/song_context.cpp`, per track: median velocity (mean of the two middle values for an even count), accented = velocity >= median + 10; per role (`roleName`, order of first track): sum notes and accented, union of bars where a note starts (`tickToBar(n.start).bar`), coverage = barsCovered / bars (0 when bars is 0); drums and percussion included

## Phase 4: User Story 2 - local key with coverage (P1)

**Independent test**: `analysis.song_context_keys`

- [x] T007 (test-a1.log: analysis.song_context_keys passed) [US2] In `tests/analysis/song_context_check.cpp` case `keys`: sections A (bars 1-8, C major scale and triads) and B (bars 9-16, E major) → C major, E major, keyCoverage 1.0; sections A (bars 1-8) and B (bars 9-16) with notes only in A → A known, B "no notes", keyCoverage 0.5; 16 bars of notes and no sections → two 8-bar windows; a section gap at bars 9-10 → one "no section" stretch; the key of section A equals the local key that `sectionCadencesLocalKey` reports for the same song; drum notes alone in a stretch → "no notes"
- [x] T008 (test-a1.log: analysis.song_context_keys passed) [US2] In `src/analysis/song_context.cpp`: stretches = sections with `bars > 0` in stored order, or 8-bar windows from bar 0 when there are none (as `src/analysis/section_cadence.cpp` lines 250-262); bars covered by no section form "no section" stretches; for each stretch copy the song, clear `keyDeclared`, `keyChanges`, `chords`, keep notes starting in `[barToTick(start), barToTick(start+bars))`, call `estimateKeyWith` with `KeyMode::NotesOnly`; reason "no notes" when the result reports `empty`, "no clear key" for `flat_distribution`, "tied" when `tied`; keyCoverage counts each bar once, in the first stretch that holds it

## Phase 5: User Story 3 - metre map (P2)

**Independent test**: `analysis.song_context_metres`

- [x] T009 (test-a1.log: analysis.song_context_metres passed) [US3] In `tests/analysis/song_context_check.cpp` case `metres`: 4/4 bars 1-8 then `setMeter(8, 3, 4)` for 4 bars → two runs (4/4 first bar 1, 8 bars; 3/4 first bar 9, 4 bars), metreCoverage 1.0; one metre → one run over the song; a change after the last note → listed with 0 bars
- [x] T010 (test-a1.log: analysis.song_context_metres passed) [US3] In `src/analysis/song_context.cpp`: one `MetreRun` per `TimeMap::meters()` entry, bars up to the next run or the song end (0 when it starts at or after the end), firstBar 1-based in JSON; metreCoverage = bars covered by runs / bars

## Phase 6: Output and planted rejection

- [x] T011 (test-a4.log: cli.analyze_context passed) `songContextToJson` in `src/analysis/song_context.cpp` per contracts/song-context.md: the `convention` sentence, shares rounded to 4 decimals, `key` null with `reason` for unknown stretches
- [x] T012 (test-a4.log: cli.analyze_context passed) In `src/cli/main.cpp` cmdAnalyze (line 956), next to the `playing` part: `if (!all) out["context"] = analysis::songContextToJson(analysis::songContext(c.value()));` so `analyze --all` stays byte-identical
- [x] T013 (test-a1.log: analysis.song_context_planted passed) In `tests/analysis/song_context_check.cpp` case `planted`: PF-1..PF-4 as listed above are rejected (4 of 4) and the unchanged report is accepted
- [x] T014 (test-a4.log: cli.analyze_context passed; the shared tests/cli/analyze_reports_g15.cmake with REPORT=context) In `tests/cli/CMakeLists.txt` add `cli.analyze_context` (`midigenesis analyze "${MG_CLI_OUT}/ref.mgproj"`, FIXTURES_REQUIRED cli_song, PASS_REGULAR_EXPRESSION `"keyCoverage"`); the existing analyze --all parity test (tests/cli/CMakeLists.txt near line 568) stays unchanged and must still pass; with `cli.analyze` it covers SC-003 for the default output, which only gains the `context` key

## Phase 7: Polish

- [x] T015 (build-2.log; test-a1.log, test-a4.log, test-a5.log) Build `mg_core_tests midigenesis` through the build token and run the feature regex plus `^cli\.analyze` and `^governance\.(interface_index|r6_test_honesty)$`; no provider call, no network
- [x] T016 (group-logs/g15/metric-files-unchanged.log: empty diff) Confirm no metric, registry or golden file changed: `git diff --stat main -- src/analysis/metric_registry.cpp tests/fixtures` is empty

## Dependencies

T001 → T002 → (US1: T005, T006) and (US2: T007, T008) and (US3: T009, T010) → T011 → T012 → T013, T014 → T015, T016. US1-US3 touch the same two files, so they run one after the other; T003/T004 can run beside T002.

## Parallel example

T003 [P-able] and T004 beside T002 (different files).

## Implementation strategy

MVP = US1 (accents with coverage) plus T011-T012; then US2, US3, then the planted case. Estimated 2-3 h in total. Split proposed outside this list: MG-3000-gui (Quality panel, studio window slot).

## Convergence (outside read, gate 6, 2026-12-25)

- [x] T017 (t1.log: analysis.song_context_accents and _keys passed) The four shares are rounded to 4 decimals in the JSON only (contract); tested with 0.3333 and 0.4286 in `analysis.song_context_accents` and `analysis.song_context_keys`
- [x] T018 (t1.log: analysis.song_context_accents, _keys, _metres and _planted passed) Two guitar tracks read as one role with both names, drums counted for accents, a drums-only stretch "no notes", section A's key equal to the section-cadence local key, in tests/analysis/song_context_check.cpp
- [x] T019 (t1.log: analysis.song_context_keys and _metres passed) `roles` in order of the first track, and a bar held by two sections counted in the first stretch that holds it (data-model.md), in src/analysis/song_context.cpp, both tested
- [x] T020 (t1.log: the three tests passed; compare-localize.log: 24 frozen songs, every older key equal, playing (MG-3378) and hardGate* (MG-4139) left out) SC-003: `cli.analyze_all_metrics`, `core.metrics_identity_w1` and `cli.r6_studio_analyze_seeds` hold the older `analyze` values; `analyze` and `analyze --all` compared with a binary from before the feature on the frozen songs
