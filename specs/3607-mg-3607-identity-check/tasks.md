# MG-3607 tasks

- [x] T001 Core: anchors file reader and identity judgement in include/midigenesis/mgl/chart_identity.h and src/mgl/chart_identity.cpp (FR-1 to FR-9).
- [x] T002 [US1] CLI `midigenesis chart check --identity` in src/cli/chart_identity_cli.cpp, wired in src/cli/main.cpp and src/CMakeLists.txt.
- [x] T003 [US5] MCP tool chart.identity_check in src/mcp/tools/mgl_tools.cpp (FR-10).
- [x] T004 Decisions 111, 112 and 114: hook and answer interval sequences and doublings, half-step backing re-pitch in key and chord, onset nudges up to 15 ms, in src/mgl/chart_identity.cpp.
- [x] T005 [P] Core and MCP tests in tests/mgl/chart_identity_check.cpp; CLI acceptance in tests/cli/chart_identity.cmake with fixtures in tests/fixtures/chart/identity/.
- [x] T006 Build, run core.chart_identity, mcp.chart_identity, cli.chart_identity, the CLI and MCP suites and agent-ninja-product; regenerate the MCP tool catalogue.
- [x] T007 Local check only (not committed): Music's 129-s002..s005 and 103-s003 fail on the hook rule. Read under decision 128 as "the hook check reports failure"; see amendments/001.md.
