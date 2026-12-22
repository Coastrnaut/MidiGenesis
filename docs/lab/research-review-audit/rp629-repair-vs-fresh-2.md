# RP-629 and RP-357, second design: repair one place, or start afresh?

Offline, 0 USD, no model or network call. Exploratory: no registered entry, no claim that one song is better than
another, and nothing was listened to. The first run (`rp522-rp629-rp357-runs.md`, B and C) gave no answer: repair was
refused on written themes, and both arms drew the same bars. This page replaces its design. The part up to "Results" was
written before the first real result (2026-12-22, EST).

## Question

RP-629: a track breaks a limit in 8 bars. Is it met more often within 8 tries by redrawing only those bars (located
repair), or by redrawing the whole song (fresh start)? What else changes on the way?
RP-357: do accepted repairs lower novelty or the contrast between sections?

## Programs and inputs

- Drop `build-proto-49b6103a98` (source 49b6103a98, not gated). Copies checked against its SHA256SUMS. `midigenesis.exe`
  `691a9f0c7692352b79a84fa133b27d17a0367935ad3ea9d9bb6d45161241dac4`, `midigenesis_ws.exe`
  `1a3d326e3ffb7dc714c8d22cf00f4e20b89ed0f14ea1d7e3e70cd98079c1abea`.
- The 24 plans `tests/fixtures/r6/main/songs/main-NN.mgl` and briefs `sidecars/main-NN.targets.json`. Their hash list has
  sha256 `6566670f9873f918390fa780dc0500abfa9bfae6144d75df9ea187133cad1f3d`.
- Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-4/`. One program at a time, 120 s limit, batches of about a minute, no
  batch while the QUIET file exists.

## What the program does, read from the source before the run

`regenerate_phrase` compiles the whole plan at the try's seed and keeps the located bars of one track
(`src/mgl/transaction.cpp:355-360`). A fresh start at that seed draws the same bars. **So each try of either arm should
have the same chance to meet the limit, and I expect no difference in "fixed".** Only the brief check, or a refusal, can
make the chances differ. The run can show whether this holds, and it measures what the tries change elsewhere. A result of
"no difference" would come from how the program works and is no evidence about repair in general, for example by a model.

## The limit (the planted fault), fixed per song before any arm runs

1. First version: the plan compiled at seed 1 (see change 1). Test versions: the plan compiled at seeds 9001 to 9020.
   No arm uses these 21 seeds.
2. Tracks: every track whose role is not drums or percussion, that has an ENGINE and no THEME anywhere in its plan
   statement, in plan order. Places: every section of at least 8 bars in which the track has a note in the first 8 bars,
   in song order; the limit covers these 8 bars.
3. Kinds, in this order: highest note at most B (`max_pitch`), lowest note at least B (`min_pitch`), at most N notes, at
   least N notes (both `note_count`). A note counts for the bar in which it starts.
4. For each track, place and kind, look at every value of the limit that the first version breaks. Its *share* is how many
   of the 20 test versions meet it. Among the values with a share of 1 to 19, take the one whose share is closest to 2
   of 20 (tie: the looser limit).
5. The song gets the first track, place and kind (tracks outermost, kinds innermost) whose share is 1 to 6 of 20. If
   there is none, it gets the one with the lowest share from 7 to 19 (tie: the first).
6. **A song is dropped** when every share is 0 or 20 (never or always met), or when its plan does not compile.
7. If fewer than 15 songs are left, no arm runs and the answer is "not estimable".

Why 1 to 6 of 20: at 2 of 20, 8 tries meet the limit in about 57% of songs. That is where two arms can differ most. With a
limit met in half of all versions both arms would almost always succeed and the test would say nothing. The limits are
chosen from test versions only, so they favour no arm. They are made by this rule; they are not musical faults that a
person named.

The limits and their hashes are committed before any arm runs, with the number of differing songs to expect: the sum
of 2q(1-q), where q = 1-(1-share/20)^8.

## Arms

`midigenesis_ws import PLAN --into DIR --seed 1 --json`, then in a new copy of DIR for every arm:
`midigenesis_ws studio auto revise --project DIR --plan PLAN --constraint C.json --brief TARGETS --rounds 8
--arm ARM --seed-base BASE --json`, then `midigenesis_ws export DIR --branch auto/revise-1 --format mgproj --out F.mgproj`.

| Arm | ARM | BASE | Seeds |
| --- | --- | --- | --- |
| Repair | located-repair | 2000 | 2001-2008 |
| Fresh A | resample | 1000 | 1001-1008 |
| Fresh B (control) | resample | 3000 | 3001-3008 |

Every arm spends 8 tries, also after the limit is met. A try is kept only when it comes closer to the limit and breaks no
brief field that held before. Everything is run twice.

## Readouts and rules

- Per song and arm: fixed after 8 tries or not; the try that first met the limit; tries refused and why; notes changed
  outside the 8 bars in the kept song (notes lost plus notes new, compared by track, start, length, pitch and velocity);
  tempo, metre, key and length of the kept song by `studio adherence`. A refused arm counts as not fixed.
- **Main test:** Repair against Fresh A, exact two-sided McNemar test on "fixed". Different only if p < 0.05. Fewer than 6
  differing songs: "not estimable". Fresh A against Fresh B is read the same way and shows how much equal arms differ.
- With about 10 differing songs, only a split of 9 to 1 or more gives p < 0.05. "No difference shown" is not "equal".
- Notes changed outside: median and range per arm, over songs whose song was changed. No test.
- **RP-357:** `midigenesis_ws studio analyze --all --input F.mgproj --json` on the first version and on the kept song of
  Repair, for songs with an accepted repair and both values known. Per measure (`development.novelty_ratio`,
  `arrangement.section_contrast`): "repairs lower it" only if an exact two-sided sign test gives p < 0.025, ties left out.
  Fewer than 7 changed songs: "not estimable". The same comparison for Fresh A is a description only.

## Checks and planted failures

- Second run: the same record hash, the same kept notes. Any difference voids the result until it is explained.
- Same draw: located repair with BASE 9000 must give, try by try, the distances of test versions 9001 to 9008. If it does
  not, the expectation above is wrong and I say so.
- Repair changes no note outside the 8 bars; no kept song is further from the limit than the first version; the first
  distance in the record equals my own count.
- Planted, on a made-up plan: a limit no version can meet stays unfixed in both arms; a limit that is always met is
  dropped by the rule; a THEME track is refused; one note moved outside the bars is counted as 1 lost and 1 new; made-up
  results where one arm always fails give p < 0.05, and equal ones do not.

## Changes from the brief and the older protocol

1. The brief asks for a first version at seed 1000. `studio auto revise` always starts from seed 1
   (`include/midigenesis/orchestration/revision_arms.h:49`). Seed 1 is used, so the product's own command runs the arms.
2. The brief names one track per song. Rule 5 looks through several places in a fixed order, because some engines hardly
   use the seed. It reads test versions only.
3. P1 used `max_pitch` = highest note minus 2 for all songs. Here kind and value come from rules 3 to 5.

**Scripts,** tried on a made-up plan only, before the first real result (work folder): `common.py`
`651aa29d0609c39c7babb20c13636e9fa94973b3f41854deaba3061dde046ec6`, `repair2.py`
`63c511976f3e72233bfa3d92fbd328c9038fd01baf305a71d20433ad57438d26`, `plant.py`
`c637b1cd80b71186a97e599f5806ecce455847a801aa8f949f1a77a397c8339d`. All planted cases came out as listed under "Checks and
planted failures". The words "with a share of 1 to 19" in rule 4 were added with this commit; rule 6 already implied them.

## Results

### Step 1: only 9 of 24 songs qualify, so no arm was run

2026-12-22, 14:29 EST. All 24 plans compiled at all 21 seeds. 15 songs are dropped by rule 6: in every place looked at,
every limit that the first version breaks is met by none of the 20 test versions. Rule 7 (at least 15 songs) stops the
run here. Songs left:

| Song | Track (engine) | Bars | Limit | Start distance | Share | sha256 of C.json |
| --- | --- | --- | --- | --- | --- | --- |
| main-04 | SOLO_GTR (contour_arch) | 37-44 | note_count 0..46 | 6 | 2/20 | `c326ce21508dd8f5` |
| main-05 | LEAD (contour_wave) | 13-20 | note_count 0..48 | 5 | 2/20 | `1eae770d8be5746d` |
| main-06 | SOLO_GTR (contour_arch) | 37-44 | note_count 0..46 | 6 | 2/20 | `c326ce21508dd8f5` |
| main-07 | PIANO (comp_comping) | 5-12 | note_count 0..115 | 5 | 2/20 | `c314baa29fb2c1aa` |
| main-08 | SOLO (contour_inverted_arch) | 21-28 | note_count 0..36 | 6 | 1/20 | `8d970a2e5801d918` |
| main-09 | PIANO (comp_comping) | 5-12 | note_count 0..115 | 5 | 2/20 | `c314baa29fb2c1aa` |
| main-13 | PAD (pad_evolving_sparse) | 1-8 | max_pitch 91 | 2 | 3/20 | `4d16813d717529df` |
| main-15 | PAD (pad_evolving_sparse) | 1-8 | note_count 0..34 | 2 | 2/20 | `02f3f1b963cceb3b` |
| main-20 | LEAD (contour_descending) | 21-28 | note_count 0..48 | 8 | 3/20 | `4d2d97d98cc90729` |
