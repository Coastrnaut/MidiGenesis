# Research: Results v2 tables

## R1 Where the renderer lives
- Decision: a `tables` subcommand of evidence.py (the plan's Files list), not a separate render_tables.py.
- Rationale: the owner's rule keeps the experiment Python in few files; evidence.py already holds the registry,
  bundle, lineage and claim-table steps it reads from.

## R2 Rounding
- Decision: `decimal.Decimal(repr(value)).quantize(..., ROUND_HALF_EVEN)`.
- Rationale: repr gives the shortest decimal string that round-trips the float, so the rounding acts on the value as
  written in the result file; binary float rounding would not be half-even on decimal ties.

## R3 Reading results
- Decision: through `results_build` (R6-058 registry), which already refuses mismatched result/manifest pairs.
- Alternatives: reading the bundle zip directly; rejected for the pre-build: the bundle's content part carries the same
  result files and MG-826 renders from the run folder.

## R4 Membership of the topic tables
- Decision: data in the specs: recorded-llm-a10 = E56, E57, E58 (the reanalysis entries of the recorded MG-286 data);
  concession-reruns = E01, E03, E06, E07, E08, E11, E60, E63, E64, E65 (the X-study reruns and E57b); mechanism-results
  = E29, E31, E50 (entries whose design states a mechanism result). The research lead may edit the lists.
