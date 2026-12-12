# Data Model: MG-1209

## CliPreflight
| field | meaning |
|---|---|
| ok | true when no API-key variable is present |
| failure | cli.api_key_env (policy refused) or cli.binary_unreadable |
| authMode | "subscription (no API-key variables set)" when ok, else "" |
| offending | sorted variable names (never values) |
| cliVersion, binarySha256 | as given |
| logLine | `claude-cli preflight: auth=<mode>; cli_version=<text>; binary_sha256=<hex>; api_key_variables=none` |

## CliRunResult additions
authMode, binarySha256, preflightLog.
