# Research: MG-3846

## R1 Field names and shape
- Decision: `"tempoEnd": <number>` at the top level; `"tension": <number>` inside a section entry; `"chordSnap": {"<role>": <number>}`.
- Rationale: matches the existing camelCase keys (`totalBars`, `kickBass`) and keeps tension with its section.
- Alternatives: storing all roleParams as `"roleParams"` (rejected in Clarifications: changes the meaning of other stored params).

## R2 Byte-identity of old text
- Decision: write each field only when set (tempoEnd has a value, a section has a tension, a role carries chord_snap).
- Rationale: the existing pattern for opt-in switches; old packages and goldens stay byte-identical.

## R3 Planted drops
- Decision: the check removes each key in turn from the stored JSON, reads it back, composes, and requires the MIDI hash
  to differ from the original (and the field to be missing), so each drop is caught.
- Alternatives: comparing request structs only (rejected: the acceptance is about the replayed song).

## R4 Replay through the manifest
- Decision: also run `reproduce()` on `reproducibilityManifest(song, &request)` and require "identical canonical MIDI".
