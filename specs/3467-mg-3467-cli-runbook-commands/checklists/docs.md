# Requirements Quality Checklist: runbook commands (MG-3467)

**Purpose**: Unit tests for the MG-3467 requirements
**Created**: 2026-12-18

- [x] CHK001 - Are both required command lines (preflight, `--backend cli`) named? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the help format defined well enough to check against? [Clarity, Clarifications, §FR-002]
- [x] CHK003 - Are both failure cases (unknown option, unknown command) required and planted? [Coverage, §FR-003, §FR-004]
- [x] CHK004 - Is the not-built case defined (skip, not fail)? [Edge Case]
- [x] CHK005 - Is the MG-1081 "paid runs are never tests" rule addressed? [Consistency, Clarifications]
- [x] CHK006 - Are the success criteria measurable (line counts, fixture outcomes)? [Measurability, §SC-001, §SC-002]
- [x] CHK007 - Is it stated that no score, metric or chart number changes? [Assumption]
