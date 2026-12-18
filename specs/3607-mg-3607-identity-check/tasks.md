# MG-3607 tasks

- [x] T001 Core: anchors file reader and identity judgement in include/midigenesis/mgl/chart_identity.h and src/mgl/chart_identity.cpp (FR-1 to FR-9).
- [x] T002 [US1] CLI `midigenesis chart check --identity` in src/cli/chart_identity_cli.cpp, wired in src/cli/main.cpp and src/CMakeLists.txt.
- [x] T003 [US5] MCP tool chart.identity_check in src/mcp/tools/mgl_tools.cpp (FR-10).
- [x] T004 Decisions 111, 112 and 114: hook and answer interval sequences and doublings, half-step backing re-pitch in key and chord, onset nudges up to 15 ms, in src/mgl/chart_identity.cpp.
- [x] T005 [P] Core and MCP tests in tests/mgl/chart_identity_check.cpp; CLI acceptance in tests/cli/chart_identity.cmake with fixtures in tests/fixtures/chart/identity/.
- [x] T006 Build, run core.chart_identity, mcp.chart_identity, cli.chart_identity, the CLI and MCP suites and agent-ninja-product; regenerate the MCP tool catalogue.
- [x] T007 Local check only (not committed): Music's 129-s002..s005 and 103-s003 fail on the hook rule. Read under decision 128 as "the hook check reports failure"; see amendments/001.md.

## Phase 2: Convergence (spec set backfill, 2026-12-18)

- [x] T008 Trace FR-17 (decision 127 riffs: contour, repeat consistency, octave; riffs required with backing_repitch) to src/mgl/chart_identity.cpp (riff_* rules) and tests/mgl/chart_identity_check.cpp (riff cases) per FR-17 (partial: traceability only, verified 2026-12-18)
- [x] T009 Trace FR-18 doubling layers (role doubling with doubles, octave relation, hook.doubling_changed) to src/mgl/chart_identity.cpp and the doubling-layer case in tests/mgl/chart_identity_check.cpp per FR-18 (partial: traceability only, verified 2026-12-18)
- [x] T010 Trace the decision-128 verdict (blocking attacks and denominators, report_only for the rest, rules mgchart-identity/2) to src/mgl/chart_identity.cpp and the verdict view in tests/mgl/chart_identity_check.cpp per spec decision-128 block (partial: traceability only, verified 2026-12-18)
- [x] T011 Add a core case in tests/mgl/chart_identity_check.cpp where the scored metric set changes (exit 5, first_failure check denominators, kind metric_set_changed) and one where a side cannot be measured (unknown) per SC-13 (partial)
- [x] T012 Add a core case in tests/mgl/chart_identity_check.cpp with a phrase of role quote whose interval changes (hook.interval_changed reported) per FR-18 (partial)

Evidence T011/T012 (2026-12-18, test code only, tests/mgl/chart_identity_check.cpp): a program change on the lead
(report-only control) changes the scored metric set -> fail, exit 5, first_failure denominators/metric_set_changed with
attacks pass; an unreadable candidate -> unknown, exit 7, denominators unknown and listed; a role quote phrase in the
Bass lane -> hook.interval_changed reported (quote 1, +7 to +8), verdict pass. Release build; chart_identity tests
(core, cli, mcp) 3/3; agent-ninja-product 2394/2394. No product bug found.
