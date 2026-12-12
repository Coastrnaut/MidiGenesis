# Contract: validation with the engine stage (MG-1258)

Surfaces: `midigenesis mgl validate [--json] [--lint]`, MCP `mgl.validate` and `mgl.lint` (midigenesis_mcp,
midigenesis_ws_mcp), `studio mgl validate`, `studio plan lint`, the LLM plan check.

1. Stages: load -> generator-free preview (unchanged) -> engine stage.
2. The engine stage runs iff the preview is ok and its estimate is within the compile limits.
3. Engine stage = strict compile (seed 1, engine fallback off, same base); every error it reports is appended verbatim.
4. No warning or note is appended.
5. Exit codes (CLI): the worst exit class of the errors (`mgl.compile.engine_failed` -> 6 generation; patch codes -> 5).
6. `ok` is false exactly when any error exists; for the tested plans, ok implies the strict seed-1 compile succeeds.
