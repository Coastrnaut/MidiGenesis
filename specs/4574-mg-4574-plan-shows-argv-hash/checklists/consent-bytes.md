# Consent bytes checklist: the planned command line (MG-4574)

**Purpose**: unit tests for the requirements that the approved bytes are the sent bytes
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is it stated which parts of a call the hash covers (arguments after the program) and which it leaves out (program file, prefix arguments)? [Completeness, Spec §FR-001, Clarifications] (reader a718, 2026-12-24: right)
- [x] CHK002 - Is the hash's byte form defined so that the plan and the record can be compared? [Clarity, Spec §Key Entities] (reader a718, 2026-12-24: right)
- [x] CHK003 - Are the plan output lines given word for word? [Clarity, Spec §FR-002, contracts] (reader a718, 2026-12-24: right)
- [x] CHK004 - Are both refusal codes named with their message and run state? [Completeness, Spec §FR-003, FR-004] (reader a718, 2026-12-24: right)

## Requirement Consistency

- [x] CHK005 - Does the plan-time assumption about supported flags agree with the send-time program check (MG-4116, MG-3915)? [Consistency, Spec §Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK006 - Does the mismatch pause agree with the consent-stale pause (approve again, nothing resent)? [Consistency, Spec §FR-003, Clarifications] (reader a718, 2026-12-24: right)
- [x] CHK007 - Is the existing text check (MG-3719) kept beside the new one? [Consistency, Spec §FR-006, Plan §Same place] (reader a718, 2026-12-24: right)

## Scenario and Edge Case Coverage

- [x] CHK008 - Are mock arms, old run folders, reruns and per-cell system texts covered? [Coverage, Spec §Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK009 - Is the case covered where only the model alias's flags change after consent? [Edge Case, Spec §US2] (reader a718, 2026-12-24: right)
- [x] CHK010 - Is a kill after a refusal covered, with no start? [Recovery, Spec §User paths] (reader a718, 2026-12-24: right)

## User paths (B13.6)

- [x] CHK011 - Do both user paths run the real binary? [Traceability, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK012 - Does each path's INPUT show the fault, with a NOT control? [Coverage, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK013 - Is "KILL: not paid" justified for the plan path? [Clarity, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK014 - Does each FR and SC name its test and where it runs? [Traceability, Spec §Tests and planted faults] (reader a718, 2026-12-24: right)

## Dependencies and promise texts

- [x] CHK015 - Is decision 201 (approve the exact recorded plan once) named as the reason? [Dependency, Spec §US1] (reader a718, 2026-12-24: right)
- [x] CHK016 - Are promise texts listed for converge with their test? [Traceability, Spec §Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK017 - Which public page names this behaviour, and does it change with this feature? [Gap] (reader a718, 2026-12-24: right)

## Notes

- `/speckit-implement` reads these markers and does not change them.
