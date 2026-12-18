# Data model: MG-3527

## Metric result (existing; meaning of two fields made precise)

| Field | Rule |
|-------|------|
| unknown | true when the metric's input is missing (the four new conditions, as well as the existing ones) |
| value | the computed value; when unknown, the legacy fallback for the four metrics (not a measurement; R1) |
| detail | "unknown: <reason>" when unknown; a scope suffix when a cap applied |
| confidence | unchanged (MG-2065 owns its rename) |

## Composite (existing)

Score, coverage and `excluded` (ids), with the format unchanged. The reason for each excluded id is the metric's own
detail (FR-002).

## Diversity search

- `DiversityConfig.descriptorRule`: "v1" (default) or "v2".
- Output: `descriptor_rule`, and per individual `unknown_axes` (v2 only).
