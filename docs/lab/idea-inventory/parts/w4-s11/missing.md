# w4-s11 missing and partly-done ideas (C13.json, C14.json at f91f77541)

No idea in this slice is fully missing; nine are partly done. Grouped by theme.

## Metric reading and validity
- R-IDEA-21101 (partly done): the pitch metrics assume 12-tone equal temperament, major/minor tonality, chord labels and a regular metre. MetricCard has no field for these assumptions, and analyze has no not-applicable result for input that breaks them.
- R-IDEA-21103 (partly done): reading a value as typical needs a band from a matched genre or corpus. Cited human-reference bands exist for only some styles. The calibration bands describe synthetic project pieces.
- R-IDEA-21105 (partly done): the metamorphic transforms exist (MG-707). The registry-wide run that checks encoding-only changes (RP-213) is still pending.

## Search pressure and diversity
- R-IDEA-21106 (partly done): MCP evolve reports its evaluation count. No optimiser checks its gains against held-out measures that it did not optimise.
- R-IDEA-21108 (partly done): selection can add a diversity term. No search records population diversity per generation or flags a collapse.
- R-IDEA-21115 (partly done): evolve.search is still capped at 64 evaluations with a population of 16, and survivors are kept by score first, with no archive. That is far too few to represent a front with five objectives.

## Selection and alternatives
- R-IDEA-21112 (partly done): the person can pick one named weight profile or a sweep. They cannot set their own weights or choose from a front view, so the developers' weight choices stay hidden.
- R-IDEA-21113 (partly done): nothing shows that the near-duplicate archive (RMS distance 0.05) or the discovery-lab shortlist separates musically distinct candidates.
- R-IDEA-21114 (partly done): the QD grid and crowding are research candidates only. The default path keeps no per-region elites on descriptors of musical character.
