# Tasks: MG-577 Developer architecture guide

**Input**: specs/577-mg-577-developer-architecture-guide/ (plan, spec, research, data-model, contracts, quickstart)

Tests requested (FR-006, FR-007, FR-009): checker rules before the guide text.

## Phase 1: Setup

- [X] T001 Record source revision in .autonomy/evidence/MG-577/source-revision.txt
- [X] T002 Add CTest `docs.guide_developer_architecture` to tests/round3_guides.cmake

## Phase 2: Foundational (test-first)

- [X] T003 Red phase: run `python -I scripts/guide_facts_check.py --guide developer-architecture` before the entry exists (exit 2) into .autonomy/evidence/MG-577/red-phase.log
- [X] T004 Add the `developer-architecture` entry to scripts/guide_facts_check.py: sections and required codes from data-model.md, "Minimum 30 facts", rules `dependency` and `adr-index` per contracts/architecture-guide-rules.md, five self-test mutations

## Phase 3: User Story 1 - One authority (P1) MVP

- [X] T005 [US1] Write `## Layers` and `## The one authority: the workspace service` in docs/guides/developer-architecture.md (service, store port, writer queue, read models, commit path, legacy paths, enforcement names) with source facts

## Phase 4: User Story 2 - Layer rules (P1)

- [X] T006 [US2] Write `## Dependency rules` (one row per rule of docs/architecture/dependency-rules.json: Rule, Kind, ADR, What it forbids) and `## ADR index` (every ADR file linked) in docs/guides/developer-architecture.md

## Phase 5: User Story 3 - Commands, state graphs, rendering (P2)

- [X] T007 [US3] Write `## Command bus`, `## State graphs` and `## Render backends` in docs/guides/developer-architecture.md with source facts

## Phase 6: User Story 4 - Extension contracts (P2)

- [X] T008 [US4] Write `## Extension contracts` in docs/guides/developer-architecture.md with source facts

## Phase 7: Polish

- [X] T009 Write `## Limitations` and `## Related documents`; add a link line to docs/architecture/boundaries.md
- [X] T010 Green runs (guide checker, self-test, arch_check, edit_paths_check, scope_check) into .autonomy/evidence/MG-577/
- [ ] T011 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` into .autonomy/evidence/MG-577/ctest-governance-docs.log
- [ ] T012 `git merge main`; rerun T010/T011 if main changed; commit scoped

## Optional real validation

None.

## Dependencies

T004 before T005-T009; guide tasks edit one file (sequential); T002 and T004 can run in parallel (different files).
