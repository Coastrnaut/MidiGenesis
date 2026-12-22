# Correctness Checklist: MG-2641 part 1

**Purpose**: Requirements-quality review of the delivered-file re-check, the no-credit rule, the planted rule, the AC-5 proof and the split
**Created**: 2026-12-21

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "the delivered file" defined as a specific export the person receives? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Are the fields the delivered-file check covers named, and those a plain file cannot carry stated as not stated? [Completeness, Spec §Edge Cases]
- [ ] CHK003 - Is the behaviour for a file that cannot be read back specified? [Edge Case, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK004 - Is "model assertion" defined with concrete examples (declared key, a claim)? [Clarity, Spec §Key Entities]
- [ ] CHK005 - Is "no credit" stated as the verdict not depending on the assertion? [Clarity, Spec §FR-002]

## Requirement Consistency

- [ ] CHK006 - Is the AC-5 proof wording consistent between FR-005, the Clarifications and SC-003? [Consistency]
- [ ] CHK007 - Is "no product change" consistent with FR-001..FR-004 being provable by a test alone? [Consistency, Spec §FR-006]

## Acceptance Criteria Quality

- [ ] CHK008 - Are SC-001 and SC-002 countable outcomes? [Measurability]
- [ ] CHK009 - Is the planted rule defined so that it fails a named test? [Measurability, Spec §FR-004]

## Scope

- [ ] CHK010 - Are AC-2, AC-3 and AC-4 named as out of scope with a one-line description each? [Scope, Spec §Assumptions]
- [ ] CHK011 - Are mock-only and no-network rules stated? [Security, Spec §FR-006]
