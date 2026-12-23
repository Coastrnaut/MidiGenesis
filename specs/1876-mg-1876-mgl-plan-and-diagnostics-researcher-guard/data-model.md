# Data model: MG-1876

- design.json: `{"methods": [string], "planned_n": int?, "clusters": int?, "varied_fields": [string],
  "arms": [{"id": string, "request": object}]}`; methods non-empty strings; arm ids unique and non-empty.
- Method verdict (lock `methods[]`): `{"method", "minimum": {"kind": "min_clusters"|"min_n", "value": number} | null,
  "planned": number | null, "verdict": "meets" | "no_validated_minimum"}`.
- Arm record (lock `arms[]`): `{"id", "request_sha256"}`.
- Lock adds `design_sha256`, `methods`, `arms` only when design.json exists.
