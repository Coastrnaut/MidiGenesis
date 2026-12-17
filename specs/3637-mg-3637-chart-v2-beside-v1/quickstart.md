# Quickstart: validate MG-3637

1. Build Release through the build token (agent-ninja-release preset).
2. `ctest --preset agent-ninja-release -R "chart_analysis"`: the v1 golden (report without O unchanged), the v2 cap,
   the frozen bands, the sparse-lane report and the definition hash pass.
3. Run the CLI and MCP suites touched by the new input (`-R "^(cli|mcp)\."` subsets named in tasks.md).
4. By hand: `studio chart analyze cand.txt --dialect funk --weights funk --original o.txt --json` prints `chart_v2` with
   `version` `mg.chart.v2/1` and the definition hash above; without `--original` there is no `chart_v2`.
5. Do not run it on the 200 private titles; that run follows the gate.
