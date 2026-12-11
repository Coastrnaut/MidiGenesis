# Tasks: System requirements (new requirements, level 2)

**Input**: Design documents from `specs/1177-mg-1177-system-requirements-new-requirements-level-2/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/dispositions.md, quickstart.md

**Parked**: no task starts before rc.2, the owner's unpark and MG-1176. Tests are the planted fixtures, written first.
Nothing here is a CMake target, build, test-preset or gate step, and nothing under `specs/` is changed.

## Phase 1: Setup

- [ ] T001 Write `manual/requirements/pilot-folders.txt` with the full spec folder name of every folder of the MG-1176 pilot subsystem, one per line, reviewed by the lead (FR-002)
- [ ] T002 Create the six fixture folders `manual/metamodel/fixtures/sysreq-missing-row/`, `sysreq-bad-disposition/`, `sysreq-unsigned/`, `sysreq-bad-target/`, `sysreq-orphan/`, `sysreq-copied/` with `expected.txt` naming `disposition-row`, `disposition-row`, `disposition-row`, `disposition-row`, `orphan`, `copied-acceptance` (FR-011)

## Phase 2: Foundational

- [ ] T003 Raise `manual/metamodel/metamodel.toml` to version 3 with a change note naming MG-1177: mandatory `req` fields `acceptance` and `verification` (one of "automated, manual-acceptance, daw-device, exploratory"); rules `orphan`, `disposition-row`, `copied-acceptance`; confirm the derived docs configuration exports the new fields to `build/manual/html/needs.json` (FR-012)
- [ ] T004 Add the read-only `obligations` step to `manual/_env/docs.py`: read the pinned commit from line 1 of `manual/requirements/obligation-dispositions.tsv` ("# pinned <commit>"), read each listed folder's `spec.md` and `amendments/*.md` through git at that commit, keep lines starting with "- **FR-" or "- **SC-", let an amendment restating an id replace the spec's text, refuse names holding "holdout", write `build/docs-inputs/obligations.tsv`; exit 0, or 2 on an unknown folder or commit (contracts/dispositions.md, FR-002, FR-003)

## Phase 3: User Story 1 - System requirements derived from needs (P1)

**Independent test**: 0 `orphan` and 0 `copied-acceptance` findings on the real pilot (SC-002, SC-003).

- [ ] T005 [US1] Extend `manual/_env/rules.py` with `orphan` (system `req` without `derives_from`; `need` without link or "none yet") and `copied-acceptance` (equal after lower-casing and joining runs of spaces) (FR-006, FR-007)
- [ ] T006 [US1] Write `manual/requirements/system-requirements.md` with system-level `req` records for the pilot, each with `derives_from` to a need, its own `acceptance`, a `verification` category, a `lifecycle` word and the aliases of the obligations it carries or merges; a `req` drawn only from the MG-1176 recovery inventory (no obligation asks for it) gets lifecycle "proposed" and is listed for owner or lead review in the commit message, never "current" on its own (FR-001, FR-008, Spec Edge Cases)

## Phase 4: User Story 2 - Every legacy obligation has a disposition (P1)

**Independent test**: every obligation has exactly one row; the four `disposition-row` fixtures fail (SC-001, SC-004).

- [ ] T007 [US2] Extend `manual/_env/rules.py` with `--obligations FILE` and `--dispositions FILE` and the `disposition-row` rule: missing or duplicate row, unknown disposition (only "carried, merged, limitation, retired"), unknown target, `retired` without reason, signer ("owner" or "lead") or date, `protected` row not signed "owner", pinned commit mismatch; pass both options from the `rules` step of `manual/_env/docs.py` (FR-004, FR-005)
- [ ] T008 [US2] Run the `obligations` step and write `manual/requirements/obligation-dispositions.tsv` with one row per obligation; take research-backed dispositions from RP-230; mark privacy, security, consent, credential and spend rows `protected` and have the owner sign any of them that are retired (FR-003, FR-004)
- [ ] T009 [US2] Write a `limitation` record for every row disposed as `limitation` in `manual/requirements/system-requirements.md`

## Phase 5: User Story 3 - Retired and superseded obligations stay findable (P2)

**Independent test**: every alias resolves to one row (SC-005).

- [ ] T010 [US3] Extend `manual/_env/rules.py` so each alias in the disposition table resolves to exactly one row and each carried or merged alias appears on its target `req` (FR-008, SC-005)
- [ ] T011 [US3] Add the count line "obligations N, rows W, carried C, merged M, limitation L, retired R, requirements Q, orphans O" (FR-009)

## Phase 6: Polish

- [ ] T012 Run quickstart steps 1-3; record the count line and the run time (under 10 s) in the commit message and gate evidence log (SC-001..SC-005, FR-009)
- [ ] T013 Confirm `git status` and `git diff --name-status` show no change under `specs/`, `.autonomy/`, `src/` or `tests/`, and that no product build file names `manual/requirements` (FR-010)
- [ ] T014 Hand over to MG-1178 (component mapping) and MG-1180/MG-1181 (retirement catalog and loss audit use the disposition table)

## Dependencies

- T001-T002, then T003-T004; US1 (T005-T006) and US2 (T007-T009) can overlap once T004 is done; US3 after US2; Polish last.

## Parallel example

T002 fixtures and T001 run together; T005 and T007 touch different rule functions but the same file, so run them one after the other.

## Implementation strategy

MVP: T001-T008 (obligation list, dispositions, system requirements). Then aliases, counts and polish.
