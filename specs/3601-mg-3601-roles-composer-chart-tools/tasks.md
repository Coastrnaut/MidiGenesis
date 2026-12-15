# Tasks: chart tools for the composer role (MG-3601)

Written after the change landed; each task is ticked with the commit that did it and the tests that show it.
Commits are on `feat/chart-roles-swap` (merge c50d9e9fa) unless noted.

- [x] T001 Spec (decisions 1-6 as Clarifications, FR-001..007, SC-001..003): 017564819
- [x] T002 [US1] chart.read and lane.info as core song tools, both bindings (FR-002, FR-003): c1bad2955;
  `test_mcp_role_tools` `composerChartTools`
- [x] T003 [US3] Composer table swap to 16 entries, other roles unchanged (FR-001): c1bad2955; `core.role_tools`,
  `test_composer_role_tools`
- [x] T004 [US1] Song-bound chart.format_preview, chart.from_score, chart.patch with bridge-filled project_id,
  workspace-only (FR-004): c1bad2955; `test_mcp_role_tools`
- [x] T005 [US2] chart.patch as a propose tool, staged result recorded as the run's staged proposal, main unchanged
  (FR-004, SC-002): c1bad2955; `test_mcp_role_tools` `composerChartTools`
- [x] T006 Statistics-only withholds the chart-text tools (FR-005): c1bad2955; oracle f9355f042; `ai.content_scope`
- [x] T007 [US3] Role subset census and generated role tool-set table regenerated with the registration (FR-006):
  c1bad2955; `governance.r6_role_subset_census`, `core.role_toolsets_doc`
- [x] T008 Pins regenerated (`goldens_update CLASS=mcp,catalogs,pins`; census count 216; MCP catalogs and tools/list
  unchanged): 7b32b94f9; `cli.r6_toolsafety_audit`
- [x] T009 Test oracles follow the swap (schema fuzz without the bridge-filled project_id, propose-only golden):
  f9355f042; `cli.r6_toolsafety_fuzz`, `core.r6_schema_fuzz`, `test_mcp_fuzz`, `core.r6_propose_only_probe`
- [x] T010 Merge main 905238a80: 159dda0a0
- [x] T011 [L1] MG-3551 plain treatment of chart.read text and names (FR-008): 05f8ee9fa; `test_mcp_role_tools`
- [x] T012 [L1, L2] Bridge plain treatment of from_score, format_preview and patch results; chart.patch offers
  scope.placement and scope.iteration; format_preview offered without input (FR-008, FR-009): 0d1b363ce;
  `test_mcp_role_tools` `composerChartTools`
- [x] T013 [L3] Propose-only probe stages a chart patch on a chart song (golden 139 steps, 27 staged, 14 approvals, no
  violations) (FR-010): 604b82146; `core.r6_propose_only_probe`, `cli.r6_toolsafety_propose_only`
- [x] T014 [L4] Spec notes for L1-L3 and FR-008..010: 5d12defd1
- [x] T015 Goldens confirmed by a clean rebuild and a normal `goldens_update` run (no diff)
- [x] T016 Id rename MG-TBD-roles to MG-3601: ea218913b (lead, batch/b7) and 3ffa3aacc (include/ and tools/;
  regenerated role-toolsets.md identical); `core.role_toolsets_doc`
- [x] T017 No live provider call anywhere: tests use direct or scripted tool calls only (FR-007)
- [x] T018 Targeted tests (role, toolsafety, census, propose_only, scope) and `ctest --preset agent-ninja-product`
  on the branch (SC-003)
