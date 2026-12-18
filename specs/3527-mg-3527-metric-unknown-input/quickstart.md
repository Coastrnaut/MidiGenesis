# Quickstart: verify MG-3527

1. At the base revision, before any engine edit, record the chart scorer outputs (`core.chart_bytes_mg3527
   --record`). Commit the recording.
2. Build (agent-ninja-release, through the build token).
3. Run `ctest -R "metric_unknown_inputs|chart_bytes_mg3527|diversity_descriptor_rule"`. All must pass, and the chart
   bytes must match. On a mismatch, stop and report to the lead.
4. Run the metric, chart, evaluation, MCP and evolution suites, and `ctest --preset agent-ninja-product`. List every
   golden that moved, with its reason, in tasks.md.
