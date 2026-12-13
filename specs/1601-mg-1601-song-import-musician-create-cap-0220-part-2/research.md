# Research: limits of the MIDI reader

- The checks exist in `readSmf` with the codes `midi.too_large`, `midi.too_many_tracks`, `midi.too_many_events`, `midi.tick_overflow`,
  `midi.meta_too_large` and `midi.sysex_too_large`; `readFileBytes` adds `io.too_large`. No test compares the old texts of `readSmf`.
- Decision: test with small limits where a real file would be large (file size, tracks, events), and with the real limits for messages and time. Rationale:
  the length of a message and the time are read from a few bytes, so small files reach these limits.
- Decision: 60 seconds. Rationale: reading is linear in the number of events; a bound near the expected time would fail on a loaded machine.
