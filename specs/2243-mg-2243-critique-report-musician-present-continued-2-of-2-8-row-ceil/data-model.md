# Data model: MG-2243

## AgentFinding (existing, MG-472) - new derived text
- `supportText()`: "confidence C; P of N cited notes present" | "confidence C; no notes cited" |
  "confidence not recorded; P of N cited notes present" | "support not recorded". C as written by the severity (3 significant digits); P = present cited notes (target.notes), N = cited notes (noteIds).

## NavigationTarget (existing) - new field
- `wholeSong` (bool): song length L >= 1 bar, notes and missingNotes empty, fromBar == 1, toBar >= L.
- `text()`: when wholeSong, "<track or all tracks>, whole song" followed by the sections are omitted.

## Fix (existing, MG-750) - new code
- `mgl.arr.too_many_tracks`: one text edit, empty range at the start of the first `TRACK` line, replacement "CHANNELS REPEAT\n", rationale "write CHANNELS REPEAT above the tracks so the later melodic tracks share channels (for a file that a DAW plays)".
