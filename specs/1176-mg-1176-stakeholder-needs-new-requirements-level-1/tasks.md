# Tasks: Stakeholder needs (new requirements, level 1)

**Input**: Design documents from `specs/1176-mg-1176-stakeholder-needs-new-requirements-level-1/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/needs-rules.md, quickstart.md

**Parked**: no task starts before rc.2, the owner's unpark and Wave 0 acceptance (MG-1171..MG-1175). Tests are the
planted fixtures, written before the rule extensions. Nothing here is a CMake target, build, test-preset or gate step.

## Phase 1: Setup

- [ ] T001 Create `manual/requirements/` and the five fixture folders `manual/metamodel/fixtures/needs-no-source/`, `needs-uncovered/`, `needs-stale-note/`, `needs-bad-step/`, `needs-bad-row/`
- [ ] T002 Collect the RP-230 research inputs (RP id and file on research/paper) into a source list in the commit message; note any missing input for the count report (Spec Assumptions)

## Phase 2: Foundational

- [ ] T003 Raise `manual/metamodel/metamodel.toml` to version 2 with a change note naming MG-1176: optional `need` field `coverage` whose only allowed value is "none yet", and rules `need-uncovered`, `need-coverage-stale`, `need-source`, `workflow-step`, `inventory-row`; confirm that the docs configuration (`manual/conf.py`, MG-1172) derives the new `coverage` field from the metamodel so it appears in `build/manual/html/needs.json`, which the rule check reads for the real manual (FR-011)
- [ ] T004 Write the five planted fixtures with `expected.txt`: `needs-no-source` (`fail need-source`), `needs-uncovered` (`fail need-uncovered`), `needs-stale-note` (`fail need-coverage-stale`), `needs-bad-step` (`fail workflow-step`), `needs-bad-row` (`fail inventory-row`) (FR-010)

## Phase 3: User Story 1 - Needs written once, top-down (P1)

**Independent test**: 0 rule-check findings on the real needs; every need has id, source, owner (SC-001).

- [ ] T005 [US1] Extend `manual/_env/rules.py` with the `need-source` rule: source must start with "owner:", "claude-md:", "constitution:", "research:" or "decision:", and a source naming only a code or test path is refused (FR-002)
- [ ] T006 [US1] Write `manual/requirements/stakeholder-needs.md` with `need` records (level `stakeholder`, owner one of `owner`, `lead`, `research`) covering at least each FR-004 goal area: offline start, quick listening, meaningful alternatives, protected material, full arrangement, DAW-ready export, offline default, consent before outbound connection, no silent fallback, credential safety, spend limits, honest evidence, no fabricated listening (FR-001, FR-004, FR-008)

## Phase 4: User Story 2 - Linked or "none yet" (P1)

**Independent test**: `needs-uncovered` and `needs-stale-note` fail; real needs pass (SC-002).

- [ ] T007 [US2] Extend `manual/_env/rules.py` with `need-uncovered` and `need-coverage-stale` (FR-003)
- [ ] T008 [US2] Mark every need without a deriving `req` with `coverage = "none yet"` in `manual/requirements/stakeholder-needs.md`
- [ ] T009 [US2] Add the count line ("needs N, linked L, none yet Y, workflows W, steps S, inventory observed O inferred I proposed P") to `manual/_env/rules.py` (FR-007)

## Phase 5: User Story 3 - Workflows and recovery inventory (P2)

**Independent test**: every step names a need; every inventory row has a class and a need or reason (SC-003, SC-004).

- [ ] T010 [P] [US3] Write `manual/requirements/workflows.tsv` (columns workflow, step, text, needs; steps numbered from 1 without gaps) for the intended workflows (FR-005)
- [ ] T011 [P] [US3] Run the Wave 1 consumer audit for MIDI input and output; if it rules MIDI I/O out, switch to the MGL parser; record the result in the first row note of `manual/requirements/recovery-inventory.tsv` and in the commit (FR-006)
- [ ] T012 [US3] Write `manual/requirements/recovery-inventory.tsv` (columns subsystem, location, behaviour, class one of "observed", "inferred", "proposed", need id or "no need", reason required for "no need") for the pilot subsystem, reading code, CLI/MCP and tests only, never `out/r6-holdout` (FR-006)
- [ ] T013 [US3] Extend `manual/_env/rules.py` with `--workflows FILE` (`workflow-step`) and `--inventory FILE` (`inventory-row`, including zero rows for the pilot) and pass both from the `rules` step of `manual/_env/docs.py` (contracts/needs-rules.md)

## Phase 6: Polish

- [ ] T014 Run quickstart steps 1-2; record the fixture results, the count line and the run time (under 5 s) in the commit message and gate evidence log (SC-001..SC-005, FR-007)
- [ ] T015 Confirm that no file under `specs/`, `.autonomy/`, `src/` or `tests/` changed and that no product build file names `manual/requirements` (FR-009)
- [ ] T016 Hand over to MG-1177: the need ids and the "none yet" list are its input

## Dependencies

- T001-T002, then T003-T004; US1 (T005-T006) then US2 (T007-T009); US3 T010 and T011 in parallel, then T012-T013; Polish last.

## Parallel example

T010 and T011 touch different files and can run together; the five fixture folders in T004 can be written together.

## Implementation strategy

MVP: T001-T009 (needs with sources and coverage). Then workflows and inventory, then polish.
