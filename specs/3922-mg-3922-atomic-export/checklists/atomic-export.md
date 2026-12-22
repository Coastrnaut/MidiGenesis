# Atomic Export Checklist: An interrupted export never leaves half a file (MG-3922)

**Purpose**: Unit tests for the requirements: fault points, leftover files, the reference file, the planted fault, the direct-write sweep
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are all five fault points named, each with its expected outcome (old file or new file)? [Completeness, Spec §FR-001, FR-002, Clarifications]
- [ ] CHK002 - Are both formats (MIDI and score) required at every fault point? [Completeness, Spec §SC-001]
- [ ] CHK003 - Is the export's answer at the folder-flush point stated (reported failure or success)? [Gap, Spec §US1/AC2]

## Requirement Clarity

- [ ] CHK004 - Is "temporary file left" defined by what may remain in the folder? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK005 - Is "complete new file" defined against a reference (same version, empty folder)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is the planted fault defined (a copy cut to half its bytes) and what refusing it means? [Clarity, Spec §FR-004, US1/AC4]

## Requirement Consistency

- [ ] CHK007 - Do SC-002 ("10 failed exports") and the fault points agree (5 points x 2 formats, the folder flush included)? [Consistency, Spec §SC-001, SC-002]
- [ ] CHK008 - Does the kill case wording (named, not run) agree with the Assumptions? [Consistency, Spec §US1/AC5, Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK009 - Is the case of no existing target covered? [Coverage, Spec §Edge Cases]
- [ ] CHK010 - Is the package export's coverage stated (which existing tests)? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK011 - Is the sweep for direct writes bounded (which code, what counts as an export write) with its outcome recorded? [Dependency, Spec §FR-005, plan §Grep result]
- [ ] CHK012 - Is the reliance on test-only fault switches stated, with no product host setting them? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
