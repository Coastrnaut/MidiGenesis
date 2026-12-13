# Specification Analysis Report: MG-3538

Run on 2026-12-12 over spec.md, plan.md and tasks.md. Fixes were made at once.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| A1 | Conflict | HIGH | spec Edge Cases, MG-3540 | 32 pitched layers do not compile today | Said in Clarifications; the limit belongs to MG-3540 |
| A2 | Coverage | MEDIUM | FR-009 | `song status` finds a song by its brief hash, so it needs the number too | `--layers` there as well |
| A3 | Ambiguity | MEDIUM | FR-005 | Whose limit wins? | The connection's; the program only warns |
| A4 | Coverage | HIGH | FR-011 | The prompt alone is not enough: lint and hard gate would report the low notes | Both use the low tuned instruments |

FR-010: T003. FR-011, SC-004: T011. FR-012: T012.
FR-001, FR-004: T001, T002. FR-002, FR-003, FR-005: T001, T003, T004. FR-006: T006, T008. FR-007: T004. FR-008: T005. FR-009: T006 to T008.
Constitution: no conflict. Coverage 100%, open critical 0. Next: implement.
