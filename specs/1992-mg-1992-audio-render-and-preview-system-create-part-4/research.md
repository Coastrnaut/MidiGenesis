# Research: programs on a shared channel

- **Finding**: `playedChannels` (MG-3544) moves a part to a free channel when its program, a controller or bends would
  change another part; parts without notes and muted parts are left out. `audio::render` takes the voice from each track.
- **Finding**: MG-3544's tests look at the set of programs sent and at the count of channels. None follows each note to the
  program active on its channel at its start, and none covers the built-in set for this promise.
- **Decision**: record the order of program, bank and note events in the stand-in and look up the active program per
  note. **Alternatives**: comparing sound of a real SoundFont (needs a file and a library the tests may not have).
- **Decision**: for the built-in set compare the mix with the sum of the single-part renders with the limiter off.
  **Rationale**: the mix is linear without the limiter; a part played with another voice breaks the equality.
- **Result (2026-12-21)**: the new check finds no wrong note, so `src/export/` is unchanged. MG-3544 already gave each part its own
  program; this feature adds the note-by-note proof, which fails when parts share a channel again (quickstart.md).
