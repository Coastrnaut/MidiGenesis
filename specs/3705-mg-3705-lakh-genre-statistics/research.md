# Research: MG-3705 Lakh genre statistics

Each decision is a reversible lead default (CLAUDE.md) unless the rules file fixes it. "Rules" means research-lakh.md,
sha256 4478ee85…0c412d1c91.

## R1. Where the command lives

- Decision: `mg_evidence lakh-stats` in `tools/evidence`.
- Rationale: Qt-free, links mg_core statistics, never installed; the aggregation is research tooling, not a product
  feature, and it must never be reachable from the studio or MCP.
- Alternatives: a `studio` subcommand of `midigenesis` (rejected: product surface for a research-only dataset step); a
  Python script (rejected: no new Python, CLAUDE.md).

## R2. Quantile definition

- Decision: Hyndman-Fan type 7 (`quantile7` in experiment_stats.h), over known values only.
- Rationale: the core's existing definition, already the stats.py port; matches R and numpy defaults, so research can
  check numbers independently.
- Alternatives: type 1/6 (rejected: no reason to diverge from the core).

## R3. Bootstrap

- Decision: cluster bootstrap over artist keys, 2,000 resamples, 95% percentile interval via `limits`, seed = first 8
  bytes of sha256("3705:" + population + "|" + metric). One loop per (population, metric): `drawClusterUnits` once per
  resample, then the five quantiles from one sort of that resample.
- Rationale: files of one artist are correlated, and the folds are artist folds, so the CI must resample artists.
  Computing five quantiles from one resample is 5x cheaper than five `clusterBootstrapCi` calls and gives jointly
  consistent intervals.
- Alternatives: file-level bootstrap (rejected: too narrow under artist clustering); `clusterBootstrapCi` five times
  (rejected: cost).
- Population names for seeds: `genre/<Label>/<tierset>`, `genre/<Label>/T1`, `genre/<Label>/<tierset>/fit<k>`, `all`,
  `all_lakh_full`, `lastfm/funk`, `lastfm/industrial`.

## R4. Artist key and fold

- Decision: artist name from unique_tracks.txt (field 3 of `<SEP>`), surrounding ASCII spaces stripped, ASCII A-Z
  lowercased; fold = sha256("lakh:" + key) read as a 256-bit big-endian integer, mod 5 (a running remainder over the 32
  digest bytes).
- Rationale: rules 1.5 and 7 (no artist id in the track list). Python's full casefold has no small C++ equivalent; the
  count of keys with non-ASCII bytes is reported so research can judge the effect (spec Clarifications).
- Alternatives: a Unicode case-folding table (rejected for now: size and maintenance; can be an amendment).

## R5. Corpus rule order and ties

- Decision: (1) per file, best-scoring MSD track (ties: smallest track id), drop if score < 0.5; (2) per track, keep the
  highest-scoring file (ties: smallest MD5); (3) drop mismatched tracks; (4) validity filters on the kept file only, with
  no fallback to the track's next file. Each drop counted once, first reason wins (FR-009).
- Rationale: rules 1.2-1.4 and 8 in their written order; no fallback keeps the rule "one file per song: the
  highest-scoring" literal.
- Alternatives: filter validity before de-duplication (rejected: changes which file represents a track, against 1.3).

## R6. T3 counting base

- Decision: an artist's T1/T2-labelled tracks are counted over the one-file-per-track set after steps 1-3 of R5, before
  validity filters.
- Rationale: research's counts in rules 7 and 8 use that base; an artist label should not depend on MIDI validity.
- Alternatives: all labelled MSD tracks in the tagtraum files (rejected: not research's base; would change T3 counts
  substantially); kept files after validity (rejected: label depends on MIDI quirks).

## R7. Descriptive tier and Last.fm n rule

- Decision: descriptive genres use the smallest tier set reaching 100; Last.fm sets follow the n rule (quantiles only at
  n >= 100), with label distribution always reported. Both reported to research (rules 7 wording differs).

## R8. Last.fm input

- Decision: a tab-separated export `tid<TAB>tag<TAB>val` made once with the `sqlite3` command-line program
  (quickstart.md); the tool records its sha256. Tags matched after ASCII lowercasing against the two ASCII sets. Top 3
  by value, ties broken by tag text ascending (byte order). Strongest = maximum val of the track.
- Rationale: no SQLite outside the Qt workspace library, and mg_evidence must not link Qt.
- Alternatives: vendoring SQLite into the evidence tool (rejected: new third-party code and licence inventory for a
  descriptive-only block).

## R9. Input formats (observed, rules 7)

- unique_tracks.txt: `track<SEP>song<SEP>artist<SEP>title`, UTF-8.
- msd_tagtraum_cd2c.cls / cd2.cls: `#` comment lines; `track<TAB>label[<TAB>minority]`.
- sid_mismatches.txt: lines starting `ERROR: <SONG TRACK>`; the track id is the second token inside `<...>`. Lines not
  in that form are counted as `unparsed_mismatch_lines` and reported.
- match_scores.json: `{track: {md5: score}}`.
- Score table: contracts/lakh-score-table.md.

## R10. Number formatting and canonical form

- Decision: mg_evidence's canonical JSON writer (sorted keys, two-space indent, LF, final newline); statistics as JSON
  numbers formatted from the value rounded half-away-from-zero to 6 decimals, trailing zeros removed (`1.5`, `0`,
  `-0.000001`), `-0` written as `0`.
- Rationale: byte identity across platforms without depending on shortest round-trip formatting of the C++ library.

## R11. Output size and privacy

- Decision: about 2-4 MB JSON. No quantile over fewer than 100 files: a fold-fit set normally holds about 4/5 of a
  profile genre (at least about 160), but when one fold is very large (a prolific artist) and the fit set falls below
  100, that fold row carries counts only and is marked `fit_too_small`. Counts are allowed at any size. No identifier of any input is written (test `evidence.lakh_stats_no_per_song`
  scans the output for every synthetic id, md5, artist and path).
