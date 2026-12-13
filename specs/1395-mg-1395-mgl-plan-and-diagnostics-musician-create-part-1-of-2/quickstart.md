# Quickstart: length and metre (MG-1395)

1. `midigenesis generate --preset pop --bars 48 --meter 3/4 --out waltz.mid` prints `bars=48`.
2. The same with `--bars 1` ends with `[song.bad_length]` and writes nothing.

Test: `ctest -R cli.generate.length_and_metre` (run deferred to the final test run).
