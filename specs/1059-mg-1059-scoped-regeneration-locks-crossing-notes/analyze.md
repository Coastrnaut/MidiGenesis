# Specification Analysis Report: MG-1059

Produced by `/speckit-analyze` (Skill tool) on 2026-12-10 over spec.md, plan.md, tasks.md, contracts/regen-scope.md and
the constitution, before any implementation of MG-1059. Implementation waits for the lead's word that MG-1030 and
MG-1054 are converged.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-008; tasks T021/T023 | The diversity diagnostic is tested (T021) but no task implements `inScopeDifference` (plan design 8, contract). | Name `inScopeDifference` in T023. |
| C2 | Coverage | MEDIUM | spec SC-002; tasks T014 | SC-002 needs 0 overlapping same-pitch pairs in the exported file; T014 compares only product events with the golden. | T014 also exports the AC02 result and runs the oracle `--spans` strict pairing through the T009 driver. |
| C3 | Coverage | LOW | spec SC-005; tasks T023/T025 | "0 silent engine substitutions remain in the callers" has no explicit check. | T025 records that the role-default substitution of edit.cpp is removed and no caller substitutes an engine (search result in the evidence log). |
| C4 | Coverage | LOW | spec SC-006; tasks T026 | The MG-1010 musical baseline cases are not in the parity run. | Add `governance.r8_musical_baseline` to T026. |
| I1 | Inconsistency | LOW | spec FR-012; tasks | FR-012 (offline, Qt-free) is a constraint with no own task. | Covered by the mg_core Qt-free configure check and governance.r8_module_edges in T026; no new task. |

No constitution conflicts: Qt-free core (II), test-first with hand-written expectations (V), independent oracle (IV),
count without ranking (VI), offline (no provider) are all reflected.

## Coverage summary

| Requirement | Has task | Task IDs |
|---|---|---|
| FR-001 scope | yes | T008, T010 |
| FR-002 protected notes | yes | T008, T010 |
| FR-003 locks fail closed | yes | T008, T010, T011 |
| FR-004 collisions | yes | T013-T015 |
| FR-005 atomic | yes | T010 |
| FR-006 proposal | yes | T017-T019 |
| FR-007 determinism | yes | T005, T021 |
| FR-008 diversity | yes (after C1) | T021, T023 |
| FR-009 stored strategy | yes | T021-T023 |
| FR-010 callers | yes | T025, T026 |
| FR-011 location | yes | T011 |
| FR-012 offline | constraint | T026 |
| FR-013 layering | yes | T019, T026 |
| FR-014 independent evidence | yes | T009 |
| SC-001..SC-006 | yes | T012, T016 (+C2), T020, T024, T025 (+C3), T026 (+C4) |

## Metrics

- Requirements: 14 FR, 6 SC; tasks: 28; coverage 100% after fixes.
- Ambiguities: 0; duplications: 0; critical: 0.

## Disposition

All five findings were fixed in tasks.md in the commit following this report (C1-C4 edits; I1 note in T026).
