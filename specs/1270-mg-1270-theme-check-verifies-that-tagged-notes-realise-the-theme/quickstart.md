# Quickstart: Theme check

Prerequisite: a Release build (`cmake -P cmake/msvc_env.cmake -- cmake --build --preset agent-ninja-release`, through
the build token).

```text
ctest --preset agent-ninja-release -R "^(core.theme_check|cli.studio_analyze_reports)$"
midigenesis_ws studio analyze --all --input song.mgproj --json
```

Expected: both tests pass; a song with one re-pitched section of three shows tagged 1, realised 0.667 and one finding.

Field by field: [contracts/theme-check.md](contracts/theme-check.md). The runs are deferred to the final test run of the build-1000 phase.
