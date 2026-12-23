# Specification Analysis Report: MG-2938

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| I1 | Inconsistency | MEDIUM | spec.md Clarifications Q3; contracts/album-draft-review.md | `album check` returns `result.order` as the arc report object, so its track order is `result.order.tracks[].track`, not `result.order.order` | Name `result.order.tracks[].track` in Q3, the contract and T006 |
| U1 | Underspecification | LOW | spec.md Clarifications Q1; tasks T002 | "main's head" source: `info --json` gives `branches[]` with `name` and `head`; the main row is `name == "main"` | Name the field in Q1 and T002 |
| U2 | Underspecification | LOW | data-model.md | `tracks[].branch` is the branch id (string or null) | Say so in data-model.md |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 | Yes | T005 | |
| FR-002 | Yes | T006 | I1 |
| FR-003 | Yes | T007 | |
| FR-004 | Yes | T002, T008 | U1 |
| FR-005 | Yes | T009 | |
| FR-006 | Yes | T008 | |
| FR-007 | Yes | T004, T010 | offline provider |
| SC-001..SC-004 | Yes | T005-T009 | |

**Constitution Alignment Issues:** none (offline, no product change, no promotion).

**Unmapped Tasks:** none (T001, T003 are setup).

**Metrics:** 7 FR, 4 SC, 10 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

## Next Actions

No CRITICAL or HIGH issue. Apply I1, U1 and U2 (wording of field names) before implement; proceed to `/speckit-implement`.
