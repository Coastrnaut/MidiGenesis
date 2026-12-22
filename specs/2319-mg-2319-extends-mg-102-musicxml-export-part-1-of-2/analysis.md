# Specification Analysis Report: MG-2319

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | tasks.md T018, plan.md | The ws CLI target is named `mg_ws` in T018; the real target is `midigenesis_ws` | Use `midigenesis_ws` when building (fixed at implement) |
| C1 | Coverage | LOW | spec.md FR-008 / Edge Cases, tasks.md T015 | The "file inside the song folder" refusal is existing MG-1392 CLI behaviour and is not re-tested | Keep; it is unchanged code |
| C2 | Coverage | LOW | tasks.md T014 | The `ws reimport` text line change has no own test | Covered by reading the code; ac04 holds the service result |
| A1 | Ambiguity | LOW | spec.md SC-001 | "100% of exports" relies on every export path writing the block; the album export passes no song | Plan states the album path stops at `structure`; acceptable |

**Coverage Summary**

| Requirement | Has Task? | Task IDs |
|-------------|-----------|----------|
| FR-001, FR-002 | yes | T003, T004, T005 |
| FR-003, FR-004, FR-005 | yes | T007, T008, T009 |
| FR-006 | yes | T010, T011 |
| FR-007, FR-008 | yes | T012..T015 |
| FR-009 | yes | T002, T019 |
| FR-010 | yes | T017 |
| FR-011 | yes | T001, T005, T009, T011, T015, T016, T018 |
| SC-001..SC-005 | yes | T005, T009, T011, T015, T017, T019 |

**Constitution alignment**: no issue (Qt-free core, offline, MIDI writer untouched, honest schema statement).

**Unmapped tasks**: none (T006 serves FR-001's golden).

**Metrics**: 11 requirements, 5 success criteria, 19 tasks, coverage 100%, ambiguity 1, duplication 0, critical 0.

**Next actions**: no critical issue; proceed to implement, building `midigenesis_ws`.
