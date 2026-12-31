# Quickstart: MG-4643

After a Release build:

```text
ctest --preset agent-ninja-release -R "^(test_ws_cli_audit_chain|backlog.cap_0262.ac01_audit_chain_detects_edit|core.mg4207_.*)$"
```

Expected: all pass. The test edits copies of a real song file with SQL, as an outside tool would, and runs
`midigenesis_ws validate` on them. Results by case: [contracts/audit-chain-witness.md](contracts/audit-chain-witness.md).

By hand, on a copy of a song: remove the last row of `provider_audit` with a database tool and run
`midigenesis_ws validate DIR`: exit code 5 and `audit chain: broken at row N (row_missing)`.
