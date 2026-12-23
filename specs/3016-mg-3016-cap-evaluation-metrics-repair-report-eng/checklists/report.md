# Repair Report Requirements Checklist: MG-3016

**Purpose**: Check that the album repair entry requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Completeness

- [x] CHK001 - Is the source of each fault's plain name stated, so no new wording is invented? [Completeness, Spec §FR-001] (met: FR-001 and Clarifications: the mg-763/1 taxonomy meaning)
- [x] CHK002 - Is "score" defined as exact named quantities rather than a loose quality notion? [Completeness, Spec §FR-002, Key Entities] (met: FR-002 and Key Entities: satisfied checks and located faults)
- [x] CHK003 - Is the sign convention of the difference (which minus which) stated for both numbers? [Clarity, Spec §FR-003] (met: FR-003 and Clarifications: after minus before, each number)
- [x] CHK004 - Are the cases with no candidate (locked target, nothing repairable, nothing realised) each given a defined set of fields? [Coverage, Spec §FR-003, Edge Cases] (met: FR-003 now defines candidate and lists the three no-candidate cases)
- [x] CHK005 - Is the rule for which score the album keeps stated for every reason (accepted, held_broken, not_better, lock)? [Completeness, Spec §FR-004] (met: FR-004 and Clarifications: after only for accepted, before for held_broken/not_better, absent for lock)

## Requirement Clarity and Consistency

- [x] CHK006 - Is it stated whether the "after" score of a rejected repair is the candidate's or the album's? [Clarity, Spec §Edge Cases] (met: Edge Cases: the candidate's score; the album keeps before)
- [x] CHK007 - Are the field names in the clarifications consistent with the contract's field names? [Consistency, Spec §Clarifications, contracts/album-repair-entry.md] (met: Clarifications score_before/score_after/score_difference/kept match contracts/album-repair-entry.md)
- [x] CHK008 - Is the name given for an entry that has no fault code defined? [Edge Case, Spec §FR-001] (met: FR-001 fixed: no name, code stays empty)
- [x] CHK009 - Is the reading of "repair report" (which report, and why the others are left out) stated with its reason? [Assumption, Spec §Background] (met: Background: album repairs chosen; song loop, chart and plan repair reports excluded with reasons)

## Non-Regression and Stored Data

- [x] CHK010 - Is it stated that the decision log records keep their exact bytes, with a reason the readers can check? [Completeness, Spec §FR-005, SC-003] (met: FR-005 and Edge Cases; SC-003 rerun record steps byte-identical)
- [x] CHK011 - Are older stored results without the new fields given a defined reading? [Coverage, Spec §Edge Cases] (met: Edge Cases: absent = not recorded)
- [x] CHK012 - Is it stated that the schema id stays the same and why that is safe (keys only added)? [Consistency, Spec §Clarifications] (met: Clarifications Q5: keys only added, id kept)
- [x] CHK013 - Is it stated that no metric, registry row or CHART reading changes? [Assumption, Spec §Assumptions] (met: Assumptions: the loop's decision score, no metric or CHART change)

## Acceptance Criteria Quality

- [x] CHK014 - Is each planted wrong result of FR-006 described precisely enough to build (what is wrong in it)? [Measurability, Spec §FR-006] (met: FR-006 rewritten: three one-edit planted entries named)
- [x] CHK015 - Is the comparison in SC-001 against an independent source (the decision log values), not the same writer? [Measurability, Spec §SC-001] (met: SC-001 rewritten against log album_repair and album check records)
- [x] CHK016 - Do the acceptance scenarios name planted albums that exist or say how they are made? [Clarity, Spec §US1] (met: US1 Independent Test and scenario 3 name the locality test albums (seam, held-break, locks))
- [x] CHK017 - Is the offline/mock-only rule stated for every test, with no provider call or spend? [Non-Functional, Spec §FR-007] (met: FR-007: offline or mock only, no spend)
