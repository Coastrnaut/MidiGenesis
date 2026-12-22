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
