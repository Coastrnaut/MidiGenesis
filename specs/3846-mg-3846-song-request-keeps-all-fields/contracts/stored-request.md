# Contract: stored song request fields (MG-3846)

1. `requestToJson(r)` adds `tempoEnd` when `r.tempoEnd` is set; `tension` inside a section entry when that section's
   tension is set; `chordSnap` (role name -> value) when any role carries `chord_snap` in `roleParams`.
2. A request with none of them is written exactly as before (same keys, same order, same text).
3. `requestFromJson(j)` restores each key when present and numeric; absent keys leave the defaults (no end tempo, no
   tension, no chord snap).
4. `reproduce(reproducibilityManifest(song, &r), midiSha)` reports identical canonical MIDI for a song made with all three.
