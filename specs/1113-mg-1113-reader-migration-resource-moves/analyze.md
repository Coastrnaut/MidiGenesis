# Specification Analysis Report: MG-1113 (speckit-analyze, 2026-12-10, read-only over spec/plan/tasks)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| S1 | Scope | MEDIUM | spec FR-004; plan Scale | About 1,520 rows over 5+ waves is far over the 3 h feature limit of cycle-time rule 7; the spec splits into waves but the ledger has one id. | Lead decision at implement: keep one id with gated waves (each at most 3 h), or allocate sub-ids (for example MG-1113a..e) in the amendment window; no FR/SC change either way. |
| I1 | Inconsistency | LOW | spec Clarifications (wave order W1..W5) vs tasks (W4 in US1 before W3 in US2) | Tasks group waves by story, so W4 is listed before W3. | Execution order follows the Implementation strategy (largest first); listing order is not a dependency. |
| U1 | Underspecification | LOW | plan W1 | Whether `src/analysis/metric_registry.cpp` and `src/generators/genre_profiles.cpp` read research files at run time or only cite them is decided at T002. | Accept; T002 inventory decides; product outputs stay byte-identical (FR-005). |
| D1 | Dependency | LOW | tasks T010, T011 | MG-1100 (manual volumes) consumes the manual queue but is not a predecessor. | None: the queue is a hand-off record; no page is deleted here. |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 | yes | T005, T006, T007 |
| FR-001a | yes | T004 |
| FR-002 | yes | T005-T007, T009, T010 |
| FR-003 | yes | T009, T010, T011 |
| FR-004 | yes | T002 |
| FR-005 | yes | T012 |
| FR-006 | yes | T014 |
| FR-007 | yes | T003, T008 |
| FR-008 | yes | T008 |
| FR-009 | yes | T014 |
| FR-010 | yes | T003, T008, T012 |
| FR-011 | yes | T013 |
| SC-001..SC-005 | yes | T003, T008, T012 |

**Constitution alignment**: no issues.
**Unmapped tasks**: none (T001 start condition, T015 hand-back).

**Metrics**: 12 FR + 5 SC; 15 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0.

**Next actions**: no critical issue; S1 is a lead allocation choice before implement. Implement waits for the start
condition and the predecessors.
