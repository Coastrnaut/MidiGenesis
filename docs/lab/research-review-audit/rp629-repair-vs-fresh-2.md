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

Start distance: how far the first version is from the limit. The sha256 is cut to 16 characters; full values are in
`real/limits.txt` (sha256 `064c41efec60f737122d8ece0719a19942f91d4b6b693d879ef0d80de15b3a95`).

- **RP-629: not estimable.** 9 songs qualify, 15 were needed. The arms were not run on any real song. Even with these 9
  songs, about 4.2 would be expected to differ, and the chance of the 6 that the test needs is 0.19.
- **RP-357: not estimable.** Without arms there is no accepted repair to compare (0 songs, 7 needed).
- **Second run:** all 504 compiles were repeated in another folder. All 504 songs and the limit list are the same.
  1,008 program starts, no error.

### Why so few songs qualify (not planned; read from the same 504 songs)

The seed does not change much in these plans. The table counts the tracks that an engine plays, without drums.

| What 21 seeds change | Tracks (of 55) | Engines |
| --- | --- | --- |
| Nothing | 28 | arp_up, arp_updown, bass_octave, bass_root_fifth, bass_syncopated, comp_alberti, comp_broken, comp_ostinato |
| Loudness only | 16 | bass_pedal, bass_walking, comp_block, pad_voice_led |
| Notes | 11, in 9 songs | comp_comping, contour_arch, contour_descending, contour_inverted_arch, contour_wave, pad_evolving_sparse |

- In the 15 dropped songs every pitched part, written themes included, has the same starts, lengths and pitches at all 21
  seeds. So no limit on pitch or number of notes could have worked there: this is a property of the songs, not of rule 5.
- **5 of 24 songs (main-10, 12, 22, 23, 24) are the same note for note at all 21 seeds,** loudness included. The E09 record
  has the same number: 5 of 24 briefs with a composite that the seed does not change (`rounds/round6/results/E-09/result.json:10`).
- This is not a product fault. `midigenesis catalog ID` names the seed rule of all 18 engines (`independent`, `limited` or
  `open`), and each one agrees with the table (MG-1262, MG-1543).

### What this means for the question

- **Another run of this kind would not answer it.** Offline, located repair at a seed writes the same bars as a fresh
  start at that seed. This was read from the source, and seen in main-20 in the first run, in main-13 and main-15 by MG-682
  (`docs/lab/eng-support/redteam-verification.md:464`), and on the made-up plan here (equal distances in 8 of 8 tries, equal
  notes in the kept song). It was not checked on the 9 songs above, because the run stopped. Different seeds only add chance. More songs would measure that chance.
- What located repair does give follows from the same source: the rest of the song stays as it is. On the made-up plan
  repair changed 0 notes outside the 8 bars, and the two fresh starts changed 122 and 119 (as many lost as new). That is
  one made-up plan, not a result.
- The open question is about a repairer that reads the fault, such as a model. That is RP-511, which waits for the owner.
- Proposal: close RP-629 for the offline engines as "not testable by construction", and leave MG-2652 AC-1 to a design
  where the two strategies can draw different bars. The lead decides.

## Papers

No sentence in `manuscript.md` or `technical-report.md` is contradicted. Two could be clearer; both are optional.

- `manuscript.md:1089` (E09). Old: "Plans are fixed text, so the seed changes only the generated parts". Proposed: "Plans
  are fixed text, so the seed changes only the generated parts, and in 5 of the 24 songs it changes nothing".
- `manuscript.md:344`. Old: "The engines are seeded C++ generators: 292 strategies and 52 genre profiles in the pinned
  catalog." Proposed addition: "Some engines ignore the seed or use it only for loudness; a later build lists this per
  engine." I did not check which engines did so in the pinned build.

## Not checked

- The arms, the brief check, the analysis step and the same-draw check on real songs. They ran on the made-up plan only.
- Whether other plans qualify more often. These 24 were written by hand, with most tunes written out as themes.
- Only 21 seeds were read. An engine that changes its notes very rarely would look fixed; the catalogue says these do not.
- Timing smaller than a tick, and drum tracks, which rule 2 leaves out.

Scripts written after step 1: `again.py` `11a34f59d3d877a1abc3ec6ff309a52d6a50da24606fa9cc03964d0b50f12261` (second run and
table), `look.py` `02c6db53d688617f5f3643a82e195ea339e021c51f40a9c41528e4cd9ffb03e5` (whole songs). No rule or limit was
changed after a result.

## Checked afterwards by the research lead (2026-12-22, 14:37 to 14:45 EST, not planned)

The page above says that the "same bars" claim was not checked on the 9 songs. It was then checked: `repair2.py same`
(repair at base 9000, 8 tries) and `lead_check.py` (sha256 f56bad2889991f02..., the fresh arm at the same base). The seeds
9001 to 9008 also helped to choose the limits, so these runs answer no question about which arm is better.

- **In 8 of 9 songs both arms had equal distances in all 8 tries, and kept the same 8 bars, note for note.**
- **In main-15 they differ, so "the same bars" is not true without exception.** The pad engine `pad_evolving_sparse` can start
  a note while the same pitch still sounds. A fresh compile keeps both notes, and the MIDI export shortens the first one.
  `regenerate_phrase` drops the second one (`src/mgl/transaction.cpp`, `replaceRegion`). Repair therefore had 1, 2, 1, 1, 0, 1, 2
  and 1 notes fewer in the 8 tries, which explains every difference in distance.
- Notes outside the 8 bars: repair changed 0 in 9 of 9 songs; the fresh start replaced between about 130 and 1,270 per song.
- main-04 and main-06, and main-07 and main-09, have the same limit and the same distances in every try. Their plans differ
  in title and key, among other lines. For this question the 9 songs count as about 7 different ones.

**Conclusion.** Offline, a repair at a seed is a fresh draw at that seed for the located bars, except for dropped repeated
notes. More songs would not show whether repair fixes faults better. RP-629 is closed with that answer; whether a model
that reads the fault repairs better is RP-511.
