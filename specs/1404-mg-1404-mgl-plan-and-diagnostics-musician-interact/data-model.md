# Data model: MG-1404

New fields of the stored plan, all optional:

- scale: name of a known scale, kept as written.
- sections[].levels[]: {from, to, intensity (optional), polyphony (optional)}; at least one of the two.
- tracks[].drum_map: note numbers 0 to 127, not empty. tracks[].max_leap: 1 to 127.
- Warnings `mgl.compile.drum_map` and `mgl.compile.max_leap` (new codes).
