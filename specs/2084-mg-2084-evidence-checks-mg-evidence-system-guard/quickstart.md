# Quickstart: MG-2084

Build `mg_evidence_status_guard_test` (agent-ninja-release) and run:

```text
ctest --preset agent-ninja-release -R "^evidence\.status_guard_"
```

Each test plants a root (registry with E01, E02 depending on E01, E03 alone) and a status records file in its work
folder, then calls the command line in process:

- `sealed`: run-all --only E02 refused 7 evidence.refused.sealed, nothing written; no --only refused too; --only E03 not
  refused by the guard; `not_run` with another reason not sealed.
- `paid`: provider_spend_usd 0.42 refused 7 evidence.refused.paid; 0 not paid; sealed wins over paid.
- `single`: run --entry E01 (sealed) refused before its out folder exists; run --entry E02 not refused by the guard.
- `malformed`: a named missing file and a non-numeric spend give exit 3 evidence.io.status_records.
