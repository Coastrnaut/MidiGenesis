# Portability and Byte-Identity Requirements Checklist: MG-986 platform seam

**Purpose**: Unit tests for the requirements of the platform seam (portability, Windows byte-identity, test coverage)
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/platform-seam.md](../contracts/platform-seam.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every seam capability listed in the plan scope (process start, environment, error mode, executable suffix) named in a functional requirement? [Completeness, Spec §FR-001]
- [x] CHK002 Are the operating-system calls of src/evolution/campaign.cpp that must move (UTC time, process CPU time) each named? [Completeness, Spec §FR-004]
- [x] CHK003 Is the set of campaign outputs that are pinned, and the fields excluded from them, specified? [Completeness, Spec §US2, Research R7]
- [x] CHK004 Is the origin of the pins (which build, before which change) stated? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK005 Is "byte-identical" defined as equal SHA-256 of named files or projections rather than left informal? [Clarity, Spec §SC-002]
- [x] CHK006 Are the per-platform answers of each seam function given in one table with a Windows and a POSIX column? [Clarity, Contract]
- [x] CHK007 Is the pin count in the spec consistent with the data model? [Clarity, Spec §SC-002, Data model]

## Requirement Consistency

- [x] CHK008 Do the Windows behaviours required by FR-005 match the contract table (flags, quoting rules, source strings)? [Consistency, Spec §FR-005, Contract]
- [x] CHK009 Are the functional requirement ids in order and each referenced at most once with one meaning? [Consistency, Spec §Requirements]
- [x] CHK010 Is the POSIX CPU-time source consistent between the edge cases, clarifications, research and contract? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 Does each success criterion name a count or a pass/fail test that can be checked objectively? [Measurability, Spec §SC-001..SC-005]
- [x] CHK012 Is the Linux outcome stated so that a missing toolchain is recorded as not run, never as a pass? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK013 Are failure results defined for an unquotable argument, a program that cannot start and unavailable CPU time? [Coverage, Spec §Edge Cases, FR-009]
- [x] CHK014 Is the behaviour for unset versus empty environment variables specified per platform (including the Windows C runtime rule for empty values)? [Edge Case, Contract]
- [x] CHK015 Are non-ASCII and lone-surrogate arguments covered by a requirement? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK016 Is the Qt-free and network-free constraint stated with the guard that proves it? [Non-functional, Spec §FR-003, US3]
- [x] CHK017 Are the determinism build flags stated as a requirement? [Non-functional, Spec §FR-008]
- [x] CHK018 Is the dependency on MG-983 (Linux presets, other group) and the split of tool work into MG-987/MG-988 documented? [Dependency, Spec §Assumptions]
- [x] CHK019 Is it stated that environment values are never logged (privacy)? [Non-functional, Gap]

## Notes

- `/speckit-implement` reads the checklist state but does not change the markers.
