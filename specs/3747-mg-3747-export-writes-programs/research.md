# Research: MG-3747

- Decision: option off by default in the library, on in the two export entry points. Rationale: factory reproof
  compares a fresh compile with archived song.mid files and the identity/analysis paths compare charts with delivered
  MIDI; turning programs on there would break every archived proof. Alternative: on by default (rejected for that reason).
- Superseded by the lead decision in spec Clarifications (programs on request with `--sound-programs`). Earlier decision: reuse `--no-program-changes` as the opt-out. Rationale: `midi-export` already has the flag for the
  production path (MG-2246); one name for one meaning. Alternative: `--no-sound-programs` (rejected: two names).
- Decision: LANE program > own SOUND > SOUND KIT (drum lanes only). Rationale: LANE is the explicit MIDI map
  (MG-3714) and a lane's own SOUND is more specific than the kit's.
- Decision: write per track even when lanes share a channel, with one warning per channel. Rationale: the file then
  states each track's declared sound (DAWs read per-track programs); a GM player's per-channel limit is reported,
  not hidden.
- Decision: `--reader-check` keeps program-free bytes. Rationale: it is a reading check whose midi_sha256 other tools
  compare with the reader's bytes; it writes no MIDI.
