# Data model: theme search

- **ThemeSearchHit**: trackIndex, track, role, voice, voiceOrder, family (`direct`|`inverted`), type, source (bool),
  bar, beat, barLast, startTick, endTick, semitones, matchedNotes, themeNotes.
- **ThemeSearchReport**: themeNotes, themeStart, themeEnd, onsetToleranceTicks, hits (ordered: startTick, trackIndex,
  voiceOrder, family direct first, type).
