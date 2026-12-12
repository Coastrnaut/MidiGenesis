# Specification Analysis Report: MG-1271

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Assumption | MEDIUM | spec.md Assumptions | AC-1 is met under the new `position` mode; today's default stays `name`, so a plain rename still reseeds until the default is switched | Keep (fixture-hash rule); report the default switch as a follow-up decision for the lead |
| U1 | Underspecification | LOW | tasks T004 | Other name-dependent compile behaviour (if any) would surface only when the check runs | The check compares full SMF bytes, so any remaining name dependence fails it |

## Coverage

| Requirement | Has task? | Tasks |
|-------------|-----------|-------|
| FR-001 key modes | yes | T001, T002 |
| FR-002 rename stable | yes | T003, T004 |
| FR-003 one-cell edit | yes | T005 |
| FR-004 all per-cell steps | yes | T003 |
| FR-005 canonical MIDI | yes | T004 |
| SC-001..SC-003 | yes | T004, T005, T007 |

Constitution: no conflicts (fixture hashes preserved; Qt-free). Unmapped tasks: none.

Metrics: 5 FR + 3 SC, 7 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

Next actions: proceed to implement.
