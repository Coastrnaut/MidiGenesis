# Research: MG-3715

- **R1 Metric values.** Decision: compute in-process the values `analyze --all` prints: the registry report's values,
  then the baseline (legacy v1) entries over them, read from the song as `analyze` loads a MIDI file (openSong, then
  completeOpenedSong). A chart is compiled (compileChart, default options) and its SMF bytes are read the same way,
  so a chart scores as its exported MIDI. Rationale: FR-003; one reading, no subprocess. Rejected: calling
  `midigenesis analyze` as a subprocess (slower, a second process in the core path).
- **R2 Chart structure.** Decision: sections and declared chords come from the chart document (toComposition), held
  beside the metric song and never written into it, so the metrics are those of the exported MIDI. The chord track of
  a chart is the text of its CHORDS lines in order with their section index. For MIDI, sections and chords are the
  imported ones (a song with no sections uses consecutive 8-bar blocks from bar 1, amendment 3).
- **R3 Lanes.** Decision: a lane is a track, identified by name; for the lanes guard its identity is (name, program,
  channel). Lane classes come from the rules file: exact track-name entries first, then GM program ranges, then
  channel 10 as drums; anything else is `other`. Range lookup takes the role and program named in the entry, else the
  track's own.
- **R4 Edit matching.** Decision: per lane, notes are matched exactly on (onset, pitch, length, velocity); the rest are
  matched on (pitch, length, velocity) with an onset difference up to the onset tolerance (a thirty-second, nearest
  first, stable order) and count as unchanged for FR-007; a match with a larger onset difference (up to one bar) is an
  onset shift (FR-008 onset_shift). Rejected: an edit distance over sorted notes (order-sensitive, slower, harder to explain).
- **R5 Term score boundaries.** Decision: closed formulas of FR-002 in double precision; P5 = P75 (or P25 = P95) is
  refused as invalid rules. Unknown values are left out of their family (decision 271). A value beyond the bad bound scores exactly 0, past the good bound exactly 1.
- **R6 Threshold comparison.** Decision: CHART ≥ threshold (owner decision 270, 0.90 in the real file). CHART = mean × gate.
- **R7 Hook-return breaks.** Decision: read an MG-3687 `mg.chart.lock-check/1` record; each `changed` entry is a v4
  fault at its lane and section (section numbers from 1, or a section name), bar = the section's first bar; the record's
  sha256 is in the report. The v1 count of this kind is 0 by definition (breaks are v1-to-v4 events).
- **R9 Range code reuse.** Decision: keep the graded profile in its own files (see plan, MG-3706 coordination).
  Rejected: a graded kind inside range_profile.cpp (unmerged, different score shape, collision risk).
- **R8 accept.py placement.** Decision: in `main()` after `accept()`, outside the rule table, so `rule_hashes` stay
  equal; a FAIL adds a cause and turns a strict pass into `retained reference`; a run error makes the verdict `error`.
