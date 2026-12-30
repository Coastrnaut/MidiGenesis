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
