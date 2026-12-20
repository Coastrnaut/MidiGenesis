# Tasks: Hook checks on actual notes (MG-1056)

**Input**: `specs/1056-mg-1056-hook-checks-actual-notes/` (plan, spec, research, data-model, contracts/hook-checks.md, quickstart)

**Tests**: requested (SC-001..SC-004); cases written before code.

**Start rule**: implementation starts after MG-1054 is implemented on this branch (finding record). Builds/tests only
through the token wrappers; targeted tests only.

## Phase 1: Setup

- [X] T001 Create `tests/core_standalone/hook_checks_check.cpp` dispatching on `generate`, `checks`, `reject`, `json`, printing `hook_checks_check: OK`
- [X] T002 Create `tests/hook_checks.cmake` (`mg_test_program(mg_core_tests hook_checks_check core_standalone/hook_checks_check.cpp)`, link `mg_core`, `add_test(NAME core.hook_checks ...)`, PASS_REGULAR_EXPRESSION `hook_checks_check: OK`); include from `tests/CMakeLists.txt`

## Phase 2: Foundational

- [X] T003 Create `include/midigenesis/analysis/hook_checks.h` per the contract: `kHooksSchema = "midigenesis.hooks/1"`, `HookRequest {count = 3, bars = 2, startBar, ctx, seed = 1, optional low/high}`, `HookCandidate`, `HookSet`, `generateHooks`, `checkHook`, `keepHook`, `toJson`
- [X] T004 Create `src/analysis/hook_checks.cpp` skeleton; re-run `cmake --preset windows-msvc-ninja`

## Phase 3: US1 - Up to three hooks from existing engines (P1)

- [X] T005 [US1] Write the `generate` cases: count 1..3 honoured; engines in order motif_repetition, motif_sequence_up, phrase_contrasting_period; slot seed = request seed + 1000*slot + attempt; refusals `hooks.count` (0, 4), `hooks.bars` (1, 5), `hooks.start` (start bar -1; 0 is valid), `hooks.range` (span 11, 37, outside 0..127); default range 60..78
- [X] T006 [US1] Implement `generateHooks` in `src/analysis/hook_checks.cpp` via `GeneratorRegistry::builtin().run(...)` with chord snap off, up to 3 extra attempts per slot; result counts requested/produced/rejected

## Phase 4: US2 - Checks on actual notes (P1)

- [X] T007 [US2] Write the `checks` cases on hand fixtures: hard `hook.length`, `hook.too_few` (< 3 notes), `hook.bounds` (one per note outside range); advisory `hook.phrase` (bars and beats), `hook.rhythm` (onsets, distinct durations), `hook.contour` (span, direction changes from sign changes of non-zero intervals), `hook.repetition` (share of interval pairs occurring more than once; 0 with < 2 pairs), `hook.strong_beat_chord_tones` (count over strong-beat onsets via `isStrongBeat` and `Context::chordAt`); non-chord tones located, never altered
- [X] T008 [US2] Implement `checkHook` in `src/analysis/hook_checks.cpp` using MG-1054 `Finding`/`locateNotes`

## Phase 5: US3 - Reject invalid or identical, keep unusual (P1)

- [X] T009 [US3] Write the `reject` cases: empty, 2 notes, out of bars, out of range, exact copy and transposed copy (same relative onsets, durations and interval sequence) rejected naming the earlier index; single-pitch 4-note hook valid (contour span 0, 0 changes); `keepHook` index -1 keeps none, out-of-range index refused `hooks.keep`
- [X] T010 [US3] Implement the identity rule and `keepHook` in `src/analysis/hook_checks.cpp`
- [X] T011 [US3] Write the `json` cases and implement `toJson`: two runs byte-identical; range note text "declared range; not a singability guarantee"; no score, quality or catchiness field anywhere

## Phase 6: Polish

- [X] T012 Build through the token; run `-R "^core\.(hook_checks|findings)$|^(governance|docs)\."`; fix failures
- [X] T013 Tick tasks, commit `MG-1056 implement: ...`, push

## Dependencies

MG-1054 T004/T005 → T003. US1 → US2 → US3 (one source file).

## Parallel examples

T001/T002 together; cases in one test file are serial.

## Strategy

MVP = US1 + US2; US3 completes the rejection rules.

## Phase 8: Research rulings 2026-12-10 section 21 (a7 D4; branch round8/r8-rulings-a5a7)

- [X] T014 Wording note in `research.md` R4: superseded by FR-003b (no FR or SC id changes)
- [x] T015 Hand fixture in `tests/core_standalone/hook_checks_check.cpp`: intervals [2, 2, 2] -> share 1.0 (FR-003b), which the R4 reading would give as 0.5; run the hook check test and `^(governance|docs)\.` through the test token (fixture on main since 8b7aa1bfc, checked by hand against the source 2026-12-12; only the run is open: run deferred to the final test run). Run 2026-12-20 on feat/g-findings-regen (slot 2): core.hook_checks passed (agent-ninja-release, through the test token); the `^(governance|docs)\.` part is run by CI under owner decision 96 (cycle-time rule 2 as amended), not by agents

## Phase 9: Convergence

- [X] T016 Verify the `hook.identical` finding states `identity: "notes"` and `velocity_differs`, and that an accent-only variant is still rejected with the velocity note in its message, in case reject of `tests/core_standalone/hook_checks_check.cpp` per amendment 001 / CX012-0150 (partial)
- [X] T017 Verify case pop: three different valid 2-bar candidates in C major with findings; a strong-beat F over C located (1.1.0) and unchanged; the weak-beat planted control not reported; keeping #2 records index 1 with its notes unchanged, per amendment 001 / RR15-0025 (partial)
- [X] T018 Run `core.hook_checks` through the test token per amendment 001 (partial)
