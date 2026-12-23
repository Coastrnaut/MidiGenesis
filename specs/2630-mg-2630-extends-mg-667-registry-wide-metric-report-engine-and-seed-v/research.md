# Research: MG-2630

## R1 One implementation of the statistics
- Decision: `seedComparison(realiseA, realiseB, n, settings)` in src/analysis/registry_report.cpp reuses
  `summarizeSeedValues` per side (so each side's numbers equal what `seedVariance` gives for that spec alone) and adds a
  difference bootstrap.
- Rationale: MG-667 FR-005/006 keep one registry-wide engine; a second statistics path would drift.
- Alternatives: run `studio analyze seeds` twice and subtract in a script (no interval of the difference, rejected); a
  new command family (duplicate catalog and parsing, rejected).

## R2 Interval of the difference
- Decision: percentile bootstrap, one `RandomStream(settings.seed)` per metric; each of the 10,000 resamples draws |A|
  values from A's known values, then |B| from B's, and records mean(B) - mean(A); quantile type 7 at 2.5% and 97.5%.
  Present only when both sides have at least two known values; the point difference needs one known value per side.
- Rationale: matches MG-667's settings and determinism; independent samples because the two specs' seed-k realisations
  are not paired observations.
- Alternatives: Welch t interval (assumes normality of 0..1 values, rejected); paired bootstrap by seed (no pairing
  basis, rejected).

## R3 Which comparison reports get a sample statement
- Decision: MCP `evaluate.compare` (result member `sample`), the MG-502 `compareCandidateMetrics` result (accessor
  `comparisonSample()` outside `toJson()`), and the new seed comparison. Inventory searched: src/mcp/tools
  (`evaluate.compare`), src/orchestration/compare_metrics.cpp, src/orchestration/durable_critique.cpp
  (`evaluate_compare` role tool: single metric between previous and current, also one sample per side; included as a
  sample note in its tool result, same `sample` shape), src/cli/studio (branch diff, smf compare, validity sets compare
  identities or bytes, not metric values: out of scope).
- Rationale: AC-1 "all comparison reports" applied to reports that compare metric values.
- Alternatives: regenerate seeds for stored candidates (they have no seed or spec; impossible, rejected).

## R4 Leap rules, exactly as the registered metrics
- Decision: line = `melodyNotes(c)`; iv[k] = pitch[k+1] - pitch[k]. Leap: |iv[k]| >= 5 (leap_recovery's `a > 4` is the
  same set). Immediate recovery (`melody.leap_recovery`): every leap qualifies; answered when k+1 exists, |iv[k+1]| <= 2
  and iv[k+1]*iv[k] < 0; step 1 or none. Gap fill (`interval.gap_fill`): qualifies when k+1 exists; answered at the
  first step s in 1..3 where the cumulative motion opposite to the leap over iv[k+1..k+s] reaches |iv[k]| / 2; step s
  (late when s >= 2). The implementer copies the gap-fill accumulation from metric_interval.cpp, not from this text,
  and the test compares shares with `registryReport()`.
- Unknown cases, per rule: immediate recovery is unknown when `melody.leap_recovery` is (guard `iv.size() < 4` in
  analysis.cpp, "melody shorter than five notes" or no melody); gap fill is unknown when `interval.gap_fill` is (its own
  reason in metric_interval.cpp); the rules are independent; with no leaps both rules give coverage and share null with reason "no leaps".
- Rationale: AC-2 oracle and SC-004 (shares equal the metrics).

## R5 Positions
- Decision: 0-based note index in the line, 1-based bar and beat from `c.timeMap.positionAt(note.start)` (MG-513
  MusicalPosition) and the text `formatPosition`.
- Rationale: the same position text the studio uses elsewhere.

## R6 Interface and census effects
- Decision: regenerate tests/resources/generated/reference/interfaces/interface-index.json (new CLI row
  `analyze leaps` and `analyze seeds-compare`, schema literals `mg.analyze_seeds.compare.v1`, `mg.leap_report.v1`); run
  `governance.r6_role_subset_census` and `cli.r6_toolsafety_audit`; if the census golden
  (tests/cli/studio/toolsafety/census.golden.json, `schema_sha256` of `evaluate.compare`) hashes the output schema,
  regenerate it in the same commit and say so.
- Rationale: CI-only checks listed in the group brief.
