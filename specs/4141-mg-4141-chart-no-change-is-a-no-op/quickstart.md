# Quickstart: MG-4141

After the combined build:
`ctest --preset agent-ninja-release -R "^(cli\.(write_noop_overlap|chart_noop_receipt|cli_faults_bytes|chart_edit_trace|help_output)|mcp\.(chart_noop|chart_cli_parity))$"`.
Expected: each prints its OK line; with the fb5dd0b012 binaries the new cases fail (receipt hashes, chart.write.size,
chart.write.overlap on a no-op, MCP source not the parent).
