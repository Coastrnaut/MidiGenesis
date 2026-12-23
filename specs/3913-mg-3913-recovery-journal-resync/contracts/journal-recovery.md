# Contract: journal recovery (MG-3913)

- Returns the last verified record; skips any number of damaged or torn records anywhere in the file.
- `journal.empty` when no record verifies (unchanged code and message).
- Writing: unchanged bytes per record.
- Classic autosave failure: one status message per streak, "Autosave failed: <reason>. The song is not saved in the
  recovery journal; save it with File > Save."; label `autosaveStatusLabel` "Autosave failed"; no dialog.
