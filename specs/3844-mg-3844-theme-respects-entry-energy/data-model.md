# Data Model: MG-3844

- **ComposeRequest.themeBelowEntryEnergy** (bool, default false): true = the earlier route (theme statements also in
  sections below the theme track's minimum energy). Package request key `themeBelowEntryEnergy`, written only when true,
  read with default false.
- **Report notes**: "theme <id> recurs in N sections" (N = statements kept); per dropped section
  "theme not stated in <label>: energy <e> below the <track> entry energy <m>".
- **ReproCheck.reason**: "identical canonical MIDI (theme route before MG-3844)" when the fallback matched.
