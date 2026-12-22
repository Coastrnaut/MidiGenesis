# Tasks: Key evidence for a phrase, honest ties and the full mode contract

**Input**: spec.md, plan.md, data-model.md, contracts/key-phrase.md

## Phase 1: Foundation

- [x] T001 Hand out the 24 scores in include/midigenesis/analysis/key_estimate.h and src/analysis/key_estimate.cpp without changing a value, a default or the JSON (FR-009)
- [x] T002 Unit include/midigenesis/analysis/key_phrase.h and src/analysis/key_phrase.cpp: notes of a bar range, tie text

## Phase 2: User Story 1, the key of a phrase (P1)

Independent test: bars 1-4 in C major, bars 5-8 in E flat major.

- [x] T003 [US1] Phrase answer with best five keys, thirds and mode; "`mode` is `major` or `minor` only when the key is untied between modes and that mode's third weighs more" (FR-002) in src/analysis/key_phrase.cpp
- [x] T004 [US1] Option `--bars` with its refusals in src/cli/studio/studio_theory.cpp (FR-001, FR-006)

## Phase 3: User Story 2, ties and estimates (P1)

Independent test: planted notes that fit two keys equally.

- [x] T005 [US2] Text, declared key and accuracy statement; "`accuracy`: always `not_measured`" (FR-003, FR-004)
- [x] T006 [US2] Tied keys on the song card and no false mismatch in src/shell/song_content.cpp (FR-003)

## Phase 4: User Story 3, sections (P2)

Independent test: a section on each half of the planted song.

- [x] T007 [US3] Section rows with chords; "`name` is `null` unless the mode is `major` or `minor` and the chord is known"; option `--sections` (FR-005)

## Phase 5: User Story 4, the mode contract (P2)

Independent test: the committed record and planted changes.

- [x] T008 [US4] core.key_all_modes with its record tests/r6/theory/key/key_all_modes.txt (FR-007)
- [x] T009 [US4] core.key_invariance over all eight combinations (FR-008)

## Phase 6: Tests, docs and checks

- [x] T010 core.key_phrase and core.song_card_key_tie in tests/r6/theory/key/key_phrase_check.cpp; cli.studio_theory_key_phrase in tests/r6/theory/cli/
- [x] T011 docs/cli/README.md, docs/lab/engineering/rounds/round6/contracts/key-estimate.md, the generated command reference and the interface index
- [x] T012 Plant each fault of SC-004, see its check fail, restore, and record it in quickstart.md

## Dependencies

T001 and T002 before all; T003 before T004, T005 and T007; T011 and T012 last. T006, T008 and T009 can run in parallel with T007.

## Implementation Strategy

User Stories 1 and 2 answer the common question honestly; 3 repeats it per section; 4 protects the existing estimate.
