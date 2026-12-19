# Tasks: Lyric prosody from the brief

**Input**: [spec.md](spec.md), [plan.md](plan.md), contracts/

**Tests**: the ledger acceptance test is required (FR traceability).

## Phase 1: Setup

- [X] T001 Register `backlog.cap_0223.ac06_lyric_prosody_from_brief` (program `lyric_prosody_check`, pass text `lyric_prosody_check: OK`) in tests/workspace_alternatives.cmake

## Phase 2: Foundational

- [X] T002 Declare LyricSyllable (text 1..64 bytes), LyricLine, Lyric (<= 4,096 bytes, <= 512 syllables), parseLyric, lyricStrongSlot, LyricPlacement and placeLyric in include/midigenesis/generators/lyric_prosody.h

## Phase 3: User Story 1 - Set my words to the melody (P1)

- [X] T003 [US1] Implement parseLyric and lyricStrongSlot in src/generators/lyric_prosody.cpp (composer.brief.lyrics refusals)
- [X] T004 [US1] Implement placeLyric in src/generators/lyric_prosody.cpp (eighth slots, stressed on strong, unstressed on weak, lines in new bars, durations, left-out count, pitches from the lead or nearest chord tone)
- [X] T005 [US1] Add ComposeRequest::lyrics in include/midigenesis/generators/song.h and apply it last in composeSong in src/generators/song.cpp (first lead track, report notes)
- [X] T006 [US1] Add SongBrief::lyrics (JSON key `lyrics`, written only when set; briefIssues composer.brief.lyrics; requestFromBrief copies it) in include/midigenesis/composer/brief.h and src/composer/brief.cpp
- [X] T007 [US1] Store ComposeRequest::lyrics in package requests only when non-empty in src/export/package.cpp
- [X] T008 [P] [US1] Write tests/core_standalone/lyric_prosody_check.cpp part 1: parse cases; placement in 4/4, 3/4, 6/8, 12/8 (counts, strong/weak); compose from a brief with a lyric (lead notes in span = syllables, stresses strong); deterministic twice

## Phase 4: User Story 2 - The brief is the only source of stress (P1)

- [X] T009 [US2] Extend tests/core_standalone/lyric_prosody_check.cpp: no marks -> all unstressed and report note; brief and request without lyric compose the same song as an untouched request; brief JSON without lyric keeps its bytes; package round trip; no lead track reported; a lyric longer than the song reports left-out syllables

## Phase 5: Polish

- [X] T010 Build agent-ninja-release and run the feature test plus the composer brief and package tests

## Dependencies

Setup -> Foundational -> US1 -> US2 -> Polish. Test tasks marked [P] can be written beside the implementation tasks of
the same story (different file).

## Implementation Strategy

MVP is User Story 1; User Story 2 adds the refusal and nothing-written checks to the same test.

## Phase 6: Convergence

- [X] T011 Keep `generate --lyrics TEXT` (src/cli/main.cpp, src/cli/brief_options.cpp/.h) as the command-line form of the brief field: it fills SongBrief::lyrics, sets ComposeRequest::lyrics, prints the `note: lyric:` report lines, and is documented in docs/cli/README.md; refusals use the same composer.brief.lyrics rules per FR-001 (unrequested)
