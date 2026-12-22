# Specification Analysis Report: MG-2563

Run: 2026-12-22, after speckit-tasks.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | contracts/latency-report-v3.md vs tasks.md T010 | Contract names a `--backends` option no task builds, and omits the test-only `--plant-parity-offset` flag that T010 adds | Drop `--backends` (backends come from `decideBackend()`); add `--plant-parity-offset` to the contract as test-only |
| U1 | Underspecification | MEDIUM | spec.md Edge Cases (60 s limit) vs tasks.md T004 | The 60 s per-sample stop applies to zoom too, but only T009 implements it | Add the 60 s stop to T004 |
| C1 | Coverage | LOW | spec.md SC-003 | "0 backends silently missing" relies on T011's checker rule only | Acceptable; T011 refuses a missing backend entry; note it in T011 |

**Coverage**: FR-001 T004; FR-002 T004; FR-003 T006; FR-004 T003; FR-005 T009; FR-006 T008, T010, T011; FR-007 T003; FR-008 T004, T009, T010; FR-009 T005, T012. SC-001..005: T004, T006, T008-T011, PF-1..4. Coverage 100%.

**Constitution**: no conflict (offline evidence tool, real events, honest "not measured").

**Metrics**: 9 FR, 5 SC, 14 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

## Resolution (applied)
- I1: contract updated. U1: T004 updated. C1: T011 updated to say both backends must appear in `backends[]`.
- Follow-up found while fixing I1: parity offscreen had nothing to compare. Spec FR-006, data model, contract and T010 now compare each backend's widget hits with the core hit test as the reference, so PF-4 works with one backend.
Re-check: 0 open findings.
