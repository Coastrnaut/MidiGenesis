---

description: "Task list for MG-3623 per-metric explanations (implemented; tasks map to the built files and tests)"
---

# Tasks: Per-metric explanations (MG-3623, F16)

**Input**: Design documents from `specs/3623-mg-3623-mgchart-per-metric-explanations/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/term-explanation.md

**Tests**: Requested by the spec (SC-005): one CTest, `cli.term_explanation`.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Register CTest `cli.term_explanation` running `scripts/experiments/review/tests/term_explanation_test.py` with the experiment Python (`-I -B`) and the `midigenesis` binary folder in tests/cli/CMakeLists.txt, with the shared experiment test properties

## Phase 2: Foundational

- [X] T002 Add `_side_terms` reading (terms, known set, unknown reasons) per side and `onset_shifts` pairing in scripts/experiments/review/review_evidence.py, used by every story

## Phase 3: User Story 1 - See which terms moved and by how much (P1)

**Goal**: every weighted term with before/after, shares and points, ordered, with tie and weakest change.
**Independent Test**: the 006 offsetting case in term_explanation_test.py names both moved terms, marks a tie, names the weakest.

- [X] T003 [US1] Implement `term_explanations` rows (metric, before, after, share pair, delta when known on both, points = 100 x contribution change) sorted by points ascending, with `weakest` (null when no negative move above the floor 1e-9) and `tie` (|delta| <= floor) in scripts/experiments/review/review_evidence.py
- [X] T004 [US1] Add `shared_sources` (terms in both scores, `independent_votes: false`) and `audio: "not measured (reported separately)"` in scripts/experiments/review/review_evidence.py
- [X] T005 [US1] Implement `explanation_lines` (melody line, per-side delta with "(tie)", moved or unknown terms with points and reason, REFUSED lines, velocity and timing lines) in scripts/experiments/review/review_summary.py
- [X] T006 [US1] Test the 006 tie, the weakest change and the shared sources in scripts/experiments/review/tests/term_explanation_test.py

## Phase 4: User Story 2 - Refuse a comparison that lost a known term (P1)

**Goal**: lost known terms refuse regardless of coverage; gained terms are not comparable.
**Independent Test**: the 147 lost-leap case with equal coverage is refused naming the term and reason.

- [X] T007 [US2] Record `lost`, `gained`, `lost_reasons`, `comparable` and the refusal strings ("<side> lost known term <m> (<reason>)", "<side> gained terms ...: not comparable") in scripts/experiments/review/review_evidence.py
- [X] T008 [US2] Test the 147 lost-leap case (equal coverage, refusal text, not comparable) in scripts/experiments/review/tests/term_explanation_test.py

## Phase 5: User Story 3 - Know where each term's data comes from (P2)

**Goal**: `suggest --json` names melody sources, unknown reasons, measured counts and unknown chart terms.
**Independent Test**: the funk-002 fixture run through the real binary carries the fields.

- [X] T009 [P] [US3] Implement `addTermExplanations` (midi.melody with weighted_terms_track, melody_source, melody_source_tracks, note; midi.unknown; midi.explanations; chart.unknown) in src/cli/suggest_explain.cpp and src/cli/suggest_explain.h, added to the CLI sources in src/CMakeLists.txt
- [X] T010 [US3] Call `addTermExplanations` once after scoring in src/cli/suggest.cpp
- [X] T011 [US3] Test the fixture run (`midi-export` then `suggest --json` on tests/fixtures/chart/funk-002.mgchart; reasons start "unknown: "; melody.stepwise_ratio explained; identical reports tie) in scripts/experiments/review/tests/term_explanation_test.py

## Phase 6: User Story 4 - Reconcile velocity and timing changes in units (P2)

**Goal**: velocity units with points per unit reconciled; paired onset shifts.
**Independent Test**: one unit gives +0.06056935 CHART points; a one-tick nudge raises weakness 0.25 -> 0.9.

- [X] T012 [US4] Implement the `velocity` section (span in 0..127, units, chart_points_per_unit = 100 x w / W / 127, reconciled within 1e-9) in scripts/experiments/review/review_evidence.py
- [X] T013 [US4] Implement the `timing` section (moved, one_tick, max_ticks, one_tick_off_grid, weakness_gain, timing_chart_points, one_tick_only, first five) or the "note counts differ: shifts not paired" status in scripts/experiments/review/review_evidence.py
- [X] T014 [US4] Test velocity reconciliation (CHART and MIDI per-unit points within 1e-12), the one-tick nudge and unpaired counts in scripts/experiments/review/tests/term_explanation_test.py

## Phase 7: Polish & Cross-Cutting

- [X] T015 Confirm the explanation is report-only (no score, threshold or eligibility change) and offline (reads only supplied reports, MIDI bytes and key map) across scripts/experiments/review/review_evidence.py and src/cli/suggest_explain.cpp
- [X] T016 Run `cli.term_explanation` in the Release suite (product gate 20261217T051341Z recorded it green) per quickstart.md

## Dependencies

- T001 and T002 come before all stories.
- US2 (T007-T008) extends the function built in US1 (T003), so it follows T003.
- US3 (T009-T011) is independent of the Python stories, except that T011's last assertion uses T003.
- US4 (T012-T014) depends on T003.

## Parallel Example

- T009 (C++ CLI) runs in parallel with T003-T005 (Python review library): different files, no shared state.

## Implementation Strategy

MVP is US1 + US2 (the ledger acceptance and the refusal rule); US3 and US4 add provenance and unit reconciliation.


## Phase 8: Convergence

- [X] T017 Name the moved term with the lowest points as the weakest change (not the first moved term in metric-name order) in scripts/experiments/review/review_evidence.py, and add a case to scripts/experiments/review/tests/term_explanation_test.py where the alphabetically first moved term gains and a later one loses, per FR-002 (contradicts) (2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build: already in review_evidence.py (weakest = lowest points) with the alphabetical case in term_explanation_test.py:60-66; cli.term_explanation passed)

## Verification (speckit-implement, 2026-12-17)

Code already on main (56aaa3513, ef3a590f7); no source changed by this run. Each task was checked against the code:
`term_explanations`, `_side_terms`, `onset_shifts` (scripts/experiments/review/review_evidence.py), `explanation_lines`
(review_summary.py), `addTermExplanations` (src/cli/suggest_explain.cpp, one call in suggest.cpp, listed in
src/CMakeLists.txt) and CTest `cli.term_explanation` (tests/cli/CMakeLists.txt). Test evidence: batch gate
20261217T051341Z on source 4e3baefae, `cli.term_explanation ... Passed` in
`.autonomy/evidence/MG-3606/20261217T051341Z/test-release.log` (2551/2551 passed); `git diff 4e3baefae origin/main --
src scripts tests` touches none of these files.
