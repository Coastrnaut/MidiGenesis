# Determinism Requirements Checklist: Cross-platform MIDI hashes (MG-1733)

**Purpose**: Requirements-quality review of pins, receipts, CI coverage and negative cases before analyze
**Created**: 2026-12-20

**Ownership**: `[x]` means the reviewer found the requirements-quality criterion met; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is the exact set of fixture cells (songs, seeds, arms) whose MIDI hash is pinned stated? [Completeness, Spec §Key Entities]
- [x] CHK002 Is the source build of the pins (platform, compiler, configuration, revision) stated? [Completeness, Spec §FR-002]
- [x] CHK003 Is it stated which MIDI bytes are hashed (the canonical SMF writer output of the compiled composition)? [Clarity, Spec §FR-001, §Assumptions]

## Requirement Clarity

- [x] CHK004 Is "same" defined with no tolerance (byte-identical hash) rather than approximate? [Clarity, Spec §FR-002]
- [x] CHK005 Is the pass line's pin total stated (60) so a missing kind cannot pass? [Measurability, Spec §FR-003, §SC-001]

## Requirement Consistency

- [x] CHK006 Do the requirements keep the existing 40 note pins and 2 MGL SMF pins unchanged? [Consistency, Spec §FR-003, §Edge Cases]
- [x] CHK007 Is the rule for a Linux/macOS mismatch (fix the cause, never the Windows pin) consistent with MG-985's rule? [Consistency, Spec §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK008 Is a negative case defined where the planted note change must change the MIDI hash? [Coverage, Spec §FR-004]
- [x] CHK009 Are a missing pin, an extra pin and an uncompilable song each defined as failures? [Edge Case, Spec §Edge Cases]
- [x] CHK010 Is the receipt comparator's behaviour for an `smf` difference and for an unknown kind defined? [Coverage, Spec §FR-005, §Edge Cases]

## CI Coverage and Dependencies

- [x] CHK011 Is it stated which CI jobs run the acceptance test on each of the three platforms? [Coverage, Spec §FR-006, §SC-004]
- [x] CHK012 Is the assumption that Linux/macOS proof comes from CI on the merged commit documented? [Assumption, Spec §Assumptions]
- [x] CHK013 Is it stated that the second test name writes no receipt, so two tests never write one file? [Conflict avoidance, Spec §Clarifications, §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
