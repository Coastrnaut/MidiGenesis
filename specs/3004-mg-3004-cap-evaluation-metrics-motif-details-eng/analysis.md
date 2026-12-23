# Specification Analysis Report: MG-3004

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Coverage | MEDIUM | spec.md FR-005; tasks.md T011, T013 | The studio refusal codes (studio.usage.params for `start` without `track` or malformed values, studio.usage.start for no note) are only planned in T013; T011 checks the core errors, and no test runs the command with a bad `start`. | Add the refusals to the `cli.studio_melody_motifs_details` script (MG-3004b part). |
| F2 | Underspecification | LOW | tasks.md T012 | Beats in halves: the tick of beat 4.5 uses `ticksPerBeat(bar-1)`, which is the denominator note; fine for 4/4, but the spec does not say what a beat is in 6/8. | State in T012 that a beat is the metre's denominator note (as `TimeMap::ticksPerBeat`), as the report's positions count it. |
| F3 | Inconsistency | LOW | data-model.md vs spec.md FR-003 | data-model gives "BEAT >= 1 in halves"; the spec does not mention halves only. | Keep data-model (halves only) and add "in halves" to FR-003 for one reading. |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T004, T005, T007 |
| FR-002 | yes | T005, T006, T007 |
| FR-003 | yes | T011, T012, T013 |
| FR-004 | yes | T004, T011 |
| FR-005 | yes | T011, T013 (+F1) |
| FR-006 | yes | T006, T007, T009 |
| FR-007 | yes | T008, T009 |
| FR-008 | yes | T005, T007, T016 |
| FR-009 | yes | T014 |
| FR-010 | yes | T016 |
| SC-001 | yes | T005, T008, T011 |
| SC-002 | yes | T014 |
| SC-003 | yes | T016 (existing tests in the regex) |

**Constitution alignment**: no conflict (mg_core stays Qt-free and I/O-free; offline).
**Unmapped tasks**: none.
**Metrics**: 10 FR + 3 SC; 16 tasks; coverage 100%; ambiguity 1; duplication 0; critical 0.

**Resolution**: F1-F3 fixed in the commit that adds this report.
