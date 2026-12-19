# Data model: lyric setting

- **LyricGroup**: `syllable` (index over all lines), `line`, `text`, `stressed`, `firstOnset` (index into onsets),
  `noteCount` (>= 1), `startTick`.
- **LyricSetting**: `onsets` (ticks, ascending), `groups`, `set`, `leftOut`, `stressed`, `stressedOnStrong`,
  `share` (optional double; absent when stressed == 0), `stressMarks` (bool).
- Invariants: groups contiguous, in order, first group starts at onset 0, last group ends at the last onset; sum of
  noteCount = onsets (when set > 0).
