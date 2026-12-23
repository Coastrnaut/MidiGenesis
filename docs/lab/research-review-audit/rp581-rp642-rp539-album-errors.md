# RP-581, RP-642, RP-539: how often does the album check flag songs that have nothing to do with each other?

Group R19, 2026-12-22, times in EST. Offline, 0 USD. Exploratory: no registered entry, no claim that one song or album is better.
Nothing was listened to. Everything above "Results" was written before the first real result.

## Question

1. How often do `studio album duplicates` and `studio album links` report shared material between songs that were written separately?
2. Which planted copies do they find, and do they leave a declared reprise alone?
3. What do the palette part and the order part of `studio album check` say, each by itself?

## Program and inputs

- Drop `build-proto-37b6567bed` (not gated), `bin/` copied to `C:/GIT/MidiGenesis-tmp/research-r/runs-19/bin/`; all 53 files agree with its
  SHA256SUMS. `midigenesis_ws.exe` `84758f11feda6888039150aaae7bf6fba3e32aeec93e27e2a9405c230f236e2c`, `midigenesis.exe`
  `728a4267b6fa8a004d562ab7742201e90dfa39c94533335e8a7a34da087f81b6`. All file:line are for 37b6567bed.
- Songs: the 24 plans `tests/fixtures/r6/main/songs/main-01.mgl` to `main-24.mgl`, seed 1 (part A also seed 2). SHA-256 list: `inputs.sha256`.
- "Unrelated" means: 24 different briefs. But one author wrote all plans, and they use the same engines, often the same chord patterns. So
  this measures false flags inside one house style. It says nothing about music from elsewhere.
- **main-01 to main-04 set the thresholds** (`src/analysis/album/album_duplicates.cpp:122-135`). Results without them are given apart and count more.

## Changes from the older protocol P-M1 (`rp-loop-m.md`)

1. `--controls` (MG-2704) is not in this build. The controls are built by hand: parts B to D.
2. P-M1 had 30 pairs. Part A has all 276 pairs of the 24 songs; the 30 pairs are read apart with P-M1's rule.
3. P-M1 asked for a Wilson interval over pairs. Pairs share songs, so no interval is given for them. An exact interval is given only for ten
   pairs without a common song, fixed here: 05-15, 06-16, ... 14-24.
4. The two-font case is `not_run`: the check reads program numbers and never a sound. A palette baseline from one artist is `not_run`: none was found.

## Parts (389 albums, 2,829 program calls a pass, in new projects)

- **A. Unrelated songs.** 50 albums of 3 or 4 songs that hold each of the 276 pairs exactly once (a block design, `plan.py`), at seed 1 and again at
  seed 2. Commands: `duplicates`, `links`.
- **B. Copies.** Sources main-05 to main-24 (20). The host is the next song with the same bar length. The *place* is the first section of 8 or more bars
  that the first lead track plays in. The first 2, 4 or 8 bars of the source's place replace the host's lead at the host's place.
  Kinds: `same`; `transposed` (3 semitones up); `mode` (third, sixth, seventh lowered in major, raised in minor); `rhythm` (in bar 2 the gaps between notes are put in
  reverse order); `moved` (one bar later). Size "all" is the whole song with the same five kinds, and `slower` (all times doubled). 420 copies. Command: `duplicates`.
- **L.** Two-song albums: source with the plain host, and with the 8-bar copies `same`, `transposed`, `mode`, `rhythm`. Commands: `links`, `duplicates`.
- **C. Declared reprise.** The 18 sources whose place is a written theme: source and its 8-bar `same` copy, with that theme declared as a motif of the album.
- **D. Decoy motif.** 13 themes of 5 or more notes. The album holds the source and up to three plain songs, and declares the theme and a decoy: the theme's own notes and lengths in
  a drawn order whose ups and downs differ from the theme and its mirror forms. Commands: `duplicates`, `check`, `motif-map`.
- **E. Order and palette.** Six albums in file order (01-04 ... 21-24; the last five are P-M1) and in two drawn orders each. Palette: all programs of the four
  songs; in the drawn orders without the lead program of the third song. Commands: `duplicates`, `links`, `check`, `arc` with each of the three profiles.

## The right answer for each case

| Case | Right answer |
|---|---|
| Unrelated songs, duplicates | no flag, unless the two spans really hold the same passage (own look, below) |
| Unrelated songs, links | not `above_chance`; by its own definition about 1 album in 40 may be above |
| `same`, `transposed`, `rhythm`, `moved`, `slower` | flagged between the source's bars and the planted bars |
| `mode` | flagged; P-M1 set no pass rule for it, and I set none |
| Declared reprise | not flagged at the planted place; its figures held out of `links` |
| Decoy motif | found in no song; nothing masked for it; not counted as a declared link; coverage not above chance |
| Shuffled order | the same flags and the same link rate as in file order. No order of unrelated songs is right, so the order result is only described |
| Palette | pass with all programs; without one program, fail for exactly the songs that use it |

**Own look at each flag.** `judge.py` reads the notes of both flagged spans and looks for the longest passage that both hold note for note, with one shift in pitch and one
time factor allowed. It is a *shared passage* when it has at least 8 onsets, 2 bars and 3 different pitch classes. A flag with a shared passage is reported apart, with what wrote
the two parts (a theme in the plan, or an engine). A flag without one is a **false flag**. The limits 8, 2 and 3 are my choice.

## Rules

- **P-M1's pass rule:** every `transposed` and `slower` whole-song copy is flagged, and at most 1 of the 30 pairs. It is applied to all flags, and to false flags beside it.
- **Found** (sizes 2, 4, 8): a span flag whose bars meet the source's bars on the source's lead and the planted bars on the host's lead. Flags elsewhere do not count. Copies
  whose place was flagged before planting are counted apart. Size "all": any flag for the pair.
- Every kind and size has n = 20 songs; exact 95% intervals (Clopper-Pearson) treat the 20 sources as independent, which is only roughly true.
- No threshold is tuned. The number of pairs at or above each value from 0.50 to 1.00 is shown.
- Part A by song: for each song, how many of its 23 pairs are flagged. Albums of links: only the six of part E have no song in common.
- **Void** when the two passes differ without a reason, when the 24 songs in the projects are not the songs I planted from, or when a planted failure is not noticed.

## What was known before the run

- main-02 TUNE and main-03 VERSE_LINE are the same tune in another key; the contract of MG-746 says so. This is a real shared passage.
- By definition a shift in pitch changes nothing (`same` and `transposed` must give equal values), and a mode change breaks interval figures but can keep the up-and-down pattern.
- A span is a whole section and the flag needs three quarters of the smaller set. A set under 8 figures is never compared. **I expect 2-bar and 4-bar
  copies to be missed often, and copies of tunes with few notes (main-13, 14, 15, 17) always.**
- The chance model of `links` shuffles the steps of each line, which destroys the regular patterns of engines. **I expect most unrelated albums to be `above_chance`.**
- Part of the order check fails unrelated albums for its built-in arc (MG-2270; seen in `rp220-planted-albums.md`).
- While learning the commands I put main-07 beside a made-up song. No pair of the 24 songs was compared before this page was committed.

## Scripts and made-up tests

`test_made_up.py` uses two made-up tunes: all 18 checks passed at the last run before this commit. Among them: two different tunes are clear, a planted copy is flagged at its place, a plant said to be
on another track or after the last bar is reported as not found, a copy with every fifth note wrong is no shared passage. SHA-256, first 16 digits:
`songs.py` 7b103d973617468f, `plan.py` c7731087dd27cec3, `run.py` 83915d6b69adea43,
`judge.py` 166d513e80588732, `compare.py` 98e4828e020136c9, `test_made_up.py` 5f2ffce24c21e1a2,
`cases.json` 12ec014356cc0d2e, `inputs.sha256` 383c8240a8f0ed27, `planted.sha256` a2335fe5801a3c51.
The run goes in batches of about one minute, one program at a time; before each batch the QUIET file and the count of research programs are read.

## Change after the first call, before any answer was read (2026-12-22 18:08)

The program refused the first album: "the key set holds 1..6 keys". My album files listed the keys of all songs. Each album now lists the keys of its own songs. Only the rule
`key_in_set` of `studio album check` reads them. Nothing else in the 389 albums changed (compared without the key sets: equal). New: `plan.py` b464e0c368d89d61,
`cases.json` d7f846cba25f60dc. The runs are in the folders `p1` and `p2`; `pass1` holds the refused try.

## Results (first pass 18:08 to 18:36, second pass 18:36 to 19:08)

**Answer.** (1) `album duplicates` flags 45 of the 276 unrelated pairs. In 8 pairs both spans really hold a shared passage; the other **37 are false flags**. All 37 have a flag from
the up-and-down pattern (`contour`), and 36 have no other flag. The interval figures flag 7 pairs, and each of the 7 holds a shared passage. (2) It finds every whole-song copy, 17 of 20 copies of 8 bars, half of the
copies of 4 bars and almost none of 2 bars. (3) A declared reprise is still flagged in 6 of 15 cases. (4) The `links` verdict is no test of "unrelated": 12 of 50 albums are above
chance and 22 below. (5) The palette part is right in 18 of 18 albums; the order part fails all 18.

**P-M1's rule is not met:** all 40 `transposed` and `slower` whole-song copies are flagged, but 7 of the 30 pairs are too (limit 1); 6 of the 7 are false.

**Two passes, 389 albums each: 0 differ** (`compare.py`; it named the one figure I changed on purpose in a copy). `result1.json` and `result2.json` are equal (`b4ca12f241d12368`). The 24 songs in the projects have exactly the notes of the songs I planted from.

### A. Unrelated songs, `duplicates`

| Pairs | n | flagged, seed 1 | with a shared passage | false | flagged, seed 2 | false, seed 2 |
|---|---|---|---|---|---|---|
| all | 276 | 45 | 8 | 37 | 49 | 41 |
| without main-01 to 04 | 190 | 36 | 7 | 29 | 40 | 33 |
| P-M1's five albums | 30 | 7 | 1 | 6 | 7 | 6 |
| ten pairs without a common song | 10 | 2 (0.03 to 0.56) | 1 | 1 (0.00 to 0.45) | 3 (0.07 to 0.65) | 2 (0.03 to 0.56) |

- By song, of its 23 pairs at seed 1: false flags 0 (main-04, 20, 23) to 8 (main-18), middle value 3. The other seed changes the verdict of 10 pairs.
- The 8 shared passages: one is written (main-02 with main-03, the known tune). **Seven are engine parts** that play the same line over the same chord pattern: `bass_root_fifth` in 12-22,
  12-24, 22-24 and 19-21, `bass_syncopated` in 16-18 and 05-17, `bass_walking` in 07-09 (up to 16 bars in a row). The notes are the same up to a shift in pitch, so these flags are right.
- What false flags look like: main-08's written melody and main-18's written run share no run of more than 3 notes, yet the value is 1.00. One melody's 6-step
  up-and-down shapes are all in the other's. The smaller set has 8 to 30 shapes (middle 10), so a few common shapes are enough.
- The old screen (`reference`, no vote) hits 27 pairs, among them 7 of the 8 with a passage. main-13 with main-14 is also flagged for its whole-song rhythm.

Pairs of the 276 at or above a value (span; no threshold was changed). The lines with "found" are planted copies, of 20:

| Value | 0.50 | 0.55 | 0.60 | 0.65 | 0.70 | 0.75 | 0.80 | 0.85 | 0.90 | 0.95 | 1.00 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| interval, all pairs (threshold 0.75) | 15 | 10 | 9 | 9 | 7 | 7 | 7 | 7 | 7 | 7 | 7 |
| contour, all pairs (threshold 0.55) | 67 | 45 | 44 | 38 | 31 | 26 | 21 | 20 | 19 | 17 | 17 |
| contour, pairs without a shared passage | - | 37 | 36 | 30 | 23 | 18 | 13 | 12 | 11 | 10 | 10 |
| contour, 8-bar `mode` copies found | 15 | 14 | 14 | 14 | 13 | 13 | 13 | 13 | 13 | 13 | 13 |
| interval, 4-bar `same` copies found | 12 | 8 | 8 | 6 | 4 | 4 | 3 | 3 | 2 | 2 | 2 |

The contour threshold looks wrong: it was set on five pairs, whose highest value was 0.125. But **no contour threshold removes the false flags**; 10 pairs stay at 1.00. The interval threshold looks right
on these songs. (The two "found" lines count the highest span value of the pair at any place.)

### B. Planted copies found by `duplicates`, of 20 sources, with exact 95% intervals

| Kind | 2 bars | 4 bars | 8 bars | whole song | by interval / contour alone, 8 bars |
|---|---|---|---|---|---|
| same | 1 (0.00-0.25) | 10 (0.27-0.73) | 17 (0.62-0.97) | 20 (0.83-1.00) | 17 / 13 |
| transposed | 2 (0.01-0.32) | 10 | 17 | 20 | 17 / 13 |
| mode | 1 | 9 (0.23-0.69) | 13 (0.41-0.85) | 20 | **0** / 13 |
| rhythm | 1 | 9 | 17 | 20 | 14 / 13 |
| moved | 1 | 10 | 17 | 20 | 17 / 13 |
| slower | - | - | - | 20 | - |

- No place was flagged before planting. The three 8-bar misses are main-13, 14 and 15, whose melodies have 12, 12 and 24 notes in the section: 3, 3 and 6 different figures (counted
  again from the notes), under the 8 that a comparison needs. The report counts such spans (`spans_too_small`) but the pair reads `clear` (MG-4006 covers pairs only when nothing at all could be compared).
- Only the contour part finds a passage in the other mode. So the part that causes the false flags also does work that nothing else does.
- `same` and `transposed` gave equal values in all 20 whole songs and all 20 copies of 8 bars, but not in 7 shorter copies: there the step from the host's note into the copy changes.
- `links` on two songs: above chance for 6 of 20 plain pairs, 19 with the 8-bar `same` or `transposed` copy, 18 `rhythm`, 11 `mode`. The number of shared figures rises in 20, 20, 18 and 6 of 20.

### C. Declared reprise and D. Decoy motif
- 18 sources; in 3 (main-13, 14, 15) the copy is not flagged without the declaration either, so they say nothing. **Of the other 15, 9 are left alone and 6 are still flagged** (main-08, 10, 16, 17, 18, 21). In 5 of the 6 the program finds no use of the theme in the copied bars, although the plan states it there, and masks nothing. In main-16 it masks 20 of 40 notes. With main-17's
  four-note theme it masks 24 notes elsewhere instead: in main-18's own melody, after the copy.
- The reason: these plans say `FOLLOW HARMONY`, which moves notes of the theme onto the chord (main-18: written D F A F E D C A, played D F A F **F** D C A). `motif-map` wants the whole theme and calls the rest "fragmented",
  which is not masked (`album_duplicates.cpp:146`). In part D the theme is found in its own song in 9 of 13 albums.
- Decoys: found in 0 of 52 songs, never masked, never counted as a declared link, never above chance. All 13 right.
- The real themes in unrelated songs: 1 of 39 (main-23's five-note theme in main-24), reported as `above_chance` and counted as a declared link.

### `links` on unrelated albums

| Albums | n | above chance | within | below |
|---|---|---|---|---|
| block design, seed 1 (seed 2) | 50 | 12 (12) | 16 (15) | 22 (23) |
| six in file order, no song in common | 6 | 3 (exact 0.12 to 0.88) | 2 | 1 |

I expected most albums to be above; that was wrong. But only 16 of 50 lie inside a band meant to hold 95 of 100. Of 554 pairs of places with the same figure, 444 are the same engine in both songs and 16 are
written in both. So the verdict mostly tells which engines the songs use. The shuffled lines are no fair model of unrelated songs, in either direction.

### E. `studio album check`, the two parts apart
- **Palette: right in 18 of 18.** No complaint with all programs; without one program it names exactly the songs that use it.
- **Order (advice, MG-2270): fails 18 of 18**, and so the whole check fails. In 4 of the 6 albums none of the 24 possible orders passes `classic-v1`; in the others 3 and 1 of 24 do.
  Under `rise-v1` 4 to 24 of 24 orders have no fault, under `arch-v1` 10 to 12. For unrelated songs there is no right order, so this only shows how strict each rule is.
- Shuffled order: flags and link rate stay the same in all 12.
## Not planned, done after the first pass
- `extra.py` (`f52bfb5139b9559b`) counted the up-and-down shapes again from the notes for the 309 flagged spans with one note at a time: all 309 values equal the program's. It also ignored rhythm:
  the longest run of equal pitch steps in the 37 false pairs is 1 to 10 onsets; 8 or more only in 03-10, 03-24 and 10-24 (all `comp_broken`, one to one and a half bars). So 34 of the 37 hold no such run.
- The split of part B by interval and contour, and the curve of pairs without a shared passage.

## Product findings (files unchanged on main at e3683f3b42)
1. **False flags from contour spans**: `src/analysis/album/album_duplicates.cpp:135`. Command: `midigenesis_ws studio album duplicates --project P --json` with main-08 and main-18. Proposal: do not let a contour span alone flag a pair;
   show it as "same up-and-down shape" beside the verdict. On these songs 8 pairs would stay flagged, 7 of them right (13-14 has a whole-song rhythm flag).
   The price: 05-17 and all passages in the other mode would only be shown, and 4 instead of 10 of the 4-bar copies flagged. Test: the 276 pairs. MG-2704 is near ("unrelated chance-band"); no id names this.
2. **A declared theme that follows the harmony is not recognised or masked**: `album_duplicates.cpp:146` with `src/analysis/album/album_motif_map.cpp`. Command: the same, with main-18's RUN as motif. Proposal: also accept a use where only notes moved by
   `FOLLOW HARMONY` differ, or say "declared but not found in its own song". No open id found (searched: motif map, follow harmony, mask, reprise).
3. **The `links` verdict is not calibrated** for engine-made parts: `src/analysis/album/album_links.cpp:217`, `:231`. MG-1234 (pending) asks in AC-2 that unrelated songs lie within the chance interval; its planted test is three written tunes. Here 34 of 50 albums
   lie outside. Proposal: count written and engine parts apart, or compare with unrelated songs instead of shuffled lines.

## Papers
Nothing in `manuscript.md` or `technical-report.md` is contradicted; both say the album layer is not evaluated. The false-flag bound of E32 (`manuscript.md:1214`) used fitted thresholds; I did not check its pairs, so I do not set it beside these numbers.
- `technical-report.md:1518`, after "Duplicate flags per album: A 3.61, B 3.42, C 3.42": add "(a later exploratory check on 276 pairs of separately written plans found 37 of 45 flagged pairs without a shared passage, so these counts are no measure of copying)".
- `technical-report.md:668`, last cell, add: "The near-duplicate screen flags 45 of 276 unrelated pairs, 37 of them without a shared passage, and finds 17 of 20 copied 8-bar passages (rp581-rp642-rp539-album-errors.md)."

## Not checked
- `--controls` (MG-2704), the two-font case, a palette baseline from one artist, songs from other authors, albums made by the album loop, more than two seeds.
- Copies in another part than the lead, with added or left-out notes, or with new chords. Passages that start inside a section of the source.
- Whether a listener would call any flagged pair alike. My limits for a shared passage (8 onsets, 2 bars, 3 pitch classes) are a choice.
