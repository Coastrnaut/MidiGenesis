# Check Requirements Checklist: Band scope stated when whole-piece bands meet single-role targets

**Purpose**: Unit tests for the requirements of MG-1272 (scope rule, warning text, whole-song case, planted defects)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Is the scope of every band origin defined (calibrated -> whole_piece, explicit -> as_stated)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the exact warning condition stated (whole_piece scope and single-role material)? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the JSON fields (`scope`, `scopeWarnings` with their members) named? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the warning's Markdown text given verbatim, and where the scope appears (a `Scope` column)? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK005 - Are the check's exit codes stated? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is "single-role target" defined to include every role, not only bass, drums and lead? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK007 - Is the meaning of "whole-song brief" (AC-4) in a lab that measures one track made explicit? [Clarity, Assumptions, Clarifications]
- [x] CHK008 - Is the reading of "diagnose output" stated, with the MCP tools explicitly out of scope and why? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK009 - Do the AC fixtures (c02 bass, c03 drums, c01 lead) match the committed briefs' roles and calibrated targets? [Consistency, Spec §US1]
- [x] CHK010 - Is the "one warning per calibrated target" rule consistent between the Edge Cases and FR-002? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Does each story name its CTest (`catalog.lab_band_scope`)? [Measurability, Spec §US1, §US2]
- [x] CHK012 - Are both planted defects (bass only; warn on every run) defined with the replay that must catch them? [Measurability, Spec §US1, §US2, SC-003]
- [x] CHK013 - Is the no-warning expectation for explicit bands (c04) stated? [Measurability, Spec §US2 scenario 2]

## Scenario and Edge Case Coverage

- [x] CHK014 - Is a brief mixing calibrated and explicit targets covered? [Edge Case]
- [x] CHK015 - Is it stated that the warning never changes values, ranks, success or promotion? [Edge Case]

## Dependencies and Assumptions

- [x] CHK016 - Is the basis for "calibrated bands are whole-piece" (MG-273 calibration on whole songs) recorded? [Assumption, Research]
- [x] CHK017 - Is the follow-up for whole-song outputs (MCP evaluation) recorded rather than silently dropped? [Dependency, Assumptions]
