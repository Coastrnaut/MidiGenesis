# Contract: originality screen report (`midigenesis.originality_screen/1`)

Fields (always present):

- `schema`: `midigenesis.originality_screen/1`
- `kind`: `near_literal_screen`
- `statement`: "Near-literal screen: it finds melodic n-grams that the song shares with the given reference sources
  only. It is not a judgement of overlap risk or merit." (fixed text)
- `disclaimer`: the engine's disclaimer string from `screenOriginality`
- `detector`: {`name`: `near_literal_ngram`, `version`: `mg-085/1`, `n`: 6, `unit`: top line of each pitched track,
  `symbols`: pitch interval clamped to +/-12 semitones and duration-ratio class, `transposition`: `invariant`,
  `transposition_rule`: "Pitch intervals and duration ratios are compared, never absolute pitches, so a copy transposed
  by any interval gives the same overlap and is reported as a hit when the original is."}
- `threshold`: {`value`, `status`: `uncalibrated` (default 0.35) | `caller_set`, `rule`: "hit when an overlap is at
  least the threshold; overlap = shared n-grams / n-grams of the reference line", `note`: "0.35 stays uncalibrated
  until experiment E04 reports"}
- `outcome`: `hit` | `clear` | `not_screened`
- `max_overlap`: number (6 decimals)
- `song_lines`: [{`track`, `notes`, `ngrams`}]
- `sources`: [{`label`, `provenance`, `lines`: [{`track`, `notes`, `ngrams`}], plus `file`, `sha256` (CLI)}]
- `matches`: [{`source`, `provenance`, `reference_track`, `track`, `overlap`, `hit`}], ordered by overlap desc, then
  source, reference_track, track.

Routes:

- CLI `studio screen (--score FILE|--input FILE|--project DIR) --references MANIFEST [--threshold X] --json`;
  exit codes 0,1,2,3,4,5,7 (R6-061 table); verdict in `result.outcome`; result also has `inputs.references`
  {file, sha256}.
- MCP `score.screen` {project_id/candidate target, references[{label, provenance, notes[{pitch,start,duration}]}],
  threshold?} -> {revision, screen}; read-only.
- GUI bundle export: `originality_screen.json` (outcome `not_screened` until a reference picker exists).
