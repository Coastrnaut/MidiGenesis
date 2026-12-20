# Presentation Requirements Quality Checklist: Studio lab presents rankings and refines honestly (MG-1551)

**Purpose**: Unit tests for the requirements of profile disclosure, rank reversals and the refine count
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Honesty of disclosure

- [x] CHK001 Is the exact label wording for the profile fixed, so it cannot drift into a quality claim? [Clarity, Spec §FR-002, Contract]
- [x] CHK002 Is it required that every weight is shown (including zero weights), not only the ones used? [Completeness, Clarifications]
- [x] CHK003 Is the direction in which a weight ranks a metric stated? [Clarity, Clarifications]
- [x] CHK004 Is the source of the profiles (existing scoring profiles, none added or changed) stated? [Assumption]

## Reversal definition

- [x] CHK005 Is a reversal defined precisely (strict swap between two complete orders of the same ids)? [Clarity, Spec §FR-005]
- [x] CHK006 Are positions defined (1-based, ranker order) and the listing order of pairs fixed? [Clarity, Clarifications]
- [x] CHK007 Is the tie case consistent with the ranker producing a total order? [Consistency, Edge Cases, Research R2]
- [x] CHK008 Are the no-reversal and one-candidate cases defined? [Edge Case, Spec §FR-006]
- [x] CHK009 Is the behaviour when the previous setting names other metrics defined? [Edge Case]

## Refine count

- [x] CHK010 Is "changed notes" defined by the same diff the studio shows (added, removed, changed)? [Clarity, Spec §FR-007, Assumption]
- [x] CHK011 Is the regenerate offer's content (message and command) specified? [Completeness, Clarifications, Contract]
- [x] CHK012 Is it stated that the offer appears exactly when the total is 0? [Measurability, Spec §SC-003]

## CLI contract

- [x] CHK013 Are the new option names, their mutual exclusions and their error codes specified? [Completeness, Spec §FR-004, Contract]
- [x] CHK014 Is it stated that existing fields and meanings are unchanged when no new option is given? [Consistency, Spec §FR-006, FR-009]
- [x] CHK015 Is the plain-language output requirement consistent with how the studio prints reports? [Consistency, Spec §FR-003]

## Test evidence

- [x] CHK016 Does each of AC-1, AC-4, AC-5 map to a named backlog test with a planted negative? [Traceability, Spec §SC-004]
- [x] CHK017 Is the out-of-scope AC-2 recorded with the reason? [Scope]
