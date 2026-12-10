# b23: song-keeping check, MIDI lane and post-RC1 runs

Date: 2026-12-10, about 11:35 EST. Doc-only, process-only check.

## Rule checked

Every experiment song is kept as an importable .mid under a `songs` folder.
The folder has an `index.csv` with a sha256 per file.
Nothing is overwritten or deleted.

## Method

- Scope: `C:/GIT/MidiGenesis-out/midi`. Every holdout path was pruned.
- Read only: file listings, `songs/index.csv`, and the process fields of `result.json`
  (`final.committed`, `final.song_kept`, `final.songs_folder`; for the T1 benches, which have no
  `final` block, `cells_run_this_process`, `cells_already_done`, `stopped`).
- Computed a fresh sha256 of every .mid under each `songs` folder and compared it with its index row.
- Did not open any .mid content, MGL, brief, metric or quality value.
- Dry-run folders and the M0 preflight were skipped as song producers (they hold no songs).
- Checks per batch: committed count; .mid count (whole batch and under `songs/`); index rows;
  sha256 match; .mid missing from the index; index rows with no file; duplicate index rows;
  duplicate file names; committed runs whose `songs_folder` holds no .mid; two committed runs
  sharing one `songs_folder` (would mean an overwrite).
- Zero-byte .mid files: none (0 of 228 at the first pass).

## Results

| Batch | result.json (non-dry) | committed | .mid kept | index rows | sha256 match | faults |
|---|---|---|---|---|---|---|
| M0 | 2 (+1 preflight) | 2 | 2 | 2 | 2/2 | none |
| M1 | 2 | 2 | 2 | 2 | 2/2 | none |
| M1c-1 | 1 | 1 | 1 | 1 | 1/1 | none |
| M1c-2 | 3 | 3 | 3 | 3 | 3/3 | none |
| M1c-3 | 3 | 0 | 0 | no index | n/a | none (see note 1) |
| M1c-4 | 3 | 2 | 2 | 2 | 2/2 | none |
| M1c-5 | 3 | 1 | 1 | 1 | 1/1 | none |
| M1c-6 | 3 | 3 | 3 | 3 | 3/3 | none |
| M1c-7 | 3 | 3 | 3 | 3 | 3/3 | none |
| M1c-8 | 3 | 2 | 2 | 2 | 2/2 | none |
| M1c-9 | 3 | 3 | 3 | 3 | 3/3 | none |
| M1c-10 | 3 | 3 | 3 | 3 | 3/3 | none |
| M2 | 24 | 17 | 17 | 17 | 17/17 | none |
| M3 | 40 | 29 | 29 | 29 | 29/29 | none |
| M4 | 40 | 28 | 28 | 28 | 28/28 | none |
| T1-s2 (bench) | 1 | n/a (60 cells run) | 48 | 48 | 48/48 | none (see note 2) |
| T1-s3 (bench) | 1 | n/a (60 cells run) | 41 | 41 | 41/41 | none (see note 2) |
| T1b-L1 (bench) | 1 | n/a (30 cells run) | 24 | 24 | 24/24 | none (see note 2) |
| T2 (incl. -a2), live | 40 | 17 | 17 | 17 | 17/17 | none (see note 3) |
| M5a | 0 | 0 | 0 | no index | n/a | not started (see note 4) |

Totals: 229 .mid kept, 229 index rows, 229 sha256 matches, 0 mismatches.

In every batch:
- every .mid under `songs/` has an index row, and every index row has its file;
- no index path appears twice;
- no .mid sits outside a `songs` folder;
- every committed run has `song_kept` true and its `songs_folder` holds a .mid;
- no two committed runs share a `songs_folder`.

Verdict: PASS for every batch with songs (M0, M1, M1c-1/2/4..10, M2, M3, M4, T1-s2, T1-s3, T1b-L1, T2).
M1c-3 and M5a: PASS vacuously (no committed song to keep).

## Notes

1. M1c-3: all three `result.json` files (`funk-1-s1..s3`) have no `final` block, so nothing was
   committed. There is no `songs` folder and no .mid. No song was lost under the rule. Whether these
   runs should have produced songs is outside this check.
2. T1 benches: `result.json` has no `final.committed`, so commit-to-file matching is not possible
   with process fields alone. Cells run versus .mid kept: T1-s2 60 vs 48, T1-s3 60 vs 41, T1b-L1 30 vs 24.
   The gap (12, 19, 6) is cells with no kept song. Mapping each cell to a song would need `cells.jsonl`,
   which this check did not read. All kept files match the index.
   Repeated file names (T1-s2: 20 names, T1-s3: 14 names, e.g. `P001_s2.mid`) are one file per arm,
   in separate `claude-direct-mgl/` and `claude-tools/` folders. Not an overwrite.
3. T2 is still running (second pass 11:35 EST picked up a new `house-1_s1_t1500_k4-a2` result).
   Attempt 1: 24 rows, 2 committed (`lofi-1_s1_t400_k4`, `lofi-1_s1_t400_k8`, neither has an attempt 2),
   22 not committed. Attempt 2 (`-a2`): 16 rows, 15 committed. One attempt-2 row did not commit:
   `C:/GIT/MidiGenesis-out/midi/T2/pop-1_s2_t1500_k8-a2/result.json`.
   Each committed song sits in its own timestamp folder (`aisong/<UTC>/songs/claude/`).
   Repeated file names (`lofi-1_s1.mid` x4, `lofi-1_s2.mid` x4, `pop-1_s1.mid` x4, `pop-1_s2.mid` x3)
   are different cells (t/k settings) in different timestamp folders. No attempt 2 overwrote an attempt 1.
   An `end.json` from 10:49 EST belongs to the first pass; the attempt-2 reruns continue after it.
   None of the 8 house attempt-1 rows committed; their reruns are in progress. This check reports
   state at 11:35 EST and should be repeated when T2 ends.
4. M5a: only `start.json`, `before-lofi-1-s8.json` and a dry run (start 10:13 EST). No run folder yet.
   No M6 folder exists.
5. RR: no RR folder exists under `C:/GIT/MidiGenesis-out/midi` or `C:/GIT/MidiGenesis-out/rc1`.
   Not checked.
6. `C:/GIT/MidiGenesis-out/rc1/offline` holds offline evidence entries (10,889 .mid, no `index.csv`
   under a songs folder of this layout). They are not MIDI-lane runs and were out of scope.
7. "Importable" was checked only as non-empty files with matching hashes. File content was not opened.

## Faults

None found.
