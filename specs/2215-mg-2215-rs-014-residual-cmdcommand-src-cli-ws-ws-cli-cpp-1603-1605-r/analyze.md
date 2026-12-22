# Specification Analysis Report: MG-2215

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | tasks.md T007 | The acceptance test for `studio --project` must show the store is not opened before the read; head/version count unchanged is the observable proxy | Keep the head + version-count assertion; the request is read before the song opens in studio_core.cpp (read at the request block, before the host opens the project) |
| C1 | Coverage | LOW | spec.md SC-002 | The 30-40 s window is tested only through the Qt-free core host; the ws host shares the same helper and mapping | Accept: same helper, same mapping table (studio::exitCodeFor); T007 covers the ws routes for size |
| I1 | Inconsistency | LOW | plan.md vs tasks.md | plan lists the helper symbols in the header; T004 places the timeout text "next to the helper" | Keep the text as a constant in studio_request_read.h so both call sites share it |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 size stop | Yes | T003, T005, T006, T007, T010 | |
| FR-002 time stop | Yes | T003, T008, T010 | |
| FR-003 both routes | Yes | T005, T006, T007 | |
| FR-004 nothing opened first | Yes | T005, T006, T007 | head/version count |
| FR-005 code + docs | Yes | T008, T011 | |
| FR-006 unchanged otherwise | Yes | T013 | existing envelope/exit tests |
| FR-007 prompt exit | Yes | T009 | |
| FR-008 discard partial | Yes | T003, T010 | empty text on refusal |
| SC-001 | Yes | T007 | under 5 s |
| SC-002 | Yes | T010 | 30-40 s |
| SC-003 | Yes | T007 | |
| SC-004 | Yes | T013 | |

**Constitution Alignment Issues:** none (helper is Qt-free; no network; no musical output changes).

**Unmapped Tasks:** T001 (setup check), T012 (governance rows), both cross-cutting.

**Metrics:** Requirements 12 (8 FR + 4 SC); Tasks 13; Coverage 100%; Ambiguity 0; Duplication 0; Critical 0.

## Next Actions

No CRITICAL or HIGH issues: proceed to `/speckit-implement`. Apply I1 during T002/T004 (constant in the header).
