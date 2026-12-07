# Platform-Port Requirements Checklist: MG-990

**Purpose**: Unit tests for the requirements of the Linux project lock, loaders, sandbox and MIDI refusals
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met, not that code is done.

## Requirement Completeness

- [x] CHK001 - Are the lock contract elements (lock file, lock byte, description schema, release on process end) all stated for Linux? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the same-process conflict requirement stated explicitly? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the loader acceptance conditions (absolute path, name, image facts) fully listed? [Completeness, Spec §FR-005, Key Entities]
- [x] CHK004 - Are the Linux error codes for every loader failure class given? [Completeness, Spec §User Story 2]

## Requirement Clarity

- [x] CHK005 - Is "a library for this platform" defined by concrete image facts rather than a vague term? [Clarity, Spec §Key Entities]
- [x] CHK006 - Is "without crashing" made testable (typed error, no dialog) for each planted case? [Clarity, Spec §FR-006, §SC-003]
- [x] CHK007 - Is the probe's "read-only" property stated measurably (bytes and modification time unchanged)? [Measurability, Spec §FR-003, §SC-004]

## Requirement Consistency

- [x] CHK008 - Are diagnosis messages required to be identical across platforms, consistent with the Windows byte-identity rule? [Consistency, Spec §FR-004, §FR-007]
- [x] CHK009 - Do the Clarifications (keep sandbox refusal, no ALSA) agree with FR-008 and the Assumptions? [Consistency, Spec §Clarifications]
- [x] CHK010 - Are the wrong-platform image outcomes consistent between the spec story and the clarification? [Consistency, Spec §User Story 2, §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK011 - Are crash recovery (description left "held") and normal close both covered? [Coverage, Spec §User Story 1]
- [x] CHK012 - Are oversized or unparseable descriptions, a missing directory and unopenable lock files covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are versioned library names and foreign architectures covered? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [x] CHK014 - Is "nothing downloaded" and "no search of the current directory or PATH" stated? [Security, Spec §FR-006]
- [x] CHK015 - Is the privacy rule for the lock description (no host, user, path) carried over? [Privacy, Spec §FR-001]
- [x] CHK016 - Is the Qt-free core constraint stated? [Constraint, Spec §FR-010]

## Acceptance and Dependencies

- [x] CHK017 - Does every story have Given/When/Then scenarios and an independent test tied to `qt.r7_linux_services`? [Acceptance Criteria, Spec §FR-009]
- [x] CHK018 - Is the skip rule for platform-specific cases named? [Measurability, Spec §FR-009]
- [x] CHK019 - Are the missing Linux toolchain on the agent machine and the follow-ups (Linux sandbox, ALSA) recorded? [Assumption, Spec §Assumptions]

## Notes

- Review 2026-12-07 (group agent): 19/19 met against spec, plan and contract; no spec change needed.
- `/speckit-implement` reads checklist state but does not modify markers.
