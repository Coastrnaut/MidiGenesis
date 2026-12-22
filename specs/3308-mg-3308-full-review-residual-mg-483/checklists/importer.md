# Importer and No-Substitution Requirements Quality Checklist: MG-3308

**Purpose**: Validate that the importer, no-substitution and archive requirements are complete, clear and measurable
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are all three readers named, with the place each reads the reference from? [Completeness, Spec §Clarifications]
- [ ] CHK002 Are all seven inputs of the matrix defined well enough to build each without guessing? [Completeness, Spec §US1]
- [ ] CHK003 Is the expected outcome given for every one of the 21 cells? [Completeness, Research R2]
- [ ] CHK004 Is the behaviour for a list with one bad member specified? [Completeness, Spec §Edge Cases]

## Requirement Clarity

- [ ] CHK005 Is "unknown id" distinguished from "tampered id"? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "substitution" defined as resolving to a profile whose id differs from the reference's? [Clarity, Spec §FR-004]
- [ ] CHK007 Is "byte-identical" stated for both the id and the archived choice text? [Clarity, Spec §FR-002, §FR-005]

## Requirement Consistency

- [ ] CHK008 Do the wrapper codes of the choice reader agree between the assumptions and the matrix? [Consistency, Spec §Assumptions]
- [ ] CHK009 Are unknown extra keys treated the same way by every reader? [Consistency, Spec §US1]

## Acceptance Criteria Quality

- [ ] CHK010 Are SC-001..SC-004 countable (21 cells, 0 substitutions, 1 planted caught, 0 secret values)? [Measurability, Spec §SC]
- [ ] CHK011 Is the planted substituting resolver described so its catch is unambiguous? [Measurability, Research R3]

## Scenario and Edge Case Coverage

- [ ] CHK012 Is the offline built-in profile's resolution covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is the archive story's "other computer" (empty registry) stated? [Coverage, Spec §US3]
- [ ] CHK014 Is a missing or non-object provider field in a draft covered? [Edge Case, Spec §Edge Cases]

## Non-Functional (Security and Privacy)

- [ ] CHK015 Is it required that no refusal repeats a secret-like value? [Security, Spec §FR-003]
- [ ] CHK016 Are made-up providers, no keys and no network required? [Privacy, Spec §FR-006]
- [ ] CHK017 Is "no credentials in the workspace or archive" stated for the archived choice? [Security, Plan §Constitution Check]

## Dependencies and Assumptions

- [ ] CHK018 Is the dependency on MG-483's codes and on the existing archive export/import stated? [Assumption, Spec §Assumptions]
- [ ] CHK019 Is it stated what happens if a reader disagrees with the matrix (a finding, product change only where MG-483 is unambiguous)? [Assumption, Research R2]
