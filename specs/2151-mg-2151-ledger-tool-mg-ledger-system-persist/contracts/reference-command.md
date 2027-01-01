# Contract: mg_ledger reference (MG-2151)

```text
mg_ledger reference add ID --kind K --title T --licence L --from F --how H --on YYYY-MM-DD --by ACTOR --licence-source S
mg_ledger reference relabel ID --licence L --from F --how H --on YYYY-MM-DD --by ACTOR --licence-source S
mg_ledger reference list [--json]
```

Exit 0 on success; exit 2 with one of: ledger.reference.origin_missing (names the field), ledger.reference.duplicate,
ledger.reference.unknown, ledger.reference.forbidden_path, ledger.reference.kind, ledger.reference.contact (an e-mail address in
any value, or a phone number in `--by`), ledger.reference.missing (id, title or licence), ledger.reference.invalid (the
stored block is broken). A refusal leaves the ledger byte-identical.
`validate` adds one message per incomplete stored reference or label (names id, label index, field); none when the block is absent.
