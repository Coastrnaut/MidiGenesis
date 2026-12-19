---
description: "Tasks for MG-1474 song-level theme stream"
---

# Tasks: Song-level theme stream for MGL compile

**Input**: `specs/1474-mg-1474-evaluation-melody-and-motif-musician-create-part-2/` (plan, spec, research, data-model, contracts)

**Tests**: requested by the ledger AC (`mgl.compile.song_level_theme_stream`).

## Phase 1: Setup

- [ ] T001 Confirm no other branch work touches the compiler options block in include/midigenesis/mgl/compiler.h (read `git log -3 -- include/midigenesis/mgl/compiler.h`)

## Phase 2: Foundational

- [ ] T002 Add `bool songTheme = false;` to `CompileOptions`, and `PhraseStructureEntry {track, section, sectionIndex, labels}` plus `std::vector<PhraseStructureEntry> phraseStructure;` to `CompileResult` in include/midigenesis/mgl/compiler.h

## Phase 3: User Story 1 - One basic idea across the song (P1)

**Goal**: lead ENGINE cells share one song-level stream per track. **Independent test**: the program test's recurrence count.

- [ ] T003 [US1] In src/mgl/compiler.cpp compute the engine-run stream key: with `options.songTheme` and a lead-role track use `mgl/<track>/song_theme` (Name keys) or `mgl/t<index>/song_theme` (Position keys); leave the variation, tension and tension_shape substreams on `cellKey(cell)`
- [ ] T004 [US1] In src/mgl/compiler.cpp store `c.metadata["mgl.theme_stream"] = "song"` only when the option is on

## Phase 4: User Story 2 - Phrase structure report (P1)

- [ ] T005 [US2] In src/mgl/compiler.cpp implement the FR-005 labelling (two-bar phrases from the section start; onsets relative to the phrase start + intervals of the highest pitch per onset; exact → same letter, same onsets or ≥ half equal intervals → prime, else next letter A..Z then A2..; empty phrase `-`) and fill `phraseStructure` for each lead track with ENGINE cells, per unmuted ENGINE section, in track then section order, only when the option is on
- [ ] T006 [US2] In src/cli/mgl_cli.cpp add `--song-theme` to `mgl compile` (sets `o.songTheme`) and print `phrase structure: <track> <section>: <labels>` lines on stderr after the diagnostics; document the flag in the command's usage text
- [ ] T007 [US1] [US2] Write tests/core_standalone/song_theme_stream_check.cpp: fixture plan with a lead ENGINE track over four sections; (1) option off equals default options byte for byte; (2) option on: ≥2 later sections whose first phrase letter equals the song's first letter, and fewer with the option off; (3) one report entry per lead section; (4) two compiles with the option are identical; (5) metadata key present only when on
- [ ] T008 [US1] Register `mgl.compile.song_level_theme_stream` in tests/generators/CMakeLists.txt (program `song_theme_stream_check`, PASS_REGULAR_EXPRESSION "song_theme_stream_check: OK")

## Phase 5: User Story 3 - Reproduce (P2)

- [ ] T009 [US3] Add a trailing `bool songTheme = false` parameter to `mgl::replayPlan` in include/midigenesis/mgl/replay.h and src/mgl/replay.cpp, passed to the compile options
- [ ] T010 [US3] In src/cli/studio/studio_reproduce.cpp read `mgl.theme_stream == "song"` from the stored song metadata and pass it to `replayPlan`; name it in the JSON output only when set
- [ ] T011 [US3] Extend the program test to replay the plan with `replayPlan(..., songTheme=true)` and compare its SMF hash with the direct compile

## Phase 6: Polish

- [ ] T012 Build the touched targets and run `ctest -R "^mgl\.compile\.song_level_theme_stream$"` plus the cli and mgl suites through the test token
- [ ] T013 Confirm the default path is unchanged: run the MGL golden/corpus tests (`ctest -R "^mgl\."`)

## Dependencies

T002 → T003/T004/T005 → T006/T007 → T008; T009 → T010/T011. US3 depends on US1.

## Parallel examples

T006 (CLI) and T009 (replay) touch different files and can proceed together after T002.

## Implementation strategy

MVP = US1 + US2 (the AC); US3 keeps reproduction exact.
