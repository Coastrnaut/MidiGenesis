# CLI Requirements Quality Checklist: MG-1724

**Purpose**: Review the command requirements before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer (this agent, autonomous run) judged the item met against spec.md, plan.md and the contract.

## Requirement Completeness

- [x] CHK001 Are the new options, their ranges and their combination rules specified? [Completeness, Spec §FR-001, §FR-004]
- [x] CHK002 Is every field of a planned track given a default? [Completeness, Clarifications, Spec §FR-002]
- [x] CHK003 Is the output for the track list specified, including when it is absent? [Completeness, Spec §FR-003]
- [x] CHK004 Are all refusal cases and their exit code listed? [Completeness, Spec §US1 scenario 3, contract]

## Requirement Clarity

- [x] CHK005 Is the slot order for 1, 2 and more tracks unambiguous? [Clarity, Clarifications]
- [x] CHK006 Is the key assignment when tracks outnumber keys stated? [Clarity, Spec §Edge Cases]
- [x] CHK007 Is "tempo" for planned tracks quantified (middle of the band)? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Is the no-change-without-options rule consistent between FR-003, SC-003 and the contract? [Consistency]
- [x] CHK009 Does storing the bible and the tracks in one revision agree with the transactional rule? [Consistency, plan Constitution Check]

## Acceptance Criteria and Coverage

- [x] CHK010 Is the AC fail condition (bible without track list) directly tested? [Measurability, Spec §SC-001]
- [x] CHK011 Are refusal outcomes measurable (exit code, nothing stored)? [Measurability, Spec §SC-002]
- [x] CHK012 Is the existing-album case addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is the catalogue entry kept in step with the parameters? [Non-Functional, Spec §FR-005]
- [x] CHK014 Is the carried row outside scope named? [Assumption, Spec §Assumptions]

## Added by the Skill run (2026-12-19)

- [ ] CHK015 Is the count defined when only `--track-titles` is given (one track per title, the same 1..16 bound)? [Clarity, contracts, Spec §FR-001]
- [ ] CHK016 Is it stated whether repeated titles are allowed? [Edge Case, Gap]
- [ ] CHK017 Are the checked-in outputs generated from the catalogue entry named as part of keeping it in step? [Completeness, Spec §FR-005, plan]

## Notes

- All items reviewed 2026-12-18; none unmet.
