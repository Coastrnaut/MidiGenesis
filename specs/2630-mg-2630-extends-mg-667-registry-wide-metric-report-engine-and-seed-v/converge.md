# Converge draft (writer): MG-2630 (first look by the group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): tasks_appended (T023 gap: MG-502 sample statement not reached; T024 plants). Open from before: T014, T022 (build
and targeted run); T021's generated lists belong to the joiner. Nothing built or run yet on this commit.

| Item | Entry point, input -> visible result (stored: nothing; every row read-only, offline) | Code | Test |
|---|---|---|---|
| FR-001..003, SC-001 | `studio analyze seeds-compare --spec A.mgl --against B.mgl --n 3 --json` -> one row per registered metric | studio_commands.cpp:226 -> studio_analyze_seeds.cpp:220 -> registry_report.cpp seedComparison/seedComparisonToJson | cli.r8_357_analyze_seeds_compare (golden analyze_seeds_compare_pop_n3.json, rerun), backlog.r8_357.ac01 |
| FR-002, SC-002 | same, unknown values null | registry_report.cpp; leap_response.cpp:21 optNumber | backlog.r8_357.ac01/ac02; plant planted-2630-unknown-zero.patch |
| FR-004, SC-006 | `studio analyze seeds` unchanged | studio_analyze_seeds.cpp (old row) | cli.r6_studio_analyze_seeds, core.r6_registry_report, core.r6_seed_variance |
| FR-005 MCP | MCP tool `evaluate.compare` -> `sample` | evaluation_tools.cpp:684 | backlog.r8_357.ac01 (through the tool registry); plant planted-2630-sample-spread.patch (seeds-compare side) |
| FR-005 role tool | role tool `evaluate_compare` in a durable critique -> `sample` | durable_critique.cpp:776 | backlog.r8_357.ac01 |
| FR-005 MG-502 comparison | NOT REACHED: compare_metrics.cpp:432 is called only by seed_comparison_check.cpp:168; the compare metrics panel does not show it | GAP (T023) | backlog.r8_357.ac01 (unit only) |
| FR-006, SC-003 | earlier fields unchanged | sample kept apart | backlog.r8_357.ac01 |
| FR-007..010, SC-004, SC-005 | `studio analyze leaps --input SONG --json` -> leaps, rules, shares | studio_commands.cpp:227 -> studio_analyze_leaps.cpp:60 -> leap_response.cpp | cli.r8_357_analyze_leaps (golden), backlog.r8_357.ac02 (shares = registry on reference songs); plant planted-2630-late-fill.patch |
| FR-011 offline, no path | | no provider in these units | cli.r8_357_analyze_* (no directory path in output) |
| FR-012 | registry report engine only path | | core.r6_registry_report |
