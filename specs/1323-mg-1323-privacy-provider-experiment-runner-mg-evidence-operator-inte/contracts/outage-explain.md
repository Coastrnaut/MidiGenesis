# Contract: `mg_evidence outage-explain` (MG-1323)

```text
mg_evidence outage-explain --wire FILE [--wire FILE ...] [--status-feed FILE] [--mock yes|no] [--json]
```

Order: usage (exit 2) → MG-1351's path refusals, reads and refusals (exit 7 / 3, same codes) → attribution →
verdict by `outage::decide` → agreement (exit 5 `evidence.outage.disagree`) → exit 0 (outage or not).

Text (one line per failure, then the verdict line of `provider-outage`):

```text
outage-explain: 3 2026-12-22T09:10:00Z overloaded sent incident inc-1 counted
outage-explain: 4 2026-12-22T09:12:00Z rate_limited sent unrelated kind:rate_limited
provider-outage: outage reason=status_incident incident=inc-1 consecutive=1 provider=claude
```

`--json`: `mg.evidence.outage_explain/1` (data-model.md). Never pauses, switches, resends or fetches.
