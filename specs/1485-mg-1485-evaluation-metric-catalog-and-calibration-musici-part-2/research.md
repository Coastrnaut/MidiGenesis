# Research: MG-1485

## Reference pitch
- Decision: L = lowest pitch over all pitched notes (duration > 0, role not drums/percussion, channel not 10) of the
  whole song.
- Rationale: a single reference makes the bands shift exactly with a transposition; research's ruling states the ids
  are "measured relative to the lowest sounding pitch".
- Alternatives: per-section L (would hide register moves between sections, the very thing the shift metric measures);
  per-track L (would make occupancy blind to registers stacked across tracks).

## Same construction as the old ids
- Decision: copy the old formulas (section JSD between consecutive sections with pitched notes, duration-weighted;
  sounding segments with o distinct bands) and change only the band function.
- Rationale: a reader can compare old and new ids directly; the only difference is the band origin.
- Alternatives: pitch-class-free register centroid (a different construct, not asked for).

## Where the code lives
- Decision: new file `metric_relative_register.cpp`, declarations in a new internal header `metric_research.h`.
- Rationale: research ruling item 4 (metric_pitch.cpp seam-frozen); `metric_families.h` is seam-frozen too (the
  literature family set the precedent of its own header).

## Relation declaration and citation
- Decision: new reason `relband_t` (transpose, invariant, tolerance 1e-9) whose text says "invariant within range,
  pitched lanes (core.relative_register_metamorphic)"; other cells copied from the old ids' rows.
- Rationale: AC-3: no invariant mark without a cited result; the test name is the citation (ruling item 1).

## Captures (ruling 253)
- Decision: the branch does not rewrite the e43 capture or platform pins. Adding ids changes the registry size and the
  relation table hash; if a test on this branch compares them, a new capture version is recorded beside the old one
  (as MG-3586); otherwise the lead records one version for the whole group after merge.
