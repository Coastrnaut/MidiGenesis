# Contract: `midigenesis export SONG --dir DIR --format-0`

Adds `full_composition_format0.mid`: header format 0, one track chunk, the same resolution, tempo, time signature, key and section names as `full_composition.mid`, and for
each channel the same notes. `manifest.json` lists it like every file.

Refusal `midi.format0_overlap` (exit 6, nothing written): "one track cannot carry the notes of tracks 'A' and 'B': both play key K on channel C in bar N; give one of them
another channel".

Without the option: the bundle as before.
