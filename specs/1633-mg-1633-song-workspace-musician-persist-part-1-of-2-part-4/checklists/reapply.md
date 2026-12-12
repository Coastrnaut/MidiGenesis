# Re-application requirements

**Purpose**: Check that the offer, its refusals and the explicit choice are fully specified
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [ ] CHK001 Are all conditions for an offer listed? [Completeness, Spec FR-002]
- [ ] CHK002 Is the content of the report defined? [Completeness, Spec FR-004]
- [ ] CHK003 Is the behaviour without an offer defined? [Completeness, Spec FR-007]

## Clarity

- [ ] CHK004 Is "nothing new" of the clash check defined against something? [Clarity, Spec FR-002, US2]
- [ ] CHK005 Is "the same part" measurable? [Clarity, Spec FR-003, SC-002]
- [ ] CHK006 Is it clear which version is "made on" after preparing twice? [Clarity, Edge Cases]

## Consistency

- [ ] CHK007 Do the requirements agree that no path avoids the version and lock checks? [Consistency, Spec FR-001, FR-005]
- [ ] CHK008 Do the story scenarios and the edge cases agree on a changed song after preparing? [Consistency]

## Coverage

- [ ] CHK009 Are a number reused by another track and a locked or removed track covered? [Coverage, Edge Cases]
- [ ] CHK010 Is undo specified? [Coverage, US1 scenario 4]
- [ ] CHK011 Are keyboard and accessible name requirements stated? [Coverage, Spec FR-008]

## Assumptions

- [ ] CHK012 Is the unbuilt alternative (new branch) and the uncovered windows stated? [Assumption]
