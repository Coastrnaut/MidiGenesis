# Contract: damaged preference entries (MG-4175)

- `activePreferences`, `activeSectionPreferences`, `preferenceSummary`: readable choices after the latest reset; a
  damaged entry is left out. Store errors (`ws.store.*`) still fail.
- `damagedPreferences(song, task)`: damaged entries after the latest reset, oldest first, each with id and reason.
- `preferenceSummary(...).damaged` and its text: " N stored choice(s) could not be read and are left out: <id>, <id>."
  appended only when N > 0.
- `resetPreferences`: `orch.preference.noop` only when there are neither readable nor damaged entries after the latest
  reset; otherwise appends one reset record (`retired_damaged` only when above 0) and returns `retired` and
  `retiredDamaged`.
- Panel: a last list line "Left out: N stored choice(s) of this task could not be read (<ids>)."; reset status names
  the damaged entries it retired.
