# Consent Wording Checklist: The consent question names the song by its title

**Purpose**: Judge whether the requirements on the shown name are complete, clear and consistent
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md)

**Note**: This checklist belongs to the outside reviewer. `[x]` means that the reviewer finds the requirement well written; it doesn't mean that the work is done.

## Requirement Completeness

- [ ] CHK001 Is it defined which name is shown for a song with a title and for one without? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK002 Is it stated that all other words of the question stay? [Completeness, Spec §FR-001]

## Requirement Clarity

- [ ] CHK003 Is "without a title" defined for a title of spaces only? [Clarity, Spec §Edge Cases]
- [ ] CHK004 Is the length limit a number, with the shown result after the cut? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK005 Do the requirements keep the consent per song, also for new and equal titles? [Consistency, Spec §FR-003, §US1-3, §US1-4]
- [ ] CHK006 Do the contract and the table of shown names agree with the requirements? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [ ] CHK007 Are titles with line breaks, markup and quotation marks covered? [Coverage, Spec §Edge Cases]
- [ ] CHK008 Is it stated that consents given earlier stay valid? [Coverage, Spec §SC-002]

## Acceptance Criteria Quality

- [ ] CHK009 Can SC-003 (no title hides the cost lines) be judged from a concrete case? [Measurability, Spec §SC-003]
- [ ] CHK010 Does each planted fault break a named requirement and name its test? [Traceability, Plan §Planted faults]

## Dependencies & Assumptions

- [ ] CHK011 Is the dependency on MG-4776 named, with the order of joining? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads the state of this list and doesn't change it.
