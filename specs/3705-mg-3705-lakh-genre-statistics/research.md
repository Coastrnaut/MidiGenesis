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

- Decision: read `artist_key` and `fold` from MG-3704's corpus.tsv; never recompute (research condition relayed by the
  lead, 2026-12-18). The bootstrap clusters are the distinct `artist_key` values.
- Rationale: one artist key everywhere (selection, folds, T3, CIs); MG-3704 owns the casefolding rule.
- Alternatives: recomputing from unique_tracks.txt (rejected by research: two keys could diverge).

## R5. Corpus rules

- Decision: none applied here. corpus.tsv is the kept set; selection.json's counts are copied unchanged into the output
  `selection` block; MG-3705 adds `score_failed` (table rows not `ok`).
- Rationale: MG-3704 FR-003 applies rules 1.2-1.4 and 8 in a fixed order; applying them twice would risk two kept sets.
- Join: corpus path = table `file` entry text (MG-3704 scores corpus.tsv as the list, so entries equal paths). Any
  difference refuses (`lakh.join`).

## R6. T3 counting base

- Decision: an artist key's T1/T2-labelled tracks are counted over corpus.tsv (one file per track, after every corpus
  rule). Research's planning counts (taken before the validity filters) are not binding.
- Alternatives: all labelled MSD tracks in the tagtraum files (rejected: needs a second artist key source).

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

## R9. Input formats

- corpus.tsv (MG-3704 FR-008 plus `artist_key`): header; path, md5, track, score, artist_key, fold; ascending MD5.
- selection.json: schema `mg.lakh.selection.v1`; read as JSON and copied (counts only; it holds no path or id).
- Stage tables: MG-3703 header `file sha256 scorer_sha256 lead_track row_status <id>... status:<id>...`; metric columns
  are the `<id>` columns; empty cell = unknown.
- msd_tagtraum_cd2c.cls / cd2.cls: `#` comment lines; `track<TAB>label[<TAB>minority]`.
- Last.fm export: `tid<TAB>tag<TAB>val` (R8).
- See contracts/lakh-score-table.md.

## R10. Number formatting and canonical form

- Decision: mg_evidence's canonical JSON writer, pretty form (sorted keys, two-space indent, LF, final newline);
  statistics rounded half-away-from-zero to 6 decimals, then written by the writer's shortest-repr float form
  (`1.5`, `0.123457`, `5e-06`), `-0` written as `0`.
- Rationale: byte identity across platforms without depending on shortest round-trip formatting of the C++ library.

## R11. Output size and privacy

- Decision: about 2-4 MB JSON. No quantile over fewer than 100 files: a fold-fit set normally holds about 4/5 of a
  profile genre (at least about 160), but when one fold is very large (a prolific artist) and the fit set falls below
  100, that fold row carries counts only and is marked `fit_too_small`. Counts are allowed at any size. No identifier of any input is written (test `evidence.lakh_stats_no_per_song`
  scans the output for every synthetic id, md5, artist and path).
