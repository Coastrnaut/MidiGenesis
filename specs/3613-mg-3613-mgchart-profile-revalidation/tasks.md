# Tasks: MG-3613 · F06 Profile revalidation

**Input**: Design documents from `specs/3613-mg-3613-mgchart-profile-revalidation/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/profiles-command.md, quickstart.md

**Note**: retrospective. Code in 79c326497; table and summary in `C:/GIT/MidiGenesis-tmp/f-programme/F06/` (outside
git). Tasks are ticked only after verification against code, tests and records.

## Phase 1: Setup

- [ ] T001 Add the `profiles [OUT.tsv]` command and its usage line to tests/tools/catalog_verify_tool.cpp

## Phase 2: Foundational

- [ ] T002 Build the four fixed lanes (lead contour_arch, first bass_, first comp_, first drums_ style; D minor fixture context) in tests/tools/catalog_verify_tool.cpp
- [ ] T003 Take each profile's declared fields from the catalogue metadata and flag attack motion when "start" is declared, in tests/tools/catalog_verify_tool.cpp

## Phase 3: User Story 1 - Every profile re-measured (Priority: P1)

**Independent Test**: the written table has 700 rows (175 x 4) with an outcome each.

- [ ] T004 [US1] Run every profile on every lane with the fixture seed and write one row per run with the columns "id, adapter, declared_fields, attack_motion, lane, outcome, changed_events, changed_fields, events_changed_by_field, violations, output_sha256" in tests/tools/catalog_verify_tool.cpp
- [ ] T005 [US1] Classify outcomes as changed, "no-op: no matching event or pulse", the two "role or instrument mismatch" kinds, or "refused: <code>" (the two mismatch kinds are decided before the editor runs, mirroring the chart surface refusal in chart_writer.cpp; a thrown exception is reported as "threw" and counted as a violation), and print the counts, in tests/tools/catalog_verify_tool.cpp
- [ ] T006 [US1] Write the table to C:/GIT/MidiGenesis-tmp/f-programme/F06/profiles.tsv (outside git)

## Phase 4: User Story 2 - Contract checks (Priority: P1)

**Independent Test**: `catalog.f06_profiles` passes with 0 violations and 0 nondeterministic.

- [ ] T007 [US2] Flag undeclared field changes, attacks without a source id, duplicated or missing attacks, and exceptions, in tests/tools/catalog_verify_tool.cpp
- [ ] T008 [US2] Run each profile twice per lane and compare kind, code and output fingerprint, in tests/tools/catalog_verify_tool.cpp
- [ ] T009 [US2] Register CTest catalog.f06_profiles (timeout 300, pass on "profiles: 0 contract violations, 0 nondeterministic") in tests/catalog/CMakeLists.txt

## Phase 5: User Story 3 - Not run and MG-3605 comparison stated (Priority: P2)

- [ ] T010 [US3] State field locks and rounded-away changes as not exercised with their reasons, the MG-3605 count-level comparison and the 13 no-change profiles in C:/GIT/MidiGenesis-tmp/f-programme/F06/F06-summary.md
- [ ] T011 [US3] List the 13 no-change profiles in the gaps column of tests/catalog/overlap.tsv (delivered with MG-3614)

## Phase 6: Polish & Cross-Cutting

- [ ] T012 Re-run the command on the gated build and compare the table's SHA-256 with the private record, per quickstart.md

## Dependencies & Execution Order

T001 → T002/T003 → T004 → T005 → T006; T007/T008 within T004's loop → T009; T010/T011 after T006; T012 last.

## Implementation Strategy

MVP is US1 plus US2 (re-measurement with contract checks); US3 reports the limits.
