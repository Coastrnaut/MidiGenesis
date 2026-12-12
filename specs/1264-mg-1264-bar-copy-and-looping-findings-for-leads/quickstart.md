# Quickstart: Bar-copy and looping findings for leads

Prerequisite: a Release build (`cmake -P cmake/msvc_env.cmake -- cmake --build --preset agent-ninja-release`, through
the build token).

```text
ctest --preset agent-ninja-release -R "^(core.lead_repetition|cli.studio_analyze_reports)$"
midigenesis_ws studio analyze --all --input song.mgproj --json
```

Expected: both tests pass; a lead of eight equal bars shows share 0.875 and one `melody.looping` finding.

Field by field: [contracts/lead-repetition.md](contracts/lead-repetition.md). The runs are deferred to the final test run of the build-1000 phase.
