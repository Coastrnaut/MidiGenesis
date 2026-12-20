# Research: MG-1871

## Where the report lives

- Decision: an option of `studio metrics` (`--smf-roundtrip`).
- Rationale: the catalogue values already come from `studio metrics`; one option keeps the surface small and the values
  identical by construction. A new command would duplicate addressing, seeds and catalog plumbing.
- Alternatives: a new `studio daw roundtrip` command (more catalog surface, same output); an option of `studio export`
  (export is a write command; this report writes nothing).

## Which file and which reader

- Decision: the bytes of `studio export --format mid` with no options (`compositionToSmf` V3 + `writeSmf`), read by the
  Midi branch of `ws::readLegacy` factored as `readLegacyMidiBytes`.
- Rationale: that is the file a DAW receives and the reader `--input song.mid` uses, so the test can check the table
  against two independent product runs. Factoring keeps one reader instead of a copy.
- Measured (examples/morning_canon.mgl): 18 of 133 metrics change (to unknown) because a plain MIDI file carries no
  chords; so the planted self-comparison (0 changes) is distinguishable.

## Changed rule

- Decision: exact comparison; known-ness differs counts as changed.
- Rationale: both values come from the same computation; any tolerance would hide small real changes.
