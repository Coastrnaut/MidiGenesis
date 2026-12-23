# Atomic Export Checklist: An interrupted export never leaves half a file (MG-3922)

**Purpose**: Unit tests for the requirements: fault points, leftover files, the reference file, the planted fault, the direct-write sweep
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all five fault points named, each with its expected outcome (old file or new file)? [Completeness, Spec §FR-001, FR-002, Clarifications] — met: FR-001 (create, write, flush, replace: old file), FR-002 (folder flush: new file), Clarifications
- [x] CHK002 - Are both formats (MIDI and score) required at every fault point? [Completeness, Spec §SC-001] — met: SC-001: for both formats
- [x] CHK003 - Is the export's answer at the folder-flush point stated (reported failure or success)? [Gap, Spec §US1/AC2] — met: US1/AC2 now says the export warns that the folder was not flushed (added in this review; wording made exact at implement)

## Requirement Clarity

- [x] CHK004 - Is "temporary file left" defined by what may remain in the folder? [Clarity, Spec §FR-001, Clarifications] — met: FR-001 and Clarifications: no file other than the export's own named outputs
- [x] CHK005 - Is "complete new file" defined against a reference (same version, empty folder)? [Clarity, Spec §FR-003] — met: FR-003: equal to the same version exported to an empty folder
- [x] CHK006 - Is the planted fault defined (a copy cut to half its bytes) and what refusing it means? [Clarity, Spec §FR-004, US1/AC4] — met: FR-004 and US1/AC4: a copy cut to half its bytes, refused by the check

## Requirement Consistency

- [x] CHK007 - Do SC-002 ("10 failed exports") and the fault points agree (5 points x 2 formats, the folder flush included)? [Consistency, Spec §SC-001, SC-002] — met: SC-002 now spells out 5 points x 2 formats (added in this review)
- [x] CHK008 - Does the kill case wording (named, not run) agree with the Assumptions? [Consistency, Spec §US1/AC5, Assumptions] — met: US1/AC5 names the writer-level test; Assumptions say no process is killed; consistent

## Scenario and Edge Case Coverage

- [x] CHK009 - Is the case of no existing target covered? [Coverage, Spec §Edge Cases] — met: Edge Cases: no target yet leaves no file
- [x] CHK010 - Is the package export's coverage stated (which existing tests)? [Coverage, Spec §Edge Cases] — met: Edge Cases: the MG-1041 bundle tests, named in the log

## Dependencies and Assumptions

- [x] CHK011 - Is the sweep for direct writes bounded (which code, what counts as an export write) with its outcome recorded? [Dependency, Spec §FR-005, plan §Grep result] — met: FR-005 and plan §Grep result: src/export and src/cli/studio, export writes only; part_clip found
- [x] CHK012 - Is the reliance on test-only fault switches stated, with no product host setting them? [Assumption, Spec §Assumptions] — met: Assumptions: MG-1282 switches, no product host sets them

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
