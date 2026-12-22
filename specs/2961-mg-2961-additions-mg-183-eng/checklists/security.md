# MCP Boundary Security Checklist: MG-2961

**Purpose**: Unit tests for the requirements of the MCP registration refusals and shipped-registry guarantees
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Is the full list of refused code-execution words given exactly? [Completeness, Spec §FR-003]
- [x] CHK002 - Are all four shipped registries named? [Completeness, Spec §FR-005]
- [x] CHK003 - Are refusal codes specified for both a name match and a capability match? [Completeness, Spec §FR-001, §FR-002]
- [x] CHK004 - Is every other part of the residual AC-1 mapped to a named existing test? [Traceability, Spec §FR-009]

## Requirement Clarity

- [x] CHK005 - Is "whole segment" defined (separators, letter case)? [Clarity, Spec §Edge Cases]
- [x] CHK006 - Is "a tool that approves or changes locks" defined by name segments? [Clarity, Spec §FR-005]
- [x] CHK007 - Is the precedence between name and capability refusals stated? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK008 - Are the excluded words (compile, run, key) consistent with the shipped tool names the spec keeps legal? [Consistency, Spec §FR-003, US1/AC3]
- [x] CHK009 - Is the "registry unchanged on refusal" rule consistent with MG-183's existing refusals? [Consistency, Spec §FR-004]

## Acceptance Criteria Quality

- [x] CHK010 - Are all success criteria counts (15/15, 0 findings, 2/2 planted, 0 changed bytes)? [Measurability, Spec §SC-001..SC-004]
- [x] CHK011 - Do the planted faults exercise the scan independently of registration? [Acceptance Criteria, Spec §US3, §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is the treatment of input property names (not affected) stated? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are the merge-grant presence and absence both specified? [Coverage, Spec §FR-006]
- [x] CHK014 - Is the role-set limit (read/analyze/propose, at most 20) included? [Coverage, Spec §FR-007]

## Non-Functional and Dependencies

- [x] CHK015 - Is it stated that no provider, network or person is needed? [Dependency, Spec §Assumptions]
- [x] CHK016 - Is byte-identity of the tool list, MCP export and role document required? [Non-Functional, Spec §FR-008]
