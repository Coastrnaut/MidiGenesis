# Platform-Port Requirements Checklist: MG-991

**Purpose**: Unit tests for the requirements of the Linux studio hosts, the pinned Windows outputs and the offscreen window
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met, not that code is done.

## Requirement Completeness

- [x] CHK001 - Is the exact list of pinned commands and their inputs stated? [Completeness, Spec §Clarifications, FR-001]
- [x] CHK002 - Is the location and line format of the pins defined? [Completeness, Spec §Key Entities, data-model.md]
- [x] CHK003 - Are all four Linux host facts and their sources named? [Completeness, Spec §FR-004, plan Summary]
- [x] CHK004 - Is the Linux key-ring behaviour stated with its diagnostic code? [Completeness, Spec §FR-006]
- [x] CHK005 - Are the offscreen test's isolation conditions (settings, MIDI, audio, credential store) listed? [Completeness, Spec §User Story 4, FR-007]

## Requirement Clarity

- [x] CHK006 - Is "byte-identical" defined as the SHA-256 of raw standard output? [Clarity, Spec §User Story 1, contracts/host-pins.md]
- [x] CHK007 - Are "neutral values" quantified (text scale 100 %, animations on)? [Clarity, Spec §User Story 4 Scenario 2]
- [x] CHK008 - Is peak memory on Linux defined (peak resident set, kilobytes times 1024)? [Clarity, Spec §Clarifications]
- [x] CHK009 - Is "unreadable fact" behaviour unambiguous ("unknown" or 0, never a guess)? [Clarity, Spec §Edge Cases, FR-004]

## Requirement Consistency

- [x] CHK010 - Do FR-005 and the Clarification on the error mode agree (no entry point gains or loses dialog suppression)? [Consistency, Spec §FR-005]
- [x] CHK011 - Is the cross-platform catalog rule (content check, no hash pin) stated consistently in User Story 2, FR-002, SC-002, the contract and research R2? [Consistency]
- [x] CHK012 - Does the key-ring refusal agree with MG-989's out-of-scope note (no `studio keys` on Linux)? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [x] CHK013 - Does every user story have Given/When/Then scenarios? [Acceptance Criteria, Spec §User Stories 1-4]
- [x] CHK014 - Is the planted-change check required so the hash comparison is not vacuous? [Measurability, Spec §FR-009]
- [x] CHK015 - Is SC-004 measurable (both shells in under 60 seconds)? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK016 - Is the fallback for an unresolvable executable path specified? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Are Windows console code-page and binary-mode streams explicitly kept? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is the Windows behaviour of the Linux-only cases specified (skipped with the reason "Linux only")? [Coverage, Spec §User Story 3]

## Non-Functional, Dependencies and Assumptions

- [x] CHK019 - Are the privacy limits of the host block stated (same fields as Windows, no user or path)? [Non-Functional, plan Constitution Check VII]
- [x] CHK020 - Is the dependency on MG-986 for the environment seam and the order of work recorded? [Dependency, Spec §Assumptions]
- [x] CHK021 - Is the missing Linux toolchain on the agent machine recorded, with the L4 CI as the Linux evidence? [Assumption, Spec §Assumptions]

## Notes

- Re-review 2026-12-07 after the catalog decision (CHK011 reworded, still met). Review 2026-12-07 (group agent): 21/21 met against spec, plan and contracts after one spec fix (CHK001: the
  validation fixture is now named, tests/fixtures/r6/main/songs/main-01.mgl).
- `/speckit-implement` reads checklist state but does not modify markers.
