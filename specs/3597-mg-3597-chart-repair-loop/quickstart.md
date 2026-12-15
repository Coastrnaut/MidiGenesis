# Quickstart (MG-3597)

Build Release, then `ctest --preset agent-ninja-release -R "chart_patch|chart_repair"`: `core.chart_repair_loop`
covers the events, the open send and its close, the budget and the three revision cases; `core.chart_patch` covers L;
`cli.studio.chart_patch` covers the studio options over captured replies.
