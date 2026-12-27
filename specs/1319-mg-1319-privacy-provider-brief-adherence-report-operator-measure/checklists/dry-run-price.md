# Dry-run Price Requirements Quality Checklist: MG-1319

**Purpose**: Unit tests for the dry-run role-call price requirements
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Price equality

- [x] CHK001 - Is "the same mocked role call" defined by every input that affects the price? [Clarity, Spec §Assumptions, §FR-001] — met: Assumptions names role, task, provider script, session and prices; FR-001 adds model, system text, tool definitions, maximum output
- [x] CHK002 - Is the compared real value named (the first call's reservation), with its precision? [Measurability, Spec §FR-005, §SC-001] — met: FR-005 names the first reservation; SC-001 gives tokens exact, cost to the micro-dollar
- [x] CHK003 - Is it stated that tool definitions are part of the priced request? [Completeness, Spec §FR-001, §Clarifications] — met: FR-001 and the first clarification

## Zero dispatch

- [x] CHK004 - Are the observable signals of zero dispatch named (mock count, ledger attempts)? [Measurability, Spec §FR-004] — met: FR-004 (count taken at the provider, ledger attempts)
- [x] CHK005 - Is the planted fault stated so that matching prices alone cannot pass? [Coverage, Spec §FR-007] — met: FR-007 states prices equal while one real call is dispatched

## Consent, budget and privacy

- [x] CHK006 - Is the admission verdict defined for admit, refuse (with dimension) and no session? [Completeness, Spec §FR-002, §US1] — met after a fix: FR-002 now also names which budget refuses (session or role) and unknown cost; US1 scenarios 2-4
- [x] CHK007 - Is it stated that the dry run writes no ledger, consent, proposal or workspace state? [Coverage, Spec §Edge Cases] — met: Edge Cases, last but one item
- [x] CHK008 - Is the mock-never-real rule kept when user prices are given? [Consistency, Spec §FR-003, §FR-006] — met: FR-003 last clause, FR-006
- [x] CHK009 - Is the offline default (provider required, never called) stated for the dry run? [Coverage, Spec §Clarifications] — met: third clarification

## Compatibility

- [x] CHK010 - Is the behaviour without `--dry-run` and without `--prices` stated as unchanged apart from named added fields? [Consistency, Spec §Edge Cases, §FR-005] — met: Edge Cases last item names first_reservation as the only added field
- [x] CHK011 - Is the boundary with MG-1348 (run-level worst case) stated? [Dependency, Spec §Assumptions] — met: Assumptions, second item

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
