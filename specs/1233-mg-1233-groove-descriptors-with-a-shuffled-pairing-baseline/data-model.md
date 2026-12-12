# Data model: Groove baseline

- **GrooveBaselineOptions**: `shuffles` (1..10000, default 200), `seed` (default 20261212).
- **GrooveBaselineEntry**: `metric` (the observed value as the registry gives it), `direction`, `drawsCounted`, `mean`, `low`,
  `high`, `shareAtOrAbove`, `baselineReason` (set when there is no baseline), `reference` (style, low, high, basis, fit) or
  `referenceReason`.
- **GrooveBaselineReport**: `shuffles`, `seed`, `entries` (five, registry order).
- Rule: an entry has a baseline exactly when the value is known, the song has at least two parts and at least one draw
  counted.
