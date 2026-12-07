# Portability Requirements Checklist: MG-988 repo_check and CMake scripts

**Purpose**: Unit tests for the requirements of Windows-verdict identity, the Linux offline probe and the host-aware scripts
**Created**: 2026-12-07
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/scripts-and-scan.md](../contracts/scripts-and-scan.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is every check named in the plan scope (offline_probe_os, performance_gate, perf_report, release_readiness, screenshot_inventory, tooling_portable, ux_json) given a stated change? [Completeness, Spec §FR-001..FR-003, Clarifications]
- [x] CHK002 Are all Linux observer capabilities (rows, descendants, child start, proxy sink, self-test child, self path) listed? [Completeness, Spec §FR-002]
- [x] CHK003 Is the observer-unavailable result for an unreadable /proc specified? [Completeness, Spec §US2]
- [x] CHK004 Are all four scripts named with their host behaviour, including the C23 ordering for build_token? [Completeness, Spec §FR-004, FR-005]

## Requirement Clarity

- [x] CHK005 Are the Linux preset names and their derivation stated? [Clarity, Spec §Assumptions, Data model]
- [x] CHK006 Is the simulated-host input defined (name, values, default, invalid values)? [Clarity, Clarifications, Edge Cases]
- [x] CHK007 Are the scan patterns and allowed files of governance.r7_repo_check_portable defined? [Clarity, Contract]

## Requirement Consistency

- [x] CHK008 Is the SC-001 baseline count consistent with the current sources? [Consistency, Spec §SC-001]
- [x] CHK009 Do the gate manifest statements (keys unchanged) agree between clarifications and data model? [Consistency]
- [x] CHK010 Is the allowlist change in FR-003 consistent with the file split in the clarifications? [Consistency]

## Acceptance Criteria and Coverage

- [x] CHK011 Does each success criterion name a test or a count? [Measurability, Spec §SC-001..SC-005]
- [x] CHK012 Are Windows-unchanged claims tied to named existing tests? [Measurability, Spec §US3 scenario 3]
- [x] CHK013 Is a missing Linux toolchain reported as not run, never as a pass? [Measurability, Spec §SC-004, Clarifications]
- [x] CHK014 Are case-only file-name differences covered per platform? [Edge Case, Spec §Edge Cases]

## Non-Functional and Dependencies

- [x] CHK015 Is the no-download, no-network rule stated for scripts and checks? [Non-functional, Spec §FR-007]
- [x] CHK016 Is the dependency on MG-983's preset names documented as a divergence note? [Dependency, Spec §Assumptions]
