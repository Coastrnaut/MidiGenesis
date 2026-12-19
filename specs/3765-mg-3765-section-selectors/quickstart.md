# Quickstart: MG-3765

```sh
midigenesis chart-extract CHART --dialect funk --section "refrain[last]" --lane BASS --boundary-policy preserve
midigenesis chart-extract CHART --dialect funk --section "refrain[5]" --lane BASS   # exit 2
ctest --preset agent-ninja-release -R "cli.section_selectors|mcp.chart_cli_parity"
```
