# E32 album fixtures (chore C59; MG-792, R6-105)

Owner decision 2026-12-08 (option A): E32's two registered input fixtures, the route items `REUSE_PAIRS` and
`ALBUM_BRIEFS` of `tools/evidence/entries/e32.cpp`, are made by a documented, deterministic generator before the
candidate SHA. This folder holds the reuse pairs; `../album-briefs/` holds the part-2 album briefs.

Every `.json` file in both folders is written by `mg_evidence fixtures e32 --root <repository root>` (source
`tools/evidence/fixtures_e32.cpp`). Do not edit them by hand. `mg_evidence fixtures e32 --root <root> --check` rebuilds
them in memory and compares them byte for byte (CTest `research.r6_e32_fixtures`, which also plants a one-byte change,
a changed brief and an extra file and expects each to be caught). `MANIFEST.json` lists the sha256 and size of every
generated file (pinned as class `determinism` in `tests/fixtures/pins-manifest.json`).

## Contract (derived from the frozen E32 entry and how E32 reads the files)

Sources: `docs/lab/round6/experiments-r6.md#e32` (units: 2-fold cross-fit over the E04 folds, 12 songs each; "200
intended-reuse negatives (100 per fold)"; negatives are "intended-reuse pairs (independent songs sharing only bible
motifs) and unrelated pairs"; part 2: "E31 arm-A albums rerun with the guard off vs on (same seeds)"), the MG-792 plan
(`specs/792-mg-792-e32-near-duplicate-guard-calibration-and-album-d/plan.md`, Assumptions) and the readers
`tools/evidence/entries/e32.cpp` (`fixturePairs`, `briefs`, `routeMissing`) and `scripts/experiments/e32/analysis.py`.

- `pairs.json`: an object with `pairs`, a list of `{id, kind, a, b, album}` (plus `fold`, informational). `kind` is
  `reuse` or `unrelated`. `a`, `b` and `album` are paths relative to the repository root. The analysis adds `a` and `b`
  as tracks `a` and `b` (`album add-track --song`) to an album made from `album` (`album create --file`) and asks
  the guard about that pair. The pair's song is the file name of `a` up to its first dot, and its fold is that song's
  E04 fold. A pair whose songs are related by construction, or whose `a` is not one of the 24 songs, is skipped.
- `album-briefs/*.json`: `mg.auto.album_brief/1` files, read in sorted file-name order; the file stem is the unit
  (`album-01|off|20261203`). Each one is run with `studio auto album --guard off|on` for the seeds 20261203..20261205.
- Both are route items: if either is missing, the run is refused (`not_run`, `route_missing`).

## Rules

Inputs read: the 24 file names `tests/fixtures/r6/main/songs/main-01.mgl` .. `main-24.mgl` (the pairs use only the
identifiers), and for the briefs each song's bytes, copied into the plan unchanged, plus its `KEY` and `TEMPO` lines.
Nothing else is read. No guard, screen, duplicate, metric or analysis output is read, no studio command runs, and the
holdout is never touched.

Seeds (20261203 family, Python `random.Random` draws through `mg::xstats::PyRandom`):

- 20261203: the E04 folds, `random.Random(20261203).shuffle(["main-01", ..., "main-24"])`, first 12 = fold A, each fold
  sorted. Fold A = main-01, 04, 07, 08, 13, 15, 16, 17, 18, 19, 20, 22; fold B = main-02, 03, 05, 06, 09, 10, 11, 12,
  14, 21, 23, 24.
- 20261206: the pair draws, one `rng = random.Random(20261206)` for both folds (fold A first). This is the first family
  seed that none of E32's other constants uses (plant seeds 20261203/4, album seeds 20261203..05).

Pairs, per fold in the order A then B:

1. `base` = every unordered pair (x, y), x < y, of the fold's songs in sorted order, minus the related-by-construction
   pairs (main-02 with main-03 in fold B, main-13 with main-15 in fold A): 65 per fold.
2. `rep = sorted(rng.sample(range(65), 35))`, then `un = sorted(rng.sample(range(65), 20))`.
3. Reuse (100 per fold, 200 in total): `reuse-<fold>-000` .. `-064` are `base` in order (a = x, b = y);
   `reuse-<fold>-065` .. `-099` are `base[r]` for r in `rep` with a and b swapped. Album `bible.json`.
4. Unrelated (20 per fold, 40 in total): `unrel-<fold>-000` .. `-019` are `base[r]` for r in `un` (a = x, b = y).
   Album `none.json`.

Both songs of every pair are in the same fold, so no pair of a test fold enters the other fold's calibration.

Albums: `bible.json` is the bible of E32's positive album (`tests/r6/autonomy/album_duplicates/fixtures/album-dup.json`:
the RIFF motif, keys C and G major, tempo band 60-180), so positives and intended-reuse negatives are measured under the
same declared bible. `none.json` is the same album with no bible motif. Both have no tracks and parse with the
product's album reader.

Briefs: E31's rule (`tools/evidence/entries/e31.cpp` and `scripts/experiments/e31/analysis.py`, `album_briefs`)
written as files. Album i (1..24) = songs main-i .. main-(i+5), wrapping. Track tj = the j-th song: title = the song
id, key and tempo from the song's `KEY <tonic>_(MAJOR|MINOR)` and `TEMPO <n>` lines (otherwise "C major" and 120, as
in E31), energy 0.5. Bible = no motifs, empty harmonic signature and palette, tempo band 60-180, keys = the sorted set
of the track keys. Title "E31 album NN", concept "E31 derived album brief", arc template classic-v1, margin 0.05.
Plans = the song file bytes. File `album-NN.json` = `{"schema": "mg.auto.album_brief/1", "album": ..., "plans": ...}`.
Every brief parses with the product's brief reader.

Bytes: `json.dumps(value, indent=2, sort_keys=True) + "\n"` (ASCII, LF), stored with `-text` in `.gitattributes`.

## Limitations (for the research review)

- The R6-004 songs declare no shared motif, and the generator may not change or plant songs. So an intended-reuse
  pair is two independent fold songs in an album that declares a bible motif. The songs do not carry that motif
  (main-04's RIFF is the motif, so only pairs with main-04 contain it, on one side). "Sharing only bible motifs"
  therefore holds only in the weak sense that the pair shares no planted material. A reuse pair and an unrelated
  pair over the same songs differ only in the declared bible.
- 12 songs give 65 distinct song pairs per fold, so 35 of the 100 reuse pairs per fold repeat a song pair, with a and b
  swapped. These repeats are not independent observations for the false-flag Wilson interval.
- In the briefs, main-06 (A mixolydian) and main-11 (E dorian) get the track key "C major". This is E31's own
  fallback, kept so that the briefs are E31's arm-A briefs.
