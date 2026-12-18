# MG-3607 implementation plan

**Branch**: `feat/mg-3607-specs` (spec set backfill under the owner's 12-17 rule "all features need spec files"; the
feature was built and gated in 20261217T051341Z) | **Spec**: [spec.md](spec.md) | **Amendments**: [001](amendments/001.md),
[002](amendments/002.md)

## Technical Context

**Language/Version**: C++20 (MSVC Release, CMake presets; Linux and macOS build the same code)
**Primary Dependencies**: mg_core only: `chart::compileChart` (MG Chart builder), the `mid-canon/1` SMF decoder
(`midi/smf_canon.h`), the core metric catalogue (denominators), `mg::Json`
**Storage**: none; the check reads bytes and writes nothing
**Testing**: `core.chart_identity`, `mcp.chart_identity` (mg_core_tests) and `cli.chart_identity` (cmake -P on the
synthetic fixtures in `tests/fixtures/chart/identity/`)
**Target Platform**: Windows x64 of record
**Project Type**: library + CLI + MCP tool
**Performance Goals**: one chart pair in well under a second (two compiles, one decode each)
**Constraints**: read only, offline, deterministic bytes, Qt-free core; private Music charts never committed
**Scale/Scope**: one core module, one CLI sub-command, one MCP tool

## Constitution Check

- I native toolchains: C++/CMake, no Python. Pass.
- II offline deterministic Qt-free core: logic in mg_core, sorted-key JSON, same bytes per input. Pass.
- III safe integrations: no provider, no network; MCP tool read only (`mgl.read`) and reads no files. Pass.
- IV MIDI correctness: notes read through a decoder that shares no code with the writer. Pass.
- V verification: three CTest entries on synthetic fixtures. Pass.
- VI honesty: `unknown` never becomes `pass`; report-only findings are labelled as such. Pass.
- VII privacy: Music's private charts are run only locally, recorded by hash. Pass.
Post-design re-check: unchanged, pass.

## Project Structure

```text
include/midigenesis/mgl/chart_identity.h   # anchors model, checkIdentity, identityExitCode, rules version
src/mgl/chart_identity.cpp                 # anchors parser, judgement, text summary
src/cli/chart_identity_cli.cpp             # midigenesis chart check --identity (wired in src/cli/main.cpp)
src/mcp/tools/mgl_tools.cpp                # MCP chart.identity_check
tests/mgl/chart_identity_check.cpp         # core.chart_identity, mcp.chart_identity
tests/cli/chart_identity.cmake             # cli.chart_identity
tests/fixtures/chart/identity/             # parent, edited candidates, anchors (synthetic)
```

## Design (as built)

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

**Phase 0/1 artifacts** (backfilled 2026-12-18): [research.md](research.md), [data-model.md](data-model.md),
[contracts/cli.md](contracts/cli.md), [contracts/mcp.md](contracts/mcp.md), [quickstart.md](quickstart.md).
