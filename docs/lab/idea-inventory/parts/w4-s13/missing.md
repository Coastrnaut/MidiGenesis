# w4 slice 13: missing and partly-done ideas (C17.json, C18.json)

Pin f91f77541. Most proposals in these two literature records are already ledgered or implemented after the paper's pinned build; the rows below are the ones still open.

## Full-song structure measurement
- R-IDEA-21300 (missing): long-range recurrence metric on MidiGenesis output with a human reference band. metric_style.cpp:210-213 says the structureness indicator is not computed, so the plan route cannot be placed beside learned generators.
- R-IDEA-21310 (missing): return-to-theme test after a contrasting interruption. Nothing checks that later A sections still carry theme A after a person inserts a B section.

## Plan fields that still fall short
- R-IDEA-21302 (partly done): recurrence ceilings exist (MG-671) but come only from the plan or job, not from a per-style human-corpus band, so dance styles and pop share no reference.
- R-IDEA-21305 (partly done): riser notes and single CC patches exist; there is no per-section controller ramp (filter sweep) in the plan.
- R-IDEA-21306 (partly done): adherence checks are wired in (MG-668), but the older promptAdherence key item still reads the declared key.
- R-IDEA-21308 (partly done): cadence realisation and checkers exist; no selectable per-style boundary-convention set (prechorus on V, chorus on I).
- R-IDEA-21309 (partly done): boundary-aware transitions are opt-in (MG-766) and rarely active; no copy-baseline comparison at dissimilar boundaries yet (E17 pending).
- R-IDEA-21312 (partly done): no EDM buildup devices (kick withheld before a drop, snare-roll acceleration).

## Album
- R-IDEA-21317 (partly done): no cross-track link command, so the shared-bible and independent-songs arms of E31 are equal by construction.
- R-IDEA-21318 (partly done): a program palette means a sound only with a fixed renderer; the album audition and palette report do not say so.
- R-IDEA-21319 (partly done): the album concept is free text; tracks carry no thematic tags.
- R-IDEA-21320 (missing): no symbolic same-artist baseline for palette consistency, so the palette check has no expected band.
