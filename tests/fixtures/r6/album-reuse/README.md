# E32 album fixtures (chores C59 and C59b; MG-792, R6-105)

What this is: the generated reuse pairs of experiment E32 and the rules of their generator.
How to run it: nothing to run here; regenerate them only with `mg_evidence fixtures e32`; the fixture tests compare
the files with a fresh run.

Owner decision 2026-12-08 (option A): E32's two registered input fixtures, the route items `REUSE_PAIRS` and
`ALBUM_BRIEFS` of `tools/evidence/entries/e32.cpp`, are made by a documented, deterministic generator before the
candidate SHA. This folder holds the reuse pairs; `../album-briefs/` holds the part-2 album briefs.

Every `.json` file in both folders is written by `mg_evidence fixtures e32 --root <repository root>` (source
`tools/evidence/fixtures_e32.cpp`). Do not edit them by hand. `mg_evidence fixtures e32 --root <root> --check` rebuilds
them in memory and compares them byte for byte. CTest `research.r6_e32_fixtures` also checks that every source song
equals its registered bytes, that every derived song is its original plus exactly one PATCH line, and that versions 1
and 2 start at different bars; it checks the counts and that the reuse pairs are distinct. It plants a one-byte change,
a changed brief, an extra file, a missing manifest and a derived song with a second statement, and expects each to be
caught. `MANIFEST.json` lists the sha256 and size of every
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

Inputs read: the 24 file names `tests/fixtures/r6/main/songs/main-01.mgl` .. `main-24.mgl`; for the derived songs each
song's `TRACK` (name and `ROLE`), `SECTION` (bar count) and `METER` lines plus its bytes (copied unchanged); for the
briefs each song's bytes plus its `KEY` and `TEMPO` lines. Each derived song is parsed and compiled (seed 20261203, the
compile seed of `album add-track --song`) for success only. Nothing else is read: no guard, screen, duplicate, metric
or analysis output, no studio command, never the holdout. The registered songs are never changed.

Seeds (20261203 family, Python `random.Random` draws through `mg::xstats::PyRandom`):

- 20261203: the E04 folds, `random.Random(20261203).shuffle(["main-01", ..., "main-24"])`, first 12 = fold A, each fold
  sorted. Fold A = main-01, 04, 07, 08, 13, 15, 16, 17, 18, 19, 20, 22; fold B = main-02, 03, 05, 06, 09, 10, 11, 12,
  14, 21, 23, 24.
- 20261206: the pair draws, one `rng = random.Random(20261206)` for both folds (fold A first).
- 20261207 (C59b, research ruling 2026-12-08): the insertion draws of the derived songs, one `random.Random(20261207)`
  for all songs.

Derived reuse songs (`songs/main-NN.reuse-1.mgl`, `songs/main-NN.reuse-2.mgl`, 48 files), per song main-01..main-24
in order, version 1 then version 2, with `srng = random.Random(20261207)`:

1. `tracks` = the song's TRACK names in file order, without the tracks whose line says `ROLE DRUMS` or `ROLE
   PERCUSSION` (an unpitched track cannot state a motif); `bars` = the sum of its SECTION bar counts; the meter n/d.
2. The RIFF (`MOTIF G3 R G3 A3 B3 A3 G3 D3; RHYTHM` eight 1/8) takes `span = ceil(8 / (8n/d))` bars (1 in 4/4, 2 in
   3/4 and 6/8).
3. Draw `track = srng.choice(tracks)`, then `start = srng.randrange(1, bars - span + 2)`. Version 2 draws again while
   its `start` equals version 1's, so the two versions sit at different start bars.
4. The derived song is the original bytes followed by one line:
   `PATCH TRACK <track> BARS <start>..<start+span-1> { NOTE <pitch> AT BAR <b> BEAT <beat> LENGTH 1/8; ... }`, with the
   seven RIFF notes (the rest is skipped) at eighth k (0..7) from the downbeat of `start`: bar `start + k // (8n/d)`,
   beat `1 + (k % (8n/d)) * d / 8` in the meter's beat unit (the denominator note), as a reduced fraction. The notes
   keep the motif's own pitches (no transposition), velocity default.
5. The derived text is parsed and compiled. If the compiler refuses it, the draw is discarded and step 3 is drawn
   again (counted as `compile_redraws`). Only the success bit is read. On these songs every refusal was
   `mgl.patch.overlap`: a RIFF note at the same pitch and time as a note the track already plays, which MIDI cannot hold.
   That code was looked at once, while writing this rule, and never by the generator. This run made 8 redraws.

`pairs.json` lists every insertion (`derived_songs.insertions`: song, version, track, start bar, span, statement).

Pairs, per fold in the order A then B:

1. `base` = every unordered pair (x, y), x < y, of the fold's songs in sorted order, minus the related-by-construction
   pairs (main-02 with main-03 in fold B, main-13 with main-15 in fold A): 65 per fold.
2. `cand` = for each `base` pair in order, for i in (1, 2), for j in (1, 2): (x version i, y version j). That gives 260
   per fold.
3. `ru = sorted(rng.sample(range(260), 100))` (without replacement, so no pair is repeated and none is a swap of
   another), then `un = sorted(rng.sample(range(65), 20))`.
4. Reuse (100 per fold, 200 in total): `reuse-<fold>-000` .. `-099` are `cand[r]` for r in `ru`. Album `bible.json`.
   Each song carries the bible RIFF exactly once.
5. Unrelated (20 per fold, 40 in total): `unrel-<fold>-000` .. `-019` are `base[r]` for r in `un`, using the original
   songs. Album `none.json`. The count 20 is a construction choice made before any run: the entry names no count,
   and 20 is the research.r6_e32 simulator's count.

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

- Superseded by C59b: in C59, reuse pairs were the original songs under a declared bible, with 35 a/b-swapped repeats
  per fold. Reuse pairs are now derived songs that each state the RIFF once, drawn without replacement.
- The 100 reuse pairs per fold cover 56 distinct song pairs (several version combinations of one song pair). Pairs
  that share a song are not independent observations for the false-flag Wilson interval.
- The RIFF is stated at its own pitches (G3..D3) whatever the song's key, so it may clash with the song's harmony.
  It is a planted occurrence, not an arrangement.
- In the briefs, main-06 (A mixolydian) and main-11 (E dorian) get the track key "C major". This follows E31's own
  fallback (KEY regex `_(MAJOR|MINOR)` only), kept so that the briefs are exactly E31's arm-A briefs.

The album briefs of experiment E32, part 2, in `../album-briefs/` come from the same command and follow the same rules.
