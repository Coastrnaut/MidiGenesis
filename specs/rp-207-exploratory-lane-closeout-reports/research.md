# Research: RP-207

## D1. Copy b134 verbatim into the shells
- Decision: each section copies its b134 table and sentences unchanged, adds a header (lane, protocol, label, status,
  placeholder count, b134 blob sha) and an empty "facts received" table.
- Rationale: makes SC-001 a mechanical count; b134 stays the single template.
- Alternatives: re-write the fields (rejected: drift from the reviewed template).

## D2. Placeholder count rule
- Decision: count `{...}` tokens per b134 `##` section with `awk` (b134 §0 has none). Template counts: frozen ring 48
  (incl. §1a table and allowed sentences), O 25, P1 36 (not a closeout), P5 10, P2 9, T1b L2 16.
- Rationale: the same command recounts the filled file (target 0 per filled section).

## D3. P1 field list
- Decision: allowed: build label and binary sha, key, segment (P1-a/P1-b), rows sent, rc 0 songs, rc 3 counts by class
  (never a rate), spend billed and booked, mean per row and max per cell, wall time per song, not-run (funds) count,
  truncated role answers, start/end EST. Excluded: any musical metric or quality score, any pooled P1 failure rate,
  any P1-a vs P1-b causal reading, any comparison with O, P2, P5 or frozen lines, use to tune a design.
- Rationale: b134 §3 and p1-midi-production.md "Reported: song count, USD per song, wall time per song, and stops. No
  quality scores"; steer §3.
