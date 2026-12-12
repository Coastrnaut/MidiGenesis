# Data model: Bar-copy and looping findings for leads

- **LeadRepetition**: `track` (index, -1 for the song-wide melody line), `name`, `source` (`lead` or `melody_line`), `tracks` (the tracks the melody line comes from),
  `bars`, `barCopies`, `barCopyShare`, `longestExactRepeatBars`, `maxConsecutiveBarCopies`, `runFirstBar` (bar copied by
  the first longest run, -1 without copies).
- **LeadRepetitionReport**: `leads` in track order, `findings`, `reason` (set when `leads` is empty).
- Rule: `barCopies <= bars`; share = copies / bars; a finding exists exactly for leads with `maxConsecutiveBarCopies >= 3`.
