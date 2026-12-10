# Regeneration Requirements Quality Checklist: Motif continuity, constraint conflict and fair comparison

**Purpose**: Unit tests for the requirements of MG-1062 (spec, clarifications, plan, contract) before tasks
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 - Is the hook defined by window, track and minimum size? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are placed onset, length and pitch each defined by a formula? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the octave-shift search order (smallest shift, ties upward) defined? [Completeness, Spec §FR-004, plan §Design 3]
- [ ] CHK004 - Are all three error codes defined with their trigger and message content? [Completeness, Spec §FR-001, §FR-004, §FR-005, data-model.md]
- [ ] CHK005 - Are the report fields listed with types and value sets? [Completeness, Spec §FR-007, data-model.md]
- [ ] CHK006 - Is the kit fixture song fully specified from the brief seed? [Completeness, Spec §Clarifications, plan §Design 6]

## Requirement Clarity

- [ ] CHK007 - Is "locked adjacent harmony" defined in observable terms? [Clarity, Spec §Clarifications, §FR-005]
- [ ] CHK008 - Is "changing authorized notes" measurable (at least one in-region pitch differs from the base)? [Clarity, Spec §US1, §SC-001]
- [ ] CHK009 - Is "no silent relaxation" made concrete (which adjustments are allowed and reported)? [Clarity, Spec §FR-004, research R3]
- [ ] CHK010 - Is the A/B assignment rule of the listening pair stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK011 - Do the arms' allowed parameter differences agree between FR-009 and the Clarifications? [Consistency]
- [ ] CHK012 - Is the order of the context steps consistent with MG-1061's step (pickup and retarget first)? [Consistency, plan §Design 2]
- [ ] CHK013 - Do the SC counts match the stories' scenarios (4 notes, 2 conflicts, 1 shift, 6 attempts)? [Consistency, Spec §SC-001..SC-003]

## Acceptance Criteria Quality

- [ ] CHK014 - Does every acceptance id (AC03, AC05, AC06) map to a named test? [Traceability, contracts/regen-context-motif.md]
- [ ] CHK015 - Is the "metadata alone" negative testable by a planted altered result? [Measurability, Spec §US1 scenario 2]

## Scenario and Edge Case Coverage

- [ ] CHK016 - Are unavailable-hook, too-few-fresh-notes, collision and drum cases covered? [Edge Case, Spec §Edge Cases, §US1 scenario 3]
- [ ] CHK017 - Is the basic-arm byte-identity with options off required and measured? [Coverage, Spec §FR-001, §SC-004]
- [ ] CHK018 - Is a refusal's effect on the song (hash unchanged, locks untouched) required? [Coverage, Spec §FR-006]
- [ ] CHK019 - Are failures in the paired run required to be recorded rather than omitted? [Coverage, Spec §US3 scenario 2, §FR-010]

## Constraints and Dependencies

- [ ] CHK020 - Are offline-only, no provider and Qt-free stated? [Constraint, Spec §FR-012]
- [ ] CHK021 - Is the human listening explicitly out of scope with no preference claim? [Constraint, Spec §US3, Assumptions]
- [ ] CHK022 - Are the predecessor contracts used (MG-1061 context, MG-1043 registry) named? [Dependency, Spec §Input]
- [ ] CHK023 - Is the old-runner parity approval change stated? [Dependency, Spec §FR-011]
