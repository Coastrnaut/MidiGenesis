# Data model: MG-3527

## Metric result (existing; meaning of two fields made precise)

| Field | Rule |
|-------|------|
| unknown | true when the metric's input is missing (the four new conditions, as well as the existing ones) |
| value | the computed value; when unknown, the legacy fallback for the four metrics (not a measurement; R1) |
| detail | "unknown: <reason>" when unknown; a scope suffix when a cap applied |
| confidence | unchanged (MG-2065 owns its rename) |

## Composite (existing)

Score, coverage and `excluded` (ids). FR-002 adds the reason per excluded id where the output carries reasons; the
existing `excluded` array keeps its form.

## Diversity search

- `DiversityConfig.descriptorRule`: "v1" (default) or "v2".
- Output: `descriptor_rule`, and per individual `unknown_axes` (v2 only).
