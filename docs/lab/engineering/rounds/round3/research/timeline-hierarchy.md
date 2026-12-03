# Research notes: MG-432 Timeline hierarchy

Sources: S510, S511 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S510 Ableton Live 12 manual, 6.1 Layout | Clips sit in per-track lanes stacked vertically under the arrangement; an overview strip shows the whole arrangement | Track lanes with per-section blocks read as an arrangement | One clip per track; clips from silence detection | `core.timeline_hierarchy`: clips per track x region equal a brute-force oracle |
| S511 Cockburn, Karlson, Bederson 2009 (abstract) | Overview+detail separates context and focus spatially; zooming separates them in time; focus+context embeds focus in context | The timeline is the overview for the piano-roll detail; it must stay an exact, linear, derived view | Distorting focus+context of time | `core.timeline_hierarchy` exact ticks; MG-436 navigation |

Design notes (project decisions, not source claims):

- The canonical score has no clip objects; clips are derived as a track's notes grouped by section (or unsectioned
  gap) so the timeline never stores music of its own.
- The read model is rebuilt from each song snapshot and carries the snapshot's fingerprint, so a view built before
  an edit is detectably stale (Round 3: one source of truth, no competing mutable scores).
- Plan status (none, matched, detached, unloadable) makes plan detachment explicit instead of silently recompiling.

## Excluded

- Logic Pro "Arrangement markers overview" and Cubase "Arranger Track": automated retrieval returned only
  navigation; not relied on.

## Limits

- One commercial DAW manual and the abstract of one survey; neither is usability evidence for this design.
