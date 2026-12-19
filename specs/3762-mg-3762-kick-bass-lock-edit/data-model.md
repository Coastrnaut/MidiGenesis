# Data model: MG-3762

- KickLockOptions: window (ticks, 1..one beat), kickPitches (set of 0..127, non-empty).
- KickLockReport: bassNotes, onKickBefore, onKickAfter, moved[] {index (in the track's note order), from, to}.
