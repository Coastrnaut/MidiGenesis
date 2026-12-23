# Contract: mg_ledger reference (MG-2151)

```text
mg_ledger reference add ID --kind K --title T --licence L --from F --on YYYY-MM-DD --by ACTOR --licence-source S
mg_ledger reference relabel ID --licence L --from F --on YYYY-MM-DD --by ACTOR --licence-source S
mg_ledger reference list [--json]
```

Exit 0 on success; exit 2 with one of: ledger.reference.origin_missing (names the field), ledger.reference.duplicate,
ledger.reference.unknown, ledger.reference.forbidden_path, ledger.reference.kind. A refusal leaves the ledger byte-identical.
`validate` adds one message per incomplete stored reference or label (names id, label index, field); none when the block is absent.
