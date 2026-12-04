# Contract: fault schedule file (`mg.fault_schedule` v1)

```json
{"format": "mg.fault_schedule", "version": 1, "id": "all-classes",
 "faults": [{"call": 1, "fault": "refusal"},
            {"call": 3, "fault": "server_error", "http_status": 503, "latency_ms": 250},
            {"call": 4, "fault": "usage", "input_tokens": 120, "output_tokens": 80}]}
```

- Keys per entry: `call`, `fault`, and only the parameters the data model allows for that class.
- Refusal codes (Result error, message names the entry index): `fault.schedule_format` (not an object, wrong format/version, `faults` not an array, wrong types), `fault.unknown_class`, `fault.unknown_key`, `fault.call_range` (< 1), `fault.duplicate_call`, `fault.status_range`, `fault.negative_value`, `fault.cost_nonzero`, `fault.missing_tokens`.
- An empty `faults` array is valid: no faults.
