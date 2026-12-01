# Research: MG-409 Track layer model

## R1 Active layer vs context layers

- **Decision**: one active layer edited by default; other visible layers drawn as context; editable flag per layer
  for the explicit multi-layer policy (MG-407 AllEditable).
- **Rationale**: Ableton Live 12's multi-clip editing shows several clips at once; in Focus mode only the active
  clip is coloured and edited while others are grey context, and without Focus edits apply to all selected clips
  (S426). This maps to the Round 3 decision "hit testing restricts to active track by default; explicit bulk editing".
- **Alternatives**: selection-only model (no persistent active layer) - loses the one-click active-track switch.

## R2 Keying

- **Decision**: key every setting by the stable track ID (`Track::id`), never by name or index.
- **Rationale**: names and song order change (rename/reorder); IDs are stable and already serialized in projects.

## R3 Where the settings live

- **Decision**: separate versioned JSON view-preferences document; workspace `viewPreferences` table later.
- **Rationale**: storing view state in `Composition::metadata` would mutate the score and its revision hash
  (autocreator section 5 lists `viewPreferences` as its own table).
- **Alternatives**: song metadata (rejected: score mutation); QSettings (rejected: Qt in core, not per project).

## R4 Visibility vs mute

- **Decision**: no mute/solo fields in the layer model; tests assert independence both ways.
- **Rationale**: Round 3 decision: track visibility is independent of mute/solo and lock.

## Excluded candidate

- Cubase Pro 16 "Handling Several MIDI Parts" (autocreator section 3): the help page returned only navigation in
  automated retrieval; not registered as a source and not relied on.
