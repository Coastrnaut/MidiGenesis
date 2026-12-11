# Locked Docs Environment Checklist: Locked docs environment

**Purpose**: Unit tests for the requirements of the locked docs environment (lock, offline rules, licences, separation
from the product build, command behaviour)
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all lock entry fields (package, exact version, hash, direct or transitive) stated? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the location of every committed file (lock, licence record, command, fixtures) named? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are all refusal rules of the lock check listed, including licence-only failures? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the content allowed in the environment (configuration and read-only adapters only) stated? [Completeness, Spec §FR-009]
- [x] CHK005 - Are the planted lock fixtures named one per refusal rule? [Gap, Spec §SC-002]

## Requirement Clarity

- [x] CHK006 - Is "no automatic downloads" made precise by naming the one step allowed to download and how it is started? [Clarity, Spec §FR-005]
- [x] CHK007 - Is "pinned Python" defined by which parts of the version are compared? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the accepted licence list stated, with the way to accept another licence? [Clarity, Spec §Clarifications]
- [x] CHK009 - Are exit codes and the 10-second bound stated for the lock check? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK010 - Is the explicit fetch step consistent with "no automatic downloads" in the scope and FR-005? [Consistency, Spec §FR-005]
- [x] CHK011 - Are output paths consistent between FR-005, FR-008 and the clarifications? [Consistency]
- [x] CHK012 - Is Sphinx-Test-Reports handled the same way in FR-002, the edge cases and the plan? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK013 - Can "no C++ compiler and network blocked" in SC-001 be set up and measured on a named machine or runner? [Measurability, Spec §SC-001]
- [x] CHK014 - Is SC-004 tied to a named check that measures it? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are requirements stated for a missing wheel, a wrong Python version and a source-only package? [Coverage, Spec §Edge Cases]
- [x] CHK016 - Is the behaviour defined when the command runs beside a product build tree? [Edge Case, Spec §Edge Cases]

## Separation, Privacy and Dependencies

- [x] CHK017 - Is it stated that the environment is never a CMake target, build, test-preset or gate step and that nothing in the product reads `manual/`? [Coverage, Spec §FR-007]
- [x] CHK018 - Are the paths the command may never read (holdout, run folders, ledger write paths) named? [Gap, Spec §Edge Cases]
- [x] CHK019 - Are the dependency on MG-1171 and the hand-over to MG-1173 stated, with the parked start condition? [Dependency, Spec §Assumptions]

## Notes

- Review is a separate step after generation; `/speckit-implement` reads these markers but does not change them.
