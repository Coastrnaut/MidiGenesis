# Quickstart: MG-3832

Build `mg_core_tests`, `mg_qt_tests` and `midigenesis_ws`, then run:

```text
ctest --preset agent-ninja-release -R "^backlog\.r8_362\."
```

By hand, with a project folder `song` that holds a compiled plan:

```text
midigenesis_ws studio export archive --project song --out song.mgarchive
midigenesis_ws studio reproduce --project song --archive song.mgarchive --seeds 4 --json
midigenesis_ws studio reproduce --project song --seed 7 --json
```

The first report says identical, valid, repeated and lineage verified. The second says different and invalid because of the seed, and still repeated.

## Planted failures

Each acceptance test was run once with the old behaviour put back (ac06 in the slot build, with the file restored afterwards; the others on a separate copy of the file). All failed:

| Test | Old behaviour put back | First failed check |
|------|------------------------|--------------------|
| `backlog.r8_362.ac02` | the replay answer follows the output answer | a replaced setting is invalid with equal notes |
| `backlog.r8_362.ac03` | the trace is dropped before the report | four steps |
| `backlog.r8_362.ac04` | both entries carry the reproduction label | the two labels differ |
| `backlog.r8_362.ac05` | no seed scope in the report | seed and its source |
| `backlog.r8_362.ac06` | a difference from the archive leaves the lineage verified | the replay is invalid after one changed value |
| `backlog.r8_362.ac07` | the number of results over seeds is given as sampling spread | sampling spread is "not estimated" |
| `backlog.r8_362.ac08` | the build comparison answers same for named builds | the build is different |

## Existing tests (SC-007)

2026-12-21, before the last merge of main: the existing reproduce, export and replay tests passed unchanged in the slot (two MusicXML schema tests were skipped there). After the merge the acceptance tests, the reproduce and MGL tests that finished, and the generated-file checks passed; the full suite is left to the gate.
