# MG-2441 test evidence (slot 6, branch feat/r7-g047-mgl)

Release build `agent-ninja-release`, through the test token:

- backlog.r8_168.ac01 (new, mg_core_tests studio_plan_section_lengths_mg2441_check): passed. With no plan, an attached plan, or a detached plan whose lengths all match, the output has no new fields. After A 4->6 and B 4->2 (C moved, D added), it lists exactly A and B and gives the updated plan text. The reference plan, the version count and the reason "manual edit: nudge" are unchanged.
- Planted fault: the MG-328 view (new fields cleared) fails the scenario check (scenarioFailures > 0).
- core.workspace_plan_bridge_standalone, core.r6_studio_plan_apply, mgl.decompile.plan_level_roundtrip: passed.
- Studio CLI suite `^cli\.studio.*$` (31 tests including cli.studio_client_cli_parity shards): passed.
- governance.interface_index, governance.r6_test_honesty, governance.gate_core_step_dropped_list: passed (core-step row added for backlog.r8_168.ac01).
No golden file changed. Shared change: src/cli/studio/studio_plan.cpp cmdPlanShow only.
