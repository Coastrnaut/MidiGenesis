# Tasks: MG-3613 · F06 Profile revalidation

**Input**: Design documents from `specs/3613-mg-3613-mgchart-profile-revalidation/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/profiles-command.md, quickstart.md

**Note**: retrospective. Code in 79c326497; table and summary in `C:/GIT/MidiGenesis-tmp/f-programme/F06/` (outside
git). Tasks are ticked only after verification against code, tests and records.

## Phase 1: Setup

- [X] T001 Add the `profiles [OUT.tsv]` command and its usage line to tests/tools/catalog_verify_tool.cpp

## Phase 2: Foundational

- [X] T002 Build the four fixed lanes (lead contour_arch, first bass_, first comp_, first drums_ style; D minor fixture context) in tests/tools/catalog_verify_tool.cpp
- [X] T003 Take each profile's declared fields from the catalogue metadata and flag attack motion when "start" is declared, in tests/tools/catalog_verify_tool.cpp

## Phase 3: User Story 1 - Every profile re-measured (Priority: P1)

**Independent Test**: the written table has 700 rows (175 x 4) with an outcome each.

- [X] T004 [US1] Run every profile on every lane with the fixture seed and write one row per run with the columns "id, adapter, declared_fields, attack_motion, lane, outcome, changed_events, changed_fields, events_changed_by_field, violations, output_sha256" in tests/tools/catalog_verify_tool.cpp
- [X] T005 [US1] Classify outcomes as changed, "no-op: no matching event or pulse", the two "role or instrument mismatch" kinds, or "refused: <code>" (the two mismatch kinds are decided before the editor runs, mirroring the chart surface refusal in chart_writer.cpp; a thrown exception is reported as "threw" and counted as a violation), and print the counts, in tests/tools/catalog_verify_tool.cpp
- [X] T006 [US1] Write the table to C:/GIT/MidiGenesis-tmp/f-programme/F06/profiles.tsv (outside git)

## Phase 4: User Story 2 - Contract checks (Priority: P1)

**Independent Test**: `catalog.f06_profiles` passes with 0 violations and 0 nondeterministic.

- [X] T007 [US2] Flag undeclared field changes, attacks without a source id, duplicated or missing attacks, and exceptions, in tests/tools/catalog_verify_tool.cpp
- [X] T008 [US2] Run each profile twice per lane and compare kind, code and output fingerprint, in tests/tools/catalog_verify_tool.cpp
- [X] T009 [US2] Register CTest catalog.f06_profiles (timeout 300, pass on "profiles: 0 contract violations, 0 nondeterministic") in tests/catalog/CMakeLists.txt

## Phase 5: User Story 3 - Not run and MG-3605 comparison stated (Priority: P2)

- [X] T010 [US3] State field locks and rounded-away changes as not exercised with their reasons, the MG-3605 count-level comparison and the 13 no-change profiles in C:/GIT/MidiGenesis-tmp/f-programme/F06/F06-summary.md
- [X] T011 [US3] List the 13 no-change profiles in the gaps column of tests/catalog/overlap.tsv (delivered with MG-3614)

## Phase 6: Polish & Cross-Cutting

- [X] T012 Re-run the command on the gated build and compare the table's SHA-256 with the private record, per quickstart.md

## Dependencies & Execution Order

T001 → T002/T003 → T004 → T005 → T006; T007/T008 within T004's loop → T009; T010/T011 after T006; T012 last.

## Implementation Strategy

MVP is US1 plus US2 (re-measurement with contract checks); US3 reports the limits.

## Verification notes (2026-12-17)

- T001-T005, T007, T008: present in tests/tools/catalog_verify_tool.cpp (lanes from contour_arch and the first bass_,
  comp_ and drums_ styles on the catalogue fixture input with kCatalogFixtureSeed; declaredFields and the "start" test
  for attack motion; two runs compared by kind, code and fingerprint; undeclared-field, source-id, duplicate and count
  checks).
- T006/T012: `mg_core_tests catalog_verify_tool profiles <scratch>/profiles.tsv` (copied gate binary of 4e3baefae)
  prints "profiles: 175 (attack-motion 47), lanes 4, runs 700: changed 530, no-op 88, role-gated 64, refused 18" and
  "profiles: 0 contract violations, 0 nondeterministic"; the written table's SHA-256 is the one in quickstart.md and
  equals the private record byte for byte.
- T009: catalog.f06_profiles registered (CMakeLists.txt line 132) and passed in gate 20261217T051341Z.
- T010: F06-summary.md (sha256 348ebd03ee4e08c08576d82a9cd9eeb7008df95cb047e021569ba6bab5f7dd72) names field locks
  and rounded-away changes as not distinguished with reasons, states the count-level baseline and lists the 13.
- T011: tests/catalog/overlap.tsv has 13 rows "profile changes nothing on the four synthetic lanes" (6 alone, 7 with
  "untested claim").
