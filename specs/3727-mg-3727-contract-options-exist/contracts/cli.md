# Contract: mg_evidence contract-options (MG-3727)

```text
mg_evidence contract-options --specs <specs-dir> [--known <list.txt>] [--json]
```

Exit 0: every option named in a contract's `mg_evidence` command lines exists (findings on the known list are allowed).
Exit 5 `evidence.validation.contract_option`: at least one finding not on the known list; the message names the
contract, `mg_evidence`, the command and the option. Exit 2: usage. Exit 3: the specs folder or the list cannot be read.
