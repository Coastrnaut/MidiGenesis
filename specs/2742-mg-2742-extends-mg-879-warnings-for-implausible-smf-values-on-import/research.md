# Research: MG-2742

## R1 Where the legacy commands print warnings
- Decision: an optional `std::ostream*` warnings parameter on the shared loader, given by `loadAny` (standard error).
- Rationale: one place covers every legacy command; the metrics batch and other callers pass nothing and stay silent, so
  their outputs do not change.
- Alternatives: print in each command (many call sites, easy to miss one); print inside openSong (would also change
  the studio and batch outputs).

## R2 Tolerating a missing End Of Track
- Decision: a read limit, off by default, set only through the workspace import's open options.
- Rationale: the strict refusal is part of the export.smf_contract refusal list and of the unit tests; the person's own
  import is the route P-E-0039 names. A chunk is tolerated only when every byte of it was read as events.
- Alternatives: accept everywhere (changes the refusal golden and scoring readers); route through `--lenient` (that
  already reports `midi.track_end_missing` as a loss, but the person must ask for it).

## R3 Defaults assumed
- Decision: an open note added by openSong when asked, from a scan of the file's tick-0 meta events (0x51 tempo, 0x58
  time signature, 0x59 key signature) on any track.
- Rationale: the import result itself cannot tell "absent" from "120 qpm written", the raw file can; an open note is
  printed by the workspace import as `code: message`, the agreed form.
- Alternatives: flag "preset-looking" values (cannot be told from a deliberate 120/4-4; rejected in the spec).
