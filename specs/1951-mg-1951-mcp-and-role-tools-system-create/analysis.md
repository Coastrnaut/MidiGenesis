# Analysis: MG-1951 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | LOW | plan.md Summary, T001 | The existing helper ties "private" to ttlMs 0 (personal resources); the song host's list needs "private" with ttlMs 3600000 | T001 passes the scope separately from the ttl (a small overload), so the resources rule is unchanged |
| C1 | Coverage | LOW | FR-003 | Legacy byte-identity is shown by the legacy interop golden staying unchanged, not only by the new test | T004 review: legacy_2025-11-25 and noise goldens must not change |

Coverage: FR-001 T001-T002; FR-002 T001-T002; FR-003 T002, T004; FR-004 T004. 4 of 4, 6 tasks. Constitution: no conflict. Critical 0.
