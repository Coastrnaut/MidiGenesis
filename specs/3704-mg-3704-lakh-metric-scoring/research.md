# Research: MG-3704 Lakh scoring

## R1. Where the selection logic lives

- Decision: `mg_evidence lakh-select` and `lakh-summary` in `mg_evidence_lib` (tools/evidence).
- Rationale: mg_evidence is the Qt-free C++ home of experiment evidence logic (CLAUDE.md: heavy experiment logic in
  C++ behind `studio` commands and `mg_evidence`); it links mg_core only and is guarded by `governance.r7_evidence_no_qt`.
- Alternatives: a Python script under scripts/experiments (rejected: logic is not thin; validity filters parse MIDI);
  a `studio` command (rejected: dataset selection is research tooling, not product).

## R2. MIDI reading for the validity filters

- Decision (revised at implement: the doc reader drops End Of Track events, which the length rule needs):
  `mg::midi::readSmf` (the product's raw SMF reader) for tempo, time-signature, note and channel data;
  tempo and metre events merged across chunks by tick, later chunk wins at equal ticks (spec clarification).
- Rationale: it exposes per-chunk raw events with channels and End Of Track, which the pitched/drum counts and the
  length need; the product importer builds a Composition and loses chunk identity.
- Consequence: a file that the doc reader parses but the product loader refuses is still selected; it shows up as a
  failed row (`error: parse`) in the stage 1 table and is counted there. This is recorded, not hidden.

## R3. Length and 4/4 share

- Decision: end tick = max(last note-off tick, last end-of-track tick) over all chunks; seconds from the merged tempo
  map (500,000 us per quarter before the first tempo event); 4/4 share = ticks under a 4/4 signature / end tick (end tick
  0 counts as length 0 s, dropped as too short).
- Rationale: matches research's "4/4 for at least 90% of its length" in score time, which is what bar-based metrics see.

## R4. Score distribution and the 0.5 cut

- Decision: report best-score counts in 20 bins of 0.05 (`[0,0.05)` ... `[0.95,1.0]`) in selection.json; the cut stays
  0.5 as research fixed it (research measured every best score >= 0.58, so nothing is expected to be removed).

## R5. Mismatch list parsing

- Decision: a line counts when it starts with `ERROR: <` and holds two space-separated ids before `>`; the second is
  the track id. Other lines are counted as unparsed (research's own regex is the same rule).

## R6. Artist fold

- Decision: key = strip(spaces) then casefold (ASCII + simple folding of Latin-1 Supplement, Latin Extended-A, Greek,
  Cyrillic uppercase); fold = sha256("lakh:" + key) as a big-endian 256-bit number mod 5, computed as the running
  remainder over the digest bytes. The count of kept tracks whose name holds letters outside the folded rules (or `ß`)
  is reported as `artist_fold_limited`.
- Rationale: matches research's rule for every ASCII and most European names; the corpus.tsv fold column is
  authoritative for MG-3705.

## R7. Stage 2 list

- Decision: every `*.mid` file under `lmd_full/<hex>/` whose MD5 (file stem) is not in corpus.tsv, ascending MD5,
  unfiltered. Validity-dropped matched files are therefore in stage 2 (they are Lakh files, scored for the no-genre
  reference only).

## R8. Tests never read the dataset

- Decision: the test writes a synthetic folder (match_scores.json, unique_tracks.txt, sid_mismatches.txt, a sha256 file
  and SMF files written with `midi::writeSmf`) under the build tree; nothing names MidiGenesis-tmp.
