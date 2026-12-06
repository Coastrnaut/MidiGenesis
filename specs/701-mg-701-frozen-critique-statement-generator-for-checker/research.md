# Research: MG-701 frozen critique statement generator

## Decision 1: facts captured once, set regenerated from the frozen facts
- Decision: `critique capture` runs `studio analyze --all` once per song into facts.json; `critique write` reads only
  facts.json and the templates.
- Rationale: byte-identical regeneration without a build (CI and docs-only runs), and the set cannot drift when a
  metric's implementation changes.
- Alternatives: regenerate from a live analyze run each time (needs a build, drifts with metric changes; rejected).

## Decision 2: labels from construction (Jacovi and Goldberg 2020; FActScore, Min et al. 2023)
- Decision: each statement's label is fixed by its construction class; no checker is consulted.
- Rationale: faithfulness evaluation needs ground truth independent of the evaluated system; FActScore scores atomic
  facts against a knowledge source, which here is the measured fact list.
- Alternatives: hand labelling by the checker author (the self-agreement problem the feature exists to avoid).

## Decision 3: located facts from song.* explanations and sidecar section spans
- Decision: section locators come from the five song.* metrics whose explanations name a section; spans from the
  R6-004 sidecar plan.
- Rationale: the registry report is song-level; these explanations are the analysis output that carries a section.
- Alternatives: per-bar metrics (not reported by `studio analyze --all`); parsing MGL in Python (duplicate parser).

## Decision 4: direction facts against the set median
- Decision: "higher/lower than typical for this set" statements compare a metric to the median of the 24 songs.
- Rationale: deterministic, derivable from captured facts alone; gives a clean true/false direction.
- Alternatives: section-to-section rises/falls (no per-section values in the report).

## Decision 5: seeded draw with RandomStream
- Decision: reuse stats.RandomStream (seed 20261203), already used by validity.py.
- Rationale: one documented generator across the experiment pipeline.
