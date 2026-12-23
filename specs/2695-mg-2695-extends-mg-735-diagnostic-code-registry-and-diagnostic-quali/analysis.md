# Specification Analysis Report: MG-2695

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md FR-001, Clarifications Q2; research.md R2 | FR-001 and clarification 2 say the KEY token is quoted "as written in the source (before lowercasing)", but research R2 decides on the text spelling `mgl format` writes (mode upper-cased), because the semantic stage has no source text. The two differ only for mixed-case input (`KEY D_NoSuchMode`). | Align the spec to research: the message names the key in its text spelling as `mgl format` writes it; for the census seeds and AC-1 this equals the source. |
| U1 | Underspecification | LOW | tasks.md T013 | "fix any test that quotes an old message" does not list which; the grep in research found only resources/mgl/diagnostics.json and the census table. | Keep; T013 names each in evidence. |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | yes | T003 | |
| FR-002 | yes | T005-T010, T011 | |
| FR-003 | yes | T003-T010, T013 | census Q1/Q2/Q4 unchanged |
| FR-004 | yes | T004, T013 | |
| FR-005 | yes | T011, T014 | |
| FR-006 | yes | T013 | |
| FR-007 | yes | T002, T012 | |
| SC-001..SC-004 | yes | T011, T013, T014 | |

**Constitution Alignment Issues:** none (Qt-free core, offline, codes never renamed, goldens named).

**Unmapped Tasks:** none (T001 serves SC-001/SC-002 reporting).

**Metrics:** 7 FR + 4 SC; 14 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

## Next Actions

No critical issue. Apply I1 (spec wording) and proceed to `/speckit-implement`.
