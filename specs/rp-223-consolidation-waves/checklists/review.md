# Review Checklist: Consolidation waves (RP-223)

**Purpose**: Requirements-quality review for a doc-only merge wave (protected paths, no deletion, link integrity,
verbatim facts, plain English)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership note: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 - Are the selection rules for a wave source stated as checkable inventory fields and searches? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK002 - Is every class of path a wave must never touch listed by name or by source list? [Completeness, Spec §FR-003]
- [x] CHK003 - Does the spec say what the wave record must hold for each source? [Completeness, Spec §FR-007]
- [x] CHK004 - Is it stated who runs the governance/docs test run and when? [Completeness, Spec §FR-011]

## Requirement Clarity

- [x] CHK005 - Are "source", "target", "reader", "code reader", "protected file" and "PARKED source" defined? [Clarity, Spec §Context terms]
- [x] CHK006 - Is the exact wording of the pointer line fixed? [Clarity, Spec §Clarifications, contracts/wave-files.md]
- [x] CHK007 - Is "broken link" defined, including what is not checked? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the allowed kind of wording change during a merge bounded? [Clarity, Spec §Clarifications, §FR-004]

## Requirement Consistency

- [x] CHK009 - Do the "no deletion" rule (FR-005) and the RP-194 retirement note agree on when sources may go? [Consistency, Spec §Context, §FR-005]
- [x] CHK010 - Do the wave limits (15 sources, 3 targets) match between FR-001, the data model and the brief? [Consistency]
- [x] CHK011 - Is the "append at end" placement consistent with targets that code cites by section? [Consistency, Spec §Edge Cases, research.md Decision 2]

## Acceptance Criteria Quality

- [x] CHK012 - Are success criteria stated as counts that can be checked by search and line counts? [Measurability, Spec §SC-001..006]
- [x] CHK013 - Does each user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are mentions that may not be updated (frozen, dated, engineering, specs) covered with a required record entry? [Coverage, Spec §FR-006]
- [x] CHK015 - Are relative links inside copied content covered? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is the case of a source folder that code reads for other files addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is duplicated content between source and target addressed? [Edge Case, Spec §Clarifications]

## Non-Functional, Dependencies and Assumptions

- [x] CHK018 - Is the plain-English, no-regex rule stated for text the wave writes? [Non-Functional, Spec §FR-008]
- [x] CHK019 - Are privacy rules (holdout never opened or searched) stated in the plan constraints? [Non-Functional, plan.md]
- [x] CHK020 - Is the dependency on the not-yet-confirmed dangling-reader check (MG-1053/MG-1006) recorded with a stand-in and who decides? [Assumption, Spec §Assumptions]
- [x] CHK021 - Is the provenance of merged content (source path and date in each section heading) required? [Traceability, contracts/wave-files.md, §FR-004]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
