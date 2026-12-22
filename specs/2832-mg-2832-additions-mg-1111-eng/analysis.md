# Specification Analysis Report: MG-2832

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | LOW | spec.md FR-005 | The unknown-token refusal code is not named; only the exit code. | Assert exit 2 and print the code; the code text belongs to MG-1111's commands. |
| C1 | Coverage | LOW | spec.md FR-002, tasks.md T004 | `album check` may not list per-track versions; FR-002 asks for versions from duplicates and the token from check. | In T004 compare versions where the command lists them (duplicates), token for both. |

**Coverage Summary Table:**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 separate processes, offline | yes | T002, T004 | |
| FR-002 later commands read T1 | yes | T004 | see C1 |
| FR-003 copy answers the same | yes | T005 | |
| FR-004 second run keeps T1 | yes | T006 | |
| FR-005 unknown token | yes | T005 | |
| FR-006 no product change | yes | T007 | |
| SC-001..SC-003 | yes | T004-T006 | |

**Constitution Alignment Issues:** none.

**Unmapped Tasks:** T001, T008 (RESUME bookkeeping).

**Metrics:** 6 FR + 3 SC; 8 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0.

**Next Actions:** LOW only; proceed to `/speckit-implement`.

## Implementation note (2026-12-22)

The first run showed `album check` and `album export` take `--album-revision TOKEN`; only `album duplicates` takes
`--album`. The spec, plan, tasks and test now name each command's own option (wording only; FR/SC ids unchanged).
