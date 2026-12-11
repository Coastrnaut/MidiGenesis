# Specification Analysis Report: MG-1061

Produced by `/speckit-analyze` (Skill tool) on 2026-12-10 over spec.md, plan.md, tasks.md, data-model.md, contracts/
and the constitution, before any implementation of MG-1061.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec Edge Cases (drums); tasks | "Drums tracks: harmonic context is not applied; rhythm context is" has no task or test. | T008 skips the retarget for drum tracks; T014 adds a drums case (no retarget, pickup rule applied). |
| I1 | Inconsistency | LOW | plan.md design 3; spec Edge Cases | Plan takes the beat length from the signature at b; the spec edge case takes it at each position (the last beat lies before b). | Plan uses the signature at the last-beat position. |
| C2 | Coverage | LOW | spec Edge Cases (locked/unlocked chords read alike; target skipped on range or collision) | `target_skipped` has no explicit test case. | T005 adds a range-blocked retarget case reporting `target_skipped`. |

No constitution conflicts: read-only context, Qt-free and offline (FR-007), descriptive diagnostics with no score or
winner (FR-005, principle VI), default-off parity (FR-006/SC-004) with a hash check.

## Coverage summary

| Requirement | Has task | Task IDs |
|---|---|---|
| FR-001 read-only context | yes | T002, T006, T014 |
| FR-002 two arms | yes | T008, T011 (+C1) |
| FR-003 harmonic diagnostic | yes | T005, T007 |
| FR-004 rhythm diagnostic | yes | T010, T012 |
| FR-005 no claim | yes | T005 |
| FR-006 determinism/parity | yes | T017 |
| FR-007 offline core | constraint | T019 |
| FR-008 option off by default | yes | T003, T008 |
| SC-001..SC-004 | yes | T005, T010, T014, T017 |

## Metrics

- Requirements: 8 FR, 4 SC; tasks: 19; coverage 100%.
- Ambiguities: 0; duplications: 0; critical: 0.

## Disposition

C1, C2 fixed in tasks.md; I1 fixed as a plan wording edit (no FR/SC change), in the next commit.
