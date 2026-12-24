# Tasks: Played-harmony report beside the harmony metrics (MG-2303)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/harmony-report.md
**Feature CTest regex**: `^backlog\.r8_030\.ac0[1-4]$` (targeted with `^cli\.r6_studio_adherence$`,
`^governance\.(interface_index|r6_test_honesty)$`, `^core\.metric_baseline$`)
**Planted faults** (each must turn a test red):
- PF-1: played change counted from the declared chord track instead of the notes -> ac01 fails (bar 2 listed).
- PF-2: melody and voicing pooled into one share -> ac02 fails (0.70 instead of 0.40 / 1.00).
- PF-3: self-transitions kept -> ac03 fails (C->C appears).
- PF-4: bars without a declared chord counted as disagreements -> ac04 fails (share below 0.75).

## Phase 1: Setup

- [ ] T001 Add the test program `mg2303_harmony_report_check` (tests/core_standalone/mg2303_harmony_report_check.cpp, new) to tests/adherence.cmake with `mg_test_program(mg_core_tests mg2303_harmony_report_check core_standalone/mg2303_harmony_report_check.cpp)` and four `add_test(NAME backlog.r8_030.ac0N ...)` entries passing `acN`, PASS_REGULAR_EXPRESSION "mg2303_harmony_report_check: OK" TIMEOUT 300; add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted) and tests/r6/end_user_paths/honesty-reasons.json if governance.r6_test_honesty asks.

## Phase 2: Foundational

- [ ] T002 Declare `HarmonyReport harmonyReport(const Composition&)` and the entities of data-model.md (HarmonyReportBar, Transition, Agreement; "share (double, 4 decimals | null)") in include/midigenesis/analysis/harmony_report.h (new, Qt-free).
- [ ] T003 Implement the chord-equality helper (root pitch class + triad quality; sevenths and tensions dropped) and the per-bar declared chord (chord sounding at the bar's first tick) in src/analysis/harmony_report.cpp (new), reading the analysed chord from `harmonyOverlay(song, 1, bars)` (src/analysis/harmony_overlay.cpp).

## Phase 3: User Story 1 - where the harmony actually changes (P1)

- [ ] T004 [US1] Write ac01 in tests/core_standalone/mg2303_harmony_report_check.cpp: planted song (chord track C|F|G per bar, accompaniment C C G) -> `played_changes` == [3], `declared_changes` == [2,3]; a silent bar is "no_chord_data" and is skipped; `harmony.harmonic_rhythm_regularity` from computeMetrics equals the value before the report call (PF-1).
- [ ] T005 [US1] Compute `declared_changes` and `played_changes` in src/analysis/harmony_report.cpp (compare with the nearest earlier bar that has a chord of the same kind).

## Phase 4: User Story 2 - melody fit apart from voicing fit (P1)

- [ ] T006 [P] [US2] Write ac02 in tests/core_standalone/mg2303_harmony_report_check.cpp: planted Lead with chord-tone time 0.40 and Pad 1.00 through `adherenceInstrumentJson(nullptr, plan, score)` (src/analysis/adherence/adherence_instrument.cpp:367) -> groups.melody 0.4, groups.voicing 1.0, per-track rows unchanged; no Lead -> melody null "no melody track"; no chord map -> both null "no chord map" (PF-2).
- [ ] T007 [US2] Add `chord_fit.groups` in src/analysis/adherence/adherence_instrument.cpp after the per-track loop (near line 519): melody = Lead, voicing = Chords, Pad, Piano, Strings, Guitar; share = sum(chordToneTime x coveredTicks) / sum(coveredTicks) using `spanChordFitByTrack` covered ticks; 6 decimals; leave every existing field byte-identical.
- [ ] T008 [US2] (AC-2 is a test addition in the ledger; the groups are additive output that the test needs) Add `groups` to the `chord_fit` description in the schema text of src/cli/studio/studio_adherence.cpp (line ~135) and to the MCP schema string in src/mcp/tools/evaluation_tools.cpp (line ~944) as an optional property.

## Phase 5: User Story 3 - played transitions (P2)

- [ ] T009 [P] [US3] Write ac03: accompaniment C|F|G|C|F|G -> C->F (2, bar 2), F->G (2, bar 3), G->C (1, bar 4); held chord gives no self-transition (PF-3).
- [ ] T010 [US3] Compute transitions in first-appearance order in src/analysis/harmony_report.cpp.

## Phase 6: User Story 4 - declared against played (P2)

- [ ] T011 [P] [US4] Write ac04: declared C F G C, played C F Em C -> agreement 0.75, disagreement bar 3 (G vs Em); a bar without a declared chord is not comparable; no chord track -> agreement null "no declared chords" (PF-4).
- [ ] T012 [US4] Compute Agreement in src/analysis/harmony_report.cpp.
- [ ] T013 [US4] Add the `studio harmony (--score FILE | --input FILE.mid | --project DIR) [--json]` command in src/cli/studio/studio_harmony.cpp (new; JSON per contracts/harmony-report.md with schema `midigenesis.harmony_report/1` and the descriptive note of FR-007; exit 0/2/3/4), declare `addHarmonyCommand` in src/cli/studio/studio_core.h and register it beside `addAdherenceCommand` in src/cli/studio/studio_commands.cpp; reuse the input loading of src/cli/studio/studio_adherence.cpp.

## Phase 7: Polish

- [ ] T014 Regenerate tests/resources/generated/reference/interfaces/interface-index.json and the CLI command catalog for the new command; add the `studio harmony` row to docs/cli/README.md beside `studio adherence`.
- [ ] T015 Run the targeted tests through the test pool (quickstart.md) plus `^core\.metric_baseline$`; record that no registry row and no metric value changed; time a 200-bar 16-track planted song in ac01 (fail above 5 s; record the measured time against the 1 s target of SC-003).

## Dependencies

T001 -> T002 -> T003 -> US1 (T004-T005); US2 (T006-T008) depends only on T001; US3 and US4 depend on T003; T013 after T012; T014-T015 last.

## Parallel examples

T006 with T004 (same test file but separate functions: write sequentially if a merge risk); T009 and T011 together.

## Implementation strategy

MVP = US1 + US2. Proposed splits: MG-2303a (US2, T006-T008) and MG-2303b (US1, US3, US4). Not planned: a registry
metric or a change to harmony.harmonic_rhythm_regularity from played changes (**needs research or owner ruling**).

## Phase 8: Convergence

- [ ] T016 Add a gated (tier_gate, not full) CLI test that runs `studio harmony --score <planted song> --json` and checks schema, played_changes, transitions, agreement and the descriptive note per FR-001, FR-002, FR-003, FR-007 (partial)
