# Contracts: MG-2119

- Song marks (opt-in `--song-marks` / `song_marks`): `mg:section {...}` and `mg:motif {...}` text events (FF 01) on the first track.
  Sorted JSON keys.
- Import: the marks restore c.sections (energy, tension) and c.motifs. A malformed mark gives `import.plan_mark_ignored`.
- MusicXML export report: new `key_change` items inside the song (dropped or changed). dropAudibility("key_change") stays `cosmetic`.
- Test name AC-6: provisional `backlog.cap_0502.ac06_replace_keeps_similar_folder`; the lead confirms it.
