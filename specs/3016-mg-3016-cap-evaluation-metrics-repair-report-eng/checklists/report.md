# Repair Report Requirements Checklist: MG-3016

**Purpose**: Check that the album repair entry requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Completeness

- [ ] CHK001 - Is the source of each fault's plain name stated, so no new wording is invented? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is "score" defined as exact named quantities rather than a loose quality notion? [Completeness, Spec §FR-002, Key Entities]
- [ ] CHK003 - Is the sign convention of the difference (which minus which) stated for both numbers? [Clarity, Spec §FR-003]
- [ ] CHK004 - Are the cases with no candidate (locked target, nothing repairable, nothing realised) each given a defined set of fields? [Coverage, Spec §FR-003, Edge Cases]
- [ ] CHK005 - Is the rule for which score the album keeps stated for every reason (accepted, held_broken, not_better, lock)? [Completeness, Spec §FR-004]

## Requirement Clarity and Consistency

- [ ] CHK006 - Is it stated whether the "after" score of a rejected repair is the candidate's or the album's? [Clarity, Spec §Edge Cases]
- [ ] CHK007 - Are the field names in the clarifications consistent with the contract's field names? [Consistency, Spec §Clarifications, contracts/album-repair-entry.md]
- [ ] CHK008 - Is the name given for an entry that has no fault code defined? [Edge Case, Spec §FR-001]
- [ ] CHK009 - Is the reading of "repair report" (which report, and why the others are left out) stated with its reason? [Assumption, Spec §Background]

## Non-Regression and Stored Data

- [ ] CHK010 - Is it stated that the decision log records keep their exact bytes, with a reason the readers can check? [Completeness, Spec §FR-005, SC-003]
- [ ] CHK011 - Are older stored results without the new fields given a defined reading? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is it stated that the schema id stays the same and why that is safe (keys only added)? [Consistency, Spec §Clarifications]
- [ ] CHK013 - Is it stated that no metric, registry row or CHART reading changes? [Assumption, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK014 - Is each planted wrong result of FR-006 described precisely enough to build (what is wrong in it)? [Measurability, Spec §FR-006]
- [ ] CHK015 - Is the comparison in SC-001 against an independent source (the decision log values), not the same writer? [Measurability, Spec §SC-001]
- [ ] CHK016 - Do the acceptance scenarios name planted albums that exist or say how they are made? [Clarity, Spec §US1]
- [ ] CHK017 - Is the offline/mock-only rule stated for every test, with no provider call or spend? [Non-Functional, Spec §FR-007]
