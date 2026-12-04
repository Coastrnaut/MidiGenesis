# Contract: fault records export (`mg.fault_records` v1)

Canonical JSON (sorted keys), byte-identical for identical schedule and authored replies.

```json
{"cost_usd": 0, "format": "mg.fault_records", "label": "mock", "not_reached": [9],
 "provider": "t4-dry-run", "records": [
   {"call": 1, "cost_usd": 0, "delivery": "failed", "failure_code": "mock.refusal", "failure_kind": "refusal",
    "fault": "refusal", "http_status": 0, "label": "mock", "latency_ms": 0,
    "usage": {"input_tokens": 0, "output_tokens": 0, "reported": false}}],
 "schedule_id": "all-classes", "version": 1}
```

- Every response from the provider: `isMock = true`, `providerKind = mock`, `providerName` = the inner name.
- Label check: `mockLabelViolations` over a response, a records export or a session audit returns an empty list only when every item is labelled mock with cost 0 (audit: `mock: true`, `provider_kind: "mock"`).
