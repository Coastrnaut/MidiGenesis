# Quickstart: Exact section repeat share metric

Prerequisite: a Release build (`cmake -P cmake/msvc_env.cmake -- cmake --build --preset agent-ninja-release`, through
the build token).

```text
ctest --preset agent-ninja-release -R "^(core.literature_section_repeat|mcp.literature_metrics)$"
midigenesis_ws studio analyze --all --input song.mgproj --json
```

Expected: both tests pass; the report lists the metric with a share or null and a reason.

Field by field: [contracts/metric.md](contracts/metric.md). The runs are deferred to the final test run of the build-1000 phase.
