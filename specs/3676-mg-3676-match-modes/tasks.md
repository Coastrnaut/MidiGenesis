# Tasks: Versioned event matcher mg.match/1 (identity, edit-2tick, hook-legacy-ppq8)

**Input**: specs/3676-mg-3676-match-modes/ (spec.md, plan.md, research.md, data-model.md, contracts/match.md, quickstart.md)
**Tests**: required by FR-010 (dev fixtures only; private runs are local with recorded summaries).

## Phase 1: Setup

- [X] T001 Merge origin/proto/1217 and configure the slot (`cmake --preset windows-msvc-ninja`) after adding new files

## Phase 2: Foundational (blocks every story)

- [X] T002 Add the mg.match/1 descriptor (modes identity, edit-2tick, hook-legacy-ppq8; version 1; `tolerance_ticks` 0 / 2, `window` "ppq/8"; unknown mode or version refused) in include/midigenesis/midi/match.h and src/midi/match.cpp
- [X] T003 Add `matchEvents(a, b, matcher)` in src/midi/match.cpp: identity = exact ids only; edit-2tick = `pairEvents(a, b, tolerance)` unchanged; then the ambiguity groups (leftovers per track, onsets joined within the tolerance, both sides present, `ambiguous` when a side has more than one note), sorted by track then first onset (std::stable_sort)

## Phase 3: User Story 2 - Ambiguous pairs are explicit (P1)

**Independent test**: a C-E-G -> D-F-A chord at one onset gives one ambiguous 3+3 group in both event modes.

- [X] T004 [US2] Core check program tests/analysis/match_check.cpp (cases descriptor, identity, edit2tick, chord, groups) and register analysis.match_* in tests/analysis/CMakeLists.txt
- [X] T005 [US2] `midigenesis events pair --match identity|edit-2tick` with `matcher`, `groups`, `counts.ambiguous_a/_b`; `--tolerance` override recorded (`tolerance_override`), refused with identity, in src/cli/events_cli.cpp
- [X] T006 [US2] Extend scripts/experiments/review/tests/events_test.py: chord group in both modes, single repitch (paired in edit-2tick, one-to-one candidate in identity), whole chord moved by 1 tick, edit-2tick pairs equal review_evidence.pair_events on every planted case, bad mode exits 2

## Phase 4: User Story 1 - Every result names its matcher (P1)

**Independent test**: events pair, a chart-write trace, a coverage receipt and an acceptance run all carry `matcher`.

- [X] T007 [US1] mg.edit.trace/1 top-level `matcher`: the mg.match/1 edit-2tick descriptor for event-paired chart-write/replace (replacing slot-7's interim `{"schema":"mg.edit.pair/1","mode":"events-pair"}` if it has landed, else adding the field); chart-morph `{"schema":"mg.edit.pair/1","mode":"index"}`, in src/mgl/edit_trace.cpp
- [X] T008 [US1] Review scripts: `MATCH_EDIT` and `MATCH_HOOK` descriptor constants in scripts/experiments/review/review_evidence.py; `matcher` in accept.py's silent, change-count (171) and hook sections, coverage.py receipts and chart_review.py rows, without touching silent_new, pair_events or hook_survival
- [X] T009 [US1] Assert the matcher fields in the existing tests (tests/cli chart edit-trace, coverage, chart review and accept tests) and keep their numbers unchanged

## Phase 5: User Story 3 - Legacy hook matcher (P1)

**Independent test**: planted hook map and MIDI: product section equals review_evidence.hook_survival.

- [X] T010 [US3] Port hook_survival to `hookSurvival(map, bytes, oSha256)` (top line without channel 10, window PPQ // 8, exact / transposed / lost, first five lost lines in Python's list repr, survival as a Python float, label) in src/midi/match.cpp
- [X] T011 [US3] `midigenesis events hook MIDI --map MAP.json --o-sha256 HEX` in src/cli/events_cli.cpp; parity cases (mapped exact, transposed, lost, map_mismatch, not mapped, no occurrence) in events_test.py
- [X] T012 [US3] Local run: the 8 registered steps through `events hook`, printed in surv8's tab format and compared byte for byte with hookmaps/surv8.txt; record the summary (counts and hashes only) in specs/3676-mg-3676-match-modes/local-runs.md

## Phase 6: User Story 4 - Old and new side by side (P2)

**Independent test**: a planted steps file lists exactly the steps whose numbers differ.

- [X] T013 [US4] `silentNew` takes an optional matcher (default edit-2tick v1, bytes unchanged) in include/midigenesis/analysis/must_sound.h and src/analysis/must_sound.cpp
- [X] T014 [US4] Comparison (mg.match.compare/1) in include/midigenesis/analysis/match_compare.h and src/analysis/match_compare.cpp: per step and mode pairs, unresolved, ambiguous, changed_gross and, with a key map, silent_new / unknown_new / unresolved_new; `changed` fields; summary
- [X] T015 [US4] `midigenesis events compare STEPS.tsv` (TSV header step final parent original keymap; paths relative to the file; failed rows; exits 0/2/3) in src/cli/events_cli.cpp; planted cases in events_test.py
- [X] T016 [US4] Local run over Music's registered steps (steps TSV written in the scratchpad, never committed); record compared, changed and failed counts and the changed step ids in local-runs.md

## Phase 7: Polish

- [X] T017 docs/cli/README.md: events pair --match, events hook, events compare, mg.match/1 and the trace `matcher`
- [ ] T018 Build Release and run the targeted tests (analysis.match_*, cli.events, chart edit-trace, coverage, chart review, accept, must_sound, sound_parity) and agent-ninja-product through the token

## Dependencies

T002-T003 before every story. US2 (T004-T006) first (it exercises the core), then US1, US3 and US4 in any order; T013
before T014; T012 and T016 after their commands. T017-T018 last.

## Parallel opportunities

T007 and T008 (different files); T010 alongside T013; tests in events_test.py are serialized (one file).

## Implementation strategy

MVP: Phase 2 plus US2 (named, explicit pairing through `events pair`). Then US1 (names everywhere), US3 (hook), US4
(comparison) and the local runs.
