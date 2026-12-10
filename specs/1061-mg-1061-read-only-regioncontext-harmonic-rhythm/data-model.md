# Data model: MG-1061

## ContextSide
- available: bool; reason: "" | `song_start` | `song_end` | `empty_window`.
- window: [begin, end) ticks. chord: optional (start, duration, symbol, pitch classes).
- nearestNote: optional Note of the regenerated track (last before a / first at or after b).
- otherOnsets: sorted unique ticks of other tracks in the window.

## RegionContext
- scope (MG-1059 RegenScope), track (StableId), before: ContextSide, after: ContextSide.

## JoinDiagnostic
- harmonic: chordAtEnd (symbol or `no_chord`), lastNote (onset, pitch) or none, prepared: bool, nextNote (onset, pitch)
  or `no_following_note`, resolved: bool, interval: int semitones (next - last) when both exist.
- rhythm: entryOffset ticks (first in-scope onset - a) or none, overlapsPickup: bool, accentTick or none,
  accentDistance ticks (accent - last in-scope onset) or none.
- contextUnavailable: bool.

## RegenReport additions (context arm)
- delayed, dropped, targetSkipped counts; contextApplied: bool.
