# CLI Contract and Held-out Guard Checklist: MG-891

**Purpose**: Unit tests for the requirements of the seams block, `--engine-mode`, the realisation assertions and the
seam guard entries
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged that the requirement text meets the criterion. It does not mean the work is
implemented.

## Requirement Completeness

- [ ] CHK001 Is the content of the seams block defined by reference to one existing serialisation, not described anew? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all input kinds that accept `--engine-mode` listed, and is the behaviour for every other input kind specified? [Completeness, Spec §FR-002]
- [ ] CHK003 Are the exact error codes and exit codes specified for a bad engine mode, a bad humanize value, a bad groove value and these options with a non-MGL input? [Completeness, Spec §FR-002, §FR-009]
- [ ] CHK004 Are the fields of the `realisation` object specified, and is it stated when the object is present? [Completeness, Spec §FR-009]
- [ ] CHK005 Is the catalog documentation of the new options and the new output key required? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK006 Is "byte-equal" defined precisely: which two values are compared and after what serialisation? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK007 Is "the realisation only" defined, so a reader can tell that analysis code never receives the mode? [Clarity, Spec §FR-002, §FR-003]
- [ ] CHK008 Is it unambiguous which song the seams block describes when `--seeds LIST` is given? [Clarity, Spec Clarifications, Edge Cases]
- [ ] CHK009 Are the guard entries specified with file, pattern, count and reason text? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK010 Does the two-entry decision in the Clarifications agree with FR-003 and the plan's Complexity Tracking, and is the deviation from research condition 1's "one line" stated openly? [Consistency, Spec §FR-003]
- [ ] CHK011 Do US2 scenario 1 and FR-008 agree on what changes in default mode (only the new block and the realisation object)? [Consistency, Spec §US2, §FR-008, §FR-009]
- [ ] CHK012 Is the divergence note consistent with MG-760 being on main? [Consistency, Spec Divergence note]
- [ ] CHK013 Do the contract's error codes match the spec's error codes? [Consistency, contracts/studio-analyze-seams.md]

## Acceptance Criteria Quality

- [ ] CHK014 Does every user story name an independent test that SC-004's regex includes? [Measurability, Spec §SC-004]
- [ ] CHK015 Are SC-001..SC-005 stated as counts that can be checked objectively? [Measurability, Spec §SC]
- [ ] CHK016 Is the planted self-test outcome measurable (the guard refuses the planted use, and the self-test count is printed)? [Measurability, Spec §FR-005, §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK017 Are the no-boundary song, the repeated or empty option, and `--seeds` with a mode covered? [Coverage, Spec Edge Cases]
- [ ] CHK018 Is the analyze-without-`--all` scenario (no block) covered? [Coverage, Spec §US1]
- [ ] CHK019 Is snapshot's write path covered for boundary-aware mode, with the equality reference named? [Coverage, Spec §US2]

## Held-out Guard and No-peek

- [ ] CHK020 Does the spec forbid seam patterns in the snapshot source, the export source, mgl_cli.cpp and compile paths, and say what happens if one were needed? [Coverage, Spec §FR-003, §FR-004]
- [ ] CHK021 Are the allowed and forbidden inputs for boundary-aware runs listed, together with the event that lifts the rule (MG-890 recorded)? [Clarity, Spec §FR-007]
- [ ] CHK022 Is it required that every test log names its inputs? [Completeness, Spec §FR-007, §SC-003]

## Non-Functional, Dependencies and Assumptions

- [ ] CHK023 Is offline-only, zero outbound and 0 USD stated? [Non-functional, Spec Clarifications, Assumptions]
- [ ] CHK024 Are the dependencies on MG-756 (frozen seam code) and MG-760 (engine mode contract) stated, with the frozen files not changed? [Dependency, Spec Assumptions]
- [ ] CHK025 Is the E17 runner (MG-785) named as the consumer whose option names FR-009 follows? [Traceability, Spec §FR-009]
