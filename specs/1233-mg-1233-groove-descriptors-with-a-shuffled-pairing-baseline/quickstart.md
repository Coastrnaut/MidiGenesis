# Quickstart: Groove descriptors with a shuffled-pairing baseline

Prerequisite: a Release build (`cmake -P cmake/msvc_env.cmake -- cmake --build --preset agent-ninja-release`, through
the build token).

```text
ctest --preset agent-ninja-release -R "^(core.groove_baseline|cli.studio_analyze_reports)$"
midigenesis_ws studio analyze --all --input song.mgproj --json
```

Expected: both tests pass; a locked four-on-the-floor song shows value 1 and a baseline mean near 0.25 for kick and bass.

Field by field: [contracts/groove-baseline.md](contracts/groove-baseline.md). The runs are deferred to the final test run of the build-1000 phase.
