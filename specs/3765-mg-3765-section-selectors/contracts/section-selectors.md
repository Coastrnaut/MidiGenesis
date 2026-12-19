# Contract: section selectors (MG-3765)

| Input | Planted chart result |
|---|---|
| `--section 9` | section 9 (unchanged) |
| `--section refrain[last]` | 9 (Refrain 4) |
| `--section refrain[2]` | 5 (Refrain 2) |
| `--section verse[1]` | 2 (Verse 1) |
| `--section Bridge` / `bridge` | 6 |
| `--section refrain` | exit 2, `chart.extract.section`, 4 matches, use `refrain[last]` or `refrain[N]` |
| `--section refrain[5]`, `chorus[last]`, `refrain[0]`, `refrain[x]` | exit 2, `chart.extract.section` |
| MCP chart.extract `section_selector: "refrain[last]"` | same request as `section: 9` |
