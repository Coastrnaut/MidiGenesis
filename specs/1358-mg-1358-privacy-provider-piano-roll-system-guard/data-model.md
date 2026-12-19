# Data Model: MG-1358

## GuardedHttpResult (transport result) additions

| Field | Type | Meaning |
|-------|------|---------|
| redirectTarget | text | host of the resolved `Location` of a 3xx answer; empty when the answer was not a redirect or had no `Location` |
| redirectDecision | policy decision | the network policy's decision for the resolved target (code, reason); unset when no target |

Rules: filled only for 3xx answers; the target is never resolved through DNS or contacted.

## Policy decision codes

New: `net.relay_endpoint` (host is a public relay or tunnel; reason names the service). Existing codes unchanged.
