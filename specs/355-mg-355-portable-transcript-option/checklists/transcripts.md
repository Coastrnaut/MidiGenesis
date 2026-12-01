# Portable Transcript Requirements Checklist: MG-355 Portable transcript option

**Purpose**: Reviewer-owned requirements-quality review (depth: standard; audience: lead reviewer at merge)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the
implementation is complete. `/speckit-implement` reads checklist state but never changes markers.

## Requirement Completeness

- [ ] CHK001 - Are both policies enumerated with exactly what each keeps or removes? [Completeness, Spec §FR-001, FR-002, data-model]
- [ ] CHK002 - Is the absence of any readable/plaintext policy stated as a requirement, not only a non-goal? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are the criteria a future portable encryption design must meet listed? [Completeness, Spec §FR-007, Clarifications]

## Requirement Clarity

- [ ] CHK004 - Is "cross-machine" defined with an observable stand-in and its limitation? [Clarity, Spec §Assumptions, Clarifications]
- [ ] CHK005 - Is "song opens" defined (every version, heads, candidates readable without a cipher)? [Clarity, Spec §FR-004, SC-002]

## Requirement Consistency

- [ ] CHK006 - Is the default policy consistent with MG-353's export and MG-492's exclusions? [Consistency, Spec §Design basis]
- [ ] CHK007 - Is the studio's behaviour (default only) consistent with the API offering `protected`? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001 and SC-003 measurable by byte searches and row comparisons? [Measurability, Spec §SC]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Is the refusal outcome for opening a kept transcript elsewhere specified without effect on the song? [Exception Flow, Spec §FR-005]
- [ ] CHK010 - Are transcripts-off songs and test-only schemes addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK011 - Is it explicit that no key, passphrase or plaintext is ever written to an archive or log? [Privacy, Spec §FR-003]
- [ ] CHK012 - Is the owner-approval dependency for portable encryption stated? [Governance, Spec §Clarifications]

## Dependencies and Assumptions

- [ ] CHK013 - Are dependencies on MG-491, MG-492, MG-353 and MG-354 named? [Dependency, Spec §Design basis]

## Notes

- Generated autonomously; every item left unchecked for the lead's review.
