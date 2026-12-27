# Data Model: MG-3844

- **ComposeRequest.themeBelowEntryEnergy** (bool, default false for a request built in code): true = the earlier route
  (theme statements also in sections below the theme track's minimum energy). Stored request key `themeEntryEnergy`,
  written as true when the field is false; a missing key reads back as `themeBelowEntryEnergy = true` (stored before
  MG-3844). The key `themeBelowEntryEnergy` is not written.
- **Report notes**: "theme <id> recurs in N sections" (N = statements kept); per dropped section
  "theme not stated in <label>: energy <e> below the <track> entry energy <m>".
- **ReproCheck.reason**: unchanged; the stored request alone decides the route (no fallback).
