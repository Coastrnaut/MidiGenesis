# MG-3703 timing (T013, SC-003)

Machine: the lead Windows machine, slot-4 Release build (Ninja, MSVC), 2026-12-18, other agents running.
Input: the first 100 committed `*.mid` files of `git ls-files` (excluding tests/fixtures/r6/smf_plausibility), absolute
paths in one list. 85 load; 15 are deliberately malformed fixtures, and `analyze --all` refuses the same 15 (exit non-zero).

| Run | Wall time | Per file |
|-----|-----------|----------|
| `studio metrics batch --jobs 1` (one process) | 4.7 s | 47 ms |
| `studio metrics batch --jobs 4` (one process) | 1.6 s | 16 ms |
| `midigenesis analyze FILE --all`, one process per file | 13.1 s | 131 ms |

The `--jobs 1` and `--jobs 4` tables have the same sha256 (6cb7c4368bb24954...). At `--jobs 4`, 6,000 files of this
size would take about 1.6 minutes; real song files take longer per file (about 0.85 s per analyze call on the EP pilot
songs, mostly scoring), so the 6,000-variant screen is about 85 minutes at `--jobs 1` and about a quarter of that at
`--jobs 4`.
