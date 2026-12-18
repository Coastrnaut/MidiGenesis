# Analysis: MG-3585 (2026-12-18)

| ID | Severity | Finding | Resolution |
|---|---|---|---|
| A1 | LOW | US2 scenario 3 lists a wrong supersedes digest; FR-005 plants it through a changed MG-769 byte | equivalent: the same field fails |
| A2 | LOW | SC-003 (under 30 s) has no task of its own | measured in T004 (0.2 s and 0.5 s) |

Coverage: FR-001..FR-005 -> T001..T003; SC-001..SC-003 -> T004 (100%). Constitution: pass (read-only, no Python,
holdout never read). Critical: 0.
