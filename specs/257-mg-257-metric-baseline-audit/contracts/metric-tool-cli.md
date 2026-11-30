# Contract: `metric_tool` (developer tool, links mg_core only)

| Command | Effect | Exit |
|---|---|---|
| `metric_tool snapshot` | print baseline snapshot of the reference fixtures to stdout | 0 |
| `metric_tool freeze <file>` | write the snapshot; refuses if `<file>` exists | 0 / 3 if exists |
| `metric_tool write-docs <docs/metrics dir>` | write `metric-catalog.md`, `metric-registry.json` | 0 |
| `metric_tool check <repo root>` | compare snapshot with `tests/fixtures/metrics/baseline_v1.txt` and docs with regenerated text; print each difference | 0 ok, 1 differences, 2 usage/IO |

CTest: `core.metric_baseline` runs `check` in every preset including `windows-msvc-core`.
