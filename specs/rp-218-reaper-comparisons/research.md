# Research: REAPER comparisons (RP-218)

- **D1 Comparison set.** Decision: C1 note events, C2 tempo map at bar lines, C3 time signatures, C4 track count and
  names, C5 end-of-song position (N2', IDEA-08); C6 take-lane offsets and loop source (IDEA-09, MG-1157); C7 stem set
  equals pack roles (MG-1158, process only); C8 event-stream stress classes (IDEA-11). Rationale: these are the fields
  an automated host readback can expose and the origin rows name. Alternatives: audio comparison (rejected: OPP-21,
  acoustic checks stay product QA; no audio-equality claim).
- **D2 Tolerances.** Decision: events and time signatures exact after ticks-per-quarter rescaling; bar-line seconds
  within 1 ms. Rationale: integer ticks admit exactness; a host may store tempo as floating point; at 960 ppq and
  120 bpm one tick is about 0.52 ms, so 1 ms allows at most about 2 ticks of drift at a bar line. Alternatives:
  exact seconds (rejected: false mismatches from float storage).
- **D3 Stress corpus.** Decision: reuse E07's event classes and add host-only cases (overlapping same-pitch notes,
  zero-length notes, simultaneous tempo and meter change, events after end of track, running status, very long file).
  Rationale: steer12-6 row 48 "Reuse E07's event classes and add only the host-specific cases".
- **D4 Writer fallback.** Decision: label `export_not_host`; never a host row. Rationale: steer 93335f23b row 8.
- **D5 Order.** Decision: synthetic fixtures first, then lead-authorized MIDI-lane derivatives per build and T2 cell.
  Rationale: steer12-6 §5 item 10; never pool builds.
- **D6 Blockers.** T6; MG-1156 receipt; MG-1090; MG-1157/1158 for C6/C7; the owner's REAPER install and licence
  decision. Until each clears, the dependent rows are `not_run (reason)`.
