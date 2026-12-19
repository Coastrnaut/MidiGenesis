---
description: "Tasks for MG-1476 lyric setting onto a melody"
---

# Tasks: Set a stress-marked lyric onto an existing melody

**Input**: `specs/1476-mg-1476-evaluation-melody-and-motif-musician-interact/`

**Tests**: requested by the ledger AC (`core.melody.lyrics_stress_alignment`).

## Phase 1: Setup

- [ ] T001 Read include/midigenesis/generators/lyric_prosody.h and src/generators/lyric_prosody.cpp (MG-1613) to reuse `parseLyric` and `lyricStrongSlot`

## Phase 2: Foundational

- [ ] T002 Declare in include/midigenesis/generators/lyric_prosody.h: `kMaxLyricMelodyOnsets = 4096`, `struct LyricGroup {syllable, line, text, stressed, firstOnset, noteCount (>= 1), startTick}`, `struct LyricSetting {onsets, groups, set, leftOut, stressed, stressedOnStrong, std::optional<double> share, stressMarks}` and `Result<LyricSetting> setLyricOnMelody(const Lyric&, const TimeMap&, const std::vector<Note>& melody)`

## Phase 3: User Story 1 - Fit words to an existing melody (P1)

**Goal**: optimal syllable groups with stresses on strong beats. **Independent test**: planted melody + lyric.

- [ ] T003 [US1] In src/generators/lyric_prosody.cpp collect onsets (distinct starts of notes with duration > 0, ascending); refuse more than 4,096 with `composer.brief.lyrics`; mark each onset strong iff it lies on the eighth grid (ppq/2 from its bar start) and `lyricStrongSlot` says so
- [ ] T004 [US1] In src/generators/lyric_prosody.cpp implement the O(S×N) dynamic programme (score = 2·N_max·stressedOnStrong + unstressedOffStrong, ties → earliest starts), with set = min(S, N); the last group takes every remaining onset
- [ ] T005 [US1] Write tests/core_standalone/lyric_setting_check.cpp: a 4/4 melody of eighths and quarters over 4 bars and a stress-marked lyric where the one-per-note mapping scores < 80% and the setter scores >= 80%; groups contiguous, ordered, covering every onset; melody vector equal before/after; determinism
- [ ] T006 [US1] Register `core.melody.lyrics_stress_alignment` (program `lyric_setting_check`, "lyric_setting_check: OK") in tests/generators/CMakeLists.txt

## Phase 4: User Story 2 - Report (P2)

- [ ] T007 [US2] In src/generators/lyric_prosody.cpp fill the report: set, leftOut, stressed (over set syllables), stressedOnStrong, share (absent when no set syllable is stressed), stressMarks
- [ ] T008 [US2] Extend the test with: over-long lyric (exact leftOut), no stress marks (share absent, stressMarks false), empty melody (set 0), 4,097 onsets refused

## Phase 5: Polish

- [ ] T009 Build `lyric_setting_check` and run the new test plus `backlog.cap_0223.ac06_lyric_prosody_from_brief` (MG-1613 unchanged) through the test token

## Dependencies

T002 → T003 → T004 → T005/T006; T007 after T004; T008 after T007.

## Parallel examples

T005 (test) can be drafted while T004 is written (different files).

## Implementation strategy

MVP = US1; US2 adds the report checks.
