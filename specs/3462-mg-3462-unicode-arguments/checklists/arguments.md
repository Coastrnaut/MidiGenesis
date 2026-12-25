# Arguments Requirements Quality Checklist: MG-3462

**Purpose**: Review the quality of the requirements for UTF-8 command-line arguments before implementation
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfactory; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 Are the programs in scope named one by one, with the out-of-scope programs stated? [Completeness, Spec §FR-001, §FR-005, Clarifications]
- [x] CHK002 Is each of the three midigenesis commands of AC-1 (validate, generate --out, midi-export --dir) given its own acceptance scenario? [Completeness, Spec §US1]
- [x] CHK003 Is an expected answer defined for each of the other three programs (MCP root printed intact, visual host's normal answer for a missing library, repository checker's normal answer)? [Completeness, Spec §US2, Plan §Test design]

## Requirement Clarity

- [x] CHK004 Is the planted folder name given exactly, with letters both inside and outside the Western code page? [Clarity, Spec §Key Entities, §Edge Cases]
- [x] CHK005 Is "byte-identical for ASCII paths" tied to a stated comparison (the same export in an ASCII folder)? [Clarity, Spec §FR-004, §SC-003] (gate 4c review 2026-12-25: met, SC-003 and FR-004 compare the same input in an ASCII folder and in the planted folder (byte-identical midi-export files, same validate exit code and output))

## Requirement Consistency

- [x] CHK006 Do the six runs of SC-001 match the six steps of the plan's test design? [Consistency, Spec §SC-001, Plan §Test design]
- [x] CHK007 Is the ledger's "wmain" wording reconciled with the chosen approach, with the reason recorded? [Consistency, Research §R1]

## Acceptance Criteria Quality

- [x] CHK008 Is the failure signal (the "No mapping for the Unicode character" text) named so its absence can be measured? [Measurability, Spec §SC-002]
- [x] CHK009 Is the test judged by its exit code, so no unreviewed pass pattern is needed? [Measurability, Plan §Technical Context]

## Scenario and Edge Case Coverage

- [x] CHK010 Are Linux and macOS behaviour and the test's run there stated? [Coverage, Spec §Edge Cases, Plan §Test design]
- [x] CHK011 Is the behaviour on Windows versions without the UTF-8 setting stated? [Edge Case, Clarifications, Research §R2]
- [x] CHK012 Is the test's folder isolation (removed at start, nothing written outside) required? [Coverage, Spec §FR-006, Data Model]

## Dependencies and Assumptions

- [x] CHK013 Is the dependency on the core reading paths as UTF-8 stated, with the core left unchanged and Qt-free? [Assumption, Spec §FR-007, Plan §Summary]
- [x] CHK014 Is the visual host's missing projectM library in tests acknowledged, with the substitute evidence named? [Assumption, Spec §Assumptions]

## Notes

- All 14 items reviewed against spec.md, plan.md and research.md on 2026-12-18; no fixes were needed.
