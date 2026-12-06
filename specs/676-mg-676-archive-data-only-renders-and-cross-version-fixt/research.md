# Research: MG-676 archive data-only renders

- R1 Render format. Decision: Standard MIDI File format 1 (the song export writer, V3) plus a JSON note list.
  Rationale: SMF is the open format every DAW and many libraries read; JSON lets a reader get exact ticks without a MIDI
  parser. Alternatives: MusicXML (lossy for timing, larger), CSV (no nesting for tracks).
- R2 Source of the renders. Decision: the staged backup snapshot (opened read-only through the StoreOpener). Rationale:
  the renders then describe exactly the archived database. Alternative: the live store (race with concurrent writes).
- R3 Note list vs score. Decision: derive the note list from the SmfFile written. Rationale: SMF and JSON can never
  disagree; V3 overlap rewrites are counted. Alternative: from the score (would disagree with the MIDI on overlaps).
- R4 Naming. Decision: by head revision id; branch names only in the index. Rationale: branch names can hold any
  characters; revision ids are fixed-alphabet.
- R5 Cap. Decision: 64 heads. Rationale: container limit 256 entries = 3 fixed + 64 assets + 2x64 renders + index.
- R6 Database-free reader. Decision: in archive_container.cpp, reads entries into memory with a bound (16 MiB each)
  and checks SHA-256 against the manifest. Alternative: extract to disk (needs a scratch folder).
- R7 Cross-version test in core-only builds. Decision: the Qt-free part runs everywhere; the SQLite reproduce part only
  in full builds, under the same test name. Rationale: the SQLite adapter is Qt (workspace_qt).
- R8 Fixture writer. Decision: the product CLI (`midigenesis_ws import` + `studio export --format archive`) from
  R6-004 song main-01. Rationale: the fixture is a real user-made archive, not a test-built one.
