# Tasks: The tooltip of Offline says what is true (MG-4438)

**Input**: Design documents from `specs/4438-mg-4438-offline-tooltip-is-true/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/tooltips.md

**Tests**: the test is written first and rests the pointer on the entries as a person does.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

None.

## Phase 2: Foundational

None.

## Phase 3: User Story 1 - A person who chooses a mode reads what it stops and what it does not (P1)

**Goal**: both tooltips are true.

**Independent Test**: open the list and rest the pointer on both entries.

- [X] T001 [US1] Test `tooltipsNameTheBatchThatGoesOn`: open the list in the window, rest the pointer on **Offline** and on **Local only**; the tooltip shown has the contract's text, no entry says "nothing leaves this computer" (FR-001, FR-002, FR-004), tests/gui/test_unchosen_network_mode.cpp (reader tick02, 2026-12-24: tests/gui/test_unchosen_network_mode.cpp:303; test_unchosen_network_mode Passed)
- [X] T002 [US1] The two texts, src/gui/panels.cpp (reader tick02, 2026-12-24: src/gui/panels.cpp:566-575)

## Phase 4: User Story 2 - A person who chose no AI provider reads what the page covers (P1)

**Goal**: the page promises nothing about Claude Code and the command line.

**Independent Test**: choose no provider in the Models panel and read the page.

- [X] T006 [US2] Test: after the choice of **Offline** as AI provider the page has the sentence about what it does not cover and never says "nothing leaves this computer" (FR-006), tests/gui/test_mg4318_settings_keep_newer.cpp; the sentence about who keeps what, tests/ai/privacy/mg2355_retention_role_check.cpp (reader tick02, 2026-12-24: test_mg4318_settings_keep_newer Passed (receiverFollowsTheProvider :931-942); backlog.r8_082.ac01 Passed (mg2355_retention_role_check.cpp:66))
- [X] T007 [US2] The texts without a provider, src/ai/consent/privacy.cpp, src/ai/consent/privacy_summary.cpp (reader tick02, 2026-12-24: src/ai/consent/privacy.cpp:469, src/ai/consent/privacy_summary.cpp:43)
- [X] T008 [US2] One sentence in the guide, docs/guides/ai-composer.md (reader tick02, 2026-12-24: docs/guides/ai-composer.md:1437)

## Phase 5: Polish

- [X] T009 Planted fault `planted-4438-page-old-promise.patch` (the old sentences without a provider): exactly `receiverFollowsTheProvider` and `backlog.r8_082.ac01` fail, src/ai/consent/ (reader PL, 2026-12-24: plant log spec-handover/MG-4438-plants-run-2026-12-24/planted-4438-page-old-promise-2026-12-24.log (the valid rerun of the corrected copy): only backlog.mg_4318.receiver_follows_the_provider and backlog.r8_082.ac01 fail; baseline-b0ed34b1.log 3 of 3 passed)

- [X] T003 Planted fault `planted-4438-old-promise.patch` (the old text of **Offline**): exactly T001's case fails, src/gui/panels.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4438-plants-run-2026-12-24/planted-4438-old-promise.log: only tooltipsNameTheBatchThatGoesOn fails; baseline-b0ed34b1.log 3 of 3 passed)
- [X] T004 Planted fault `planted-4438-local-only-silent.patch` (**Local only** without the sentence): exactly T001's case fails, src/gui/panels.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4438-plants-run-2026-12-24/planted-4438-local-only-silent.log: only tooltipsNameTheBatchThatGoesOn fails; baseline-b0ed34b1.log 3 of 3 passed)
- [X] T005 The tests of the changed areas and of lists, guides and rules pass with current programs; the change of the program holds only texts (FR-003, SC-003), tests/gui/test_unchosen_network_mode.cpp (reader tick02, 2026-12-24: gate 2 test-product.log, test_unchosen_network_mode, test_mg4318_settings_keep_newer, backlog.r8_082.ac01, core.privacy_summary, test_privacy, governance.provider_privacy and docs.guide_privacy_security Passed)

## Dependencies & Execution Order

T001, then T002; T006, then T007 and T008; then T009 and T003 to T005.

## Parallel Example

None: one text file and one test.

## Implementation Strategy

One step.
