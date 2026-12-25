# Tasks: MG-3027 Phrase boundaries shown with their reasons and real durations

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/phrase-report.md](contracts/phrase-report.md)

**Tests**: requested (FR-007, SC-001..SC-004).

**CTest regex** (feature and touched areas):
`^(analysis\.phrase_boundaries_(rests|cadence|planted)|cli\.analyze_phrases|cli\.analyze(_all_metrics|_melody_source)?|cli\.r6_seam_metrics_in_analyze|cli\.open_notes|mgl\.genre\.kept_and_checked|core\.metrics_identity_w1|core\.analysis\.boundary_cadence_labels|governance\.r6_test_honesty)$`

**Planted faults** (each made from the real report by one edit; `analysis.phrase_boundaries_planted` must reject all three):
- PF-1: phrase 2 of the US1 melody with `quarters` 8 instead of 7 (differs from `phraseLengths`).
- PF-2: a fourth phrase inserted at the half-beat gap of US1 scenario 2 (a rest break under one beat).
- PF-3: the bar-5 boundary of the US2 song with `join` "rest" instead of "no_rest".

**Splits**: MG-3027a = Phase 1-3 (US1, about 1.5 h); MG-3027b = Phase 4 (US2, about 1.5 h). MG-3027-gui (a phrase lane in the studio) goes to the studio window slot and is not in these tasks.

## Phase 1: Setup

- [x] T001 (read while building; build-2.log) Read src/analysis/metric_form.cpp:257-282 (`detail::melodyPhrases`, `phraseLengths`), src/analysis/metric_families.h:34,95, include/midigenesis/analysis/boundary_cadence.h:22-43, src/analysis/boundary_cadence.cpp:63-89, src/analysis/section_cadence.cpp:246-262, include/midigenesis/analysis/analysis.h:64-75, src/cli/main.cpp:1040-1050 and tests/analysis/playing_report_check.cpp

## Phase 2: Foundational

- [x] T002 (build-2.log rc 0) Create include/midigenesis/analysis/phrase_boundaries.h (MG-3027 comment, contract path, Qt-free): `kPhraseBoundariesSchema = "mg.phrase_boundaries/1"`, `PhraseRow{index, start, end, quarters, std::optional<double> restBefore, notes}`, `PhraseBoundaryRow{section, bar, kind, label, reason, cadence, join, std::optional<int> phrase}`, `PhraseBoundaryReport{source, note, phrases, boundaries}`, `phraseBoundaryReport(const Composition&)`, `phraseBoundaryJson(const PhraseBoundaryReport&)`; `join` is one of "rest|no_rest|song_end|none; none only without a melody" (data-model.md)

## Phase 3: User Story 1 - Phrases, durations, rests (P1, split a)

**Goal**: the phrases exactly as the phrase-length metric splits them, with start, end, duration and rest before.
**Independent Test**: `analysis.phrase_boundaries_rests` on the US1 melody.

- [x] T003 (test-a1.log: analysis.phrase_boundaries_rests passed) [US1] Create src/analysis/phrase_boundaries.cpp: include "metric_families.h"; phrases from `detail::melodyPhrases(c)`; per phrase `start` = first onset, `end` = latest note end, `quarters` = (end - start) / ppq (the `phraseLengths` formula), `restBefore` = start minus the previous phrase's end in quarters (absent for phrase 1), `notes`; `source` = `melodySourceKindName(melodySource(c).kind)`; `note` = "no melody" when there are no phrases
- [x] T004 (test-a4.log: cli.analyze_phrases passed) [US1] In the same file write `phraseBoundaryJson`: schema, source, note (only when set), `phrases` with start/end as "bar:beat" from the time map (`formatPosition` style, 1-based), quarters, rest_before (only from phrase 2), notes; key order fixed
- [x] T005 (test-a4.log: cli.analyze_phrases passed) [US1] In src/cli/main.cpp cmdAnalyze, beside the `playing` part (line ~1046), add `if (!all) out["phrases"] = analysis::phraseBoundaryJson(analysis::phraseBoundaryReport(c.value()));` with an MG-3027 comment; nothing printed under `--all`
- [x] T006 (test-a1.log: analysis.phrase_boundaries_rests passed) [US1] Create tests/analysis/phrase_boundaries_check.cpp case `rests`: the planted 8-bar 4/4 melody (Lead track; 1:1-3:1, 1-beat rest, 3:2-5:1, 2-beat rest, 5:3-9:1): exactly 3 phrases, quarters 8, 7, 14 equal to `phraseLengths(c)` element by element, rest_before 1 and 2; the half-beat-gap variant gives one phrase fewer at that gap; a song with no pitched notes gives source "none", note "no melody", no phrases
- [x] T007 (test-a1.log, three tests registered and passed) [US1] Register in tests/analysis/CMakeLists.txt (pattern of lines 3-10): `mg_test_program(mg_core_tests phrase_boundaries_check ...)`, link mg_core, `mg_apply_flags`, `analysis.phrase_boundaries_rests` with PASS_REGULAR_EXPRESSION "phrase_boundaries_check rests: OK", TIMEOUT 300; add the reviewed entry to tests/r6/end_user_paths/honesty-reasons.json

## Phase 4: User Story 2 - Cadences without a rest (P2, split b)

**Goal**: every section end with its cadence kind and label and its join.
**Independent Test**: `analysis.phrase_boundaries_cadence` on the US2 song.

- [x] T008 (test-a1.log: analysis.phrase_boundaries_cadence passed) [US2] In src/analysis/phrase_boundaries.cpp add boundaries from `boundaryCadenceLabels(c)`: per label `section`, `bar`, `kind` = subtype, `label`, `reason`, `cadence` = kind in {PAC, IAC, HC, PC, DC}; boundary tick = `c.timeMap.barToTick(bar - 1)`; `join` = "song_end" when `songEnd`, else "none" without a melody, else "rest" when the first melody onset at or after the tick is the first note of a phrase, else "no_rest" with `phrase` = the index of the phrase holding that onset (a silence of at least one beat after the boundary always starts a phrase, so it gives "rest")
- [x] T009 (test-a4.log: cli.analyze_phrases passed, boundaries checked) [US2] Extend `phraseBoundaryJson` with `boundaries` (section, bar, kind, label, reason, cadence, join, phrase only for no_rest) per contracts/phrase-report.md
- [x] T010 (test-a1.log: analysis.phrase_boundaries_cadence passed) [US2] Add case `cadence` to tests/analysis/phrase_boundaries_check.cpp: the US2 song (C major, sections A bars 1-4 and B bars 5-8, G7 then C in bar 4, melody C from 4:3 to the end of bar 4, next melody note at 5:1): the bar-5 boundary has kind PAC, label closing, cadence true, join no_rest, phrase 1; the bar-9 boundary is song_end; the variant with a one-beat rest before bar 5 gives join rest at bar 5 and the same kind; phrases equal `phraseLengths` in both; register `analysis.phrase_boundaries_cadence` (PASS "phrase_boundaries_check cadence: OK")

## Phase 5: Polish

- [x] T011 (test-a1.log: analysis.phrase_boundaries_planted passed) Add case `planted` to tests/analysis/phrase_boundaries_check.cpp: a checker (phrases against `phraseLengths` and the one-beat rule, boundaries against `boundaryCadenceLabels` and the join rule) passes the real reports and rejects PF-1, PF-2, PF-3; print "phrase_boundaries_check planted: OK" only when 3 of 3 are rejected; register `analysis.phrase_boundaries_planted`
- [x] T012 (test-a4.log: cli.analyze_phrases passed; the shared tests/cli/analyze_reports_g15.cmake with REPORT=phrases) Create tests/cli/analyze_phrases.cmake and register `cli.analyze_phrases` in tests/cli/CMakeLists.txt (fixture cli_song): `midigenesis analyze ref.mgproj` output has `"phrases": {"schema": "mg.phrase_boundaries/1"`; `analyze --all` output has no `"phrases"` key; `cli.analyze_all_metrics` and `core.metrics_identity_w1` pass unchanged (SC-004); the `phrases` text has no `seam.` (tests/r6/seams/seam_cli.cmake:85) and no `note: ` (tests/cli/open_notes.cmake:13)
- [x] T013 (test-a1.log, test-a4.log, test-a5.log) Run the CTest regex above through the build and test tokens; all pass

## Dependencies

T001 → T002 → T003 → T004 → T005, T006 → T007 (split a done) → T008 → T009 → T010 → T011 → T012 → T013. T005 and T006 are [P] (different files) after T004.

## Implementation Strategy

Split a (US1) first and shippable alone; split b adds boundaries without changing phrases.
