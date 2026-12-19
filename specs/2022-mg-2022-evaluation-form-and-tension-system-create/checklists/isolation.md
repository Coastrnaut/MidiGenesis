# Isolation Requirements Quality Checklist: MG-2022

**Purpose**: Validate the no-network, fail-closed and scope requirements
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met.

## Completeness

- [ ] CHK001 - Is "no network" defined by socket families, including what stays allowed? [Completeness, Clarifications, §FR-001]
- [ ] CHK002 - Is the behaviour when isolation cannot be set up specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Are child processes of an extension covered? [Coverage, Edge Cases]

## Clarity and Consistency

- [ ] CHK004 - Is the platform scope (Linux, macOS; Windows unchanged) consistent across spec and plan? [Consistency, §FR-005, plan.md]
- [ ] CHK005 - Is the reported isolation status defined per extension? [Clarity, Spec §FR-004]
- [ ] CHK006 - Are non-extension workers explicitly excluded? [Clarity, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK007 - Does the check's failure condition match the acceptance (a socket opens on Linux)? [Measurability, Spec §FR-006]
- [ ] CHK008 - Is it measurable that the extension still works while isolated? [Measurability, Spec §SC-002]
- [ ] CHK009 - Is the fail-closed path testable without weakening any protection? [Measurability, research.md R4]

## Assumptions

- [ ] CHK010 - Are the platforms where the check runs (Linux/macOS CI) stated? [Assumption]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
