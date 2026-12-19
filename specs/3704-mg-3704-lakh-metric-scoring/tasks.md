# Tasks: Score the Lakh MIDI Dataset with every metric (MG-3704)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Gate on implement**: implement starts only after MG-3703 (`studio metrics batch`, slot-4) is reported done and merged
(pipelined Spec Kit, schedule rule 2). No task touches metric code (guard: no metric value changes).

Tests are requested by the spec (SC-001, synthetic folder only; FR-014: no test reads the dataset).

## Phase 1: Setup

- [X] T001 Merge main (with MG-3703) into feat/mg-3704-lakh-scoring and confirm `studio metrics batch` and its table header in src/ match contracts/cli.md (no edit to MG-3703 files)
- [X] T002 Add `lakh.cpp` and `lakh_commands.cpp` to `mg_evidence_lib` in tools/evidence/CMakeLists.txt and declare `lakhCommands()` in tools/evidence/commands.h, registered in tools/evidence/commands.cpp

## Phase 2: Foundational

- [X] T003 Declare the pure selection API in tools/evidence/lakh.h: input parsing (match scores, track list `track<SEP>song<SEP>artist<SEP>title`, mismatch lines `ERROR: <SONG TRACK>`, sha256 list `sha256 *path`), `FileFacts` (parsed, seconds, pitched tracks, drum track, 4/4 share), selection result and summary types per data-model.md
- [X] T004 Implement the input parsers and the artist key (strip spaces; casefold ASCII plus simple one-to-one folding of Latin-1 Supplement, Latin Extended-A, Greek and Cyrillic uppercase; `artist_fold_limited` flag) and fold = sha256("lakh:"+key) big-endian mod 5 in tools/evidence/lakh.cpp
- [X] T005 Implement `FileFacts` from SMF bytes in tools/evidence/lakh.cpp with `mg::midi::readSmf`: tempo and metre events merged across chunks by tick (later chunk, then later event wins at equal ticks); end tick = max(last note-off, last end-of-track); seconds with 500,000 us per quarter before the first tempo; pitched track = chunk with a note on a channel other than index 9; drum track = chunk with a note on channel index 9; 4/4 share over [0, end tick), no signature = 4/4

## Phase 3: User Story 1 - Select the corpus (P1)

**Independent test**: `evidence.lakh_select` on a synthetic folder; selection and every drop count equal the hand-computed values.

- [X] T006 [US1] Implement the ordered steps in tools/evidence/lakh.cpp (FR-003): best track per MD5 (ties: smaller track id); score >= 0.5; mismatch exclusion; one per track (highest score, ties smallest MD5); no-artist removal; validity in the order missing_file, parse, length_below_60s, length_above_600s, pitched_tracks_below_3, no_drum_track, metre_4_4_below_90pct; 20 score bins ([0.05k, 0.05(k+1)), last bin holds 1.0); fold counts; distinct artist keys
- [X] T007 [US1] Implement `lakh-select` in tools/evidence/lakh_commands.cpp: options `--root --out-dir --overwrite --json`; sha256 check of the three inputs against lmd_full.tar.gz.sha256 before any MIDI read (exit 5 on mismatch or missing entry); refuse an out-dir inside a Git working tree (exit 5, FR-016); write corpus.tsv (`path\tmd5\ttrack\tscore\tfold\tartist_key`, ascending md5), artist_keys.tsv (every MSD track's key), sample1000.tsv, rest.tsv (`path\tmd5`, every lmd_full `*.mid` not in the corpus, ascending md5) and selection.json (schema `mg.lakh.selection.v1`) through temp files renamed into place; exit 7 when an output exists without --overwrite
- [X] T008 [US1] Write tests/evidence/lakh/test_lakh.cpp case `select`: build under the given work folder a synthetic Lakh folder (SMF files written with `mg::midi::writeSmf`, one per drop reason plus kept files across several artists, a file matching two tracks, two files on one track with equal scores, a mismatch-list track, a track missing from the track list, a sha256 list) and check corpus.tsv, rest.tsv, selection.json counts, same-artist same-fold, and byte-identical output on a second run
- [X] T009 [US1] Add case `refusals` to tests/evidence/lakh/test_lakh.cpp: changed input sha256 (exit 5, no output), malformed match_scores.json (exit 5), existing output without --overwrite (exit 7), out-dir inside a planted `.git` folder (exit 5)
- [X] T010 [US1] Register `mg_evidence_lakh_test` and tests `evidence.lakh_select` and `evidence.lakh_refusals` (LABELS evidence, TIMEOUT 300, work folder under the build tree) in tests/evidence/CMakeLists.txt

## Phase 4: User Story 2 - Score the corpus (P1)

**Independent test**: quickstart steps 3-4 on the real dataset (operator run, not a CTest test).

- [X] T011 [US2] Run quickstart step 2 (lakh-select on C:/GIT/MidiGenesis-tmp/lakh into C:/GIT/MidiGenesis-tmp/lakh-run) with a Release build copied out of the slot; record the step counts and compare with research's 895 / 18,110 (report both numbers on any difference)
- [X] T012 [US2] Run quickstart step 3: sample1000 with `--jobs 1` and `--jobs 4`, equal sha256; lakh-select twice, byte-identical outputs
- [X] T013 [US2] Run quickstart step 4 (stage 1 over corpus.tsv) and tell the lead the stage 1 table is ready for MG-3705

## Phase 5: User Story 2b - Stage 2 in the background (P3)

- [X] T014 [US2b] NOT RUN (research-lakh.md section 21, decision 248: stage 2 counted, never scored). Start quickstart step 5 (stage 2 over rest.tsv) as a background run with below-normal priority; it never blocks MG-3705

## Phase 6: User Story 3 - Counts-only summary (P2)

**Independent test**: `evidence.lakh_summary` on a synthetic MG-3703-shaped table; output holds counts only.

- [X] T015 [US3] Implement `lakh-summary` in tools/evidence/lakh.cpp and tools/evidence/lakh_commands.cpp: options `--selection --table [--rest-table] --out --overwrite --json`; per stage scorer_sha256, rows, scored, failed, failed_by_reason (io, parse, melody-track, other), per metric known/unknown counts; refuse (exit 5) a header not in the MG-3703 form or differing scorer_sha256 values; attribution text S1261-S1264; no path, md5, track id or artist in the output
- [X] T016 [US3] Add case `summary` to tests/evidence/lakh/test_lakh.cpp (synthetic table with ok and error rows, bad header refused, mixed scorer hash refused, output searched for 32-hex strings and `TR` ids: none) and register `evidence.lakh_summary` in tests/evidence/CMakeLists.txt
- [X] T017 [US3] Run quickstart step 6 after stage 1 (and again after stage 2) and commit specs/3704-mg-3704-lakh-metric-scoring/evidence/summary.json and evidence/run.md (input sha256s, both sample sha256s, commit, counts, attribution, the scorer_sha256 and `git diff --stat main...` showing no file under src/analysis or other metric code changed, SC-006); check SC-005 over the committed files

## Phase 6b: Shared lead-lane rule (lead addition 2026-12-18, FR-017/FR-018)

- [X] T020 [US1] Implement `mg::analysis::leadLaneByRule` (rule `mg3706-highest-median-30pct-v1`) in include/midigenesis/analysis/lead_lane_rule.h and src/analysis/lead_lane_rule.cpp (mg_core, Qt-free)
- [X] T021 [US1] lakh-select: lead columns in corpus.tsv, lead_map.tsv and sample1000_lead_map.tsv, lead counts in selection.json (tools/evidence/lakh_commands.cpp); lakh-summary records lead_mapped_rows and stage 1 lead_rule (tools/evidence/lakh.cpp)
- [X] T022 [US1] Tests on planted compositions and the synthetic folder (tests/evidence/lakh/test_lakh.cpp)
- [X] T023 After MG-3703 merges, switch leadOf() to MG-3703's `openSongForAnalysis` so the lead index and name come from the exact loader of the batch (tools/evidence/lakh_commands.cpp)

## Phase 7: Polish

- [ ] T018 (partial, builds held by the lead: lakh tests pass; targeted evidence/metrics_batch/qt_free 163/164 with evidence.r7_endpoint_poller passing alone; product guards still to run) Build Release through the build token, run `ctest -R "^evidence\.lakh_"` and the touched-area evidence tests plus `ctest --preset agent-ninja-product` (tests/ and CMake changed), confirm the new sources hold no network or process-start call (FR-011), and regenerate any generated command catalogue that lists mg_evidence commands if a check requires it
- [X] T019 Update quickstart.md with the measured evidence and tick tasks; restore .specify/feature.json to main's version before handing over

## Dependencies

- T001 needs MG-3703 merged. T003-T005 before T006. T006-T007 before T008-T010 and T011. T011 before T012-T014.
  T015-T016 independent of T011-T014; T017 needs T013 and T015 (and T014 for the stage 2 numbers).
- MG-3705 needs T013 only.

## Parallel opportunities

- T004 and T005 (different functions in one file, written in sequence by one agent; no parallel file split).
- T015/T016 can be written while stage 1 (T013) runs.

## Implementation strategy

MVP = US1 (selection with tests) then US2 stage 1, handed to MG-3705 at once; US3 summary and stage 2 follow.
