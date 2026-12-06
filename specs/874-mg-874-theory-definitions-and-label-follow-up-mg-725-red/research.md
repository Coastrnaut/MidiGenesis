# Research: MG-874

- Decision: delta definitions file. Rationale: each change is visible with its source; version 1 stays the single text
  of unchanged rules. Alternatives: full copy (hides the changes; two texts to keep in step).
- Decision: author version 2 with validity.py. Rationale: it authored version 1, owner rule keeps experiment fixture
  tooling in scripts/experiments, add to an existing file. Alternatives: a C++ tool (no reuse), hand-written labels
  without a generator (not reproducible).
- Decision: held tendency tones are checked (note sounding at tc - 1). Rationale: textbook practice treats a prepared
  seventh and a tied leading tone as tendency tones that still resolve (MG-742 M4); the literal version 1 reading is
  recorded by MG-742 as P-RD1. Alternatives: keep the literal reading (silent on held tones).
- Decision: crossing persistence of one beat. Rationale: finding 4 asked for a time-based reading; one beat matches the
  version 1 phrase-end minimum granularity. Alternatives: two beats (misses a crossed half bar of quarters).
- Decision: separation `sep/1` by pitch rank per onset. Rationale: simple, deterministic, versioned; recorded per
  finding. Alternatives: nearest-pitch voice leading (needs search; later version).
- Decision: performed-MIDI `pre/1` thresholds 30 ticks snap, 120 ticks rest bridging. Rationale: same tolerance as the
  MG-753 realised readings (PPQ/16) and a sixteenth note. Alternatives: none recorded.
