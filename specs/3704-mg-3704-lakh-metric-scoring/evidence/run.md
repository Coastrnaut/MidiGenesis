# MG-3704 run record (2026-12-18)

Only counts and hashes are recorded here. Every per-file output stays in MidiGenesis-tmp/lakh-run.

## Builds
- Selection and stage 1 use bin-d9a2b42187, branch feat/mg-3704-lakh-scoring at d9a2b42187. That build includes MG-3703
  c4f5d6d0135df717e1a7dbbfe484601b8957c29c (lead by index).
- The scorer reports scorer_sha256 1aa31dbb96f1800d0c81ccebb921c09f2d5df452829b14d76a8ea0ef932b2b40 and source commit
  350bae458934529d6fde9d7a01dcd69f2ae95d45.

## Inputs (sha256, checked against lmd_full.tar.gz.sha256)
- match_scores.json: 267bc606dfa21f0ad0601a4a080972cd4ae8088fe4003b9bb2811b5be060a102
- msd-mismatch/sid_mismatches.txt: 5aae73d9ef1611ad9e875d72bacd41801b1f07865f2954ecfec45acc8ecdf70d
- msd/unique_tracks.txt: f9bb19e7f5d39b22c958a3653f0fac60411fb0e4f0405f5a547d613d81adaa3a

## Selection (selection.json sha256 561cf5cd7d11dd5902fea186a30a1a9c1d0d13434307f2344a9c90007597cbd5)
| step | kept | removed |
|------|------|---------|
| matched_md5 | 45,129 | 0 |
| score_cut | 45,129 | 0 |
| msd_mismatch | 42,853 | 2,276 |
| one_per_track | 18,110 | 24,743 |
| artist | 18,110 | 0 |
| validity | 13,733 | 4,377 |

Research's numbers, compared:
- one_per_track keeps 18,110, equal to research's 18,110.
- The MSD-mismatch step removes 2,276 files. Research's 895 counts tracks, not files.

Removals by reason (the first reason wins):
- duplicate_per_track: 24,743
- length_above_600s: 160
- length_below_60s: 533
- metre_4_4_below_90pct: 1,071
- missing_file: 0
- msd_mismatch: 2,276
- no_artist: 0
- no_drum_track: 1,464
- parse: 209
- pitched_tracks_below_3: 940
- score_below_0_5: 0

Other counts:
- lmd_full holds 178,561 files.
- Stage 1 has 13,733 rows.
- Stage 2 has 164,828 rows. They are counted and never scored (research-lakh.md section 21, owner decision 248).
- There are 6,699 artist keys; 0 have a limited artist fold.
- Lead lanes follow rule mg3706-highest-median-30pct-v1:
  - 13,731 files are mapped as `#N`;
  - 2 files have no lead;
  - 0 files failed to load.

## Determinism (SC-003)
- lakh-select was run twice into two folders, and the outputs are byte-identical.
- On the index build, the selection bodies equal the earlier build's; only the list header lines changed, to `# `.
- The 1,000-file sample was scored on the name-map build, bin-1778d48790, with scorer f742b4c3…7aa2. At `--jobs 1` and
  `--jobs 4` both tables have sha256 277abd78217ac02877cfa602a4e6f62a6e21be21d21d3051328519b2c8802755.

## Stage 1
- The table is stage1.tsv, sha256 19bbb1a3dadbe600d494360fadba6626f6e80f5be00acfdefd3324f90704c2bd: 13,733 rows,
  13,733 scored, 0 failed, 133 metrics.
- 13,731 rows were scored under the `#N` lead map.
- The run took 41.3 min (12:48:12 to 13:29:31 EST) at `--jobs 8`, beside a running gate.
- evidence/summary.json (sha256 ec969f1596f3cfc4661721b26733809046b0e50762b8bc73dd1a14da8e2287c5) is lakh-summary's
  counts-only output.

## Guard: no metric changes (SC-006)
`git diff --stat main...feat/mg-3704-lakh-scoring -- src include` lists:
- the new src/analysis/lead_lane_rule.cpp and include/midigenesis/analysis/lead_lane_rule.h (MG-3706's shared lead
  rule);
- MG-3703's own files (metrics_batch, studio).

No metric implementation is changed.

## Hygiene (SC-005)
- The committed files hold no dataset path, md5 or TR id.
- The only file names in them are the three dataset-relative input names above.

## Attribution
S1261 Lakh MIDI Dataset (Raffel 2016), CC-BY 4.0; S1262 Million Song Dataset (Bertin-Mahieux et al. 2011); S1263
tagtraum genre annotations (Schreiber 2015), research-only; S1264 Last.fm dataset (licence unverified). Statistics only.
