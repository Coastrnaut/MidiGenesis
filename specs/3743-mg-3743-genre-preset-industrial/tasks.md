# Tasks: industrial and metal presets; honest genre adherence (MG-3743)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/adherence-genre-item.md
**Tests**: requested by the spec (planted prompts, hashes); they are listed in each story.

## Phase 1: Setup

- [x] T001 Record seed-1 MIDI SHA-256 hashes of the 57 earlier presets with the pre-change build into tests/cli/expected/presets_unchanged_mg3743/hashes.txt

## Phase 2: Foundational

- [x] T002 Add `unmatchedGenre`, `suggestions`, `otherUnmatched` to PresetResolution in include/midigenesis/generators/preset_alias.h and `reason` to AdherenceItem in include/midigenesis/analysis/analysis.h (empty by default)

## Phase 3: User Story 1 - industrial and metal presets (P1)

Independent test: planted prompts resolve to the new presets; seeds 1..8 compose.

- [x] T003 [US1] Append `industrial_metal` and `metal` (research.md R1) after `trap` in src/generators/genre_profiles.cpp
- [x] T004 [US1] Add synonyms "industrial", "industrial rock", "heavy metal", "thrash", "thrash metal", "doom metal", "death metal", "nu metal" in src/generators/preset_alias.cpp
- [x] T005 [US1] Add weight overrides industrial_metal -> rock and metal -> rock in src/analysis/analysis.cpp
- [x] T006 [US1] Update counts 57 -> 59 (earlier 57 unchanged) in tests/core_standalone/genre_presets_check.cpp and tests/core_standalone/preset_aliases_check.cpp
- [x] T007 [US1] New tests/core_standalone/genre_preset_industrial_check.cpp: the 11 planted prompts of SC-001, seeds 1..8 compose, distortion guitar program 30, weight basis derived:rock, `industrial` analysis profile unchanged; register it in tests/core/CMakeLists.txt (where the core_standalone checks are registered) as core.genre_preset_industrial_mg3743

## Phase 4: User Story 2 - honest adherence (P1)

Independent test: "punk at 150 bpm" scores below 1.0 with a reason; a no-genre prompt is unchanged.

- [x] T008 [US2] Fixed list of genre words without a preset and their suggestions (research.md R2); record the first one on a fallback in src/generators/preset_alias.cpp
- [x] T009 [US2] promptAdherence adds the soft unmatched genre item in src/analysis/analysis.cpp; "reason" written only when non-empty in src/analysis/adherence/brief_parse.cpp
- [x] T010 [US2] Adherence cases (punk, electronic, no genre word, matched genre) in tests/core_standalone/genre_preset_industrial_check.cpp

## Phase 5: User Story 3 - generate says "did you mean" (P2)

- [x] T011 [US3] Fallback announcement appends `"<word>" names no preset (did you mean <presets>?)` in src/generators/preset_alias.cpp; case in tests/core_standalone/genre_preset_industrial_check.cpp

## Phase 6: User Story 4 - earlier presets unchanged (P1)

- [x] T012 [US4] tests/cli/presets_unchanged.cmake regenerates the 57 seed-1 songs and compares hashes with T001's file; register as cli.presets_unchanged_mg3743 in tests/cli/CMakeLists.txt

## Phase 7: Polish

- [x] T013 docs/guides/engines.md: preset rows, aliases, analysis profile counts (59 presets: 15 authored, 38 derived, 6 neutral), genre words without a preset
- [ ] T014 Build midigenesis and the touched tests; run core.genre_presets, core.preset_aliases, core.genre_preset_industrial_mg3743, cli.presets_unchanged_mg3743, test_genre_profiles and the cli adherence tests

## Dependencies

T001 before T003. T002 before T008-T011. US1 and US2 touch the same files in different functions: do them in order.
Parallel: T006 and T013 can run beside T007.

## Implementation strategy

MVP = US1 + US4 (presets with unchanged earlier bytes); then US2 and US3.
