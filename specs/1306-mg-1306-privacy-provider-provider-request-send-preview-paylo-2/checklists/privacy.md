# Privacy Checklist: MG-1306

**Purpose**: Unit tests for the requirements on withholding private harmony, not guessing it, the local-only marker and
byte identity
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is "harmony track" defined by a closed list of roles? [Completeness, Spec §Key Entities] (met: Key Entities: pad, piano, chords, strings (the existing harmony-role rule))
- [x] CHK002 - Is the rule for which bars are withheld stated, including what "covering a bar" means? [Completeness, Spec §FR-001, Gap] (met: FR-001 rewritten at checklist review: covers = a note sounding in the bar; private covers and no shared covers)
- [x] CHK003 - Is every kind of harmony claim that must not be sent named (symbols, numerals, pitch classes, progressions, key-derived chords)? [Completeness, Spec §FR-001, §Clarifications] (met: FR-001 (symbols, numerals, pitch classes, other claims) and Clarifications Q3 (no progression or key-derived chord))

## Requirement Clarity

- [x] CHK004 - Is the statement text fixed word for word, with the bar range format? [Clarity, Spec §FR-002] (met: FR-002 gives the sentence; Clarifications Q2 gives the 1-based <a>-<b> range)
- [x] CHK005 - Is the marker text fixed, for whole tracks and for private regions? [Clarity, Spec §US2, Plan §Design 4] (met: US2 example and plan Design 4 / data-model (track and region texts))
- [x] CHK006 - Is it clear that tempo, metre and key stay shared? [Clarity, Spec §FR-002, §Clarifications Q3] (met: FR-002 and Clarifications Q3)

## Requirement Consistency

- [x] CHK007 - Does withholding the song chord list agree with the rule that a shared harmony track keeps chords shared? [Consistency, Spec §FR-001, §FR-004] (met: FR-001 and FR-004 (only bars with no shared harmony are withheld))
- [x] CHK008 - Do the preview row and the request come from the same content (no second decision)? [Consistency, Spec §FR-003] (met: FR-003 (row derived from the request content))
- [x] CHK009 - Does "byte-identical without private harmony" agree with adding the statement only when needed? [Consistency, Spec §FR-007, Plan §Design 2] (met: FR-007 and plan Design 2 (withheld.harmony only when a bar is withheld))

## Acceptance Criteria Quality

- [x] CHK010 - Are SC-001..SC-005 countable on built songs? [Measurability, Spec §SC-001..005] (met: SC-001..SC-005 on built songs)
- [x] CHK011 - Are both planted faults (invented claims beside a true count; marker copied to the wire) tied to scenarios? [Measurability, Spec §US1 scenario 4, §US2 scenario 3] (met: US1 scenario 4 and US2 scenario 3)

## Scenario and Edge Coverage

- [x] CHK012 - Are all-private selection, private regions, a name also in the title, and estimated chords covered? [Coverage, Spec §Edge Cases] (met: Edge Cases (all private, regions, name in the title, estimated chords))
- [x] CHK013 - Is a private harmony track that is not selected covered? [Coverage, Gap] (met: Edge case added at checklist review: unselected private harmony track counts)
- [x] CHK014 - Are bars with no harmony track at all covered? [Coverage, Gap] (met: Edge case added at checklist review: no harmony track, chords as today)

## Scope, Dependencies and Assumptions

- [x] CHK015 - Is the set of request paths covered stated, and the summary path excluded? [Scope, Spec §FR-009] (met: FR-009 and Clarifications Q1)
- [x] CHK016 - Is the reading of the song chord list as harmony content stated as an assumption with its reason? [Assumption, Spec §Assumptions, Research] (met: Assumptions second bullet and research decision 1)
- [x] CHK017 - Is "how the musician marks a track private" stated as out of scope? [Scope, Spec §Assumptions] (met: Assumptions first bullet)
