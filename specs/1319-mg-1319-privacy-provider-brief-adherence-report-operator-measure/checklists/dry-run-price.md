# Dry-run Price Requirements Quality Checklist: MG-1319

**Purpose**: Unit tests for the dry-run role-call price requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Price equality

- [ ] CHK001 - Is "the same mocked role call" defined by every input that affects the price? [Clarity, Spec §Assumptions, §FR-001]
- [ ] CHK002 - Is the compared real value named (the first call's reservation), with its precision? [Measurability, Spec §FR-005, §SC-001]
- [ ] CHK003 - Is it stated that tool definitions are part of the priced request? [Completeness, Spec §FR-001, §Clarifications]

## Zero dispatch

- [ ] CHK004 - Are the observable signals of zero dispatch named (mock count, ledger attempts)? [Measurability, Spec §FR-004]
- [ ] CHK005 - Is the planted fault stated so that matching prices alone cannot pass? [Coverage, Spec §FR-007]

## Consent, budget and privacy

- [ ] CHK006 - Is the admission verdict defined for admit, refuse (with dimension) and no session? [Completeness, Spec §FR-002, §US1]
- [ ] CHK007 - Is it stated that the dry run writes no ledger, consent, proposal or workspace state? [Coverage, Spec §Edge Cases]
- [ ] CHK008 - Is the mock-never-real rule kept when user prices are given? [Consistency, Spec §FR-003, §FR-006]
- [ ] CHK009 - Is the offline default (provider required, never called) stated for the dry run? [Coverage, Spec §Clarifications]

## Compatibility

- [ ] CHK010 - Is the behaviour without `--dry-run` and without `--prices` stated as unchanged apart from named added fields? [Consistency, Spec §Edge Cases, §FR-005]
- [ ] CHK011 - Is the boundary with MG-1348 (run-level worst case) stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
