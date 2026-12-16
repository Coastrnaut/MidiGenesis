# Quickstart: MG-3580

Not run yet; for the one full test run.

1. `ctest -R "core.lanes|test_mcp_evaluation"`: `lanes_check` prints `lanes_check: OK`; the Qt test slot `laneReferenceByStableId` passes.
2. By hand over MCP: rename one track of a session song to the name of another, then call `evaluate.metrics` with that name (refused, both IDs listed) and with `id:<n>` (measured).
