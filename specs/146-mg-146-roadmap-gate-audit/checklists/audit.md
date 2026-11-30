# Roadmap Audit Requirements Quality Checklist: MG-146 Roadmap gate audit

**Purpose**: Validate that the gate-audit requirements are precise enough to reject fabricated and stale passes without false alarms
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete.

## Fabricated Passes

- [x] CHK001 Are all check fields that must match a manifest step enumerated (name, exit code, log path, log hash, run id)? [Completeness, Spec §FR-002]
- [x] CHK002 Is the manifest-level requirement (exists, same source revision, clean tree) stated? [Completeness, Spec §FR-002]
- [x] CHK003 Is the shared-manifest case (several features gated together) explicitly allowed? [Edge Case, Spec §Edge Cases]

## Stale Evidence

- [x] CHK004 Is "stale" defined by which files and which commit range count? [Clarity, Spec §FR-003, Research R2]
- [x] CHK005 Is post-gate bookkeeping (ticking boxes, appending notes) explicitly excluded from staleness? [Edge Case, Spec §Edge Cases]

## Spec Completeness and Dependencies

- [x] CHK006 Are the required documents and the "all ticked, no clarification markers" conditions listed? [Completeness, Spec §FR-004]
- [x] CHK007 Are dependency rules (known, earlier, equal to the plan) stated, including interaction with divergence notes? [Clarity, Spec §FR-005, §Edge Cases]
- [x] CHK008 Is the scope boundary to round-2 identifiers stated, with round-1 left to the baseline check? [Assumption, Spec §Assumptions]

## Owner Review Honesty

- [x] CHK009 Is the content of the owner-review report specified (blocked features, sub-gates, autonomous decisions) and its source (ledger notes)? [Completeness, Spec §FR-007, §Assumptions]
- [x] CHK010 Is a staleness check for the report required, with when it is regenerated? [Measurability, Spec §FR-007, §Clarifications]
- [x] CHK011 Must a blocked real-validation sub-gate name the owner action? [Completeness, Spec §FR-006]

## Repair Honesty

- [x] CHK012 Is the rule that existing gaps are repaired by evidence or re-gating, never by weakening a rule, stated? [Constraint, Spec §FR-008]
- [x] CHK013 Is the measurable acceptance (13 seeded defects, zero violations on the real ledger) countable? [Measurability, Spec §SC-001, §SC-002]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
