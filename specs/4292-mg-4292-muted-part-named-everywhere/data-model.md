# Data Model: MG-4292

No stored data changes. Output only:

- **Muted part line** (text): from `exporter::mutedPartLines(song, leftOut, optionHint, where)`, one per track with the
  mute flag set, in track order: `track <n> '<name>' is muted in the song but is in <where> with its <count>, so it plays
  there[ (--exclude-muted leaves it out)]` or `... and is left out of <where> (<count>)`; `<where>` is "the MIDI files"
  or "the score"; a part with no notes reads "with no notes" and is not said to play (MG-4195).
- **`muted_parts`** (JSON array of strings): in studio, ws (--json) and MCP replies; absent when empty.
- **`CandidateExportResult::mutedParts`** (vector of strings): in memory only, never in the manifest.
- **Album form**: `<album track id>: <line>`.
