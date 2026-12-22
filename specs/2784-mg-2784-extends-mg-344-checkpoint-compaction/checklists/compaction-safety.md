# Compaction-Safety Requirements Checklist: Close compaction and read-only fallback (MG-2784)

**Purpose**: Unit tests for the requirements of MG-2784 (history kept, explicit and announced, deferral, fallback
limits, paths, byte-identity, planted controls)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are the records that must survive a compaction listed (versions, checkpoints, events, all other rows) with a measurable before/after comparison? [Completeness, Spec §FR-003]
- [x] CHK002 - Is the rule that compaction runs only on an explicit request, with a returned report, stated? [Completeness, Spec §FR-004]
- [x] CHK003 - Are all three outcomes (done, deferred, not applicable) defined with the condition that leads to each? [Completeness, Spec §Key Entities, §Edge Cases]
- [x] CHK004 - Is the state of the song file after compaction and after the next writable open specified? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "only connection" defined by an observable rule rather than a guess? [Clarity, Spec §Clarifications]
- [x] CHK006 - Are the exact conditions for using the read-only fallback (read-only open, failure, helper files missing) stated? [Clarity, Spec §FR-006]
- [x] CHK007 - Is "plain sentence, no path" stated for both the report and the fallback notice? [Clarity, Spec §US1/AC3, §US2/AC2]

## Requirement Consistency

- [x] CHK008 - Do FR-007 (default paths byte-identical) and the compaction's journal switch agree (only compacted songs change state on disk)? [Consistency, Spec §FR-007, §Clarifications]
- [x] CHK009 - Is the "writable open never falls back" rule consistent between FR-006 and US2 scenario 3? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Are the success criteria countable (0 helper files, 1 of 1 deferred, 2 of 2 read-only opens, 0 paths)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 - Is each test mapped to its story (ac01 → US1, ac02 → US2) and is a planted control stated? [Traceability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are compaction on a read-only store, inside a transaction and on a rollback-journal song covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is a second connection during compaction covered, including that it still reads the head? [Coverage, Spec §US1/AC2]
- [x] CHK014 - Is the fallback required to write nothing and refuse writes, with a byte comparison? [Coverage, Spec §US2/AC2]

## Dependencies and Assumptions

- [x] CHK015 - Is the simulation of the platform-specific failure stated as an assumption with its limits? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the studio's display of the report named as out of scope? [Assumption, Spec §Clarifications]
- [x] CHK017 - Are offline, temporary folders and MG-344 as only predecessor stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
