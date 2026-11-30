# Role Routing Requirements Checklist: MG-484

**Purpose**: Unit tests for the requirements of per-role and per-task provider routing (reviewer gate)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the lead judged the requirement-quality criterion satisfied. Defaults: standard depth, PR reviewer, with the focus on safe failure and provenance.

## Completeness and clarity

- [x] CHK001 Is resolution precedence stated unambiguously, including what the source label reports? [Clarity, Spec §FR-002]
- [x] CHK002 Are the offline-only roles identified by a rule (role contract flag) rather than a hard-coded list? [Clarity, Spec §FR-003]
- [x] CHK003 Are all dispatch record fields enumerated, and are prompts and secrets excluded? [Completeness, Spec §FR-004, data-model]
- [x] CHK004 Are all failure codes listed, with "nothing sent" stated for each? [Completeness, Spec §FR-005, plan]
- [x] CHK005 Is "available" defined, and who decides it? [Clarity, Spec §Assumptions]

## Safety and consistency

- [x] CHK006 Is "no substitution" stated for both remote and offline alternatives at dispatch? [Consistency, Clarifications Q1]
- [x] CHK007 Is it consistent with MG-482 that providers come only from factory-built chains? [Consistency, Spec §FR-008]
- [x] CHK008 Is the model-substitution rule (profile model wins; both recorded) specified? [Clarity, Clarifications Q4]
- [x] CHK009 Is the behaviour when the provider reports a different model defined? [Edge Case, Spec §Edge Cases]

## Coverage, persistence and evidence

- [x] CHK010 Are the limits on task IDs and override counts quantified? [Measurability, Spec §Edge Cases]
- [x] CHK011 Is all-or-nothing import of a malformed table specified? [Coverage, Spec §Edge Cases]
- [x] CHK012 Is the persistence location defined, and is the workspace deferral explicit? [Completeness, Clarifications Q2]
- [x] CHK013 Is the scope of GUI wiring bounded (no editing UI), with the accessibility impact stated? [Gap, Assumptions]
- [x] CHK014 Is the coordinator rewiring explicitly deferred, with the owning feature range named? [Dependency, Assumptions]
- [x] CHK015 Is the dependency divergence recorded? [Traceability]
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; factory-only construction, consent/failover rules and profile/routing contracts cross-checked against the arch check and tests.
