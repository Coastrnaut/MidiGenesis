# Contract: role run report (Qt-free, `midigenesis/orchestration/role_run_report.h`)

Result fields of `real_validation aisong` (developer tool, mocks in tests): `generation.role_summary` (RoleRunSummary) and
`generation.work` (WorkRecord), added next to the MG-1141 fields. Refusal codes of the comparison: `orch.compare.request_differs`,
`orch.compare.same_limit`, `orch.compare.bad_limit` (a limit below 1).
