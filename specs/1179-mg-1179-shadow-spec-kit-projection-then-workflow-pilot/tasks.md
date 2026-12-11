# Tasks: Shadow Spec Kit projection, then workflow pilot

**Input**: Design documents from `specs/1179-mg-1179-shadow-spec-kit-projection-then-workflow-pilot/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/shadow-steps.md, quickstart.md

**Parked**: Phases 1-4 (shadow, wave 1) start only after rc.2 and the owner's unpark; Phase 5 (pilot, wave 5) starts only
after a separate owner amendment. Tests are the planted fixtures, written first. Nothing here is a CMake target, build,
test-preset or gate step; nothing under `specs/`, `.specify/` or `.claude/skills/` changes.

## Phase 1: Setup

- [ ] T001 Create the fixture folders `manual/metamodel/fixtures/shadow-write/`, `shadow-copy/`, `shadow-pilot/`, each with `expected.txt` naming `specs-changed`, `spec-copy`, `pilot-unapproved` (FR-010)

## Phase 2: Foundational

- [ ] T002 Add the `specs-guard --before` and `--after` steps to `manual/_env/docs.py`: SHA-256 of every tracked file under `specs/`, `.specify/` and `.claude/skills/speckit-*`, listed through git, sorted by path, paths holding "holdout" skipped, written to `build/docs-inputs/specs-hashes.txt`; `--after` reports one `specs-changed` per changed, added or missing path; under 30 s (FR-001, FR-006)

## Phase 3: User Story 1 - Specs appear without copies (P1)

**Independent test**: `shadow-write` and `shadow-copy` fail as expected; on the real tree the guard passes and `git status` is clean outside `build/` (SC-001, SC-002).

- [ ] T003 [US1] Add the `spec-copy` scan to `specs-guard --before` in `manual/_env/docs.py`: any tracked file outside `specs/` whose SHA-256 equals that of a tracked spec file of at least 200 bytes, naming both paths (FR-002)
- [ ] T004 [US1] Add the `projection` step to `manual/_env/docs.py`: one page per tracked folder under `specs/`, written only to `build/docs-inputs/specs-pages/<folder>.md`, with the folder name and MG id as title and one include per Markdown file by its path under `specs/`; under 60 s (FR-003)
- [ ] T005 [US1] Add the guard and projection to `.github/workflows/docs-ci.yml` in the order `specs-guard --before`, `projection`, build, `specs-guard --after` (contracts/shadow-steps.md), coordinating with MG-1173's owner of that file

## Phase 4: User Story 2 - Ledger status and traceability links (P2)

**Independent test**: a pilot folder page links each FR and SC id; a non-pilot page shows files only.

- [ ] T006 [US2] In the `projection` step, show each folder's ledger status read through the MG-1175 adapter (read-only) (FR-005)
- [ ] T007 [US2] For folders listed in `manual/requirements/pilot-folders.txt`, add a table linking each FR and SC id to its row in `manual/requirements/obligation-dispositions.tsv` and its `req` record; add no links for other folders (FR-004)

## Phase 5: User Story 3 - Owner-approved pilot (P3, wave 5, needs the owner amendment)

**Independent test**: `shadow-pilot` fails with `pilot-unapproved`; with an amendment the planted feature completes 8 of 8 skills and the rollback restores the pre-pilot hash list (SC-004).

- [ ] T008 [US3] Add the `pilot-check --planted <folder>` step to `manual/_env/docs.py`: exit 0 only when a file in `specs/1179-mg-1179-shadow-spec-kit-projection-then-workflow-pilot/amendments/` quotes the owner's words and time and names the planted folder; otherwise exit 1 with `pilot-unapproved` (FR-007)
- [ ] T009 [US3] After the owner writes the amendment (never this feature), take `specs-guard --before`, run the eight skills (specify, clarify, plan, checklist, tasks, analyze, implement, converge) on the planted folder named there, bind it, review its checklists, gate it, then make the rollback commit that removes the planted folder; run `specs-guard --after` against the pre-pilot list (FR-008)
- [ ] T010 [US3] Record the pilot result as a `decision` record in `manual/architecture/architecture.md` (architecture decisions section, MG-1178); delete no record (FR-008)

## Phase 6: Polish

- [ ] T011 Run quickstart steps 1-3; record counts and times (projection under 60 s, guard under 30 s) in the commit message and gate evidence log (SC-001..SC-005)
- [ ] T012 Confirm no step reads a path holding "holdout", reads anything off the MG-1173 input allowlist, builds the product, runs CTest, calls a provider or writes a ledger (FR-009)

## Dependencies

- T001, then T002; US1 (T003-T005) after T002; US2 (T006-T007) after T004 and MG-1175, MG-1177; US3 only after the owner amendment and wave 5; Polish last.

## Parallel example

T001 beside T002; T006 and T007 both edit `projection`, so one after the other.

## Implementation strategy

MVP: T001-T005 (guard, copy scan, projection, job order). Then US2 links; the pilot waits for the owner.
