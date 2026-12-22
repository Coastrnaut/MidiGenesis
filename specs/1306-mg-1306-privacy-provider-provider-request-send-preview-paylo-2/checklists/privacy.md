# Privacy Checklist: MG-1306

**Purpose**: Unit tests for the requirements on withholding private harmony, not guessing it, the local-only marker and
byte identity
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is "harmony track" defined by a closed list of roles? [Completeness, Spec §Key Entities]
- [ ] CHK002 - Is the rule for which bars are withheld stated, including what "covering a bar" means? [Completeness, Spec §FR-001, Gap]
- [ ] CHK003 - Is every kind of harmony claim that must not be sent named (symbols, numerals, pitch classes, progressions, key-derived chords)? [Completeness, Spec §FR-001, §Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is the statement text fixed word for word, with the bar range format? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is the marker text fixed, for whole tracks and for private regions? [Clarity, Spec §US2, Plan §Design 4]
- [ ] CHK006 - Is it clear that tempo, metre and key stay shared? [Clarity, Spec §FR-002, §Clarifications Q3]

## Requirement Consistency

- [ ] CHK007 - Does withholding the song chord list agree with the rule that a shared harmony track keeps chords shared? [Consistency, Spec §FR-001, §FR-004]
- [ ] CHK008 - Do the preview row and the request come from the same content (no second decision)? [Consistency, Spec §FR-003]
- [ ] CHK009 - Does "byte-identical without private harmony" agree with adding the statement only when needed? [Consistency, Spec §FR-007, Plan §Design 2]

## Acceptance Criteria Quality

- [ ] CHK010 - Are SC-001..SC-005 countable on built songs? [Measurability, Spec §SC-001..005]
- [ ] CHK011 - Are both planted faults (invented claims beside a true count; marker copied to the wire) tied to scenarios? [Measurability, Spec §US1 scenario 4, §US2 scenario 3]

## Scenario and Edge Coverage

- [ ] CHK012 - Are all-private selection, private regions, a name also in the title, and estimated chords covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is a private harmony track that is not selected covered? [Coverage, Gap]
- [ ] CHK014 - Are bars with no harmony track at all covered? [Coverage, Gap]

## Scope, Dependencies and Assumptions

- [ ] CHK015 - Is the set of request paths covered stated, and the summary path excluded? [Scope, Spec §FR-009]
- [ ] CHK016 - Is the reading of the song chord list as harmony content stated as an assumption with its reason? [Assumption, Spec §Assumptions, Research]
- [ ] CHK017 - Is "how the musician marks a track private" stated as out of scope? [Scope, Spec §Assumptions]
