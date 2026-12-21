# Research: MG-2543

- Decision: record dropped notes inside `applyPipeline`'s existing loop. Rationale: it is the only place that decides
  what is dropped; recomputing elsewhere could disagree. Alternative: a separate analysis pass over layer and song
  (rejected: duplicates the region rule).
- Decision: lengths as ticks in the report, formatted as bar.beat.tick with `TimeMap::positionAt` in the text.
  Rationale: same form as the playhead (MG-513). Alternative: seconds (rejected: tempo-dependent and not the source's
  "phrase length").
- Decision: cap listed lines at 32 per output, always print the total. Rationale: a 4096-note layer would flood the
  terminal. Alternative: no cap (rejected).
- Decision: pitch as `theory::midiPitchName` plus MIDI number. Rationale: existing sharp spelling, exact number.
- Decision: test with QtTest under tests/unit (glob-registered). Rationale: no new driver program, so no honesty entry
  and no core-filter dropped-list row (Qt tests are not built in the core preset).
- Note on MG-498: the before/after diff compares written versions only; dropped notes are in neither, so the pipeline
  apply report is the surface that can show them (the ledger's "@ pipeline-report").
