# Research: anchor notes in MGL

## R1 Where the anchors are written

- **Decision**: an item of the section block `IN <SECTION> { ... }`.
- **Rationale**: the acceptance says "an MGL track section"; this block is where a track states what differs in one section.
- **Alternatives**: `PATCH TRACK ... NOTE` already writes exact notes, but after generation, so the melody around them does not lead to them.
  A new statement would need its own section and track names.

## R2 Which notes surround the anchors

- **Decision**: `search::anchoredMelody` of MG-1537, unchanged, with the default noise and the leap limit of MAX_LEAP or 7.
- **Rationale**: the feature is its MGL entry; MCP `melody.constrained` gives the same rules.
- **Alternatives**: running the track's engine and moving its nearest notes to the anchors. Engines know no anchors, and the joints would
  break range and leap rules.

## R3 Steps after generation that change notes

Read in `src/mgl/compiler.cpp`: DENSITY, ARRANGE ENERGY, VARIATION, TENSION, VOICING, CADENCE and the boundary modes act inside the engine
branch only. Later steps for every cell are section energy, the velocity curve, bar levels and the closing fade (loudness only), the drum
feel (drum roles only) and the closing hit (removes and adds notes).

- **Decision**: a branch of its own, so the first group cannot act; the closing hit together with anchors is refused; drum and percussion
  roles are refused.
- **Alternatives**: protecting anchors inside each step. That touches nine steps, and the next new step would forget them.

## R4 Refusals and their place

- **Decision**: no new diagnostic codes. `mgl.sem.range` for section, range and velocity; `mgl.time.inexact` for inexact times;
  `mgl.sem.contradiction` for overlap and for a second source of notes; `mgl.compile.engine_failed` when no line joins the anchors. Every
  message starts with "anchor". The place is the ANCHOR item (line and column of the word) and its JSON pointer.
- **Rationale**: these codes already mean this, and tools that react to them keep working.

## R5 Revision

- **Decision**: grammar 8, schema 10, in the way of MG-1424 (specs/1424 plan and tasks): new corpus document and grammar snapshot, older ones
  untouched. The reference text that plan prompts embed gets no sentence on ANCHOR.
- **Rationale**: the lead fixed 7 and 9 as the base (2026-12-21). The composed plan prompt is near its size limit.
