# Quickstart: verify RP-185 offline

1. `python -I -m py_compile docs/lab/keep_songs.py <each changed script>`: no errors.
2. Throwaway keeper test (gitignored): `python -I out/rp185/test_keep.py` checks layout, header, sha256, `_2`
   naming, two runs in the same second (`-2`), 4 threads x 25 songs (100 rows, no clash), missing song (no row),
   `set_aside` on a file and a folder. Expected: `ok`.
3. Free offline script run: `python -I docs/lab/mg621-sentence/reference_recurrence.py <Release midigenesis.exe>
   out/rp185/refrec-1` and again into `out/rp185/refrec-2` (offline CLI, explicit exe path, writes no committed
   file); expect two run folders under `out/experiments/mg621-reference-recurrence/`, 24 `midi` rows each (8 `_H`
   plans x seeds 1-3), each sha256 equal to the working .mid, the first run's files unchanged after the second run,
   and `git status` clean.
4. `git diff --stat main...` lists only docs/lab scripts, `docs/lab/keep_songs.py` and this spec folder.
5. If a configured Release tree exists: `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`.
