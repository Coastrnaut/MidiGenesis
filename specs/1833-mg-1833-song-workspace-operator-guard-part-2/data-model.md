# Data model: MG-1833

- Report `mg.evidence.provenance/1`: `{"schema", "verdict": "pass" | "not_run", "reason": "provenance_mismatch" | null,
  "counts": {"recorded", "planned", "wire_calls", "model_calls"}, "not_checked": [rule names], "mismatches": [{"kind": "count" |
  "order" | "argv" | "exit" | "timeout" | "model_requested" | "model_served" | "effort" | "wire_missing", "step" | "call", "expected",
  "found"}]}`; secret-like values replaced by `"<secret-like value>"`.
- Inputs as research R1. Each served model of a call (attempt record or legacy result line) must equal the
  registration's `model_pinned`, its requested model `model_requested`, its effort `effort`; an attempt record needs a
  wire line with its id (`wire_missing` otherwise). Errors (exit 7): `evidence.provenance.input` (missing or malformed file, field or type).
