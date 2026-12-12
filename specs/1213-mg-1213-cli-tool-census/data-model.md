# Data model: MG-1213

- **CensusInput**: `apiTools` (ToolDefinition list), `bridgeTools` (Json list of tools/list entries), `cliOffered`
  (optional name list), `used` (name list, host order), `mock` (bool).
- **Census record**: see contracts/census.md. `pass` = no extra, missing, changed, duplicate, cli_unexpected or
  used_not_offered entries.
