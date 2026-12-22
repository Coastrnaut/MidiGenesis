# Readiness Section Requirements Quality Checklist: MG-2367

**Purpose**: Validate that the readiness-section requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Are all four steps and their fixed order specified? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the full set of allowed step states listed, with no open-ended state? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the host-dependent action text defined for every host value (claude-code, mcp-json, claude-desktop, all)? [Completeness, Spec §FR-004, Clarifications]
- [ ] CHK004 - Is the AC-2 documentation requirement stated with its location? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 - Is the rule that decides the install state defined by reference to an existing, named rule? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is the exact line form of the heading and each step given? [Clarity, Clarifications]
- [ ] CHK007 - Is "connection diagnostics" tied to a concrete product surface? [Clarity, Assumptions]

## Requirement Consistency

- [ ] CHK008 - Is the handshake state consistent with MG-198's "no claim without observed handshake" across spec, contract and data model? [Consistency, Spec §FR-005]
- [ ] CHK009 - Do the spec and contract agree that the stderr warnings and refusals stay unchanged? [Consistency, Spec §FR-007, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 - Does the test requirement name the CTest and both planted faults it must reject? [Measurability, Spec §FR-009]
- [ ] CHK011 - Are success criteria countable (step count, path test set size, zero ready handshakes)? [Measurability, Spec §SC-001..SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are refused requests, no-root requests and host `all` covered? [Coverage, Edge Cases]

## Non-Functional Requirements

- [ ] CHK013 - Are no file I/O, no process start and no outbound connection stated as requirements? [Security, Spec §FR-006]
- [ ] CHK014 - Is byte-identity of the MG-198 text above the new section stated? [Compatibility, Spec §FR-007]

## Dependencies and Assumptions

- [ ] CHK015 - Is the dependency on the passed MG-198 generator and its tests stated? [Dependency, Spec §SC-004, Plan]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
