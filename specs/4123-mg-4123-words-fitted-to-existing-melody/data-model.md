# Data model: MG-4123

## Stored lyric entry (song metadata)
- Key: `lyric.track.<part id>` (part id = the track's stable id, decimal).
- Value: JSON text, at most 64 KiB:
  - `words`: the text as typed (1..4,096 bytes, the parseLyric bound).
  - `events`: array of `[tick, text]`, ticks ascending, text 1..64 bytes (one per set syllable).
- One entry per part; a new fit replaces it. A part without the entry has no words.
- An entry that does not parse is ignored on export (no event, no error).

## Fit result (report)
- set, leftOut, stressed, stressedOnStrong, share (absent when no set syllable is stressed), stressMarks.
- groups: per set syllable its text, stressed, first bar (1-based), note count.
- leftOutText: the texts of the syllables beyond the onsets, in order.
