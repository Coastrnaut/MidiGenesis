# Quickstart

Run from the repository root, outside a quiet window (no `QUIET` file in the build-token folder).

```text
cmake -DSOURCE=<results repository>/rc1/offline -DOUT=<staging>/rc1/offline -P cmake/song_index.cmake
cmake -DSOURCE=<results repository>/rc1/offline -DOUT=<staging>/rc1/offline -DMODE=check -P cmake/song_index.cmake
```

Expected: 12 entries, 33,325 rows; a second write reports every file `unchanged`; the check passes. After the files are
copied, the same check with `OUT` equal to `SOURCE` checks the committed indexes.

Planted test without a build: `cmake -DWORK=<scratch folder> -P tests/cmake/song_index_test.cmake`.
Arguments and cases: [contracts/song-index.md](contracts/song-index.md).
