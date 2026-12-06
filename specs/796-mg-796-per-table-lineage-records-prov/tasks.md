# Tasks: Per-table lineage records (PROV)

**Input**: Design documents from `specs/796-mg-796-per-table-lineage-records-prov/`
**Prerequisites**: plan.md, spec.md, data-model.md, contracts/lineage.md, research.md, quickstart.md
**Tests**: required (test-first); named tests `governance.r6_lineage_chain`, `governance.r6_lineage_check`,
`governance.r6_lineage_prov_schema`. No core build (B6).

## Phase 1: Setup

- [ ] T001 Create the synthetic run folder tests/r6/paper/lineage/fixtures/run/ (two entries E-81, E-82: result.json, manifest.json with entry/fixture/seeds/configurations clis and started_utc, attempts.jsonl with `kind: call` records, plan.json, summary.json, run.log) and fixtures/tables.json (`midigenesis.r6.table_list.v1`: tables T1 [E-81], T2 [E-81, E-82]; number E-82/primary); add the byte-exact .gitattributes line
- [ ] T002 Create tests/r6/paper/lineage/lineage_common.py (bundle the fixture run into a temp folder, run `evidence.py lineage ...`, report())
- [ ] T003 Register the three tests in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_lineage_<name>: OK", TIMEOUT 300) and add them to tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Foundational

- [ ] T004 Add the `lineage` command dispatch (`write|query|check`, usage errors exit 2) to scripts/experiments/evidence.py

## Phase 3: User Story 1 - Every table has a complete chain (P1)

- [ ] T005 [US1] Write tests/r6/paper/lineage/test_lineage_chain.py: one record per table and number, complete chain (entry, fixture, binary hashes, seeds, command lines), query prints the chain, two writes byte-identical and equal golden-lineage.json, unknown result file / field exits 5 and writes nothing; see it fail
- [ ] T006 [US1] Implement `lineage write` in scripts/experiments/evidence.py: read the table list ("ids unique", "at least one" result), read every chain element from the bundle (content/, environment/raw/), build the PROV-JSON record (Plan §Design 3), write `<id>.prov.json` (`/` as `__`) with sorted keys and LF
- [ ] T007 [US1] Implement `lineage query ID` (chain in walk order; exit 3 when no record has the id)
- [ ] T008 [US1] Create tests/r6/paper/lineage/golden-lineage.json and make T005 pass

## Phase 4: User Story 2 - A broken link fails the check and names the table (P1)

- [ ] T009 [US2] Write tests/r6/paper/lineage/test_lineage_check.py: untouched `lineage_ok`; missing run manifest, edited record hash, changed result file in a re-made bundle, removed `used` relation and a run whose command lines were removed each `lineage_broken` naming the table; missing bundle and missing lineage folder exit 3; see it fail
- [ ] T010 [US2] Implement `lineage check`: completeness walk, hash comparison against the bundle, report `midigenesis.r6.lineage_check.v1` with broken `[{id, reason}]` sorted by id

## Phase 5: User Story 3 - The records are PROV-JSON (P1)

- [ ] T011 [US3] Write tests/r6/paper/lineage/test_lineage_prov_schema.py with its own PROV-JSON structure validator (sections, endpoint definitions, prov:type on every entity and activity) over every written record, and planted defects (undefined endpoint, unknown section) that `check` must reject; see it fail
- [ ] T012 [US3] Implement the structure validation step of `check` (only PROV-JSON sections, every relation endpoint defined)

## Phase 6: Polish

- [ ] T013 Document the commands in the evidence.py docstring and scripts/experiments/README.md
- [ ] T014 Regenerate pins (tests/fixtures/pins-manifest.json) with `cmake/goldens_update.cmake` CLASS=pins
- [ ] T015 Re-run `cmake --preset windows-msvc-ninja`; test-count check `ctest --preset agent-ninja-release -N -R "^(governance\.r6_lineage_chain|governance\.r6_lineage_check|governance\.r6_lineage_prov_schema)"` gives Total Tests: 3; run them through the build token
- [ ] T016 Write evidence under .autonomy/evidence/MG-796/ (command, exit code, log sha256, revision); checklist count 0
- [ ] T017 Open task (divergence, after MG-769): lineage of record for the MG-821 tables of the bundle of record, copied by MG-826

## Dependencies

Setup → Foundational → US1 (write) → US2 (check) → US3 (structure step of check) → Polish.

## Parallel examples

T005, T009 and T011 are separate test files and can be written together; the evidence.py tasks run in order.

## Implementation strategy

MVP = US1 (records with complete chains); then the check (US2) and its structure step (US3).
