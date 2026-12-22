# Data model: MG-1410

- **MigrationRegistry**: ordered steps {from, name, apply}; builtin = {0->1 round1_song_plan_to_mgl1}.
- **MigrationResult**: json (iff ok), fromVersion, applied step names, diagnostics.
- **Written note** (JSON): an element of `patches[].ops[]` whose `op` is `"note"` (track from the patch; pitch, at,
  length, velocity, articulation as stored). Compared as the whole JSON object, in order.
