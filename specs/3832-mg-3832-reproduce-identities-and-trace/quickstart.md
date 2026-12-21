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

Each acceptance test was run once with the old behaviour put back. The results are recorded here after the runs.
