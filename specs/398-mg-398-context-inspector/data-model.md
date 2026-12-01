# Data model: MG-398

- **InspectorSelection** (copy of the shared selection's state, view only): tracks (sorted), activeTrack (0 = none),
  range (optional RangeScope), notes (sorted IDs).
- **Inspection** (derived, never stored): kind (Nothing | Track | Notes | Range; precedence Notes > Range > Track);
  title; rows (id, label, value, locked); lockLines (text); notes (existing selected IDs); missingNotes; lockedNotes;
  trackId; trackLocked; rangeLine (range summary when notes also selected); canEditNotes / canEditTrack and reason.
- **InspectorEdit**: kind (SetVelocity | Transpose | LockNotes | UnlockNotes | RenameTrack | SetInstrument | LockTrack |
  UnlockTrack); notes; track; value (velocity 1..127, semitones -24..+24, program 0..127); text (track name, 1..64
  bytes after trimming, MG-438 rules).
- Rules: note edits are all-or-nothing; any missing, locked or region-locked target refuses the whole edit; lock and
  unlock commands change only lock flags; the song is unchanged on every refusal.
