# Completeness Checklist: The not-tried line names every grammar item (MG-5364)

**Purpose**: Are the requirements for the line complete, clear and checkable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

The boxes belong to a reader who didn't write the spec. `[x]` means the requirement is written well, not that the code is done.

## Completeness

- [x] CHK001 Is it defined which rules of the page give a setting? [Completeness, Spec Clarifications, FR-002]
- [x] CHK002 Are the words that are left out on purpose (COMPOSITION, IN, PHRASE, PATCH, the insides of THEME and HARMONY) named with a reason? [Completeness, Spec Clarifications]
- [x] CHK003 Is the full text of the line given? [Completeness, contracts/output.md]

## Clarity and consistency

- [x] CHK004 Do the counts 6, 32 and 38 agree in the spec, the contract and the page's rules? [Consistency, SC-001]
- [x] CHK005 Is the text of the line the same as the owner's list W6? [Consistency, contracts/output.md]
- [x] CHK006 Is it clear when a PARAM counts as tried and when it is named? [Clarity, FR-003]

## Coverage

- [x] CHK007 Are a plan that doesn't compile, the limit of 40 numbers and a PARAM on two tracks covered? [Coverage, Spec Edge Cases]
- [x] CHK008 Is it stated what must not change? [Coverage, FR-005]
- [x] CHK009 Can each requirement be checked without judging? [Measurability, SC-001 to SC-004]
- [x] CHK010 Is the wait for the owner's answer written down? [Dependency, Spec Clarifications]
