# Data model: mg.boundary_report/1

- BoundaryEntry: index (1-based in the list), kind (declared | proposed), bar (1-based), section_before,
  section_after (declared only), novelty (number or null), seams (declared only: object id -> number, unknown: object
  id -> reason, cadence subtype), nearest_declared (proposed only: bar distance, null without declared boundaries).
- BoundaryReport: schema, bars (song bars), analysed_bars (the last song bar the curve reads: last curve bar + 1; 0 without a curve), threshold 0.25, min_distance 2, boundaries (bar order),
  declared count, proposed count, curve (list of {bar, novelty}), statement ("suggestions, not changes").
- PlayRange: index, bar, around, first_bar, last_bar, start_tick, end_tick, start_seconds, end_seconds, clamped.
- Rules: declared boundaries are section start bars after the earliest section, distinct, in bar order; a proposal
  never shares a bar with a declared boundary; selecting index k outside 1..n is an error
  (`analysis.boundary.select`); around outside 1..8 is an error (`analysis.boundary.around`).
