# Privacy and Correctness Checklist: MG-2535 part 1 archive-open report

**Purpose**: Requirements-quality review of report separation, report privacy, the CLI output contract, the planted fault
and the AC proof table
**Created**: 2026-12-21

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are both statements (lost music, unavailable transcripts) required to be present even when their counts are zero? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every transcript-unavailable reason named, with exactly one reason per exchange? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the no-candidate-or-approval statement defined for the same report, with its membership rule? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is the AC-2 split recorded with the reason it is out of part 1? [Completeness, Plan §Split]

## Requirement Clarity

- [ ] CHK005 - Is "lost music" defined by an observable condition (linked result not stored) rather than by a judgement? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is the classification of exchanges without a transcript in an archive that excluded transcripts stated unambiguously? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Are the exact CLI line texts and their order specified? [Clarity, Spec §FR-005, Data model]
- [ ] CHK008 - Is "approval" defined (linked accepted version) so the no-approval list is decidable? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK009 - Do the JSON fields of the contract carry the same three statements as the text lines? [Consistency, Contract]
- [ ] CHK010 - Is the restore command name consistent across spec, plan and contract (`midigenesis_ws restore`)? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 - Is the planted fault (one combined statement) defined so that it measurably fails the AC-1 test? [Measurability, Spec §SC-003]
- [ ] CHK012 - Does every acceptance item AC-1, AC-3..AC-6 map to a named test in the proof table? [Traceability, Plan §Proof table]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are the empty song, backup-folder and stored-but-unaccepted cases addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is the behaviour defined when the report cannot be built after a successful restore? [Exception Flow, Contract]

## Non-Functional: Privacy

- [ ] CHK015 - Does the spec forbid prompt or answer text, keys, credentials and absolute paths in both the text and JSON forms? [Security, Spec §FR-006]
- [ ] CHK016 - Is the proof of privacy defined with planted values (text, key, path)? [Measurability, Spec §SC-004]
- [ ] CHK017 - Is it stated that the report only reads the store and changes no schema, format or golden? [Constraint, Spec §FR-008]
