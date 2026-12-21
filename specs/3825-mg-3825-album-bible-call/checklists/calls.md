# Calls Checklist: Album bible call

**Purpose**: quality of the requirements for announcement, approval, failures and the second opinion
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: a tick means that the reviewer finds the requirement well written. It does not mean that the code is done.

## Requirement Completeness

- [x] CHK001 Is everything that the announcement shows listed? [Completeness, Spec §FR-001]
- [x] CHK002 Is the content of the text to be sent limited to named parts? [Completeness, Spec §FR-010]
- [x] CHK003 Are the form and size of both replies defined? [Completeness, Spec §Clarifications]
- [x] CHK004 Is it stated what is kept with an opinion? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is it clear what an approval covers and when it is used up, for a bible and for an opinion? [Clarity, Spec §FR-002]
- [x] CHK006 Is "leaves the album unchanged" defined so that it can be measured? [Measurability, Spec §FR-006, §SC-002]
- [x] CHK007 Is it clear whether the second opinion must come from another receiver than the bible? [Ambiguity]

## Requirement Consistency

- [x] CHK008 Do the rules for one call and no repetition agree between stories, edge cases and requirements? [Consistency, Spec §FR-003]
- [x] CHK009 Do both calls follow the same consent and budget rules? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK010 Are refusal, cancellation, failure, unreadable text and a bible that breaks an album rule each covered? [Coverage, Spec §User Story 2]
- [x] CHK011 Is a change of the album between announcement and reply covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Is it stated that no real model can be reached, and who may change that? [Coverage, Spec §FR-009, §Assumptions]

## Notes

- Reviewed 2026-12-21 against spec, plan and contract. Three gaps were fixed in the spec before the tick:
  CHK005 (an opinion did not use the code up), CHK007 (receiver of the opinion), CHK011 (change while the call runs).
