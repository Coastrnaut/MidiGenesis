# Requirements review checklist: CLI contract, refusals, privacy and testability (MG-1511)

**Purpose**: Unit tests for the requirements of this feature (spec, plan, contract) before tasks
**Created**: 2026-12-18

`[x]` means the reviewer found the requirement-quality criterion met; it does not mean the code is done.

## Requirement quality

- [ ] CHK001 - Are all four classes and every reason code enumerated with one precedence order so each song lands in exactly one class? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is "completed" defined so a replied-but-undelivered song is classed without ambiguity? [Clarity, Spec §Clarifications]
- [ ] CHK003 - Is "committed" defined in observable terms (final name appears only when complete)? [Clarity, Spec §FR-005]
- [ ] CHK004 - Are refusal codes specified for every failure path (usage, exists, copy mismatch, I/O)? [Completeness, Contract]
- [ ] CHK005 - Is the order of the report rows specified for both --song and --songs inputs? [Clarity, Gap]
- [ ] CHK006 - Is the behaviour defined when two given song folders have the same folder name (the copied file name would clash)? [Edge Case, Gap]
- [ ] CHK007 - Is it specified which sub-folders of --songs count as songs, and how a --song folder without a record is classed? [Consistency, Spec §FR-001, Edge Cases]
- [ ] CHK008 - Is what is hashed (the copied MIDI bytes, sha256) stated unambiguously? [Clarity, Spec §FR-004]
- [ ] CHK009 - Are offline and read-only requirements on the song folders stated? [Non-Functional, Spec §FR-007]
- [ ] CHK010 - Are the success criteria measurable against the planted batch? [Measurability, Spec §SC-001..003]

## Notes

- `/speckit-implement` reads this state; it does not change the markers.
