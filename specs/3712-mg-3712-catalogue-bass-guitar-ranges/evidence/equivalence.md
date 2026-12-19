# MG-3712 scorer equivalence (FR-006, SC-004)

Result: **equal**. No registered metric changes.

- Before: the Lakh stage 1 scorer, `MidiGenesis-tmp/lakh-run/bin-d9a2b42187` (read-only).
- After: d9a2b42187 with only this feature's source changes (theory.h, voice_counterpoint_instruments.cpp,
  orchestrator.cpp), so the comparison isolates MG-3712. Local temporary build, not merged.
- Inputs (outside every repository): the first 200 data rows of the Lakh 1,000-file sample with its lead map, and the
  200 funk parents (v4) with their lead tracks. `studio metrics batch --all --jobs 4`.
- Both runs: 200 of 200 scored per set, 0 failed, 133 metrics, equal headers. Every column is byte-equal except
  `scorer_sha256`, which names the binary and so differs by construction.
- Range gate on the 35 blocked funk titles: of the 31 blocked by range, 27 now pass the hard gate. The other 4 fail on
  ranges outside this feature (the drop-D bass tuning, PROGRAM 38, PROGRAM 61). The 4 blocked by parsing pass the gate
  before and after.

No song, path, per-file value or table is committed here.
