# Import Correctness Checklist: ABC text after the end of a tune

**Purpose**: Validate that the requirements for where an imported ABC tune ends are complete, clear and testable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the point where a tune ends defined for every state of the reader (header, tune, after the tune)? [Completeness, Spec §FR-001, Data Model] Note: Data Model table (three states and transitions); FR-001. -> right on second look, reader GG A14 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: stands; T009's test a282759ae2
- [x] CHK002 Is what happens to each kind of line after the end (text, field-like text, `X:`, comment, formatting line) specified? [Completeness, Spec §FR-002, §FR-003, Edge Cases] Note: FR-002 (text), Edge Cases (field-like text, comments, `%%`), FR-003 (`X:`).
- [x] CHK003 Is the case of a tune that ends before any music specified? [Completeness, Spec §FR-001, Clarifications] Note: Clarifications Q1 and FR-001 last sentence. -> right on second look, reader GG A14 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: stands; T009's test a282759ae2
- [x] CHK004 Is the user reference that must state the rule named? [Completeness, Spec §FR-006] Note: FR-006 names docs/mgl/README.md.

## Requirement Clarity

- [x] CHK005 Is "empty line" defined precisely enough to cover lines with only spaces, tabs or a carriage return (files with Windows line ends)? [Clarity, Spec §FR-001, Clarifications] Note: fixed in this review: FR-001 and the contract now name the carriage return of a Windows line end. -> right on second look, reader GG A14 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: stands; T009's test a282759ae2
- [X] CHK006 (reader acac, 2026-12-23: wrong, FR-002 lacked the code prefix and ", first in line <L>"; FR-002 repaired, awaits a new reading) Is the exact report wording, including the line it names, given? [Clarity, Spec §FR-002, Contract] Note: FR-002 and the contract give "<n> line(s) of text after the tune left out, first in line <L>". (gate 4c review 2026-12-25: met on second look: FR-002 gives the exact line with the mgl.import.left_out: prefix and ', first in line <L>')
- [x] CHK007 Is the planted fault `text-as-notes` described so that a reader knows what the check is given and what must fail? [Clarity, Spec §FR-007, §SC-004] Note: fixed in this review: FR-007 says the check is given the old rule's result (ten extra notes) and must fail.

## Requirement Consistency

- [X] CHK008 (reader acac, 2026-12-23: wrong, the spec and contract wording differed; FR-002 repaired, awaits a new reading) Do the spec's report wording and the contract's wording match? [Consistency, Spec §FR-002, Contract] Note: FR-002 and contract wording now the same. (gate 4c review 2026-12-25: met on second look: FR-002 (spec.md:91-92) and the contract (line 9) give the same wording)
- [x] CHK009 Is the second-tune refusal the same before and after the change (same message, line named, nothing written)? [Consistency, Spec §FR-003, US2] Note: FR-003 and US2/1 keep the message, the line and "nothing written".

## Acceptance Criteria Quality

- [x] CHK010 Can SC-001 to SC-004 each be measured by a count from one run? [Measurability, Spec §SC-001..SC-004] Note: SC-001 note and report counts, SC-002 plan text equality, SC-003 2 of 2, SC-004 1 of 1.
- [x] CHK011 Does SC-002 name which existing inputs must keep their plan text? [Measurability, Spec §SC-002, Plan §Goldens] Note: SC-002 says the existing import test inputs; Plan §Goldens names note_import_check and cli.mgl_import.

## Scenario and Edge Case Coverage

- [x] CHK012 Are the primary (tune plus text), alternate (no text) and exception (second tune) flows each given as Given/When/Then? [Coverage, Spec §US1, §US2] Note: US1/1 (text), US1/2 (none), US2/1-2 (second tune).
- [x] CHK013 Is a comment-only line inside the tune covered so that it does not end the tune? [Edge Case, Spec §FR-004, US1/3] Note: FR-004 and US1/3.
- [x] CHK014 Are several text lines and several empty lines after the tune covered (count and first line)? [Edge Case, Spec Edge Cases] Note: Edge Cases item 3.

## Dependencies, Assumptions and the User's Way

- [x] CHK015 Is the test through the real `midigenesis mgl import` command required, not only a core check? [Coverage, Spec §FR-007, Assumptions] Note: FR-007 and Assumptions last item.
- [x] CHK016 Is it stated that the gated MG-1600 contract is not edited and where the new rule is written instead? [Assumption, Spec Assumptions, Contract] Note: Assumptions item 4; contract header.
- [x] CHK017 Is the offline, no-spend rule stated? [Constraint, Spec §FR-007] Note: FR-007 first clause.

## Notes

- Reviewed one by one on 2026-12-22: 15 met as written, 2 (CHK005, CHK007) met after a spec fix in the same commit.
