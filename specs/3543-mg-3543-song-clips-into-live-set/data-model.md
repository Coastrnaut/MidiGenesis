# Data model: MG-3543 (study)

Objects a later build would handle; nothing is built now.

- **Template set**: the owner's saved Live set. Rules: one MIDI track per album lane, named exactly as in the lane
  table; instruments, effects, return tracks and mix allowed; arrangement empty (no clips, locators or tempo
  changes); no frozen track; saved by a checked Live version; never changed by the program.
- **Lane table**: for each song part, the template track name; optional per-key changes for a drum or articulation
  lane; a part or key with no lane is refused.
- **Song copy**: a new file next to the template (same project folder). Holds the song's notes as arrangement clips
  (cut at section starts, never through a sounding note), tempo and metre on the main track, one locator per section.
  Left out and listed: program changes, volume, pan, sends. Kept: expression, pedal, pitch bend.
- **Change list**: the text spans replaced in the copy; applying it in reverse gives the template back byte for byte.
- **Trial file**: a set with named lanes, no instruments and one song, already written by the private prototype.

State of the item: study (pending) → owner trial run → build approved by owner decision (new id) | adjusted | closed.
