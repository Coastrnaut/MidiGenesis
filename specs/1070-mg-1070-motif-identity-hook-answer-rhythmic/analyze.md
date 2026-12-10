# Specification Analysis Report: MG-1070

Produced by `/speckit-analyze` (Skill tool) on 2026-12-10 over spec.md, plan.md, tasks.md, data-model.md,
contracts/motif-develop.md and the constitution, before any implementation of MG-1070.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec US2-3 vs FR-003 and Edge Cases | US2-3 says "a duration below 1 tick"; FR-003 and the edge case use the 30-tick figure minimum. | US2-3 names "below the 30-tick figure minimum (or not positive)", matching FR-003. Wording only; FR/SC unchanged. |
| I2 | Inconsistency | LOW | spec US2-1; tasks T009/T010 | US2-1 lists augmentation among relations matched to a worked table, but on the full-bar phrase every augmentation overruns. | T010 checks augmentation as the `motif.overrun` refusal and adds one augmentation table on a half-bar phrase (augment 3/2 fits). |
| C1 | Coverage | LOW | spec Edge Cases (one-note source) | No test for rhythm relations refused on a one-note source. | T010 adds it (`motif.invalid`). |
| C2 | Coverage | LOW | spec Edge Cases (key change inside the source) | No test that degrees follow the key at each onset. | T006 adds a diatonic answer over a source with a key change. |

No constitution conflicts: deterministic Qt-free core, test-first hand tables, MG-223 outputs byte-identical (FR-007,
T018), landing judged from notes (principle VI).

## Coverage summary

| Requirement | Has task | Task IDs |
|---|---|---|
| FR-001 figure from notes | yes | T004 |
| FR-002 answer | yes | T005-T007 |
| FR-003 rhythm variation | yes | T009-T012 |
| FR-004 phrase ending | yes | T014-T016 |
| FR-005 relation report | yes | T004, T006 |
| FR-006 writing via MG-1059 | yes | T006, T007 |
| FR-007 MG-223 unchanged | yes | T001, T011, T018 |
| FR-008 offline core | constraint | T020 |
| SC-001..SC-004 | yes | T006, T010, T015, T018 |

## Metrics

- Requirements: 8 FR, 4 SC; tasks: 20; coverage 100%.
- Ambiguities: 0; duplications: 0; critical: 0.

## Disposition

I1 fixed in spec.md wording (no FR/SC id change); I2, C1, C2 fixed in tasks.md, in the next commit.
