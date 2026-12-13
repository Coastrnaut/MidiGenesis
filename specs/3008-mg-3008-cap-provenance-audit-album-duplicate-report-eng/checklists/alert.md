# Alert Checklist: The album duplicate alert names what it compared

**Purpose**: Check whether the requirements for a complete alert are well written
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the requirement is written well enough, not that the work is done. Each item was read against spec, plan and contract.

## Requirement Completeness

- [ ] CHK001 Are the facts that a complete alert must hold listed one by one? [Completeness, Spec FR-001, FR-002, FR-005]
- [ ] CHK002 Is the behaviour defined for a track whose named branch no longer exists? [Gap, Edge Case]
- [ ] CHK003 Is it stated which parts of the result must not change? [Completeness, Spec FR-004]

## Requirement Clarity

- [ ] CHK004 Is it clear which version counts when a song is edited while the check runs? [Clarity, Spec FR-003]
- [ ] CHK005 Is "exempted reuse" defined? [Clarity, Key Entities]
- [ ] CHK006 Are the cases that the test must reject named? [Clarity, Spec User Story 2, scenario 3]

## Requirement Consistency

- [ ] CHK007 Do the spec and the contract agree on empty values for a track without a song? [Consistency, Spec FR-002]
- [ ] CHK008 Do the clarification about too few songs and the edge case say the same? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 Can each success criterion be decided from two results and the project's branches alone? [Measurability, Spec SC-001, SC-002]

## Dependencies & Assumptions

- [ ] CHK010 Is it stated that the limits stay provisional? [Assumption, Spec Assumptions]
