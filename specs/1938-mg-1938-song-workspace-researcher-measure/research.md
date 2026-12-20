# Research (MG-1938)

- Decision: reuse the ingestion scope type as the declared scope. Rationale: it is what a parallel role job declares
  (tracks and bars); no new scope notion. Alternative: the computed footprint (rejected: that is what was written, not
  what was declared, so the measure would be zero by definition).
- Decision: the bar of a note is the 1-based bar of its start in the song's time map. Rationale: the same numbering as
  edit footprints and ingestion bar checks.
- Decision: count faults at the harness (every helper run that reached its fault point) and book them per QtTest check.
  Rationale: one place sees every injected fault; QtTest's per-check failure flag is the fixtures' own verdict.
  Alternative: per-fixture counters at each kill site (rejected: five different loops, easy to miss one).
- Decision: records in the build folder and a CMake script tally ordered by CTest fixtures. Rationale: no new tool, no
  committed output; the five fixtures already run in every gate.
