# Natural-language brief Checklist: MG-447 Natural-language brief

**Purpose**: Reviewer-owned requirements-quality review (save-before-dispatch, no request on typing, durability, privacy, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work is
implemented. Generated unchecked (autonomous run, standard depth, audience: lead reviewer).

## Requirement Completeness

- [x] CHK001 - Are all brief fields (prompt, genre, mood, tempo, meter, duration, instruments, constraints) enumerated with their optionality? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the stored location of the brief (branch draft bundle key) specified? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are the contents of the dispatch ticket (text, hash, branch, checkpoint) specified? [Completeness, Spec §Clarifications]
- [x] CHK004 - Are requirements defined for the brief's behaviour without a workspace (legacy mode)? [Coverage, Spec §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "saved before any dispatch" defined as an observable ordering (store, re-read, then dispatch)? [Clarity, Spec §FR-005]
- [x] CHK006 - Is "no request on typing" stated for every edit kind (typing, paste, field change)? [Clarity, Spec §FR-003]
- [x] CHK007 - Are numeric ranges (tempo, meter, duration) and list/text size limits quantified? [Clarity, Spec §US3]
- [x] CHK008 - Is the distinction between a parse error (malformed record) and a validation issue (out-of-range draft value) explicit? [Clarity, Gap]

## Requirement Consistency

- [x] CHK009 - Is the 10-second checkpoint default consistent with MG-343 and autocreator.md section 5? [Consistency, Spec §FR-004]
- [x] CHK010 - Is the prompt size limit consistent with the durable session brief limit (16 KiB, MG-359)? [Consistency, Spec §Edge Cases]
- [x] CHK011 - Is the artist-reference rule consistent with the existing lead composer and genre specialist refusals? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 measurable with explicit counts (1,000 edits, 0 dispatches, 100% stored-before-receipt)? [Measurability, Spec §SC]
- [x] CHK013 - Does each failure scenario (read-only, store error, no workspace, invalid brief) map to an acceptance criterion? [Coverage, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are recovery requirements defined for a stored draft that is malformed or of an unknown version? [Recovery, Spec §Edge Cases]
- [x] CHK015 - Are duplicate-start (repeated press) requirements specified? [Edge Case, Spec §Clarifications]
- [x] CHK016 - Are requirements defined for branch switches while a brief is unsaved? [Coverage, Spec §Clarifications]
- [x] CHK017 - Is the empty-brief case (no prompt, no fields) specified for both saving and starting? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK018 - Are no-network requirements stated so they can be checked with an outbound-request oracle? [Measurability, Spec §SC-001]
- [x] CHK019 - Are credential-exclusion requirements for the brief text specified? [Security, Spec §FR-008]
- [x] CHK020 - Are keyboard and accessible-name requirements defined for every brief control and the start action? [Accessibility, Spec §FR-009]
- [x] CHK021 - Is it stated that the brief is user-authored data distinct from provider transcripts? [Privacy, Spec §Non-goals]

## Dependencies, Regression and Evidence

- [x] CHK022 - Are the unchanged existing behaviours (Simple page, wizard, lead composer, session brief) listed as regression scope? [Dependency, Spec §Dependency]
- [x] CHK023 - Is the panel's shell integration identified as a seam owned by MG-402..406? [Assumption, Spec §Assumptions]
- [x] CHK024 - Are evidence expectations (red phase, release and core-only runs, no mock-as-real claims) traceable to the constitution? [Traceability, Plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; offline only; panels undocked pending the MG-466 journey gate placement
