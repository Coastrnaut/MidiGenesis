# Build Requirements Quality Checklist: Semantic merge check (MG-745)

**Purpose**: Unit tests for the requirements of MG-745 (domain set: build), before /speckit-tasks
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the implementation
is done. Audience: the feature agent and the lead at merge; depth: merge gate.

## Requirement Completeness

- [ ] CHK001 - Does each user story have Given/When/Then scenarios, including the negative cases (clean merge, pre-existing clash, refusal without approval)? [Completeness, Spec §User Scenarios]
- [ ] CHK002 - Is each of the four finding kinds defined well enough to plant a fixture for it? [Completeness, Spec §Terms]
- [ ] CHK003 - Are the fields of a finding and its key format specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is what gets recorded in the stored version on approval specified (content and limit)? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "created by the merge" defined unambiguously (compared against which version, matched by what)? [Clarity, Spec §FR-001]
- [ ] CHK006 - Is the chord-fit drop quantified (measure, threshold, which parts)? [Clarity, Spec §FR-003]
- [ ] CHK007 - Are the success criteria measurable (counts of findings, versions stored)? [Measurability, Spec §SC-001..SC-004]

## Requirement Consistency

- [ ] CHK008 - Do the requirements agree with the Clarifications (advisory, explicit approval, MG-742 checker only, offline)? [Consistency, Spec §Clarifications]
- [ ] CHK009 - Is the order of refusals (conflicts before semantic) consistent between edge cases, FRs and the contract? [Consistency, Spec §Edge Cases, contracts/semantic-merge.md]
- [ ] CHK010 - Is the dry-run behaviour consistent with how dry runs report conflicts? [Consistency, Spec §Edge Cases]

## Error and exit-code semantics

- [ ] CHK011 - Is the new error code mapped to an existing R6-061 exit class with no new exit code, and are verdicts in the JSON result? [Consistency, Spec §FR-007]

## Traceability

- [ ] CHK012 - Does every acceptance scenario map to one of the two named tests and is the evidence location named? [Traceability, Spec §SC-004, Plan §Evidence]

## Constraints

- [ ] CHK013 - Are the Qt-free core, offline and no-prompt (no step waits for a person) constraints stated? [Constraints, Spec §FR-008, FR-009]
- [ ] CHK014 - Are privacy constraints for reports stated? [Constraints, Spec §FR-010]
- [ ] CHK015 - Is the effect on other merge entry points (MCP song.merge, midigenesis_ws merge) stated? [Coverage, Spec §FR-007, Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
