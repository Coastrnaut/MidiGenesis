# Data Model: MG-4049

- **SongDamage** (StudioDocument member, cleared at each attach): `problems` (list of the integrity report's lines; empty when
  clean), `checkRan` (false when the report itself failed; its error text is then the one problem), `shownRevision` and
  `damagedNewest` (set when the newest version did not read and an earlier one is shown), `checkedOffWindowThread` (the report
  ran on a thread other than the window's).
- **Damage notice text**: "The song file is damaged: <first problem> (and <N> more). Nothing is stored into it. You can look at
  it here (read-only), restore a backup as a new workspace (File > Restore Backup as New Workspace) or save a recovery copy
  (Edit > Save Recovery Copy)." With `damagedNewest`: "The newest version is damaged; showing version <id>."
- **Edit refusal**: code `ws.health.corrupt`, message "Not stored: the song file is damaged (<first problem>). Nothing is
  stored into it."
