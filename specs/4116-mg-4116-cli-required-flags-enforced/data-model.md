# Data model: MG-4116

- **CliOptionalSupport** (existing, mg::ai): `maxTurns`, `effort`, `effortLevels`; new `helpRead` (bool: a help text was
  read and checked) and `missingRequired` (names of absent required flags, table order).
- **Flag table** (existing, MG-1205): 16 required, 2 optional, 1 forbidden rows; unchanged. Tool-only rows:
  `--mcp-config`, `--allowedTools`.
- **Refusal**: code `cli.flags_missing`; message names each missing flag in table order, or says the help could not be
  read, and ends "nothing was sent" (contracts/refusal.md).
