# Quickstart: MG-872
`ctest --preset agent-ninja-release -R "^(cli\.r6_studio_keys|cli\.r6_studio_keys_redaction|gui\.r6_keys_panel)$"` → 3/3.
Manual: `echo <fake key> | midigenesis_ws studio keys add k1 --key-from stdin --ledger <scratch>/ledger.json --json`.
