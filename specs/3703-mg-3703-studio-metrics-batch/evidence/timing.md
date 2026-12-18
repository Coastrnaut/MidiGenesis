# MG-3703 timing (T013, SC-003)

Machine: the lead Windows machine, slot-4 Release build (Ninja, MSVC), 2026-12-18, other agents running.
Input: the first 100 committed `*.mid` files of `git ls-files` (excluding tests/fixtures/r6/smf_plausibility), absolute
paths in one list. 85 load; 15 are deliberately malformed fixtures, and `analyze --all` refuses the same 15 (exit non-zero).

| Run | Wall time | Per file |
|-----|-----------|----------|
| `studio metrics batch --jobs 1` (one process) | 4.7 s | 47 ms |
| `studio metrics batch --jobs 4` (one process) | 1.6 s | 16 ms |
| `midigenesis analyze FILE --all`, one process per file | 13.1 s | 131 ms |

The `--jobs 1` and `--jobs 4` tables have the same sha256 (6cb7c4368bb24954...).

Full songs (the 4 committed EP pilot MIDI files, docs/lab/ep-pilot/midi): batch `--jobs 1` 1.9 s (0.48 s per song),
`--jobs 4` 0.75 s, analyze loop 2.6 s (0.65 s per song); the two batch tables are byte-identical. At about 0.5 s of
scoring per full song, 6,000 song-sized files take about 50 minutes at `--jobs 1` and about 20 minutes at `--jobs 4` on
this machine (an estimate from 4 songs; scoring time grows with song length).
