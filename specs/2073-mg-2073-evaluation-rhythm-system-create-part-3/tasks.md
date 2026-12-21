# Tasks: MG-2073

## Phase 1: Kicks follow the bass (US1, 2026-12-12)

- [X] T001 [US1] `kicksFollowBass` and `ComposeRequest::drumsFollowBass` in include/midigenesis/generators/song.h and src/generators/song.cpp (FR-001 to FR-004)
- [X] T002 [US1] `--drums-follow-bass` and the printed notes in src/cli/main.cpp; docs/cli/README.md
- [X] T003 [US1] Package and project round trip in src/export/package.cpp
- [X] T004 [US1] `drums_follow_bass_check` parts bass and fill in tests/core_standalone/drums_follow_bass_check.cpp (FR-005)

## Phase 2: Drums follow the parts (US1 and US2, 2026-12-21)

- [X] T005 [US1] `drumsFollowParts` with the bar and chord rules in include/midigenesis/generators/song.h and src/generators/song.cpp (FR-006, FR-008)
- [X] T006 [US2] Fill fitted to the parts in src/generators/song.cpp (FR-007)
- [X] T007 [US1] `--drums-follow-parts`, its refusal and notes in src/cli/main.cpp; src/export/package.cpp; docs/cli/README.md
- [X] T008 [US1] Test: sync check with a planted failure, chord changes, silent bars, a song, storage, in tests/core_standalone/drums_follow_bass_check.cpp
- [X] T009 [US2] Test: a fill moved into a section is refused, a planted fill hit by hit, the fills of a song, in tests/core_standalone/drums_follow_bass_check.cpp
- [X] T010 [US1] Command line checks in tests/cli/beat_feel.cmake

## Phase 3: Records

- [ ] T011 Build and run `backlog.cap_0477c.ac01_drums_conditioned_on_bass_chords`, `backlog.cap_0477c.ac02_drum_fill_at_section_edges` and `cli.beat_feel` (SC-001, SC-002)

The tool and window routes that were task T005 before 2026-12-21 are a proposed follow-up; its acceptance text is in plan.md.
