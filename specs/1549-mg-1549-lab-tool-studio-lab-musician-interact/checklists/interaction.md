# Interaction Requirements Quality Checklist: Generator preview audition and transition window (MG-1549)

**Purpose**: Unit tests for the requirements of audition, cancel, responsiveness and the transition window
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Audition timing and song safety

- [x] CHK001 Is the 1 s limit defined with a start point, an end point and the preview length it applies to? [Clarity, Spec §FR-003, Clarifications]
- [x] CHK002 Is "song unchanged" defined in observable terms (notes, revision, undo history)? [Measurability, Spec §FR-002]
- [x] CHK003 Is the behaviour when another source takes the transport specified? [Coverage, Spec §US1 scenario 2, Edge Cases]
- [x] CHK004 Is the no-transport case specified? [Edge Case]

## Cancel semantics

- [x] CHK005 Is it defined which clicks cancel and which restart? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK006 Is it stated that a cancelled result is never shown or played, including a late one? [Completeness, Spec §FR-005, Edge Cases]

## Responsiveness

- [x] CHK007 Is the turnaround limit quantified and the measured period defined (during preparation)? [Measurability, Spec §FR-004]
- [x] CHK008 Is the slow preparation used for the measurement specified as longer than 1 s? [Clarity, Spec §US2 scenario 1]

## Transition window

- [x] CHK009 Is the window defined in bars with its range and default? [Clarity, Spec §FR-006]
- [x] CHK010 Is the thinning comparison for N bars defined? [Clarity, Clarifications]
- [x] CHK011 Is the window's behaviour at the song start defined? [Edge Case]
- [x] CHK012 Is default-identity stated as byte-identical output? [Consistency, Spec §FR-007, FR-008]
- [x] CHK013 Is the refusal for an out-of-range window specified? [Coverage, Spec §US3 scenario 3]

## Test evidence

- [x] CHK014 Does each of AC-1..AC-3 map to a named backlog test with a planted negative? [Traceability, Spec §SC-004]
- [x] CHK015 Is it stated that tests do not claim audibility (logical playback only)? [Assumption]
