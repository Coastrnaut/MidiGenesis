# Research: Human-referenced bands and style-band diagnosis (MG-661)

No new literature search, download or reading (Clarification Q1). Inputs: the verified lit records
docs/lab/paper/lit/C13.json, C15.json, C16.json and the metric registry formulas.

## R1 Which sources form the reference set?

- Decision: every link of C13/C15/C16 whose `finding` contains a digit (52 links), keyed `<claim reason>:<work_key>`.
- Rationale: "numbers already quoted there" made mechanical; no judgement per link.
- Alternatives: hand-picking links with "reference values" (judgement call, rejected); all links (some quote no number).

## R2 How is a measure matched to a registry metric?

- Decision: a frozen mapping table; match only when numerator, denominator and note population equal the registry
  formula (Clarification Q2).
- Rationale: a band compared with a differently measured metric is the failure the spec forbids.
- Findings (frozen): Choi et al. 2021 chord tone ratio (all melody notes, count) vs `song.melody_chord_tone_time`
  (duration), `song.melody_strong_beat_chord_tones` (strong beats), `harmony.chord_tone_ratio` (on-beat, all tracks):
  mismatch. Dai et al. 2020 repeated melodic phrase coverage vs `form.repeated_block_coverage` (all pitched tracks,
  exact bar blocks): mismatch. Yeh et al. 2021 CT/NCT ratio, the IPSJ expert non-chord-tone share and the crossing
  proportion: mismatch. MAI, SI, CBS, swing ratio, tempo ranges, section-repeat share: no registry metric.
- Consequence: 0 production bands; all 52 sources `literature-only, not transcribed`.
- Alternatives: accepting near matches with a declared difference (rejected: a mismatched measure would be used);
  adding a new registry metric here (rejected: scope, registry and fixture ripple; proposed as follow-up).

## R3 Where does the product read the file?

- Decision: built-in C++ table mirroring the file; tests assert equality; the loader parses any band file for tests
  and tools.
- Rationale: shipped binaries must not depend on docs/ at runtime; the core stays I/O-free here.
- Alternatives: configure-time embedding of the JSON (CMake change, MSVC string-literal limits; rejected).

## R4 What does "soft everywhere" change in the genre specialist?

- Decision: style-metric targets get deviation and soft penalty (as tempo and harmonic rhythm already do); every range
  target is flagged `soft` in the review JSON; band targets are soft and advisory.
- Rationale: metric targets were binary met/missed; genre ranges overlap (C16-R4).
- Alternatives: dropping style ranges entirely (loses information; rejected).
