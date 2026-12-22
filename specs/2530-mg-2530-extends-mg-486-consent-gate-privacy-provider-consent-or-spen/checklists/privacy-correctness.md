# Privacy and Correctness Checklist: MG-2530 part 1

**Purpose**: Requirements quality of the rights statement in consent grants (privacy, fail-closed rules, verification)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the stored form of the rights statement (field name and value) specified? [Completeness, Spec §FR-001, contracts/consent-rights.md]
- [ ] CHK002 - Is it specified what a request names to mark imported material (origin values) and the confirmation? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are both grant scopes (persistent and session) covered by the recording requirement? [Coverage, Spec §FR-004]

## Requirement Clarity

- [ ] CHK004 - Is "byte-identical" tied to a concrete comparison (a plain grant's file against the predecessor's)? [Clarity, Spec §FR-002, §SC-002]
- [ ] CHK005 - Is the refusal defined by kind, code and message, with "nothing was sent"? [Clarity, Spec §FR-005, Clarifications]

## Requirement Consistency

- [ ] CHK006 - Is the statement id consistent with MG-3449's statement (one text for one question)? [Consistency, Spec §Assumptions, research R2]
- [ ] CHK007 - Do the clarifications (a plain re-grant replaces a confirmed grant whole) agree with the edge cases? [Consistency, Spec §Edge Cases]

## Edge Case Coverage

- [ ] CHK008 - Are unknown or older statements, revocation and a damaged store defined as fail closed? [Edge Case, Spec §Edge Cases]

## Non-Functional (Privacy)

- [ ] CHK009 - Does the spec exclude notes, prompt text, file paths and credentials from the record? [Privacy, Spec §FR-007]
- [ ] CHK010 - Is zero outbound connection stated for every test, with a request count as the measure? [Privacy, Spec §FR-008, §SC-003]

## Acceptance Criteria Quality

- [ ] CHK011 - Is a planted fault (the MG-486 rule) required to fail the check? [Measurability, Spec §SC-004]

## Scope

- [ ] CHK012 - Are AC-2, AC-3, AC-4 and the consent dialog control named as out of scope with the safe interim behaviour stated? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
