# Tasks: GigaMIDI selection of known released songs (MG-3709)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/cli.md](contracts/cli.md)
**Tests**: required by the spec (FR-016, SC-001, SC-002), synthetic only.

## Phase 1: Setup

- [x] T001 Add giga.cpp and giga_commands.cpp to tools/evidence/CMakeLists.txt and register gigaCommands() in tools/evidence/commands.h and tools/evidence/commands.cpp

## Phase 2: Foundational

- [x] T002 Add the shared note-content hash (FR-009: "d p o l" lines, 1/48 beat, sorted, sha256; pairing per track, channel and pitch first-on first-off; open notes end at their track's end; SMPTE division fails) and a one-parse `fileFactsAndHash` in tools/evidence/lakh.h and tools/evidence/lakh.cpp, keeping `fileFacts` unchanged in behaviour
- [x] T003 Move the lead-lane helper of tools/evidence/lakh_commands.cpp into a shared function (tools/evidence/lakh.h `leadLaneCells`) used by both commands

## Phase 3: User Story 1 - Select the known released songs (P1)

**Independent test**: evidence.giga_select on a synthetic folder; corpus rows and every count as expected.

- [x] T004 [US1] Streaming RFC 4180 CSV reader (quoted commas, quotes, line breaks; 1 MiB buffer) in tools/evidence/giga.h and tools/evidence/giga.cpp
- [x] T005 [US1] Genre map reader (header `field value genre`; values casefolded; labels, "(none)", "(descriptive:x)") and the tier rules G1/G2 ("every value maps to one genre") in tools/evidence/giga.cpp
- [x] T006 [US1] The isolated eligibility decision (FR-007): no_spotify_match, match_score_below_0_5 (list maximum), no_artist_or_title, released_no_genre, else genre and tier; G3 artist majorities (>= 3 labelled files, >= 70%) from whole-CSV G1/G2 rows plus Lakh T1/T2, in tools/evidence/giga.cpp
- [x] T007 [US1] giga-select command in tools/evidence/giga_commands.cpp: pins (CSV, map, rules), pass 1 (majorities, repeated MD5 refusal), pass 2 (eligibility, Lakh MD5), parallel read and hash by candidate index (--jobs), content de-duplication, section 1.4 filters, folds, lead lanes, corpus.tsv / lead_map.tsv / selection.json per contracts/cli.md, refusals (repository, existing outputs)
- [x] T008 [US1] Synthetic test program tests/evidence/giga/test_giga.cpp (select: every reason reached, drops plus kept equals rows, corpus columns and order, no path/md5/artist/title in selection.json) registered in tests/evidence/CMakeLists.txt as evidence.giga_select

## Phase 4: User Story 2 - De-duplication with a shared content hash (P1)

- [x] T009 [US2] Test case `hash` in tests/evidence/giga/test_giga.cpp: velocity, tempo, meta, track name and track order changes keep the hash; one pitch, onset or duration step, or a drum-channel move, changes it; registered as evidence.giga_hash
- [x] T010 [US2] Test case `dedup` in tests/evidence/giga/test_giga.cpp: Lakh MD5 copy, Lakh content copy, two Giga copies (lowest MD5 kept); registered as evidence.giga_dedup

## Phase 5: User Story 3 - Counts and refusals (P2)

- [x] T011 [US3] Test case `refusals` (pin mismatch, repeated MD5, output inside a Git tree, existing output) and `determinism` (--jobs 1 vs 4 byte-identical) in tests/evidence/giga/test_giga.cpp; registered as evidence.giga_refusals and evidence.giga_determinism

## Phase 6: Polish

- [X] T012 Build Release through the build token; run `ctest -R "^evidence\.(giga|lakh)_"` through the test token (9fd7670e1e: 8/8)
- [X] T013 Run `ctest --preset agent-ninja-product` through the test token (tests/ and CMake changed) (2394/2396 at c3bc66fbf3; core.unspecified_order fixed in 6580dea6b1, core.factory_run load-only flake, both pass in a rerun)
- [X] T014 Real run per quickstart.md once the lead confirms all three splits are unpacked; report counts (dedup against Lakh, filter drops, per genre and tier, RnB and Metal first) and the elapsed time (SC-004) (giga-run/select, 42 s, kept 8,469, combined 22,202, combined_corpus_sha256 f2271b88)

## Dependencies

T001 -> T002/T003 -> T004..T007 -> T008..T011 -> T012 -> T013; T014 after T012 and the lead's go.

## Parallel opportunities

T004 and T005 touch the same file; the work is sequential in one slot.

## Implementation strategy

US1 with the hash (T002) first, then the tests, then the real run.
