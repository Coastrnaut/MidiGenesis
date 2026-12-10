# Specification Analysis Report: MG-1071

Produced by `/speckit-analyze` (Skill tool) on 2026-12-10 over spec.md, plan.md, tasks.md, data-model.md,
contracts/motif-import-fold-relation.md and the constitution, before any implementation of MG-1071.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec FR-004, US2-2; plan design 3; MG-1070 AnswerSpec | "Hard register" has no field: MG-1070's `AnswerSpec` has low/high and `allowOctave` only. | Plan states: a hard register is `allowOctave = false` with the requested low/high, so `motif.range` is the refusal; T008 uses exactly that. |
| U2 | Underspecification | LOW | plan design 4; spec FR-005 | Equal length of the pair needs the variation to fill the same span as the source; not stated. | Plan: both files are source + (source or variation) laid out over two equal spans; a variation that does not fit the span is refused by MG-1070 first. |
| I1 | Inconsistency | LOW | spec FR-003 vs FR-001 | FR-003 forbids source pitch lists in reports while FR-001's refusal lists each voice's pitch range. | Consistent: a range (low-high) and a count are not a pitch list; recorded here, no change. |
| C1 | Coverage | LOW | tasks T013 | Fixture updates are conditional ("only if they list the vary output schema"). | Kept conditional; T013 records in the evidence log which fixtures were checked and whether they changed. |

No constitution conflicts: no fabricated listening (AC06 `manual`, principle VI), privacy and study ineligibility
(FR-003), offline Qt-free core with the MCP tool in its library (FR-008), defaults byte-identical (FR-006/FR-007).

## Coverage summary

| Requirement | Has task | Task IDs |
|---|---|---|
| FR-001 imported selection | yes | T003, T005, T006 |
| FR-002 develop around hook | yes | T005 |
| FR-003 privacy | yes | T005 |
| FR-004 conflict | yes | T008, T009 (+U1) |
| FR-005 audition pair | yes | T015, T016 (+U2) |
| FR-006 melody relation | yes | T011-T014 |
| FR-007 MGL fold diagnostic | yes | T018-T022 |
| FR-008 offline core | constraint | T024 |
| FR-009 independent reading | yes | T004 |
| SC-001..SC-005 | yes | T005, T008, T015, T011, T018 |

## Metrics

- Requirements: 9 FR, 5 SC; tasks: 24; coverage 100%.
- Ambiguities: 0; duplications: 0; critical: 0.

## Disposition

U1 and U2 fixed as plan wording (no FR/SC change); C1 fixed in tasks.md; I1 recorded, no change. Next commit.
