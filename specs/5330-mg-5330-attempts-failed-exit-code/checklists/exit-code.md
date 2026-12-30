# Exit Code Requirements Checklist: Every attempt failed ends with the exit code of a refused plan

**Purpose**: quality of the requirements, for the independent reader
**Created**: 2026-12-29
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer found the requirement well written; it says nothing about the code. The reader ticks, not the writer.

- [x] CHK001 Is the exit code given as a number and is its reason named? [Clarity, Spec §FR-001, §Clarifications]
- [x] CHK002 Is everything that must stay the same listed? [Completeness, Spec §FR-002]
- [x] CHK003 Does the spec agree with the contract of MG-1406? [Consistency, Spec §Background]
- [x] CHK004 Are the neighbouring cases (one attempt, some failed) covered? [Coverage, Spec §Edge Cases]
