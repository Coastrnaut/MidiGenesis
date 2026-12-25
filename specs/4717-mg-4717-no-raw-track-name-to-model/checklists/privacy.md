# Privacy Requirements Checklist: No raw track name in text sent to a model

**Purpose**: Unit tests for the requirements on withheld and private track names in model-bound text (MG-4717)
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement text satisfied, not that code is done. Every box is left open for
the implementing agent's review before /speckit-analyze (CLAUDE.md, lesson 2026-12-03).

## Requirement Completeness

- [ ] CHK001 - Are all three fallback cases (0 matches, 2+ matches, track missing from the snapshot) given an explicit output? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 - Is every model-bound field of the window request (track, task, issue lines, issues) covered by a requirement? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the private-marked track case required both at route level and at the formatter level? [Completeness, Spec §FR-005]
- [ ] CHK004 - Does the audit requirement name a minimum site list and a search method for the rest? [Completeness, Spec §FR-006]
- [ ] CHK005 - Is the unparsable-draft line covered by the same rule as the issue lines? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK006 - Are the neutral-place words given verbatim, including the "counted from 0" wording? [Clarity, Spec §FR-002, contracts/window-place.md]
- [ ] CHK007 - Is "sent name" defined once and used the same way across spec, plan and contract? [Clarity, Spec §Key Entities]
- [ ] CHK008 - Is "model-bound" defined (request text, tool results, tool inputs of earlier turns) so audit rows can be classified without judgment calls? [Ambiguity, Spec §FR-006]
- [ ] CHK009 - Are the allowed audit decisions a closed list with the reason each needs? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK010 - Do FR-002 and the Clarifications agree that the window's name string is never a fallback? [Consistency, Spec §FR-002, §Clarifications]
- [ ] CHK011 - Is SC-003 (unchanged bytes for unique plain names) consistent with FR-003's change of the task field? [Consistency, Spec §SC-003, §FR-003]
- [ ] CHK012 - Is the sharing setting treated the same in the edge cases, FR-004 and the Clarifications? [Consistency, Spec §FR-004]
- [ ] CHK013 - Does the spec avoid changing MG-4303's route refusal while relying on it? [Consistency, Spec §FR-005, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK014 - Are the outbound bytes defined as the bytes after the privacy layer, as the provider receives them? [Measurability, Spec §US1, §FR-007]
- [ ] CHK015 - Is "no raw name" defined for short names (whole word) and for JSON-escaped forms? [Measurability, Spec §US1 AS3]
- [ ] CHK016 - Are all five plants tied to a success criterion with a count? [Acceptance Criteria, Spec §SC-001, §SC-002]
- [ ] CHK017 - Is "zero sends" for the marked song measurable as a provider request count? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Are names with control characters, line breaks and over-long names addressed? [Edge Case, Spec §US1 AS4]
- [ ] CHK019 - Is a role-name track name (skipped by the alias layer) addressed? [Edge Case, Gap]
- [ ] CHK020 - Is the case of a track id that differs between the reference and the base snapshot addressed? [Edge Case, research.md R2]
- [ ] CHK021 - Are callers outside the product route (the experiment tool's formatter call) required to pass the track id too? [Coverage, plan.md Design 1]

## Non-Functional, Wording and Versioning

- [ ] CHK022 - Is the change of the repair-turn text hash required to be recorded, and are runs with different hashes kept apart? [Traceability, Spec §FR-008]
- [ ] CHK023 - Is it stated which new text is model-facing and which is person-visible, with owner wording marked for the latter? [Clarity, Spec §FR-009]
- [ ] CHK024 - Is the Qt-free core constraint stated? [Non-Functional, Spec §FR-010]
- [ ] CHK025 - Is telling research before the hash change lands a stated requirement or only a plan note? [Dependency, research.md R4]

## Dependencies and Assumptions

- [ ] CHK026 - Are the overlaps with MG-4303, MG-3551, MG-179/611 and MG-3817 named with who owns what? [Dependency, research.md R6]
- [ ] CHK027 - Is the proposed follow-up for chart repair's lane list stated with an owner (the lead) and a trigger? [Assumption, research.md R5 row 15]

## Lead addition: shared names cut before redaction (FR-011)

- [ ] CHK028 - Is the order "the person's policy, then the cut" stated for every place a sent name is cut? [Completeness, Spec §FR-011]
- [ ] CHK029 - Is "fragment" defined measurably (prefixes of 3+ characters, case-insensitive)? [Measurability, Spec §SC-005]
- [ ] CHK030 - Is the way back from an answer that names the safe form required? [Coverage, Spec §FR-011]
- [ ] CHK031 - Is the unchanged-bytes case (short names, no listed terms) required? [Consistency, Spec §FR-011, §SC-003]

## Notes

- /speckit-implement reads checklist state but does not modify markers.
