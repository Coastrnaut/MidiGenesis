# Folders in MG-1134's form (MG-5365)

Made up, no product output. `base/` is a true records folder: three windows (piano bar 1, bass bar 1, piano bar 2), one bare answer, one in a fence with a stand-in track name, one with text
around it and no track. `cases/<id>/` holds only the files that differ; the test lays them over `base/` and makes `song.mid` from `hex/song.hex`. The verdicts are in `expected.txt`.
Notes, records and verdicts were worked out by hand from the public rules (MG-1134 data model, MG-1342 contract, MG-1038 FR-001); byte lengths and hashes were counted by a script.

| Folder | What it is |
|---|---|
| R-01 | true: `base/` as it is |
| R-02 | true: arm P+; a receipt with the same note is no cause |
| R-03 | planted: an exported note that no answer holds |
| R-04 | planted: the bass note is lost at the export |
| R-05 | true: a tool offered the note; the latest current result of the same window counts (not a stale one, not one of another window) |
| R-06 | planted: the sidecar calls a tool copy `model_direct` |
| R-07 | planted: the answer changes a note by its id |
| R-08 | true: a check-built answer; its hash and the wire hash differ |
| R-09 | planted: R-08 with changed answer bytes |
| R-10 | planted: R-08 with only a stale check receipt and one of another window |
| R-11 | planted: R-08 with source `provider` |
| R-12 | planted: R-08 without `from_check` |
| R-13 | planted: R-08 in arm P+, which has no tools |
| R-14 | true: overlaps, see below |
| R-15 | planted: R-14 with the first note ending at 240 instead of 239 |
| R-16 | planted: R-14 with the first transform left out of the sidecar |
| R-17 | an engine note fails; the model's note that it shortens doesn't |
| R-18 | planted: no wire record for the bass window; the piano window covers the same bar |
| R-19 | planted: no wire record for window 3, whose first note shortens the note before |
| R-20 to R-23 | planted: answer of window 3 cut off, nested too deep, of another format, with velocity 0 |
| R-24 | true: overlaps one tick apart, see below |
| R-25 | planted: answer of window 3 with pitch -1, pitch 128 and velocity 128 |
| R-26 | planted: answer of window 3 with a start before the song (-1) |
| R-27 | planted: answer of window 3 with duration 0 and duration -480 |
| R-28 | planted: answer of window 3 with half values (pitch 62.5, start 1920.5, duration 480.5, velocity 70.5); a reader that cuts them would find the exported note |
| R-29 | true: the smallest and largest values that count: pitch 0 and 127, velocity 1 and 127, duration 1 (start 0 is in `base/`) |

R-14, piano, answer to export (start-end):

| Pitch | Answer | Export | Why |
|---|---|---|---|
| 60 | 0-480, 240-720 | 0-239, 240-720 | ends one tick before the next start |
| 64 | 0-480, 0-240 | 0-1, 2-240 | one start: the second moves, its end stays |
| 67 | 960-1920, 1200-1800, 1440-1680 | 960-1199, 1200-1439, 1440-1680 | chain |
| 72 | 0-480 three times | 0-1, 2-3, 4-480 | the second is moved, then shortened. MG-1038 gives no example of this; the order of the two names is this test's choice |
| 76 | 480-960, 960-1440 | the same | they only touch |
| 62 | 1680-2160, then 1920-2400 of window 3 | 1680-1919, 1920-2400 | across two windows |

The bass track also has a 60 over the piano's 60: another track, no overlap.

R-24, piano, answer to export (start-end):

| Pitch | Answer | Export | Why |
|---|---|---|---|
| 60 | 0-480, 1-481 | 0-1, 2-481 | the first keeps one tick; the second starts where it ends, so it moves (the export does this; MG-1038's text leaves it open) |
| 64 | 0-480, 0-480, 3-483 | 0-1, 2-3, 4-483 | the same after a chain |
| 67 | 480-481, 481-720 | the same | they only touch |
| 72 | 960-961, 960-1440 | 960-961, 962-1440 | the first already lasts one tick: only the second changes, so only `smf_overlap_shift` |
