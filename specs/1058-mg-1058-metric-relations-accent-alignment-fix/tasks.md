# Tasks: Metric relations accent_alignment fix and declaration check (MG-1058)

**Input**: `specs/1058-mg-1058-metric-relations-accent-alignment-fix/` (plan, spec, research, data-model, contracts/metric-relations-change.md, quickstart)

**Tests**: requested (SC-001..SC-005); cases written before the data change.

**Start rule (WIN item)**: no task below starts until the lead messages this slot that the E41 run is done and its
quiet window closed. The relation table is frozen by sha256 in the E41 entry; RC1 reports keep the old cell. Builds
and tests only through the token wrappers; targeted tests only.

## Phase 1: Setup

- [X] T001 Record the current relation table sha256 printed by `core.r6_metric_relation_declarations` (old hash) in the implement commit draft (no file change)

## Phase 2: Foundational

- [X] T002 Add a fixture builder for R12 §3.5 fixtures (A1 4/4 on-beat 75 / off-beat 55 or 56; A3 clamped; A4 6/8 eighths) in `tests/r6/metamorphic/relation_declarations_check.cpp`

## Phase 3: US1 - accent_alignment velocity relation states what the formula does (P1)

- [X] T003 [US1] Write fixture cases in `tests/r6/metamorphic/relation_declarations_check.cpp`: A1 0.875; A1 x0.82 round half up (75/56) 0.796875; truncated (75/55) 0.8125; A3 1.0 and 1.0; A4 0.5 and 0.5 with confidence 0.2; tolerance 1e-9; the old invariant tol 0.05 declaration fails on A1 (recorded as counterexample)
- [X] T004 [US1] In `src/analysis/metric_relations_data.cpp` add reason key `mg287_vel_acc_toward_half` (known-change, map "does not move away from 0.5", reason from the formula 0.5 + d/64 with d scaled by 0.82 before rounding and clamping) and point the `rhythm.accent_alignment` row (~line 169) at it; remove `mg287_vel_acc` (~line 121) if no other row uses it
- [X] T005 [US1] Assert in the check that |value - 0.5| does not increase on all 5 fixtures under the new declaration
- [X] T006 [US1] Update the accent_alignment card failure modes in `src/analysis/metric_registry.cpp`: gap > 17.8 changes the value under velocity scaling; clamp hides changes for |d| >= 32; drums included; 6/8 eighth grid gives 0.5

## Phase 4: US2 - Targets without weight refused (P1)

- [X] T007 [US2] Write the zero-weight case in `tests/r6/metamorphic/relation_declarations_check.cpp`: every profile of `genreWeightProfiles()` and `presetWeightProfiles()` has no target key without weight > 0; a planted profile with a zero-weight target is refused naming profile and metric
- [X] T008 [US2] Remove the `rhythm.syncopation` target from progressive_trance in `src/analysis/analysis.cpp` (~line 654); weights unchanged

## Phase 5: US3 - Declarations checked against the formula (P2)

- [X] T009 [US3] Make the check evaluate every invariant-with-tolerance declaration that has a listed fixture and fail naming metric, relation and value; print `relation_table_sha256 old=<hex> new=<hex>`
- [X] T010 [US3] Regenerate `docs/lab/engineering/rounds/round6/metric-relations.md` with the check's `--write` and `docs/lab/engineering/rounds/round6/metric-cards/rhythm.accent_alignment.md` with the card writer

## Phase 6: Polish

- [X] T011 Build through the token; run `-R "^core\.r6_metric_(relation_declarations|validity|cards)|composite|^(governance|docs)\."`; composite values unchanged (SC-004)
- [X] T012 Send the old and new table sha256 to the lead for the E41 deviation note; tick tasks; commit `MG-1058 implement: ...`; push

## Dependencies

E41 window closed → all. US1 and US2 touch different source files (T004/T006 vs T008) and can be done in either order; US3 after US1.

## Parallel examples

T006 [metric_registry.cpp] and T008 [analysis.cpp] are independent files.

## Strategy

MVP = US1 (the wrong cell); US2 and US3 follow in the same commit set.

## Implement notes (2026-12-10)

- Start rule: the lead's brief assigning MG-1058 to slot-2 after the E41 window is the start message (FR-005).
- T001: old table sha256 61adeeaae33647f3554ee9e200054e58fa53874692f8bea3d58be05e84b4fcb0; new fbb14729409eecda0176825d2ab27e3c9bc5e3299802395bc1f615d07b075155.
- T004: `mg287_vel_acc` had no other row and is removed; `mg287_vel_acc_toward_half` replaces it.
- T009: the evaluation covers every invariant velocity_scale declaration over the four fixture pairs (249 values).
- T010/T011: also regenerated docs/metrics/metric-registry.json, metric-validity.md and the e43 capture line; evidence in evidence/targeted-tests.txt.
- T012: hashes sent in the slot report to the lead; the E41 deviation note is the lead's.
