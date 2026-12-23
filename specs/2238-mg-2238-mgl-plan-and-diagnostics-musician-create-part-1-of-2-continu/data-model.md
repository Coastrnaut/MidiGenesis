# Data model: MG-2238

- InputKind: Midi | SongText | MglText | MglJson | Unknown. Midi wins when bytes start with `MThd`; MglText needs an `MGL`
  header after optional BOM, blank lines and `//` comments, and a parsed COMPOSITION; MglJson needs JSON that `fromJson`
  accepts; SongText is the `.txt` fallback; Unknown otherwise (callers keep today's route, MIDI read).
- Diagnostic quote (derived, never stored): string, at most 40 bytes after sanitizeText, "..." when clipped; `end of file`
  at end; empty when no position and no pointer.
- RoleInstrumentRule: role (TrackRole), instrument (catalogue name, must exist), reason (shown in the error). Shipped
  table: 0 rows. A rule naming an unknown instrument is a programming error caught by the test.
