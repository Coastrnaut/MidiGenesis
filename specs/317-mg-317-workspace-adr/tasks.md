# Tasks: MG-317 Workspace ADR

**Input**: Design documents from `specs/317-mg-317-workspace-adr/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/adr-structure.md, quickstart.md
**Tests**: required (constitution V, round 3 rule: executable check for design features), written first.

## Phase 1: Setup

- [X] T001 Create directories docs/round3/adr/, docs/round3/research/, tests/fixtures/workspace/

## Phase 2: Foundational (blocking)

- [X] T002 Extend scripts/research_check.py to accept Round 3 IDs MG-302..MG-581 in `informs` and `feature_map` keys (coverage still required for MG-137..MG-301 only; a present Round 3 entry must be valid)
- [X] T003 Register sources S360..S377 (all required fields, categories api-spec/format-spec/security/legal-license) in docs/research/sources.json with `informs` MG-317..MG-321 as applicable and feature_map entries for MG-317..MG-321
- [X] T004 Add the same sources under a new heading "Round 3 workspace storage" and feature-map rows MG-317..MG-321 in docs/research/source-register.md; run `python -I scripts/research_check.py`

## Phase 3: User Story 1 - One place where the song lives (P1)

**Goal**: ADR names one authoritative store and an ownership table; **Independent test**: checker rules for decision, ownership rows and rule phrases.

- [X] T005 [US1] Write scripts/workspace_adr_check.py per contracts/adr-structure.md: required level-2 sections (Context, Sequencing divergence, Local availability, Alternatives, Decision, Ownership of musical state, Commit path, Durability and backup, Identity, hashing and authorization, Consequences, Sources); `**Decision**:` exactly once; ownership rows for StudioDocument, composer session, coordinator state, workbench, MGL editor, CLI, MCP workspace sessions, library index; phrases "no competing mutable score copies", "compare-and-commit", "detached", "never authorization", "VACUUM INTO", "3.37.0", "synchronous=FULL", "foreign_keys=ON", "workspace-enabled" (FR-014), "never credentials" (FR-015)
- [X] T006 [P] [US1] Write negative fixture tests/fixtures/workspace/adr_negative.md (alternatives table with 2 rows, no ownership table, out-of-range source S999, no divergence)
- [X] T007 [US1] Register CTest `governance.workspace_adr` (PASS_REGULAR_EXPRESSION `workspace_adr_check: OK`) and `governance.workspace_adr_negative` (WILL_FAIL) in tests/CMakeLists.txt
- [X] T008 [US1] Red phase: run the checker before the ADR exists and on the fixture; save .autonomy/evidence/MG-317/red-phase.log
- [X] T009 [US1] Write docs/round3/adr/0001-workspace.md sections Context, Decision, Ownership of musical state, Commit path, Consequences

## Phase 4: User Story 2 - Qt-free core storage choice (P1)

**Independent test**: checker alternatives rules (>= 3 rows x >= 8 criteria, sources in S360..S379 and registered); core-only build passes.

- [X] T010 [US2] Write ADR sections Alternatives (pinned SQLite C API vendored; Qt Sql bundled QSQLITE; Windows SDK winsqlite3; files + journal) x criteria (durability, multi-table transactions, foreign keys, live backup, bounds, licence, pinning, Qt dependence, offline availability, CLI/MCP impact), Durability and backup, Identity, hashing and authorization in docs/round3/adr/0001-workspace.md
- [X] T011 [US2] Add checker rules for alternatives table size, source range and registration in scripts/workspace_adr_check.py

## Phase 5: User Story 3 - Offline availability record (P2)

- [X] T012 [US3] Write ADR sections Local availability (>= 4 rows with method) and Sequencing divergence in docs/round3/adr/0001-workspace.md
- [X] T013 [P] [US3] Write Round 3 research note docs/round3/research/workspace-storage.md (sources S360..S377: claims, limits, design hypothesis, alternatives, test, feature IDs)

## Phase 6: Polish and verification

- [X] T014 Run configure, Debug and Release builds, `ctest --preset windows-msvc-release -R "governance.(workspace_adr|research_register)"`, core-only configure/build/test; save logs in .autonomy/evidence/MG-317/
- [X] T015 Commit MG-317 scoped (spec dir, ADR, research note, sources, checker, fixture, CTest, evidence)

## Dependencies

T001 -> T002 -> T003 -> T004; T005/T006 -> T007 -> T008 (red) -> T009..T013 -> T014 -> T015.
Parallel: T006 with T005; T013 with T010..T012.

## Implementation strategy

MVP = US1 (single authority + ownership table with checker). US2 and US3 complete the ADR in the same commit.
