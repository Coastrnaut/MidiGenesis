# Build Configuration Requirements Checklist: Job limits in presets (MG-1742)

**Purpose**: Unit tests for the requirements of the preset job-limit test
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is the set of presets the limit applies to defined by a rule rather than a fixed list, so new agent presets are covered? [Completeness, Spec §Clarifications, §FR-001, §FR-002]
- [ ] CHK002 Are both build and test presets covered? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK003 Is the required value stated exactly, with its source? [Clarity, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK004 Is inheritance resolution defined (which preset in the chain supplies the count)? [Clarity, Spec §FR-002, §Edge Cases]
- [ ] CHK005 Are the failure kinds listed (missing count, other value, unknown inherited preset, no agent preset)? [Clarity, Spec §FR-003]
- [ ] CHK006 Is a presets file that pulls in other files (an `include` field) addressed? [Edge Case, Gap]

## Acceptance Criteria Quality

- [ ] CHK007 Does the ledger's fail clause ("only in a wrapper script") map to a requirement that the preset itself holds the limit? [Traceability, Spec §FR-001, §Assumptions]
- [ ] CHK008 Are the planted negatives defined concretely (which change, which preset kind) and required to be refused? [Measurability, Spec §FR-004]
- [ ] CHK009 Are success counts measurable? [Measurability, Spec §SC-001..003]

## Non-Functional and Governance

- [ ] CHK010 Is the host scope stated (every host, not Windows-only)? [Consistency, Spec §Clarifications, §FR-005]
- [ ] CHK011 Are the pass line, non-zero exit on failure, honesty entry and dropped-list row required? [Completeness, Spec §FR-005]
- [ ] CHK012 Are gate and CI presets explicitly out of scope with the reason? [Scope, Spec §Clarifications, §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
