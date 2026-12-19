# Tasks: Duration-aware chord fit against the heard harmony (MG-2039)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/span-chord-fit.md
**Tests**: requested by the ledger acceptance (evaluation.chord_fit_span).

## Phase 1: Setup

- [ ] T001 Register `evaluation.chord_fit_span` (program chord_fit_span_check, pass text "chord_fit_span_check: OK") in tests/adherence.cmake

## Phase 2: Foundational

- [ ] T002 Declare `SpanChordFit` (track, role, notes, coveredTicks, chordToneTicks, uncoveredTicks, optional share) and `spanChordFitByTrack(const Composition&, const HarmonicSettings&)` in include/midigenesis/analysis/chord_fit_span.h

## Phase 3: User Story 1 - held notes judged under every chord (P1)

- [ ] T003 [US1] Planted cases (held E over C then F = 0.5 with onset 1.0; held C = 1.0; boundary-free track span = onset within 1e-12) in tests/core_standalone/chord_fit_span_check.cpp
- [ ] T004 [US1] Implement the span split and chord-tone credit (chord at t: last chord by stable start with start <= t < end; tones: pitch classes plus root + tension) in src/analysis/chord_fit_span.cpp

## Phase 4: User Story 2 - uncovered time (P2)

- [ ] T005 [US2] Gap case (C held over a bar of C and a bar without chord: share 1.0, uncovered one bar) and no-chord track (share null) in tests/core_standalone/chord_fit_span_check.cpp
- [ ] T006 [US2] Uncovered ticks and the null share in src/analysis/chord_fit_span.cpp

## Phase 5: User Story 3 - shown without a pass line (P3)

- [ ] T007 [US3] Add `span_chord_tone_time` (6 decimals or null) and `uncovered_ticks` per track, and `span_pass_line` null plus `span_note` on the block, in src/analysis/adherence/adherence_instrument.cpp; null with "no chord map"
- [ ] T008 [US3] Instrument case in tests/core_standalone/chord_fit_span_check.cpp: fields present, span_pass_line null, outcome unaffected

## Phase 6: Polish

- [ ] T009 Build mg_core_tests and run the quickstart regexes (adherence, song metrics, autonomy)

## Dependencies

T001, T002 -> T003/T004 -> T005/T006 -> T007/T008 -> T009.

## Implementation strategy

MVP is US1 (T001-T004); US2 and US3 complete the acceptance.
