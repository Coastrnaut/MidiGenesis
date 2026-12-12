# Quickstart: Album cross-track motif link rate

Prerequisite: a Release build (`cmake -P cmake/msvc_env.cmake -- cmake --build --preset agent-ninja-release`, through
the build token).

```text
ctest --preset agent-ninja-release -R "^(core.album_links|cli.studio_album_links)$"
midigenesis_ws studio album links --project P --json
```

Expected: both tests pass; the planted album is `above_chance`, the unrelated one `within_chance`.

Field by field: [contracts/album-links.md](contracts/album-links.md). The runs are deferred to the final test run of the build-1000 phase.
