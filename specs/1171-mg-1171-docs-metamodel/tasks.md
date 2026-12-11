# Tasks: Docs metamodel

**Input**: Design documents from `specs/1171-mg-1171-docs-metamodel/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/rules-check.md, quickstart.md

**Parked**: no task starts before rc.2 and the owner's unpark. Tests are the planted fixtures (FR-010), written before
the rule check. Nothing here is a CMake target, build, test-preset or gate step (FR-011).

## Phase 1: Setup

- [ ] T001 Create `manual/metamodel/` and `manual/metamodel/fixtures/` with one folder per case: `positive`, `missing-field`, `bad-link`, `cycle`, `duplicate-alias`, `bad-id`, `ledger-word`, `more-rules` (plan Project Structure)

## Phase 2: Foundational

- [ ] T002 Write `manual/metamodel/metamodel.toml` version 1 with its change note, the 7 types (prefix, mandatory fields "id, title, level, owner, source" plus the per-type extras of FR-006, allowed levels of FR-004, `owner_role`, `chapter`), the 6 links with `from`, `to`, `min`, `max` and `acyclic` exactly as the data-model link table, the 5 levels, the 4 categories, the lifecycle words "proposed, current, superseded, retired", the refused ledger words "pending, in_progress, pass, blocked, not_run", the alias forms and the `[reconciliation]` table for DM-002, DM-003 and DM-006 (FR-001..FR-007, FR-012)

## Phase 3: User Story 1 - One place says what a record may be (P1)

**Independent test**: the file lists 7 types, 6 links, 5 levels and 4 categories exactly once (SC-003).

- [ ] T003 [US1] Write `manual/metamodel/fixtures/positive/records.toml` using all 7 types and all 6 links correctly, and `expected.txt` holding `pass` (FR-010, SC-001)
- [ ] T004 [US1] Add a one-paragraph reader note at the top of `manual/metamodel/metamodel.toml` (comments) saying it is the only definition and that the docs configuration derives its settings from it (FR-001, SC-005)

## Phase 4: User Story 2 - Malformed records are rejected (P1)

**Independent test**: each negative folder fails with exactly its `expected.txt` findings; positive passes (SC-001, SC-002).

- [ ] T005 [P] [US2] Write `manual/metamodel/fixtures/missing-field/` (a `req` without `lifecycle`) with `expected.txt` `fail missing-field REQ-0001`
- [ ] T006 [P] [US2] Write `manual/metamodel/fixtures/bad-link/` (a `verifies` link from a `need` to a `req`) with `expected.txt` `fail link-endpoint NEED-0001`
- [ ] T007 [P] [US2] Write `manual/metamodel/fixtures/cycle/` (three `req` records refining each other in a ring) with `expected.txt` naming the `cycle` finding
- [ ] T008 [P] [US2] Write `manual/metamodel/fixtures/ledger-word/` (a `req` with `lifecycle = "pass"`) with `expected.txt` `fail lifecycle REQ-0001`
- [ ] T009 [P] [US2] Write `manual/metamodel/fixtures/more-rules/` with one record each for unknown type, unknown link, link count, level, category, duplicate id, alias form and supersede target, and one `expected.txt` line per finding (FR-010)
- [ ] T010 [US2] Write `manual/_env/rules.py` (standard library only, plain string steps, no regular expressions): read the metamodel, refuse a self-contradicting metamodel with exit 2, check every rule of FR-008 and the exploratory-only `unverified` notice, sort findings by file, record and rule, print `file: record: rule: message`, exit 0, 1 or 2 per FR-014, and support `--metamodel`, `--records DIR`, `--needs FILE` (the docs build's `build/manual/html/needs.json`) and `--fixtures` per contracts/rules-check.md
- [ ] T011 [US2] Make `rules.py` read only the metamodel and the given folder: refuse any path under `out/`, any path holding `holdout`, the two ledgers and `specs/` (Spec Edge Cases)

## Phase 5: User Story 3 - Stable ids and old aliases (P2)

**Independent test**: `duplicate-alias` and `bad-id` fail; the positive fixture's aliases each resolve to one record.

- [ ] T012 [P] [US3] Write `manual/metamodel/fixtures/duplicate-alias/` (two records listing `MG_001_FR_001`) with `expected.txt` naming both records
- [ ] T013 [P] [US3] Write `manual/metamodel/fixtures/bad-id/` (`REQ-12` and `REQ-00A1`) with `expected.txt` `fail id-form` for each
- [ ] T014 [US3] Add the id and alias checks to `manual/_env/rules.py` as plain steps (prefix, dash, exactly four digits; `MG_` number `_FR_` or `_SC_` number; `DV_` two digits) (FR-007)

## Phase 6: Polish

- [ ] T015 Run `python -I manual/_env/rules.py --fixtures` and record its output and run time (under 5 s) in the commit message and the gate evidence log, never by editing this spec folder; quickstart steps 1-3 (SC-001, SC-002, FR-014)
- [ ] T016 Confirm by search that no `CMakeLists.txt`, `*.cmake`, `CMakePresets.json`, gate step or product workflow names `manual/metamodel` or `rules.py`, and that `git diff --name-status` shows no change under `specs/` other than this feature's folder, `.autonomy/` or `src/` (FR-011, FR-013, SC-004)
- [ ] T017 Hand over to MG-1172 (`rules` step and derived Sphinx-Needs settings in `manual/conf.py`) and MG-1173 (docs job); record the first docs job run as this feature's acceptance (quickstart steps 4-5)

## Dependencies

- T001 then T002; US1 (T003-T004) after T002; US2 fixtures T005-T009 in parallel after T002, then T010-T011; US3 T012-T013 in parallel, T014 after T010; Polish last.
- MG-1172 and MG-1173 follow this feature; T017 waits on them.

## Parallel example

T005, T006, T007, T008, T009, T012 and T013 write separate fixture folders and can run together.

## Implementation strategy

MVP: T001-T003 and T005-T011 (model, positive fixture, four main negatives, rule check). Then US3 and polish.
