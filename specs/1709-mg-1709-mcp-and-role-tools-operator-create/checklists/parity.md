# Plan Size Parity Checklist: MG-1709

**Purpose**: Unit tests for the requirements of the shared plan size limit (MCP and command line)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.
`/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Is the limit value stated once, in bytes, with its unit and its KiB form? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all four covered calls (two CLI subcommands, two MCP tools) named explicitly? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the refusal side effects on the command line (stdout, output files, exit code) specified? [Completeness, Spec §FR-004]
- [x] CHK004 - Is the form of the MCP refusal (tool error, code plus message) specified? [Completeness, Spec §FR-005, Clarifications]

## Requirement Clarity

- [x] CHK005 - Is the refusal message given as exact text with its one variable part defined? [Clarity, Spec §FR-003]
- [x] CHK006 - Is "size" defined as bytes of UTF-8 text rather than characters on both paths? [Clarity, Spec §Edge Cases]
- [x] CHK007 - Is the boundary inclusive behaviour (at the limit accepted, one byte over refused) unambiguous? [Clarity, Spec §FR-002, §FR-003]

## Requirement Consistency

- [x] CHK008 - Do the MCP schema bound and the tool's own byte limit avoid contradicting each other? [Consistency, Spec §FR-007, Contract]
- [x] CHK009 - Is the single shared definition requirement consistent with keeping the other `mgl` subcommands' limits unchanged? [Consistency, Spec §FR-006, §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK010 - Are the success criteria countable (calls, refusals, distinct messages)? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK011 - Is a planted negative defined that proves the parity test can fail? [Measurability, Spec §SC-003, §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are multi-byte plans, plans over the MCP message limit and empty plans addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Are all forms of `mgl format` (print, --check, --out) covered by the limit? [Coverage, Spec §FR-009]

## Dependencies and Assumptions

- [x] CHK014 - Is the reason for choosing 262144 over the CLI's 16 MiB recorded? [Assumption, Spec §Assumptions, research.md]
- [x] CHK015 - Is the studio's third surface (`studio mgl validate`) explicitly out of scope with a follow-up note? [Assumption, Spec §Assumptions]
- [x] CHK016 - Is the Qt-free core constraint for the shared definition stated? [Dependency, Spec §Assumptions, Plan §Constitution Check]
