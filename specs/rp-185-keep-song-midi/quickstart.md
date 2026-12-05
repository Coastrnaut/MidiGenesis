# Quickstart: verify RP-185 offline

1. `python -I -m py_compile docs/lab/keep_songs.py <each changed script>`: no errors.
2. Throwaway keeper test (gitignored): `python -I out/rp185/test_keep.py` checks layout, header, sha256, `_2`
   naming, two runs in the same second (`-2`), 4 threads x 25 songs (100 rows, no clash), missing song (no row),
   `set_aside` on a file and a folder. Expected: `ok`.
3. Free offline script run: `python -I docs/lab/songs/build.py out/rp185/songs-run` twice (Release CLI only, no
   provider); expect two run folders under `out/experiments/lab-songs/`, 24 `midi` rows each, hashes equal to the
   working files, and `git status` clean apart from the plan files the script regenerates identically.
4. `git diff --stat main...` lists only docs/lab scripts, `docs/lab/keep_songs.py` and this spec folder.
5. If a configured Release tree exists: `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8`.
