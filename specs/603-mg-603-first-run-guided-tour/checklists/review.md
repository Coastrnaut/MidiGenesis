# Review Checklist: MG-603 First-run guided tour

**Purpose**: Requirements-quality review (unit tests for the English of spec.md, plan.md and the contract)
**Created**: 2026-12-02
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not
mean the implementation is done. Generated unchecked; `/speckit-implement` reads but never changes these markers.

## Requirement Completeness

- [ ] CHK001 - Are all seven steps named in a fixed order with a word limit and a key for each? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all four tour states and every transition between them defined, including the decline path? [Completeness, Spec §FR-004, data-model]
- [ ] CHK003 - Are the ways to end the tour (Skip tour, Escape, window close, Finish) each mapped to a stored state? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the behaviour when Help starts the tour while it is already open specified? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 - Is "never repeats unasked" made concrete as "no automatic opening and no offer once the state leaves not seen"? [Clarity, Spec §FR-003, §SC-002]
- [ ] CHK006 - Is the keyboard model (Tab order, default button, mnemonics, Escape) specified precisely? [Clarity, Spec §FR-007]
- [ ] CHK007 - Is "describe only" defined as no song, layout, selection, provider or network change? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK008 - Is the opt-in offer consistent with R4-D02 (no tutorial at first launch) and with MG-586's focus rule (Compose with AI stays focused)? [Consistency, Spec §US1/AC1, research D1]
- [ ] CHK009 - Is the Panels tab key wording dependency on MG-597 stated so the tour text cannot silently contradict the shell? [Consistency, Assumptions]
- [ ] CHK010 - Are the start screen's own recorded choices kept separate from the tour state? [Consistency, Clarifications]

## Acceptance Criteria Quality

- [ ] CHK011 - Are SC-001..SC-004 countable in an offscreen automated run? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are store-write failure and malformed stored values covered with a conservative outcome? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Are "song open at launch", "start screen turned off" and "classic shell" covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is smoke/test-run behaviour defined? [Coverage, Spec §US2/AC4]

## Non-Functional Requirements

- [ ] CHK015 - Are accessible names, descriptions and the position-in-words requirement stated for every control? [Accessibility, Spec §FR-007, §SC-003]
- [ ] CHK016 - Is the token-palette (no style sheet) rule stated? [Consistency, Spec §FR-008]
- [ ] CHK017 - Is the per-user storage location kept out of the song workspace and portable archive? [Privacy, Spec §Data ownership]

## Dependencies and Assumptions

- [ ] CHK018 - Is the divergence from the MG-602 predecessor recorded with the files touched? [Dependency, Spec header]
- [ ] CHK019 - Is the regression obligation for the existing start-screen tests stated? [Dependency, Spec §NFR-002]

## Notes

- Items are left unchecked for the lead's review.
