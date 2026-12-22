# Data Safety Checklist: Recovery journal resync (MG-3913)

**Purpose**: Requirements-quality review of recovery and failed-autosave requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion.

## Completeness

- [x] CHK001 - Are all five damage kinds to be survived listed by name? [Completeness, Spec §US1]
- [x] CHK002 - Is the outcome for a journal with no verified record stated? [Completeness, Spec §US1 AC-3]
- [x] CHK003 - Is the message text and label of a failed autosave given in words? [Completeness, Spec §Clarifications]

## Clarity and Consistency

- [x] CHK004 - Is "verified record" defined by length and hash alone, the same in FR-001 and FR-002? [Consistency, Spec §FR-001]
- [x] CHK005 - Is "failure streak" defined (when it starts and ends)? [Clarity, Spec §US2]
- [x] CHK006 - Is "linear in the file size" stated with the condition under which it holds? [Clarity, Spec §FR-004]

## Edge Cases

- [x] CHK007 - Is the case of a false header inside a damaged body covered without accepting unverified data? [Edge Case, Spec §Edge Cases]
- [x] CHK008 - Is a torn record without its line break followed directly by a new record covered? [Edge Case, Spec §Clarifications]

## Scope

- [x] CHK009 - Is the boundary with MG-2902 (song-folder status) and RP-283 T1/T2 stated? [Assumption, Spec §Assumptions]
- [x] CHK010 - Is it stated that the write format and bytes do not change? [Completeness, Spec §FR-003]
