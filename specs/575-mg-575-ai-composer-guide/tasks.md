# Tasks: MG-575 AI composer guide

**Input**: Design documents from `specs/575-mg-575-ai-composer-guide/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/guide-facts-check.md, quickstart.md

Tests are requested (constitution V, FR-010): the checker and its negative self-test come before the guide text.

## Phase 1: Setup

- [X] T001 Record source revision in .autonomy/evidence/MG-575/source-revision.txt
- [X] T002 Create tests/round3_guides.cmake and include it from tests/CMakeLists.txt inside the Python3_FOUND guard (CTests `docs.guide_ai_composer`, `docs.guide_facts_negative`)

## Phase 2: Foundational (checker, test-first)

- [X] T003 Implement scripts/guide_facts_check.py per contracts/guide-facts-check.md: guide table (`ai-composer` -> docs/guides/ai-composer.md, required sections from data-model.md, "at least 30 rows", required codes), rules section/facts/file/symbol/test/code/required-code/path/link/adr/claim/secret/wording, output and exit codes
- [X] T004 Implement `--self-test` in scripts/guide_facts_check.py: one in-memory mutation per rule class (12 classes) each detected exactly by its class
- [X] T005 Red phase: run `python -I scripts/guide_facts_check.py --guide ai-composer` before the guide exists (expect exit 2) and save to .autonomy/evidence/MG-575/red-phase.log

## Phase 3: User Story 1 - Local versus cloud (P1) MVP

**Independent test**: the `## Local or cloud` table has 4 rows x 6 aspect columns, no empty cell; facts resolve.

- [X] T006 [US1] Write `## Local or cloud` table and the `## Consent` and `## Cost` sections in docs/guides/ai-composer.md (FR-001, FR-005, FR-006)
- [X] T007 [US1] Add source facts for consent rule, loopback policy, factory consent refusal, budget reservation, unknown price and cost view to the `## Source facts` table in docs/guides/ai-composer.md

## Phase 4: User Story 2 - Modes and routing (P1)

**Independent test**: each mode states approvals, write target and limits with a resolving fact.

- [X] T008 [US2] Write `## Two composer surfaces`, `## Modes` and `## Routing roles to providers` in docs/guides/ai-composer.md (FR-002, FR-003, FR-013)
- [X] T009 [US2] Add source facts for guided, collaborative, autonomous modes, run policy, routing precedence and role tools (limit 20, propose-only) in docs/guides/ai-composer.md

## Phase 5: User Story 3 - Saved semantics and interruption (P1)

**Independent test**: `## What is saved and when` has at least 9 moments; every cited code resolves.

- [X] T010 [US3] Write `## What is saved and when` and `## Interrupted work` in docs/guides/ai-composer.md (FR-007, FR-008)
- [X] T011 [US3] Add source facts for request journal receipt/recover, durable tool loop, provider pause, resume overview, offline fallback, provider handoff and the required codes in docs/guides/ai-composer.md

## Phase 6: User Story 4 - Task map and cost view (P2)

- [X] T012 [US4] Write `## Task map` in docs/guides/ai-composer.md with the stage order and dependency rule from include/midigenesis/orchestration/task_dag.h (FR-004)

## Phase 7: User Story 5 - Real runs (P3)

- [X] T013 [US5] Write `## What real runs have shown` and `## Limitations` in docs/guides/ai-composer.md from .autonomy/evidence/MG-496, MG-494 and MG-375 real-notes.md, no quality claim (FR-009)

## Phase 8: Polish and integration

- [X] T014 Write `## Related guides` and add one link line to docs/guides/composer-session.md and docs/guides/provider-operations.md (FR-012)
- [X] T015 Green run: checker, self-test, provider_privacy_check, research_check; save logs under .autonomy/evidence/MG-575/
- [X] T016 Configure (`cmake --preset windows-msvc`) and run `ctest --preset windows-msvc-release -R "^(governance|docs)\."`; save log to .autonomy/evidence/MG-575/ctest-governance-docs.log
- [X] T017 `git merge main`, rerun T015/T016 if main changed, commit the feature scoped

## Optional real validation (not part of this feature)

- None. The guide summarises recorded real runs; no new provider request is made (offline rule).

## Dependencies

Setup -> Foundational (T003-T005) -> US1..US5 (same file, sequential) -> Polish. US phases edit one file, so no
parallel tasks within them; T002 and T003 can be done in parallel ([P] not marked because T004 depends on T003).

## Implementation strategy

MVP = checker + US1. Then US2, US3 (both P1), US4, US5, polish. Commit once, after green.
