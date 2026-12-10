# Specification Analysis Report: MG-1080 (2026-12-10)

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | spec US2-2, SC-002, tasks T012 | Some records may name the run's own output paths by design (for example keep-copy indexes); the allow table only lists console output | At implement: list every by-design own-run path field found, and either make it relative to `--out` or add it to the allow table with its reason; converge records the choice |
| U2 | Underspecification | LOW | tasks T008 | The machine-metadata check reads the user and host name of the test process | Read them in memory only (never logged); this is not key material |
| C1 | Coverage | LOW | spec FR-001 | `dry-run.json` holds no provider text; no explicit task | Covered by the T012 tree scan; no change |

**Coverage summary**

| Requirement | Task IDs |
|-------------|----------|
| FR-001 | T009, T010, T012 |
| FR-002 | T003, T005, T009 |
| FR-003 | T007, T008 |
| FR-004 | T008 |
| FR-005 | T006 |
| FR-006 | T004, T005, T012 |
| FR-007 | T003, T013 |
| FR-008 | T005, T008, T012, T013 |
| SC-001..004 | T008, T012, T013, T005 |

**Constitution alignment**: no conflict. **Unmapped tasks**: none.

**Metrics**: 8 FR + 4 SC; 14 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

**Next actions**: proceed to implement after MG-1078; apply U1 at implement.
