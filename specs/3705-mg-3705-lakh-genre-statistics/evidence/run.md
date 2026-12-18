# MG-3705 run of record (combined Lakh + GigaMIDI corpus)

Date: 2026-12-18 (computed_utc 2026-12-18T20:01:39Z). Output:
`resources/analysis/statistics/genre-statistics.json`, 11,577,916 bytes, sha256
`1cb0d0c85ff49089382e2808e3992ef50e9a69d4e37fbe7d19af914936d96cf7`.

**Amendment 19 rerun (amendment 002).** This replaces the first run of record (computed_utc 2026-12-18T19:49:58Z,
sha256 `fc030899…`, rules pin `0a62bada…`, binary from ab449091ed). The inputs are the same files with the same
sha256 values, except the rules file, now pinned at `c9cba21e…`. Against the first run, only Punk changed: it is
descriptive (top-3 artist share 0.528517, single-source dominated: GigaMIDI), without rotations, Spearman or lead P50.
Every other genre block, and every other top-level block, is identical except `computed_utc`. Each genre now also
carries `top3_artist_share`, `concentration` and `single_source_dominated`.

## Binary and command

- **Binary:** `mg_evidence.exe` built from branch commit c34dc39cff (Release agent preset, through the build token) and
  copied out of the slot build to MidiGenesis-tmp/combined-run/bin. Its sha256 is
  `c64045c1d6da25e1088af0b99c6bd21985990e2fbd644ab9ed5f703f17243a8d`.
- **Tests:** all four `evidence.lakh_stats_*` tests passed on that build, through the test token.
- **Command:** the waiter MidiGenesis-tmp/combined-run/stats_waiter.sh ran it:

  ```
  mg_evidence lakh-stats --rules research-lakh.md --corpus combined_corpus.tsv
      --selection lakh/selection.json --table stage1.tsv --selection giga/selection.json --table giga-prescore.tsv
      --cd2c msd_tagtraum_cd2c.cls --cd2 msd_tagtraum_cd2.cls --lastfm lastfm_tags.tsv --artist-keys artist_keys.tsv
      --lead-rule mg3706-highest-median-30pct-v1 --computed-utc 2026-12-18T20:01:39Z --jobs 12 --out genre-statistics.json
  ```

## Inputs (sha256; all files kept in MidiGenesis-tmp, none committed)

| Input | sha256 |
|---|---|
| research-lakh.md (pin, through section 32) | c9cba21ec4da3268f186ab5014055cd8c6053c418d2bd7dcd4e4d6edc3209f4a |
| combined_corpus.tsv (giga-select, 22,202 rows) | f2271b8885b199b496591d6dc755b348f9a36b992aebaefefd82404d7ae5b566 |
| Lakh selection.json | 561cf5cd7d11dd5902fea186a30a1a9c1d0d13434307f2344a9c90007597cbd5 |
| Lakh stage 1 table (stage1.tsv) | 19bbb1a3dadbe600d494360fadba6626f6e80f5be00acfdefd3324f90704c2bd |
| GigaMIDI selection.json | f6b44405dbe75a53a33b280b7ce9ef1e2b54bfde038031cb4ed02494bfcd848d |
| GigaMIDI scores (giga-prescore.tsv, superset; only the selected rows are read) | 50c10e6ea6b430c220eb0c78b324bcbe3438b689d780d9ffb3525a4be8abc9e7 |
| msd_tagtraum_cd2c.cls | a2e016608bab1979506e3b1b04bb1aad59d872f9f14ecafa2c7223b25a6f3048 |
| msd_tagtraum_cd2.cls | 46d45b030dd2871c10630877a3c0658531e7389af3986aaf7744b6cbbe5ea429 |
| lastfm_tags.tsv | 2a26536ae42f38fc45b011fe7085754e1bbc8898f4df25182eb8715a213ea138 |
| artist_keys.tsv (MG-3704) | 3c094ceef0810c324c810b833e5330069bcef047dc6e818d061cdbb9c5b7a213 |

**Last.fm export (T027).** The `sqlite3` program is not installed, so the quickstart query was run once through Python's
read-only sqlite module, in MidiGenesis-tmp/lakh/lastfm (not repository tooling). The query was:

```
SELECT tids.tid, tags.tag, tid_tag.val FROM tid_tag JOIN tids ON tid_tag.tid = tids.rowid
JOIN tags ON tid_tag.tag = tags.rowid ORDER BY 1, 2
```

Tabs and newlines inside tag text were replaced by spaces. The export has 8,598,630 rows.

## Result

- **Kept files:** 22,202, of which 13,733 are Lakh and 8,469 GigaMIDI. Score failures: 0.
- **Tiers:** T1 3,074, T2 1,630, T3 3,852, G1 708, G2 2,174, G3 5,587, unlabelled 5,177.
- **Artists:** 7,315 artist groups, 208 of them with more than one key.
- **Metrics:** 133 registered metrics are described.

| Genre | Status | Level | A | B | C | Lakh / Giga in the population | Top-3 artist share | Expected (research section 13, Lakh only) |
|---|---|---|---|---|---|---|---|---|
| Rock | profile | A | 2582 | 3049 | 8215 | 1288 / 1294 | 0.057 | A (T1) |
| Pop | profile | A | 1073 | 1726 | 3206 | 758 / 315 | 0.045 | A (T1) |
| Country | profile | A | 428 | 465 | 1139 | 310 / 118 | 0.089 | A (T1) |
| Electronic | profile | A | 241 | 377 | 774 | 167 / 74 | 0.087 | B (T1+T2) |
| RnB | profile | A | 211 | 290 | 634 | 163 / 48 | 0.076 | B (T1+T2) |
| Metal | profile | A | 729 | 743 | 1257 | 104 / 625 | 0.147 | descriptive |
| Punk | descriptive (amendment 19) | A | 263 | 271 | 396 | 5 / 258 | 0.529 | n only |
| Jazz | profile | C | 128 | 153 | 318 | 232 / 86 | 0.110 | C (T1+T2+T3) |
| Latin | profile | C | 80 | 174 | 417 | 318 / 99 | 0.118 | C (T1+T2+T3) |
| Rap | descriptive | C | 67 | 79 | 184 | 115 / 69 | 0.196 | descriptive |
| Blues | descriptive | C | 41 | 61 | 125 | 58 / 67 | 0.376 | n only |
| Reggae | descriptive | C | 58 | 63 | 128 | 74 / 54 | 0.227 | n only |
| Folk | count_only | - | 27 | 45 | 55 | - | 0.164 | n only |
| New Age | count_only | - | 16 | 37 | 86 | - | 0.233 | n only |
| World | count_only | - | 12 | 53 | 91 | - | 0.187 | n only |

**Observed against expected (T030, SC-005).** The expected column is research's Lakh-only recount. With the GigaMIDI
rows added:
- Electronic and RnB move from level B to A.
- Metal becomes a profile at A, mostly from GigaMIDI. Punk reached 263 files at A, almost all from GigaMIDI, but its
  top 3 artist groups hold 0.529 of them, so amendment 19 makes it descriptive.
- Blues and Reggae become descriptive.

On the Lakh-only smoke run, the same code reproduces section 13 exactly: T3 3,829, unlabelled 5,200, and the same
status for every genre. Every difference above therefore comes from the added source, not from a rule change. All
differences go to research through the lead, and no rule was changed.

**Industrial and Last.fm:**
- Industrial reference (amendment 16): 83 songs (34 Lakh, 49 GigaMIDI) from 43 artist groups, with a top-3 artist
  share of 0.265.
- Lakh Last.fm sets under amendment 18: funk 48, industrial 34, conflict 0.

## Checks

- **Determinism (FR-023):** a second run on the same inputs wrote byte-identical output (both runs of record).
- **Leak check (T029, SC-004):** 1,000 rows were drawn from combined_corpus.tsv (seed 3705). None of their paths, MD5s,
  track ids, file sha256s or quoted artist keys occurs in the output: 0 hits. The file contains no `.mid`, no `C:/` and
  no `MidiGenesis-tmp` (rechecked on the amendment 19 output, which only drops Punk's rotation and Spearman blocks
  and adds three per-genre fields). Its top-level keys hold aggregates, counts, input hashes and attribution only.
- **Inputs unchanged (T031, SC-006):** the input table sha256 values are the same before and after the run (stage1.tsv
  19bbb1a3…, giga-prescore.tsv 50c10e6e…). `git diff main...HEAD -- src` is empty, so no metric code changed.

**Size:** 12.8 MB in the first run; 11.6 MB after amendment 19 (8 eligible genres). By bytes, Spearman matrices are about 58%, rotations about 33% and pooled statistics about 7%:
133 metrics give 8,778 pairs per eligible genre, over 9 eligible genres in the first run.
