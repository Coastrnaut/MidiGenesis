# Quickstart: MG-3705 Lakh genre statistics

## Prerequisites

- MG-3704 done: `corpus.tsv`, `selection.json` and the stage 1 `table.tsv` (optionally `rest-table.tsv`) in its run
  folder under MidiGenesis-tmp (never inside a Git working tree).
- tagtraum `msd_tagtraum_cd2c.cls` (sha256 9c7e3437…) and `msd_tagtraum_cd2.cls`, and the rules file `research-lakh.md`
  (sha256 4478ee85…0c412d1c91, or 6acc66cb…c9b84b62bb with amendment 1, section 10), in MidiGenesis-tmp.
- `mg_evidence` built (Release, agent preset, through the build token).
- Check `.claude/worktrees/build-tokens/QUIET` first; never run during a quiet window.

## 1. Synthetic tests (no dataset)

```
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R ^evidence\.lakh_stats_ -j 8 --timeout 900"
```

Expected: `evidence.lakh_stats_rules`, `_determinism`, `_no_per_song`, `_refusals` pass.

## 2. Last.fm export (optional, once)

With the `sqlite3` command-line program, in the Last.fm folder of MidiGenesis-tmp:

```
sqlite3 -separator "	" lastfm_tags.db "SELECT tids.tid, tags.tag, tid_tag.val FROM tid_tag JOIN tids ON tid_tag.tid = tids.rowid JOIN tags ON tid_tag.tag = tags.rowid ORDER BY 1, 2;" > lastfm_tags.tsv
```

(The separator is one tab character.) Record the export's sha256; it is also written into the output.

## 3. Real run (twice, for byte identity)

```
T=C:/GIT/MidiGenesis-tmp
mg_evidence lakh-stats --rules $T/steer-dialogue/quality-metrics/research-lakh.md \
  --corpus $T/lakh/run/corpus.tsv --selection $T/lakh/run/selection.json --table $T/lakh/run/table.tsv \
  [--rest-table $T/lakh/run/rest-table.tsv] --cd2c $T/lakh/tagtraum/msd_tagtraum_cd2c.cls \
  --cd2 $T/lakh/tagtraum/msd_tagtraum_cd2.cls [--lastfm $T/lakh/lastfm/lastfm_tags.tsv] \
  --out resources/analysis/statistics/lakh-genre-statistics-v1.json
mg_evidence lakh-stats … --out $T/lakh/run/lakh-genre-statistics-rerun.json
sha256sum resources/analysis/statistics/lakh-genre-statistics-v1.json $T/lakh/run/lakh-genre-statistics-rerun.json
```

Expected: equal sha256 (SC-002); record both in the spec's evidence notes.

## 4. Checks before commit

- No identifier leak (SC-003): for a sample of 1,000 corpus rows, none of their path, md5, track or artist_key strings
  occurs in the output file (check run from MidiGenesis-tmp; the sample stays there).
- Expected tiers (SC-005): compare each genre's `tierset`/`status` with `expected_tierset`; send every difference to
  research.
- `git diff --stat` shows the one JSON file plus code; no file from MidiGenesis-tmp.
