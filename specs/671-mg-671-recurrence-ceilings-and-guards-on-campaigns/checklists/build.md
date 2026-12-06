# Build Checklist: Recurrence ceilings and guards on campaigns

**Purpose**: Unit tests for the requirements of MG-671 (build domain set)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text adequate, not that the work is done.

## Requirement Completeness

- [ ] CHK001 Is the measure "exact recurrence" defined with window size, compared attributes and the line it is taken from? [Completeness, Spec §FR-002]
- [ ] CHK002 Are both campaign kinds (plain and staged) and every stage that evaluates candidates named? [Completeness, Spec §FR-003]
- [ ] CHK003 Are all fields of the job guard block enumerated? [Completeness, Spec §FR-005, Data model]
- [ ] CHK004 Are the outcomes for a job with no passing candidate defined for both campaign kinds? [Completeness, Spec §FR-006]
- [ ] CHK005 Are the diagnostic codes for a flagged candidate named? [Completeness, Spec §Key Entities]

## Requirement Clarity

- [ ] CHK006 Is the valid range of the ceiling and the response to an invalid one stated? [Clarity, Spec §Edge Cases]
- [ ] CHK007 Is "the hard melody guards" pinned to a named, versioned band table? [Clarity, Spec §Assumptions]
- [ ] CHK008 Is precedence between a job ceiling and a campaign ceiling stated? [Clarity, Spec §Edge Cases]
- [ ] CHK009 Is the meaning of `rejected` vs `recorded` actions defined? [Clarity, Spec §FR-004, §FR-005]

## Requirement Consistency

- [ ] CHK010 Is "reject and record; no silent repair" (Clarifications) consistent with FR-003 and FR-006? [Consistency]
- [ ] CHK011 Are the CLI exit codes consistent with the existing campaign exit table (2 usage, 5 validation, 6 job failed)? [Consistency, Spec §FR-006, §FR-007]

## Acceptance Criteria Quality

- [ ] CHK012 Are SC-001..SC-003 expressed as counts that a test can compute? [Measurability, Spec §SC-001..003]
- [ ] CHK013 Is the named-test count (3) and the regex stated? [Measurability, Spec §SC-004]

## Scenario and Edge Coverage

- [ ] CHK014 Is the no-ceiling case defined (null ceiling, note, hard guards still apply)? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the too-short melody case defined (unknown never triggers)? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is the resume case defined (guard flag refused, state stored, old checkpoints)? [Coverage, Spec §US2 AC4, §FR-008, §Assumptions]
- [ ] CHK017 Is the bound on the listed flagged entries stated? [Coverage, Spec §Edge Cases]

## Non-Functional

- [ ] CHK018 Are offline, cost, Qt-free and determinism constraints stated? [NFR, Spec §FR-009]

## Dependencies and Assumptions

- [ ] CHK019 Is the mapping of "the plan's THEME declaration" to the campaign configuration documented as a reversible decision? [Assumption, Spec §Assumptions]
- [ ] CHK020 Is the decision not to add guard objectives to campaign scores documented with its reason? [Assumption, Spec §Assumptions]
