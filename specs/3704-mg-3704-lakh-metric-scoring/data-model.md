# Data model: MG-3704

## Inputs (read-only, under --root)

| File | Use |
|------|-----|
| `match_scores.json` | `{track_id: {md5: score}}`; best track per MD5 |
| `msd/unique_tracks.txt` | `track<SEP>song<SEP>artist<SEP>title`; artist key per track |
| `msd-mismatch/sid_mismatches.txt` | `ERROR: <SONG TRACK> ...`; excluded tracks |
| `lmd_full.tar.gz.sha256` | `sha256 *relative/path` lines; checked for the three files above |
| `lmd_full/<h>/<md5>.mid` | MIDI file per MD5 |

## Selected file (corpus.tsv row)

Header lines of corpus.tsv, sample1000.tsv and rest.tsv start with `# ` so `studio metrics batch` reads them as comments.

`path` (absolute), `md5`, `track`, `score` (shortest round-trip decimal), `fold` (0-4), `artist_key` (the casefolded,
stripped artist name, escaped: `\` as `\\`, tab as `\t`; the fold is computed from the unescaped key). Header:
`path\tmd5\ttrack\tscore\tfold\tartist_key\tlead_track\tlead_median_pitch\tlead_name`. Ascending md5. `lead_track` is the index
in the song's track list as `analyze` opens it, `lead_median_pitch` its median pitch (shortest decimal) and `lead_name`
its name (escaped); all three empty when the rule finds no lead (FR-017).

## Lead maps (lead_map.tsv, sample1000_lead_map.tsv)

`# lead rule mg3706-highest-median-30pct-v1`, then `path<TAB>track name` for each mappable kept file (FR-018); the
`--lead-lane-from` input of `studio metrics batch`.

## Artist keys (artist_keys.tsv)

`track`, `artist_key` (same escaping) for every unique_tracks.txt line, in file order. Header `track\tartist_key`.

## Stage 2 row (rest.tsv)

`path`, `md5`. Header `path\tmd5`. Ascending md5.

## Selection summary (selection.json, schema mg.lakh.selection.v1)

- `inputs`: {file: sha256} for the three checked inputs.
- `steps`: ordered list of {step, kept, removed} for: matched_md5, score_cut, msd_mismatch, one_per_track, artist,
  validity.
- `removed`: {reason: count} with reasons `score_below_0_5`, `msd_mismatch`, `duplicate_per_track`, `no_artist`,
  `missing_file`, `parse`, `length_below_60s`, `length_above_600s`, `pitched_tracks_below_3`, `no_drum_track`,
  `metre_4_4_below_90pct`.
- `score_bins`: 20 counts.
- `mismatch_lines_unparsed`, `mismatch_tracks`.
- `folds`: [5 counts]; `artist_keys`: distinct keys among kept; `artist_fold_limited`.
- `lmd_full_files`, `stage1_rows`, `stage2_rows`, `sample_rows`.

Invariant: `matched_md5` kept = sum of every removed count + stage1_rows.

## Aggregate summary (summary.json, schema mg.lakh.summary.v1)

- `selection`: the whole selection summary (counts and input hashes only).
- `stages`: {stage1: StageSummary, stage2?: StageSummary}; StageSummary = `scorer_sha256`, `rows`, `scored`, `failed`,
  `failed_by_reason` {io, parse, melody-track, other}, `metrics` {id: {known, unknown}}.
- `attribution`: fixed text naming S1261-S1264.
- Never: paths, md5s, track ids, artist names, per-file values.
