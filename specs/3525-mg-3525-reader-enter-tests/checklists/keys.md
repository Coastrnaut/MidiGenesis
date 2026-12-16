# Keyboard and refusal checklist: requirements quality

**Purpose**: Check that each list and each refusal has a visible result
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are all four lists named with the result of Enter? [Completeness, Spec US2]
- [X] CHK002 Is it clear which keys are meant? [Clarity, Spec FR-002, Clarifications]
- [X] CHK003 Is "nothing is imported" measurable? [Measurability, Spec FR-001]
- [X] CHK004 Is the size of a "small file" a number? [Clarity, Spec FR-001]
- [X] CHK005 Is it stated how the check proves itself? [Coverage, Spec FR-003]
- [X] CHK006 Are rows without an action covered? [Edge Case, Spec Edge Cases]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: scenarios 1 to 4, table in the data model
- CHK002: Met: Return and the number pad's Enter
- CHK003: Met: no song from three ways to open the file
- CHK004: Met: 32 KiB
- CHK005: Met: a planted list must fail
- CHK006: Met: group, missing song, no result

## Second review 2026-12-13

All items unticked in thought and read again against the spec, then the code and both tests.

- CHK001 to CHK006: Met as before. The test presses both keys in each of the four lists and in a list that ignores them, and opens each of
  the three files in three ways.
- Not said in the spec: the list of the command palette has an action on Enter too. There the key goes to the search line, which runs the
  command itself, so it does not belong to the four.
