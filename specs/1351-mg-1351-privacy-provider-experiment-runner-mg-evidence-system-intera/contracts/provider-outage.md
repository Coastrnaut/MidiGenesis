# Contract: `mg_evidence provider-outage` (MG-1351)

```text
mg_evidence provider-outage --wire FILE [--wire FILE ...] [--status-feed FILE] [--mock yes|no] [--json]
```

Order: usage (exit 2) → `refusedPath` on every path (exit 7 `evidence.refused.*`) → read (exit 3 `evidence.io.read`) →
damaged line (exit 7 `evidence.outage.damaged`) → two providers in the wire logs (exit 7 `evidence.outage.providers`) →
feed malformed (exit 7 `evidence.outage.feed`) or of another provider (exit 7 `evidence.outage.feed_provider`) →
decision (exit 0, outage or not).

Text:

```text
provider-outage: outage reason=consecutive_failures consecutive=3 provider=claude mock=declared
provider-outage: outage reason=status_incident incident=inc-1 consecutive=1 provider=claude
provider-outage: no_outage consecutive=1 notes=inc-2(unconfirmed) provider=claude
```

`--json`: schema `mg.evidence.provider_outage/1` (data-model.md). The command never pauses, switches or resends.
