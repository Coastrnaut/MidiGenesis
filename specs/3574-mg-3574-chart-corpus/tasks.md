# Tasks: MG Chart corpus manifest and the 400-song run (MG-3574)

**Input**: specs/3574-mg-3574-chart-corpus/
**Tests**: requested (written and compiled, not run: BUILD-1000). The corpus run itself is the proof and runs only per quickstart.md.

## Phase 1: Setup

- [X] T001 Declare CorpusScan, CorpusRow, CorpusTotals, scanCorpus, corpusSong, runCorpus, corpusTableText and manifestText in include/midigenesis/mgl/chart_corpus.h

## Phase 2: Foundational

- [X] T002 Implement manifestText (header `id dialect raw_reply effective_source delivered_midi raw_from build_date`, LF) and corpusTableText (kParityHeader + `raw_from raw_first_pass raw_first_pass_cause`) in src/mgl/chart_corpus.cpp

## Phase 3: User Story 1 - Write the corpus manifest (P1)

- [X] T003 [US1] Implement scanCorpus: list the delivered folder (`studio.io.chart`-mapped error `chart.corpus.folder` when missing or unreadable); rows only for folders named three digits + space; exactly one `.mid` else skipped with reason `no MIDI file` / `N MIDI files`; effective source `source.txt` or `source - version N.txt` for `... - version N.mid`; raw reply `<replies>/NNN/reply.txt`, else `<replies>/NN/reply.txt` when NNN starts with 0, else `reply-original.txt`, else the source, with raw_from `replies|reply-original|source`; funk build_date = the YYYY-MM-DD after the funk credit text inside the delivered MIDI (research R3); rows ordered by (number, folder) in an ordered map, in src/mgl/chart_corpus.cpp
- [X] T004 [US1] Write tests: temp corpus with `035 A` (reply folder `035`), `002 B` (reply folder `02` only), `007 C - version 2` folder holding `C - version 2.mid` + `source - version 2.txt` + `reply-original.txt`, `010 D` (no MIDI, skipped), `Old song` (ignored); assert rows, raw_from, effective source names and order, in tests/mgl/chart_corpus_check.cpp

## Phase 4: User Story 2 - Run the corpus and read the totals (P1)

- [X] T005 [US2] Implement corpusSong (paritySong, then raw first pass: raw bytes == source bytes reuses the match; else compileChart on the raw text alone and compareCanonical with the delivered MIDI: yes | no (canonical_differs) | stopped (build_stopped:<code>) | empty (missing_file:raw_reply)) and runCorpus over several manifests with totals per dialect and overall (matched = match; mismatched = cause canonical_differs; failed = the rest) in src/mgl/chart_corpus.cpp
- [X] T006 [US2] Add `chart manifest` and `chart corpus` rows to addChartCommands (holdout guard on every argument and every manifest path before reading; `studio.usage.chart`, `studio.io.chart`, `studio.parse.chart`, `studio.refused.chart.holdout_path`; results `mg.chart.manifest/1` and `mg.chart.corpus/1`; outcome match only with ≥1 row all matched; exit 0 for a verdict) in src/cli/studio/studio_chart.cpp
- [X] T007 [US2] Write tests: the temp corpus's manifest run gives 035 matched with raw first pass yes (raw == source), a song with a raw reply that differs but builds the same music (raw first pass yes), a raw reply that stops (stopped with build code), a delivered MIDI from another song (mismatched, canonical_differs); totals add up; an empty manifest gives outcome mismatch, in tests/mgl/chart_corpus_check.cpp

## Phase 5: Polish

- [X] T008 Register core.chart_corpus (fixture folder argument, PASS_REGULAR_EXPRESSION "chart_corpus_check: OK") in tests/mgl/CMakeLists.txt
- [X] T009 Re-configure and compile mg_core_mgl, chart_corpus_check and mg_studio_cli through cmake/build_token.cmake (QUIET checked)

## Dependencies

T001 → T002 → US1 (T003-T004) → US2 (T005-T007) → T008-T009. The corpus run (quickstart) waits for the factory to stop and the window to reset.

## Implementation strategy

US1 alone gives a reviewable manifest; US2 is the proof.

## Notes (implement, 2026-12-14)

- T009: configure rc=0; build c3574-b1 (`mg_core_mgl chart_corpus_check mg_studio_cli`, 510 steps after the integ merge) rc=0, token 2/4, no warnings. core.chart_corpus written, not run (BUILD-1000).
- T006: the commands join `chart parity` in addChartCommands; registration in studio_core.h / studio_commands.cpp is still the lead's change.
- The corpus run itself (quickstart) has not run: the factory processes were still running.

## Phase 6: Convergence

- [X] T010 Move the funk build-date read out of scanCorpus into fillBuildDates, called by `chart manifest` only after every row path passed the holdout guard, in include/midigenesis/mgl/chart_corpus.h, src/mgl/chart_corpus.cpp, src/cli/studio/studio_chart.cpp and tests/mgl/chart_corpus_check.cpp per FR-010 (partial)

## Phase R: Second-reader fixes (2026-12-14)

- [X] T101 M3: funk build date from the factory's status.tsv (`--status`), else the delivered credit line; `build_date_from` column in the manifest and the corpus table, counts in the totals, in include/midigenesis/mgl/chart_corpus.h, src/mgl/chart_corpus.cpp, src/cli/studio/studio_chart.cpp; core.chart_corpus checks both sources per FR-005
