# Research: Album continuity (RP-220)

- **D1 Measure set.** Decision: A1 count and order, A2 tempo, A3 key, A4 seam relation, A5 motif presence, A6 palette,
  H1 hook slice. Rationale: IDEA-24 is an "identity/transition oracle ... declared constraints only"; these are the
  album-plan fields a realised album can be checked against. Alternatives: E31's held-out motif link rate over chance
  (rejected: that is E31's registered primary; repeating it would duplicate a frozen design).
- **D2 Rules.** Decision: exact for count, order, key, palette; 0.01 bpm for tempo (decimal tempo storage); seam band as
  declared; motif by the released all-voices finder at its shipped threshold; H1 at E32's frozen threshold. Rationale:
  no tuning; every threshold is either exact or already frozen elsewhere.
- **D3 Fixture first.** Decision: each measure must give `holds` on its planted pass and `violated` on its planted fail
  before any album row. Rationale: acceptance "computed on B12 (MG-1161) fixtures"; a measure that cannot tell them
  apart is invalid.
- **D4 Hook slice.** Decision: E32's guard reused, cross-track and cross-seed pairs, count over pairs with a Wilson
  interval. Rationale: steer12-6 row 23 "Not a new metric"; waits for E32's report.
- **D5 Album outputs.** Decision: only a hashed list from the lead after T6; one table per build and arm. Rationale:
  never pool frozen, optimised and E31 arms.
