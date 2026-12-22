# RP-220: are the planned faults in the 14 planted albums found and named?

Group R17, 2026-12-22, times in EST. Offline, 0 USD. Exploratory: no registered entry, and no album is called better than
another. Nothing was listened to. Everything above "Results" was written before the first real result.

## Deviation 003 to the RP-220 protocol (2026-12-22, before any case ran)

Applies to `after-t6/rp-220-album-continuity.md` with its deviations 001 and 002, which stay as they are. Where this note
differs, it governs. It is written here and not in a new file, because the brief asks for one page.

1. **Fixtures.** The planted albums are those of MG-3824: `tests/fixtures/album_stage/planted/` at 37b6567bed, index version 1
   (`cases.json`, sha256 `1c8d2abfb011eb1b3dbb37d6a95ce3c0bcb7585de8940f8474260417fd4b3ed3`; it holds the sha256 of every other file).
2. **Key part of A4: `not_run (fixture missing)`.** The set has no FX-A4-F2 (deviation 001, 220-2). A4 is read on its tempo part.
3. **H1: `not_run`.** E32 gave no threshold of record. FX-H1-P and FX-H1-F are not built. So 12 of the 14 cases run.
4. **A3 has two readings.** Deviation 001 (220-1) wants the key read from the notes. The album-stage record holds the key that the
   song states in its KEY line (`src/composer/album_stage.cpp:223`), and FX-A3-F changes that line together with the notes. So
   FX-A3-F cannot show whether A3 sees wrong notes. **A3** below is the record's key and carries P-M2's pass rule. **A3n** is the
   key from the notes and is reported beside it. The command for it, as 220-1 asks:
   `midigenesis_ws studio theory key --batch --inputs LIST --mode notes_only --estimator kk`.
5. **A2 reads the tempo at the start of the song**, not at the first note (220-5). In all songs here both are the same.
6. **Two routes.** See "What was known". The pass rule is applied to each route by itself.

## Question

Does the released command `studio album stage` give, for each planted album, a record from which the planted fault is found and
its place named? Does a clean album get no complaint?

## Program and inputs

- Drop `build-proto-37b6567bed` (not gated), `bin/` copied to `C:/GIT/MidiGenesis-tmp/research-r/runs-17/bin/`; all 53 files agree with
  its SHA256SUMS. `midigenesis_ws.exe` `84758f11feda6888039150aaae7bf6fba3e32aeec93e27e2a9405c230f236e2c`, `midigenesis.exe`
  `728a4267b6fa8a004d562ab7742201e90dfa39c94533335e8a7a34da087f81b6`. All file:line are for 37b6567bed.
- The 12 cases of MG-3824 for A1 to A6. **The six -P cases are one and the same album**, so there are 7 different albums, not 12.
- The group's own album: five songs, two parts each (the MG-3824 songs have one), other keys, tempos, programs and motif:

| Case | Planted | Planned answer |
|---|---|---|
| own-P | nothing is wrong | no complaint in A1 to A6, both parts of A4 |
| own-F1 (the chosen fault) | the bass of the last song uses program 38; the lead is in the palette | A6 violated at e, nothing else |
| own-F2 | every note of song c is a whole tone higher, the KEY line is unchanged (what 220-1 asked for) | A3 violated at c |
| own-F3 | song e is in F# minor, so the last join is a tritone and no dominant (what 220-2 asked for) | A3 violated at e, A4 key violated at d>e |

own-F3 does not lift the `not_run` of point 2: it was made by the group that judges it.

## Commands, for each case in a new project

1. `midigenesis_ws create P --title planted`; `studio album create --project P --file ALBUM`; for each song
   `studio album add-track --project P --mgl SONG --id ID`.
2. **Route 1:** `studio album stage --project P --out FILE`.
3. **Route 2:** `album show P --json`; write the planned key, tempo and energy of the album file back; `album set P --file F --base
   TOKEN` (left out when nothing changed); then `studio album stage --project P --out FILE`.
4. Beside it, with no pass line: `studio album check`, `studio album relations`, and `theory key` on the songs compiled with seed 1.

16 cases, all of them twice in new folders. The two passes must agree; the album revision token and the record's own sha256 are left
out of that comparison, because they contain random branch ids.

## Rules

The record states facts; only the joins carry a verdict. So a small script, `judge.py`, gives the labels, from the record alone:
A1 title in each place, A2 start tempo within 0.01, A3 first key, A4 both tempos at a join inside the band (and, for the group's own
album, the program's key verdict), A5 every album motif found, A6 every program in the palette. It was written from the tables in the
protocol and in MG-3824's spec. I had read MG-3824's test before, so it is a second program but not a blind one.

- **Pass (P-M2), for each route:** each of the 12 labels as planted, with the planted place and no other place.
- **Clean:** the clean albums get no complaint in any measure. In a broken case, complaints of other measures are listed.
- **Planted failure of the check:** (a) `python -I judge.py` breaks a made-up record in seven ways; each must be named, and a wrong
  expectation must be noticed. (b) FX-A6-F is entered once more as if it were clean; the report must say NOT AS PLANTED on both
  routes. If (a) or (b) fails, the run is void.
- These are lists, not samples: no rate and no interval.

## What was known before the run

- **`add-track` replaces the plan.** When a song is added to a planned track, the track's planned key, tempo and energy are overwritten with
  the song's own (`src/workspace/album_store.cpp:190-192`). The command's contract says so ("key, tempo and energy are taken from the
  plan", `specs/629-mg-629-album-layer/contracts/album-cli.md`). A record made after that compares the song with itself. MG-3824's test
  does not go this way: it builds the record in memory from the album file. I saw the replacement on a made-up two-song album while testing the
  scripts. **I expect route 1 to miss FX-A2-F and FX-A3-F**, and route 2 to be as planted in all 12.
- I expect the record to miss own-F2 on both routes, because it reads the KEY line; A3n should name song c.
- The automatic album loop saves the planned album unchanged (`src/composer/autonomous_album.cpp:402-412`), so it should not have the fault of
  route 1. Read only, not run.
- While designing the own album I read the keys of its five clean songs from the notes, and gave the three minor songs a bass with
  more thirds, because the first version of one was read as D major. The clean own album is therefore made to fit A3n.

## Scripts and own songs, sha256 (first 16 digits)

make_own.py a5c7b317793ec8f2, run.py b394d218db6b4325, judge.py 31b1896f4ee0e6ef, report.py a2fcccb76a6a96d1,
cases-mg3824.json 4fddbabd391aa863, cases-own.json 48c556cf40052cf7, cases-wrong.json 7e625278afb001b6, own/album.json
eca6d77f9181b6db, own/alpha.mgl 415546827f893d01, own/bravo.mgl af21f27e784f0c4d, own/charlie-notes-up.mgl 5b9325bb55d1ae87,
own/charlie.mgl 54b84feadbc1e4cf, own/delta.mgl 08ad9d49da8e8493, own/echo-other-bass.mgl b7a8de8d40b91a04,
own/echo-tritone.mgl 726e3ce42509f027, own/echo.mgl 15da1b5159f8f1c9.

## Change after the 12 cases of MG-3824 had run, before any of the group's own albums (2026-12-22 17:10)

The program refused the own album: `ws.album.relations.relation: unknown key relation 'parallel'`. My fault in the file, and also a
gap: deviation 001 lists `parallel` as an allowed relation, the program knows only same, relative, dominant, subdominant, step and
free (`src/composer/autonomous_album_plan.cpp:38`). The join c>d (C major to C minor) is now `free`, so its key part is `undeclared` and not
counted. No planned answer changes. New: make_own.py 28206b4e09bcd531, own/album.json 7b8b290d8b22e4c4; all other files as above. The own
cases run in the new folders pass3 and pass4, because the refused try left a folder in pass1 and pass2.
