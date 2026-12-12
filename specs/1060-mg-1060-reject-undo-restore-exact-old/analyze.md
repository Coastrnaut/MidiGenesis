# Specification Analysis Report: MG-1060

Produced by `/speckit-analyze` (Skill tool) on 2026-12-10 over spec.md, plan.md, tasks.md, data-model.md, contracts/
and the constitution, before any implementation of MG-1060.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec FR-001; data-model.md; tasks T002 | FR-001 says each proposal keeps its seed, but MG-1059's `ScopedProposal` carries no seed and the ProposalSet entry does not name one. | ProposalSet entries store the seed given to `add` (T002/T006). |
| C1 | Coverage | MEDIUM | spec FR-007; tasks T011 | "drum tracks stay on the percussion channel" and "use the song's time map" have no check in the oracle driver. | T011 also requires the new Drums tuples on channel 10 (index 9) and the exported tempo/meter equal to the import. |
| C2 | Coverage | LOW | spec FR-002; tasks T005 | "no undo step" is not checked separately from the version count. | T005 also records that undo is not available after reject-all and after the stop case. |
| I1 | Inconsistency | LOW | plan.md design 2 | Mentions `EditAutosave` preview calls that the design does not use. | Wording only; the tests never call the studio preview path. No change to FR/SC. |

No constitution conflicts (Qt-free core, offline, independent oracle, test-first).

## Coverage summary

| Requirement | Has task | Task IDs |
|---|---|---|
| FR-001 proposal set | yes | T002, T006 (+U1) |
| FR-002 audition/reject | yes | T005, T006 (+C2) |
| FR-003 accept | yes | T008, T009 |
| FR-004 undo exactness | yes | T008 |
| FR-005 no partial edit | yes | T005 |
| FR-006 canonical hash | yes | T004 (MG-1059 hash over all tracks) |
| FR-007 imported idea | yes | T011, T012 (+C1) |
| FR-008 provenance/eligibility | yes | T012, T013 |
| FR-009 offline | constraint | T016 |
| FR-010 independent reading | yes | T011 |
| SC-001..SC-006 | yes | T005, T008, T011, T012 |

## Metrics

- Requirements: 10 FR, 6 SC; tasks: 16; coverage 100%.
- Ambiguities: 0; duplications: 0; critical: 0.

## Disposition

U1, C1 and C2 fixed in tasks.md and data-model.md in the next commit; I1 fixed as a plan wording edit (no FR/SC change).
