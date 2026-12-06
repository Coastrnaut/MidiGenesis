# Build Requirements Quality Checklist: Plan edit and MGL apply commands

**Purpose**: Merge-gate review of how the MG-686 requirements are written (completeness, clarity, consistency, exit-code semantics, traceability, constraints)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/studio-plan.md](../contracts/studio-plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation. `/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [ ] CHK001 Does every command (show, lint, diff, apply) have at least one Given/When/Then acceptance scenario? [Completeness, Spec §US1-US3]
- [ ] CHK002 Are negative scenarios written for each failure line of the input (invalid plan changes the project; CLI and compile-plus-import differ)? [Completeness, Spec §US1 sc.1-3]
- [ ] CHK003 Are the refusal cases (stale base, missing base, replace guard, locked unit) each specified with code, exit and "nothing written"? [Completeness, Spec §US1 sc.5-7]
- [ ] CHK004 Is the result content of each command (fields of show, lint, diff, apply) specified? [Completeness, Contract §Results]
- [ ] CHK005 Is the handling of plan files that declare locks specified? [Completeness, Spec §Edge Cases]
- [ ] CHK006 Are file-level failures (missing, unreadable, over 1 MiB, JSON form) specified? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK007 Is "music hash" defined precisely enough to compute it the same way on both sides of the FR-008 comparison? [Clarity, Spec §FR-008, Plan §Music hash]
- [ ] CHK008 Is "located diagnostic" defined (line and column for text, JSON path for JSON input)? [Clarity, Spec §FR-002]
- [ ] CHK009 Is "change by track and by section" defined, including how a note is assigned to a section and notes outside sections? [Clarity, Spec §FR-007, Plan §Change report]
- [ ] CHK010 Is "music that did not come from its current plan" defined in terms of plan state and notes? [Clarity, Spec §US1 sc.6, FR-005]
- [ ] CHK011 Are the success criteria measurable (counts, 100% targets, named fixtures and seeds)? [Measurability, Spec §SC-001-SC-004]

## Requirement Consistency

- [ ] CHK012 Do the clarification answers (dry run on a copy, lock refusal, lint severity, offline) agree with FR-002, FR-006, FR-010 and FR-012? [Consistency, Spec §Clarifications]
- [ ] CHK013 Do the plan Assumptions (equality basis, diff read-only, two versions for locks, fixture subset) agree with the spec? [Consistency, Plan §Assumptions]
- [ ] CHK014 Does the contract's error table agree with the spec's codes and exits for every case? [Consistency, Contract §Errors]
- [ ] CHK015 Is the default seed stated the same way in spec, plan and contract? [Consistency, Spec §FR-003]

## Error and Exit-Code Semantics

- [ ] CHK016 Does every error use an exit code of the R6-061 table and no new exit number? [Spec §FR-011]
- [ ] CHK017 Is the parse-vs-validation split (4 vs 5) tied to the MGL exit-code mapping, including lint errors? [Clarity, Spec §FR-002]
- [ ] CHK018 Is it stated that no command reports a verdict (`result.outcome` unused)? [Spec §FR-011]
- [ ] CHK019 Is the dry-run exit code required to equal the real run's? [Spec §FR-010]

## Traceability

- [ ] CHK020 Does every acceptance scenario map to a named test (`core.r6_studio_plan_apply` or `cli.r6_studio_plan`)? [Traceability, Plan §Test mapping]
- [ ] CHK021 Is the evidence location and content named (`.autonomy/evidence/MG-686/`, the cli transcript)? [Traceability, Plan §Test mapping]
- [ ] CHK022 Are the fixtures (R6-004 songs and seed) named for the equality test? [Traceability, Spec §SC-001, Plan §Assumptions]

## Constraints

- [ ] CHK023 Is the Qt-free command logic constraint stated? [Constraint, Plan §Constraints]
- [ ] CHK024 Is offline-only (no provider, no network, 0 USD) stated? [Constraint, Spec §FR-012]
- [ ] CHK025 Is privacy of outputs specified (file name only, no paths, no credentials)? [Constraint, Spec §FR-012, Contract §Results]
- [ ] CHK026 Is "refusals write nothing" stated as a requirement rather than only in scenarios? [Constraint, Contract §Errors]

## Notes

- Items are evaluated in the checklist review (preamble S4.1) before /speckit-tasks.
