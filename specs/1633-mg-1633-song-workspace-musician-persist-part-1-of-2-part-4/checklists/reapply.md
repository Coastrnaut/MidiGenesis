# Re-application requirements

**Purpose**: Check that the offer, its refusals and the explicit choice are fully specified
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Completeness

- [X] CHK001 Are all conditions for an offer listed? [Completeness, Spec FR-002]
- [X] CHK002 Is the content of the report defined? [Completeness, Spec FR-004]
- [X] CHK003 Is the behaviour without an offer defined? [Completeness, Spec FR-007]

## Clarity

- [X] CHK004 Is "nothing new" of the clash check defined against something? [Clarity, Spec FR-002, US2]
- [X] CHK005 Is "the same part" measurable? [Clarity, Spec FR-003, SC-002]
- [X] CHK006 Is it clear which version is "made on" after preparing twice? [Clarity, Edge Cases]

## Consistency

- [X] CHK007 Do the requirements agree that no path avoids the version and lock checks? [Consistency, Spec FR-001, FR-005]
- [X] CHK008 Do the story scenarios and the edge cases agree on a changed song after preparing? [Consistency]

## Coverage

- [X] CHK009 Are a number reused by another track and a locked or removed track covered? [Coverage, Edge Cases]
- [X] CHK010 Is undo specified? [Coverage, US1 scenario 4]
- [X] CHK011 Are keyboard and accessible name requirements stated? [Coverage, Spec FR-008]

## Assumptions

- [X] CHK012 Is the unbuilt alternative (new branch) and the uncovered windows stated? [Assumption]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts.

- CHK001: Met: read context, tracks, locks, roles, clashes, writable project.
- CHK002: Met: tracks, bars, counts, both versions, no change until accepted.
- CHK003: Met: the existing new proposal action stays.
- CHK004: Met after a spec fix: against the current song and the part as first proposed.
- CHK005: Met: start, length, pitch and velocity unchanged.
- CHK006: Met: the first one.
- CHK007: Met.
- CHK008: Met: same refusal, offer checked again.
- CHK009: Met.
- CHK010: Met.
- CHK011: Met.
- CHK012: Met: Assumptions list both with reasons.
