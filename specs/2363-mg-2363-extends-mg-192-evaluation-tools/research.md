# Research: MG-2363

## R1 Where the exemption applies
- Decision: in the MCP diagnose tool after localizeMetric, on the flagged list before max_flagged; the analysis library
  is unchanged.
- Rationale: the core localizer feeds the critic and other callers; a tool-level filter cannot change them.
- Alternatives: a LocalizationOptions field (touches every caller's defaults).

## R2 Wholly inside
- Decision: a slice with 0-based startBar s and exclusive endBar e (as MetricSlice holds) lies inside the 1-based
  inclusive region [f, t] when s + 1 >= f and e <= t.
- Rationale: the result already prints start_bar = s + 1 and end_bar = e, so the user reads the same numbers.

## R3 Section resolution
- Decision: the section's bars come from the composition's sections (same lookup as the MG-627 metric scope); an
  unknown label is refused with mcp.evaluate.exempt and the field path /exempt/section.

## R4 Route checks
- Decision: one function per route; each runs on a sparse song, collects every object whose `unknown` is true (or a
  step without a value where the library reports unknown), checks that none carries `value` (or `a`/`b` for compare),
  checks that at least one unknown is present, then checks the assessment and banned words. Gate and adherence check
  that no `value` key appears at all.
- Rationale: FR-005; a route that loses its unknown handling fails alone.

## R5 Golden
- Decision: regenerate tests/fixtures/mcp/interop with `cmake -DREASON=... -DCLASS=mcp -P cmake/goldens_update.cmake`;
  the diff is reviewed to hold only the diagnose schema change.
