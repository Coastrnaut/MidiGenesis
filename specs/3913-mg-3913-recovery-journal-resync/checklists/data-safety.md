# Data Safety Checklist: Recovery journal resync (MG-3913)

**Purpose**: Requirements-quality review of recovery and failed-autosave requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the criterion.

## Completeness

- [x] CHK001 - Are all five damage kinds to be survived listed by name? [Completeness, Spec §US1]
  - Review: Met: US1 scenario 1 names wrong hash, wrong length, torn header, torn body and a body containing "MGJ1"; SC-001 counts 5 of 5.
- [x] CHK002 - Is the outcome for a journal with no verified record stated? [Completeness, Spec §US1 AC-3]
  - Review: Met: US1 scenario 3 (nothing is offered, as today).
- [x] CHK003 - Is the message text and label of a failed autosave given in words? [Completeness, Spec §Clarifications]
  - Review: Not met at first: US2 scenario 1 said the label says "not saved in the recovery journal", which is the message text in Clarifications Q2, not the label. Fixed: US2 scenario 1 now gives the message and the label "Autosave failed" separately.

## Clarity and Consistency

- [x] CHK004 - Is "verified record" defined by length and hash alone, the same in FR-001 and FR-002? [Consistency, Spec §FR-001]
  - Review: Met: FR-001 (length and stated sha256) and FR-002 (never accepted unless both verify) use the same test.
- [x] CHK005 - Is "failure streak" defined (when it starts and ends)? [Clarity, Spec §US2]
  - Review: Not met at first: no section said when a streak starts. Fixed: FR-005 defines start (first failure after the window opens or after a good autosave), end (next good autosave) and that skipped autosaves do neither.
- [x] CHK006 - Is "linear in the file size" stated with the condition under which it holds? [Clarity, Spec §FR-004]
  - Review: Met (re-checked after the analyze fix): FR-004 names the condition (journals the product writes, "MGJ1 " only at record starts) and the bound (each verified record read once; extra work only per candidate "MGJ1 " text, a hash only when its body ends at a line break or the end of the file).

## Edge Cases

- [x] CHK007 - Is the case of a false header inside a damaged body covered without accepting unverified data? [Edge Case, Spec §Edge Cases]
  - Review: Met: Edge Cases, first bullet (a false header is accepted only if it verifies).
- [x] CHK008 - Is a torn record without its line break followed directly by a new record covered? [Edge Case, Spec §Clarifications]
  - Review: Met: Clarifications Q1 and Edge Cases, second bullet.

## Scope

- [x] CHK009 - Is the boundary with MG-2902 (song-folder status) and RP-283 T1/T2 stated? [Assumption, Spec §Assumptions]
  - Review: Met: Assumptions (MG-2902 keeps song folders; RP-283 T1 and T2 are out).
- [x] CHK010 - Is it stated that the write format and bytes do not change? [Completeness, Spec §FR-003]
  - Review: Met: FR-003 and Key Entities (format unchanged).
