# Conflict Contract Requirements Checklist: MG-385 Three-way conflict UI contract

**Purpose**: Unit tests for the requirements of the conflict view and resolution (reviewer-owned; requirement quality)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means a reviewer judged the requirement-quality criterion satisfied. Generated items stay unchecked.
Defaults (autonomous run): depth standard, audience reviewer (lead), focus determinism, ancestor refusal and accessibility.

## Requirement Completeness

- [x] CHK001 Are all row fields (key, title, reason, three texts, options) specified? [Completeness, Spec §FR-001]
- [x] CHK002 Are the options per row kind (including plan and lock rows) specified? [Completeness, Spec §FR-003]
- [x] CHK003 Are all invalid resolution sets (unknown, duplicate, missing, disallowed, wrong-kind manual) enumerated? [Completeness, Spec §FR-004]
- [x] CHK004 Are the cases of an unavailable ancestor enumerated? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK005 Is "deterministic" defined as equal keys, order and text for equal inputs? [Clarity, Spec §FR-002]
- [x] CHK006 Is the default choice stated (keep current)? [Clarity, Spec §FR-007]
- [x] CHK007 Is the text for an absent side defined? [Clarity, Spec §US1]

## Requirement Consistency

- [x] CHK008 Do the option rules agree with MG-384's "plan never merged" and lock rules? [Consistency, Dependency]
- [x] CHK009 Is "nothing written before commit" consistent across resolution and dialog requirements? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-004 measurable (repeat counts, refusal counts, exact hash)? [Measurability]

## Scenario and Edge Case Coverage

- [x] CHK011 Are stale targets during resolution and notes on missing tracks covered? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is a choice that would change locked material covered? [Exception Flow, Spec §FR-005]

## Non-Functional Requirements

- [x] CHK013 Are keyboard reachability and accessible names required for every dialog control? [Accessibility, Spec §FR-007]
- [x] CHK014 Are values presented as text rather than colour only? [Accessibility, Spec §Edge Cases]
- [x] CHK015 Do texts exclude paths, prompts and credentials? [Privacy, Spec §FR-008]
- [x] CHK016 Is it stated that no provider or network is involved? [Security, Gap]

## Dependencies and Assumptions

- [x] CHK017 Is the dependency on MG-384's staged merge and identities recorded? [Dependency]
- [x] CHK018 Is deferring a visual piano-roll merge editor documented as an assumption? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. Left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; history-neutral branch switch with origin guard, ID-matched diff, conflict-keeping three-way merge, keep-current default choices and restore-as-new cross-checked against oracles.
