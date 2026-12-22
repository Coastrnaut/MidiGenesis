# Data model: MG-1833

- Report `mg.evidence.provenance/1`: `{"schema", "verdict": "pass" | "not_run", "reason": "provenance_mismatch" | null,
  "counts": {"recorded", "planned", "wire_calls"}, "not_checked": [rule names], "mismatches": [{"kind": "count" |
  "order" | "argv" | "exit" | "timeout" | "model_requested" | "model_served" | "effort", "step" | "call", "expected",
  "found"}]}`; secret-like values replaced by `"<secret-like value>"`.
- Inputs as research R1. Errors (exit 7): `evidence.provenance.input` (missing or malformed file, field or type).
