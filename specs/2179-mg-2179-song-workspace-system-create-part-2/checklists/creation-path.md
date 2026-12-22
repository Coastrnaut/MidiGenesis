# New-Song Creation Path Requirements Quality Checklist: MG-2179

**Purpose**: Unit tests for the requirements of one new-song creation path (route coverage, initial workspace, bypass detection, refusals, old route, offline)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all in-scope routes named, including both command-line forms? [Completeness, Spec §FR-003, §Assumptions]
- [ ] CHK002 Is the content of the first version listed field by field? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the summary used for comparison defined, including what is excluded? [Completeness, Spec §FR-005, §Clarifications]
- [ ] CHK004 Is the route-specific follow-up (drafts, chart, plan) required to stay out of the first version? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is the default title stated exactly, with the rule for blank titles? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK006 Is the new-song mark defined (what it records, where, its values)? [Clarity, Spec §FR-010]
- [ ] CHK007 Is "studio song create" given one stated reading? [Ambiguity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK008 Do the empty-title rule in FR-002 and the command line's required title agree? [Consistency, Spec §FR-002, §Clarifications]
- [ ] CHK009 Is the changed studio input default title consistent between the clarifications and the success criteria? [Consistency, Spec §SC-006]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001..SC-006 measurable with counts? [Measurability, Spec §SC]
- [ ] CHK011 Does the ledger fail case (a default track only one route adds) map to a criterion? [Traceability, Spec §SC-002]

## Scenario and Edge Coverage

- [ ] CHK012 Is the bypass case (a route creating a song another way) covered with a detectable outcome? [Coverage, Spec §US2, §SC-004]
- [ ] CHK013 Are the AI window's scratch workspace, `--project`, classic .mgproj and other creators explicitly out of scope? [Scope, Spec §Edge Cases]
- [ ] CHK014 Are the song kinds covered stated? [Scope, Spec §Assumptions]

## Exception Flows

- [ ] CHK015 Are the existing refusals required to keep their messages and leave nothing created? [Exception, Spec §FR-007]

## Non-Functional and Safety

- [ ] CHK016 Is creation required to stay offline, with the AI route's consent and no resend stated? [Safety, Spec §FR-008]
- [ ] CHK017 Is the old route for existing song folders stated? [Compatibility, Spec §FR-009]
- [ ] CHK018 Is the mark required to leave existing readers of the creation record unaffected? [Compatibility, Spec §FR-010]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
