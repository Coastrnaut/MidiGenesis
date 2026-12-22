# Data Model: MG-2372

- BassOptions / BassRequest (appended): `deliberateRubs` (note ids, duplicates count once; default empty),
  `syncopatedKicks` (bool, default false).
- BassMeasures (appended): `deliberateRubs` (count), `syncopatedKicks`, `syncopatedMet` (counts), `syncopatedAlignment`
  (share rounded to 4 places; -1 when no syncopated kick or the switch is off).
- BassCandidate (appended): `keptRubs` (note ids kept unchanged, ascending).
- Findings (new codes, Info): `bass.deliberate_rub` (bar of the rub; track = bass, other = kick track),
  `bass.syncopated_kick_missed` (bar of the kick).
- Error: `orch.bass.rub` - unknown note, not locked, no kick, or not within the flam window (on a kick or too far).
