# Drag and overlap requirements checklist

**Purpose**: Review of the requirements for the drag refusal and the engine check
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Review Ownership**: `[x]` means the reviewer judged the requirements-quality criterion to be met. It does not mean the code is done.

## Requirements quality

- [X] CHK001 Are all ways in which the active track can change listed? [Completeness, FR-004]
- [X] CHK002 Is the wording of the message defined, including a removed track? [Clarity, FR-002, Edge Cases]
- [X] CHK003 Is it stated what happens to the song, the undo list and the selection? [Completeness, US1 scenario 1, FR-001]
- [X] CHK004 Is the duration of the message defined? [Clarity, FR-003]
- [X] CHK005 Is a press without movement covered? [Coverage, Edge Cases, Clarifications]
- [X] CHK006 Is the sample of the engine check fixed? [Measurability, Assumptions]
- [X] CHK007 Is the list checked in both directions? [Consistency, FR-005, US2 scenarios 1-2]
- [X] CHK008 Are allowed differences after export defined? [Clarity, US2 scenario 3]
- [X] CHK009 Is the conflict between "no engine overlaps" and frozen output resolved? [Conflict, FR-007, Assumptions]
- [X] CHK010 Is it stated that the list is not yet measured? [Assumption]

## Review 2026-12-12

Each item was read against spec.md, plan.md and the contracts where there are any.

- CHK001: Met: keys, track list, other views, removal.
- CHK002: Met: both tracks by number and name, or "a track that was removed".
- CHK003: Met: all as before the press.
- CHK004: Met: until the release or the next status; no hints while the button is held.
- CHK005: Met: handled like a drag.
- CHK006: Met: defaults, eight bars, C major, 4/4, seeds 1 to 3.
- CHK007: Met.
- CHK008: Met: only reported ones.
- CHK009: Met: listed, not changed.
- CHK010: Met: reported as open.

## Second review 2026-12-13

Every item was unticked and read again against spec.md, the gesture code, the roll, the editor, the Studio window and the tests.

- CHK001, CHK002, CHK004, CHK006 to CHK010: met as written. The engine list is still not measured; T008 says so.
- CHK003, CHK005: the words are there, but the program did not keep them for a lasso: its press clears the selection, and giving it up did not bring the
  selection back. Corrected in amendment 001; the requirement itself is right and stays ticked.
- Clicking another part of the program takes the focus from the roll first. The drag is then given up by that older rule, without this message; with the
  button held that needs a second pointer. Written down in amendment 001 as a limit of FR-004.
