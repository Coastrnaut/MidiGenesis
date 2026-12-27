# Research: MG-2416

## R1 Note matching
- Decision: stable note id, then (track id, onset, pitch, duration).
- Rationale: workspace edits keep stable ids (Song Workspace Service); imports without ids still match by content.
- Alternatives: content-only matching (loses "modified" vs "removed + added"); id-only (fails on imported pairs).

## R2 Reuse MG-272 slices rather than a new per-bar metric pass
- Decision: call `localizeMetric` with the bar kind on each version.
- Rationale: identical slice construction and values; MG-272 output and the registry stay unchanged.
- Alternatives: a new per-bar computation (would duplicate slice rules and risk drift).

## R3 Region threshold
- Decision: the MG-272 default 0.15 on the normalized scale, overridable through `LocalizationOptions::flagThreshold`.
- Rationale: one threshold across the localization family.

## R4 Motif limit reporting
- Decision: opt-in `limits` block; default report byte-identical.
- Rationale: stored motif reports and goldens keep their bytes (FR-007).

## R5 CHART
- Decision: no research ruling needed; the CHART reads neither localization nor motif search output (checked: no
  reference from the chart analysis sources to `localization.h` or `motif_search.h`).
