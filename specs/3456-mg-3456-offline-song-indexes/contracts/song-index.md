# Contract: `cmake/song_index.cmake`

```text
cmake -DSOURCE=<folder holding the entries> -DOUT=<output folder> [-DENTRIES=<a;b>] [-DMODE=write|check]
      -P cmake/song_index.cmake
```

- `SOURCE`: required, read only. `OUT`: required; the index of entry E is `<OUT>/E/songs/index.csv`.
- `ENTRIES`: default the 12 entries of spec FR-001. `MODE`: default `write`.
- A `.mid` is a file whose extension is `.mid` in any letter case. A name containing "holdout" in any letter case is
  skipped; a `SOURCE` or entry containing it is refused.
- Output: `song_index: <entry>: <n> rows, written|unchanged|checked`, then `song_index: OK <n> rows in <m> files`.
- Failure: exit code not 0 and a message naming the entry or file. All entries before the failing one keep their result.

| Case | Situation | Result |
|---|---|---|
| T1 | songs at several depths, one `.MID`, other files beside them | exact expected file text |
| T2 | second write | `unchanged`, same bytes |
| T3 | planted holdout folder and file | not listed, not counted |
| T4 | check of a good index | pass with the count |
| T5 | changed, missing and unlisted song | check fails, names the entry and the first differing row |
| T6 | existing index with other bytes | write refused, file unchanged |
| T7 | missing entry, entry without songs, missing argument, holdout name as `ENTRIES` | refused, nothing written |
| T8 | comma, bracket or semicolon in a song name | refused, nothing written |
| T9 | source folder after all runs | same files and hashes as before |
