# Tasks: Voice-leading details for polyphonic parts, intended parallels and part distance

**Input**: spec.md, plan.md, data-model.md, contracts/voice-details.md

## Phase 1: Foundation

- [x] T001 Add the core unit in include/midigenesis/theory/voice_details.h and src/analysis/voice_details.cpp with the report type and its JSON (FR-010)

## Phase 2: User Story 1, polyphonic parts (P1)

Independent test: a planted song with one two-note part.

- [x] T002 [US1] Version 2 report on the song and the list of split parts with their number of lines (FR-002) in src/analysis/voice_details.cpp
- [x] T003 [US1] Option `--details` in src/cli/studio/studio_theory.cpp; without it no changed byte; refusals of the contract (FR-001)

## Phase 3: User Story 2, intended parallels (P1)

Independent test: a planted power-chord riff, a triad move and a parallel between two parts.

- [x] T004 [US2] Style `power_chords` moves parallels of one part's power chords to `intended` (FR-003) in src/analysis/voice_details.cpp and `--style` in src/cli/studio/studio_core.cpp

## Phase 4: User Story 3, part pairs (P2)

Independent test: planted parts with known moments, crossings and distances.

- [x] T005 [US3] Pair table; "`crossing_share` and `mean_distance` are `null` when `moments` is 0"; "`ordered` is false for equal medians; then `crossings` and `crossing_share` are `null`" (FR-004, FR-006)

## Phase 5: User Story 4, leading tone (P2)

Independent test: one melody in major, in Mixolydian and with a key change.

- [x] T006 [US4] Leading-tone counts by the key at each finding's bar; "`applies` + `left_out` = metric leading-tone findings" (FR-005)

## Phase 6: Tests, docs and checks

- [x] T007 core.voice_details and core.voice_chord_labels in tests/r6/theory/voice/voice_details_check.cpp (FR-002 to FR-006, FR-008)
- [x] T008 core.voice_no_change in the same file: baseline and aggregate equality joined, song by song (FR-007)
- [x] T009 cli.studio_theory_details and cli.studio_theory_commands in tests/r6/theory/cli/ (FR-001, FR-009)
- [x] T010 docs/cli/README.md, the generated command reference and the interface index
- [x] T011 Plant each fault of SC-004, see its check fail, restore, and record it in quickstart.md

## Dependencies

T001 before all; T002 before T004; T010 and T011 last. T005 and T006 can run in parallel with T003.

## Implementation Strategy

User Stories 1 and 2 make the check useful for real songs; 3 and 4 add rows to the same report.

## Phase 7: Convergence

- [x] T012 Name exit 2 `studio.usage.params` for an unknown style in contracts/voice-details.md and docs/cli/README.md, as the command catalogue refuses it before the command runs, per plan: contracts/voice-details.md (contradicts)
