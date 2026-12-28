# Research: analyze says why there is no chord-tone share

**The fault, seen**: with the published build c3c9a59fe9, a plan without chords and the MIDI file of a plan with chords both give
`"chord_tone_time": 0.0` and `"strong_beat_chord_tones": 0.0` for every track, while the song-level metric of the same output says
"unknown: no chord map".

## Decisions

- **Decision**: change only the output of `analyze`. **Rationale**: the shared calculation has other readers. **Alternatives considered**: an
  optional value in `TrackChordFit`; it touches every reader for no gain.
- **Decision**: the strong-beat share is null too. **Rationale**: the same false zero; the adherence report does it. **Alternatives
  considered**: only `chord_tone_time`, as the title says; the false zero beside it would stay.
- **Decision**: `reason` appears only when there are no chords. **Rationale**: FR-004 allows no new field for other songs.
  **Alternatives considered**: `reason: null` always, as in the adherence report; it changes every output.
