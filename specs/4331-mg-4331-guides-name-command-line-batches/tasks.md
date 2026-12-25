# Tasks: The guides name the batches that Offline doesn't stop (MG-4331)

**Input**: Design documents from `specs/4331-mg-4331-guides-name-command-line-batches/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/sentence.md

**Tests**: the sentence must be true and must stay in the guides; tests first, the check of the guides seen to fail without the sentence.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [X] T001 Register `docs.command_line_batches`, tests/song_album_guide.cmake (reader tick01, 2026-12-24: tests/song_album_guide.cmake:30-32; docs.command_line_batches Passed)

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - A person who wants to stop everything finds the exception (P1)

**Goal**: the sentence stands where the two modes are explained.

**Independent Test**: read the three places.

- [x] T002 [US1] Check: the sentence stands once in each of the three guides, after the heading words of its place; "nothing leaves this computer" and "everything stays offline" are said of no mode; the guides still say that both modes stop Claude Code in the studio; seen to fail before T003, tests/docs/command_line_batches/command_line_batches.cmake (gate 4c review 2026-12-25: docs.command_line_batches passed in gate 4c; its failure without the sentence is shown by the T005 plant log (spec-handover/MG-4331-plants-run-2026-12-24/planted-4331-sentence-missing.log))
- [X] T003 [US1] The three guides, docs/guides/ai-composer.md, docs/guides/privacy-security.md, docs/cli/README.md (reader tick01, 2026-12-24: docs.command_line_batches Passed)

## Phase 4: User Story 2 - The sentence is true and the batches go on (P1)

**Goal**: the behaviour stays.

**Independent Test**: a batch from the command line while a mode is stored.

- [X] T004 [US2] Test with the stand-in: with **Offline**, with **Local only** and without a stored mode the same batch sends 1 song; after `factory stop` a further start sends 0, tests/cli/factory/test_factory_auto_usage.cpp (reader tick01, 2026-12-24: test_factory_auto_usage.cpp:206-224; cli.factory_auto_usage Passed)

## Phase 5: Polish

- [X] T005 Planted fault `planted-4331-sentence-missing.patch`: exactly `docs.command_line_batches` fails, docs/guides/privacy-security.md (reader PL, 2026-12-24: plant log spec-handover/MG-4331-plants-run-2026-12-24/planted-4331-sentence-missing.log: only docs.command_line_batches fails; baseline-3ad58188.log 2 of 2 passed)
- [X] T006 Planted fault `planted-4331-command-line-follows-mode.patch`: exactly the rows of T004 fail, src/cli_ws/factory_host.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4331-plants-run-2026-12-24/planted-4331-command-line-follows-mode.log: only cli.factory_auto_usage fails, on its four MG-4331 offline and local rows; baseline-3ad58188.log 2 of 2 passed)
- [x] T007 The tests of the changed areas and of lists, guides and rules pass with current programs; no file under src/, include/ or tools/ changed for this feature (FR-003, FR-005), tests/song_album_guide.cmake (gate 4c review 2026-12-25: docs.command_line_batches, cli.factory_auto_usage, docs.song_album_guide_mg640 and _negative and the governance and docs tests of the product scope passed in gate 4c; the only program file in the joint commit 7bea674be8 (src/gui/panels.cpp) is MG-4379's T010, so this feature changed no program file)

## Dependencies & Execution Order

T001 and T002, then T003. T004 at any time. T005 to T007 last.

## Parallel Example

T004 and T002 are in different files.

## Implementation Strategy

User story 2 is true today; its test guards it. User story 1 says it.
