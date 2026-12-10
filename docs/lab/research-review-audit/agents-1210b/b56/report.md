# b56: paid-folder hash check (T6 C13 / XC-10), 2026-12-10 11:58 EST

Script `verify_index_hashes.py` (`python -I -B`, standard library), 4 workers at below-normal priority, exit 0.
Read only the index columns path, sha256, plan_path and plan_sha256, plus SHA256SUMS lines. No result files opened.

**Result: PASS.** 1,541 files listed (761 .mid, 761 plan files, 19 SHA256SUMS entries). All 1,541 are present and
match. 0 missing, 0 mismatched, 0 extra .mid.

| Line | Listed | .mid |
|---|---:|---:|
| RP-031 stage 1 | 56 | 28 |
| RP-031 stage 2 | 624 | 312 |
| R-1..R-6 (one shared index) | 322 | 161 |
| M0, M1 | 4, 4 | 2, 2 |
| M1c-1/2/4/5/6/7/8/9/10 | 42 | 21 |
| M2, M3, M4 | 34, 58, 56 | 17, 29, 28 |
| M6a | 2 | 1 |
| T1-s2, T1-s3, T1b-L1 | 96, 82, 48 | 48, 41, 24 |
| T2 | 46 | 23 |
| SHA256SUMS (rc1-supp runner, MIDI briefs, MIDI runner) | 4, 2, 5 | - |

M1c-3 and M5a have no index (no committed song). Not checked yet:
- M6b (still running);
- the RR folder (dry run only so far);
- the offline folders, checked after the quiet window. The script does not yet read their manifest and bundle .sha256 files.

A match means the bytes on disk equal the indexed hash. It says nothing about whether a song imports or how good it is.
