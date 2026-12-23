# Specification Analysis Report: MG-1421 part 1

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec SC-001, tasks T005 | The arc report lists track ids and measured flags but not energies, so "from the songs' own readings" needs a source the test controls. | Fixed in T005: the test derives the energy order from the planned ENERGY values it wrote (all songs share the same notes and velocities, so the combined energy follows the planned value; the steps 0.2/0.5/0.9 exceed the 0.05 margin after the mean of three components). |
| C1 | Coverage | LOW | SC-002 | Site count = score is checked in the test for one album only. | Accept: every order (6) under all 3 profiles of the test album, plus the one-track album. |

**Coverage**: FR-001 T002/T005; FR-002 T004/T005; FR-003..006 T003/T005; FR-007 T004 (read-only, no registry row); SC-001..004 T005. 7/7 FR and 4/4 SC covered (100%).
**Constitution**: Qt-free core (T002/T003 in mg_core), offline and deterministic, advisory only, interface regeneration (T007). No conflict.
**Metrics**: 7 requirements, 4 success criteria, 8 tasks, 0 critical, 0 ambiguity markers, 0 duplicates.
**Next**: proceed to implement.
