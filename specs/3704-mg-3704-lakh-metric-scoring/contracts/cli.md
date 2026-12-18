# Contract: mg_evidence lakh-select and lakh-summary

## lakh-select

`mg_evidence lakh-select --root LAKH --out-dir DIR [--overwrite] [--json]`

- Reads only the inputs in data-model.md. Checks three input sha256 values first (FR-002).
- Writes `DIR/corpus.tsv` (columns `path, md5, track, score, fold, artist_key`; the fold column and the artist_key
  column are authoritative for MG-3705), `DIR/artist_keys.tsv` (`track, artist_key` for every MSD track),
  `DIR/sample1000.tsv`, `DIR/rest.tsv`, `DIR/selection.json`, `DIR/lead_map.tsv`, `DIR/sample1000_lead_map.tsv`
  (corpus.tsv also has `lead_track, lead_median_pitch, lead_name` under rule `mg3706-highest-median-30pct-v1`) via temp files renamed into place.
- Prints the selection.json document (in the mg_evidence envelope with `--json`).
- Refuses (5) an --out-dir inside a Git working tree (FR-016).
- Exit: 0 written; 2 usage; 3 I/O (missing input, unwritable DIR); 5 validation (sha256 mismatch or missing entry,
  malformed match_scores.json); 7 an output exists without `--overwrite`.

## lakh-summary

`mg_evidence lakh-summary --selection selection.json --table table.tsv [--rest-table rest-table.tsv] --out summary.json
[--overwrite] [--json]`

- Reads the MG-3703 table format (header `file, sha256, scorer_sha256, lead_track, row_status, <metric ids>,
  status:<metric ids>`). Refuses (5) a table whose header does not have that form or whose scorer_sha256 differs between
  rows.
- Writes summary.json (data-model.md). Output never contains a path, md5, track id or artist.
- Exit codes as above.

## Studio command used unchanged (MG-3703)

`studio metrics batch --list corpus.tsv --all --lead-lane-from lead_map.tsv --out table.tsv --jobs N` (stage 1)
`studio metrics batch --list rest.tsv --all --out rest-table.tsv --jobs N` (stage 2, no lead map)

## Shared lead-lane rule (core library)

`mg::analysis::leadLaneByRule(const Composition&)` in `include/midigenesis/analysis/lead_lane_rule.h`, name
`kLeadLaneRuleName` = `mg3706-highest-median-30pct-v1` (FR-017); MG-3706 links it from mg_core.
