# MG-3607 implementation plan

**Core (Qt-free, mg_core)**: `include/midigenesis/mgl/chart_identity.h`, `src/mgl/chart_identity.cpp`. Inputs are
SMF bytes; chart text is first compiled with `chart::compileChart` (the exported MIDI). Notes and lane events come from
the `mid-canon/1` decoder (`midi/smf_canon.h`), which shares no code with the chart writer. One function parses the
anchors JSON (`identityAnchorsFromJson`, refusal codes `chart.identity.anchors`), one judges (`checkIdentity`) and one
renders the text summary. The result object is built with `mg::Json` (sorted keys), so the bytes are deterministic.

**CLI**: `midigenesis chart check --identity PARENT CANDIDATE --anchors ANCHORS.json [--dialect D] [--json]` in
`src/cli/main.cpp` (command `chart`, sub-command `check`). Reads the three files (holdout paths refused by the corpus
guard), prints the text or the JSON, exits 0/5/7, usage 2, io 3, parse 4.

**MCP**: `chart.identity_check` in `src/mcp/tools/mgl_tools.cpp`, read only, `mgl.read`, inputs `parent`, `candidate`,
`dialect`, `anchors`; returns the core object. MCP catalogues are regenerated with `cmake/goldens_update.cmake`
(class mcp).

**Constitution check**: Qt-free core (Principle on mg_core), offline, read only, no provider, no Python. Pass.

**Tests**: `tests/mgl/chart_identity_check.cpp` registered as `core.chart_identity` and `mcp.chart_identity`; CLI
`cli.chart_identity` runs the binary on the synthetic fixtures in `tests/fixtures/chart/identity/` (parent chart, the
edited candidates and anchors files) for acceptance (a)-(e), unknown, determinism and exit codes. Fixtures are made by
editing a copy of the committed funk fixture; no private Music data is committed.
