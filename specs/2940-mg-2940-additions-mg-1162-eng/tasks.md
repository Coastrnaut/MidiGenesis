---

description: "Task list for MG-2940"
---

# Tasks: MG-2940 reproduction leg records v2

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reproduce-label-v2.md in `specs/2940-mg-2940-additions-mg-1162-eng/`

## Phase 1: Setup

- [X] T001 Confirm `evidence.reproduce_labels` passes on the current build (baseline) in build/windows-msvc-ninja/Release (run on the changed build: all 25 earlier cases pass against their unchanged expected files)

## Phase 2: Foundational

- [X] T002 Parse the optional third protocol column in tools/evidence/reproduce_label.cpp: accept header `leg_id<TAB>allowed_origins` or `leg_id<TAB>allowed_origins<TAB>tolerance`, keep each leg's tolerance, refuse any other header (exit 7)
- [X] T003 Add the `none` tolerance rule to the outcome order in tools/evidence/reproduce_label.cpp: after failed/not reproduced, a within-tolerance entry on a leg whose tolerance is `none` gives `failed`
- [X] T004 [P] Add the third column to tests/evidence/reproduce_labels/protocol.tsv: W `note onsets within 1 tick`, A-L1..A-L3 and M-L1..M-L3 `none`
- [X] T005 [P] Let tests/evidence/reproduce_labels.cmake use `protocols/<case>.tsv` when it exists, and raise its case floor to the new count

## Phase 3: User Story 1 - explanation, versions and seed (P1)

- [X] T006 [US1] Accept `mg.reproduce_leg_input/2` in tools/evidence/reproduce_label.cpp: require non-empty `engine_version` and `model_version` strings and a `regeneration_seed` string or integer (exit 7 otherwise); write `mg.reproduce_leg/2` with every v1 field plus `engine_version`, `model_version`, `regeneration_seed` (text), `tolerance`, `render_kind` and `explanation` (research.md R3, first match in FR-003 order)
- [X] T007 [US1] Print the second stdout line `reproduce label: explanation: <sentence>` for v2 records in tools/evidence/reproduce_label.cpp
- [X] T008 [P] [US1] Register `evidence-reproduce-leg-v2.schema.json` in tools/evidence/record-schemas.json and its row in tests/ai/boundary/free-text-fields.tsv
- [X] T009 [US1] Add planted cases v2-exact, v2-tolerance, v2-failed, v2-patched, v2-inputs-missing, v2-zero-entries, v2-no-engine, v2-no-seed with legs and expected files under tests/evidence/reproduce_labels/ and rows in its README.md

## Phase 4: User Story 2 - not-run reason (P1)

- [X] T010 [US2] Require `not_run_reason` for a v2 leg that did not run and write it in the record in tools/evidence/reproduce_label.cpp
- [X] T011 [US2] Add planted cases v2-not-run and v2-not-run-no-reason in tests/evidence/reproduce_labels/

## Phase 5: User Story 3 - per-leg tolerance (P1)

- [X] T012 [US3] Refuse a v2 leg read with a two-column protocol (code `evidence.refused.protocol`) and give `not stated` to a leg missing from a three-column file in tools/evidence/reproduce_label.cpp
- [X] T013 [US3] Add planted cases v2-tolerance-none (A-L1 with one-tolerance track, outcome failed), v1-tolerance-none (v1 leg, same), v2-two-column-protocol (protocols/v2-two-column-protocol.tsv, exit 7) and v2-unlisted-leg (tolerance `not stated`, conflict yes) in tests/evidence/reproduce_labels/

## Phase 6: Polish and verification

- [X] T014 Update the header comments of tools/evidence/reproduce_label.cpp and tools/evidence/reproduce_label.h
- [X] T015 Build `mg_evidence` and run `ctest -R "^evidence\.reproduce_labels$"` through the tokens; every existing expected file unchanged (git diff empty on them) (the driver also writes the 12-character sha as @SHA12@, since the v2 explanation names it)
- [X] T016 Regenerate the interface index if it reports the new schema; run `ctest -R "^governance\.(interface_index|r6_test_honesty)$"` and the free-text boundary test
- [X] T017 Planted faults (local, reverted): explanation dropped; not-run reason not required; `none` tolerance rule removed; each fails `evidence.reproduce_labels` (all three caught: 12 v2 records differ; v2-not-run-no-reason exits 0; v2-tolerance-none and v1-tolerance-none give tolerance)
- [X] T018 Delete RESUME.md and commit

## Dependencies

T001 → T002-T005 → US1 (T006-T009) → US2 (T010-T011) → US3 (T012-T013) → T014-T018. T004, T005 and T008 touch other files and can go in parallel.

## Implementation Strategy

Foundational protocol work first, then the v2 record (US1) with its cases, then the not-run reason and the tolerance cases.

## Phase 7: Convergence

- [ ] T019 Add planted case v2-no-model (v2 leg without model_version, exit 7) in tests/evidence/reproduce_labels/ per FR-004 (partial)
