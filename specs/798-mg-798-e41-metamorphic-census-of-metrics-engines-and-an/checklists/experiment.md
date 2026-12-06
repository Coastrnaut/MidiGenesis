# Experiment and Recorded-Data Requirements Checklist: MG-798 (E41)

**Purpose**: Requirements-quality review against the preregistered entry E41 and the recorded-data rules
**Created**: 2026-12-06
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text adequate; `/speckit-implement` reads but never changes markers.

## Fidelity to the registered entry

- [x] CHK001 - Is the primary (count and share of declared invariant or equivariant pairs that hold on all cases) stated as in E41? [Consistency, Spec §FR-002]
- [x] CHK002 - Is "holds" defined so that a pair with no passed case cannot count as holding? [Clarity, Spec §FR-002, §Edge Cases]
- [x] CHK003 - Is the support predicate (zero violations on every declared pair and the negative control flagged) stated, including the void run when the control is missed? [Completeness, Spec §FR-004, US1-3]
- [x] CHK004 - Is the detectable rate (rule of three) stated with its basis (passed cases, nominal 1,000)? [Measurability, Spec §FR-002]
- [x] CHK005 - Are all E41 secondaries listed (per relation and family counts, engine and analyzer verdicts, shrunk counterexample size, inapplicable counts, negative-control detection)? [Completeness, Spec §FR-005]
- [x] CHK006 - Is the stopping rule (fixed case counts, no early stop, time-budget stop is incomplete) stated? [Completeness, Spec §FR-001, US1-4]
- [x] CHK007 - Is the statement that no interval and no p are reported present? [Clarity, Spec §FR-004]
- [x] CHK008 - Is "metric family" defined? [Clarity, Spec §FR-005]

## Data and pinning

- [x] CHK009 - Are the relation declarations and tolerances pinned (frozen, sha256 recorded, never changed after data)? [Traceability, Clarifications Q1, Spec §FR-005]
- [x] CHK010 - Is the source of engine, analyzer and export verdicts stated with its provenance (recorded tables, CTest equality, sha256)? [Traceability, Spec §FR-003]
- [x] CHK011 - Are the preregistration mismatches (song arm, component source, identity arm, canary, extra relation) stated without editing the entry? [Traceability, Spec §Assumptions]
- [x] CHK012 - Is treatment of inapplicable, unknown and not-checkable cases defined (never passes)? [Coverage, Clarifications Q2, Spec §Edge Cases]

## Process and safety

- [x] CHK013 - Is product access restricted to the named studio command? [Completeness, Spec §FR-001]
- [x] CHK014 - Are offline, 0 USD, no provider and no recorded model data stated? [Completeness, Clarifications Q4, Spec §SC-003]
- [x] CHK015 - Are exclusion rules (technical failures only, counted, listed, never resent) stated? [Completeness, Spec §Edge Cases]
- [x] CHK016 - Is the consequence of violations (they are the result; fixes are separate bugs never re-run into the entry) stated? [Clarity, Clarifications Q3, Spec §FR-004]
- [x] CHK017 - Is the run of record named as open with its predecessor, divergence note and evidence files? [Dependency, Spec §US3, §FR-008]
- [x] CHK018 - Is the named test with its anchored ctest line given? [Measurability, Spec §SC-004]

## Notes

- Generated 2026-12-06 from spec.md and plan.md. Evaluated 2026-12-06 (S4.1): fixed before ticking CHK006 (fixed case
  counts and no early stop added to FR-001). 18/18 met.
