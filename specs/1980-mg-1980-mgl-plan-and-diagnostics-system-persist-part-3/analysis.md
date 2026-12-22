# Analysis: MG-1980 (2026-12-22)

| ID | Category | Severity | Summary | Resolution |
|----|----------|----------|---------|------------|
| I1 | Inconsistency | HIGH | the final refused turn was built from `refusedMgl`, which a person's local repair (MG-624) overwrites, so the "model's rejected text" could become the person's edit | T007 builds it from the result event alone; case person_repair; data-model and spec edge case updated |
| U1 | Underspecification | MEDIUM | the "repair prompt unchanged" check relied on switching product code off in a test | T006 compares the recorded digest with one computed directly from the same payload |

Coverage: FR-001 (T003-T004, T006), FR-002 (T007), FR-003 (T005, T007), FR-004 (T003, T009), FR-005 (T006 old_events,
digest check), FR-006 (T010); SC-001 (T006, T008), SC-002 (T009), SC-003 (T006). 12 tasks. Constitution: no conflict.
Critical: 0. Open after fixes: 0.
