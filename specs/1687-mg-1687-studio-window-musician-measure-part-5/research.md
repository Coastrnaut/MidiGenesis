# Research: MG-1687

## R1 Where the new version lives
- Decision: append `groove.kick_bass_alignment_v2` (version 2) to the `versioned` family.
- Rationale: that family already holds the `_v2` fixes with the rule that old ids stay byte-identical and the CHART reads
  the old ids (ruling g019); the groove family's order and values stay untouched.
- Alternatives: bumping `groove.kick_bass_alignment` in place (rejected: the CHART reads it; owner decision 325).

## R2 How a kit declares its kick
- Decision: song metadata `analysis.kick_keys` ("24" or "24,25") plus kick-named drum tracks.
- Rationale: the versioned family already reads `analysis.grouping` from metadata; tracks carry no drum map in the score
  (the MGL `DRUM_MAP` lists the notes a kit has, not which one is the kick), and track roles have no kick role. Split
  kits (DAW lane layouts, "01 Kick") name the kick lane.
- Alternatives: a new track field (rejected: changes project bytes and schema); reading the lane layout's `--map`
  (rejected: export-side file, not part of the song).

## R3 Relationship check version
- Decision: new function `kickBassRelationshipV2` with the same signature and result; v1 left as is.
- Rationale: callers of v1 (tests/core_standalone/rhythm_guide_check.cpp) keep their results.

## R4 Golden impact
- Decision: append-only; registry size grows by one. Goldens that list every metric get one more row under a new pin
  version (composite base and --all pins, seam-table oracle, registry export, catalogue and relations views). Linux and
  macOS runtime pin sets cannot be re-recorded on Windows: named as an open point.
