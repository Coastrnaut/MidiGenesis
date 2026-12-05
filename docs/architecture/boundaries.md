# Architecture boundaries (MG-009)

Checked against the code 2026-12-04. The diagram below is the MG-009 (Round 1) picture; the Round 2 table and the
ADR list below are kept current, and the machine-readable layer contract is [dependency-rules.json](dependency-rules.json).

For the Round 3 picture (workspace service, command layers, state graphs, render backends, extension contracts and
every dependency rule with its ADR), see the [developer architecture guide](../guides/developer-architecture.md).

```
                +-------------------+      +----------------------+
  prompt/config |  midigenesis CLI  |      |  midigenesis_studio  |  Qt Widgets
                +---------+---------+      +----------+-----------+
                          |                           |
                          |                 +---------v-----------+
                          |                 |  mg_gui (widgets)   |
                          |                 +---------+-----------+
                          |                 +---------v-----------+
                          |                 | mg_qtsupport        |  Qt Core/Network/Sql/Multimedia:
                          |                 | (LLM client, library|  optional local LLM, SQLite library,
                          |                 |  DB, playback, jobs)|  audio device playback, job runner
                          |                 +---------+-----------+
                          v                           v
          +--------------------------------------------------------------+
          | mg_core (pure C++20, STL only — NO Qt, NO AI runtime, NO audio) |
          | core: time, score, json, random, validate, project            |
          | midi: SMF read/write/import                                    |
          | theory, generators, analysis, evolution, export (WAV/MusicXML) |
          +--------------------------------------------------------------+
  optional isolated workers (models, experimental generators) talk to mg_qtsupport over a
  versioned protocol (MG-068/MG-096); they are separate processes and never linked into mg_core.
```

Allowed dependency directions: `cli → core`, `gui → qtsupport → core`, tests → anything.
Forbidden: `core → Qt/AI/audio`, `cli → Qt`, `core → gui`.

Enforcement:
1. `src/CMakeLists.txt` fails configure if `mg_core` links Qt/AI/audio or the CLI links more than `mg_core`.
2. `policy.repo_hygiene` (tests/cmake/repo_hygiene_test.cmake) fails if a source in core, midi, theory, generators, ai,
   analysis, evolution or export includes a Qt header; `governance.qt_free_core` (`mg_repo_check qt-free-core`) and
   `governance.architecture` cover the whole core layer.
3. The `windows-msvc-core` preset builds and tests core + CLI with Qt disabled (no Qt in the CMake cache).

## Round 2 layers (MG-143)

Round 2 adds the Music Genesis Language, composer orchestration, provider transport and an MCP tool
service. The layer contract is machine-readable in [dependency-rules.json](dependency-rules.json) and
enforced by `mg_repo_check architecture` (CTest `governance.architecture`, every preset).

| Layer | Contents | May depend on |
|---|---|---|
| core (`mg_core`) | core, midi, theory, generators, ai, analysis, evolution, export, **mgl**, **orchestration state**; since Round 3 also workspace, pianoroll, timeline, arrange, shell and composer (`MG_CORE_MODULES` in src/CMakeLists.txt) | nothing outside the core; no Qt, no network headers |
| service (`mg_qtsupport`) | provider transport, credentials, network policy (MG-139), workers, playback, library, extensions | core |
| tool service (`mg_mcp`, `midigenesis_mcp`) | MCP stdio server, no listening socket by default | core only (configure fails if `mg_mcp` links more than `mg_core`); never the service, the studio or Qt |
| storage (`mg_workspace_qt`) | Qt Sql workspace store and project lock (ADR 0008) | core, Qt Core and Qt Sql |
| workspace CLI (`mg_ws_cli`, `midigenesis_ws`, `midigenesis_ws_mcp`) | workspace command line and workspace MCP server (ADR 0008) | core, storage, `mg_mcp`, `mg_studio_cli`; no Qt Widgets, Gui or Network |
| studio (`mg_gui`, `midigenesis_studio`) | Qt Widgets application | core, service, `mg_mcp`, storage |
| CLI (`midigenesis`) | headless command line | core only |
| studio command family (`mg_studio_cli`, `midigenesis_studio_core`, MG-662) | Qt-free studio commands (src/cli/studio_*.cpp) | core and `mg_mcp`; no Qt, service, studio, storage or workspace CLI |
| visualiser host (`midigenesis_visualhost`) | optional projectM host (src/visualhost) | service and Qt Gui; no studio, tool service, storage or Qt Widgets |

Decisions and their rules:

- [ADR 0001](../lab/reference/architecture/adr/0001-qt-free-network-free-core.md): the core is Qt-free and network-free.
- [ADR 0002](../lab/reference/architecture/adr/0002-mgl-in-core.md): MGL lives in the core.
- [ADR 0003](../lab/reference/architecture/adr/0003-orchestration-state-in-core.md): orchestration state lives in the core; providers are reached through an interface.
- [ADR 0004](../lab/reference/architecture/adr/0004-provider-transport-in-service-layer.md): provider transport lives in the Qt service layer.
- [ADR 0005](../lab/reference/architecture/adr/0005-mcp-tool-service-process.md): the MCP tool service is a separate headless process.
- [ADR 0006](../lab/reference/architecture/adr/0006-cli-and-studio-composition.md): the CLI uses the core only; the studio composes all layers.
- [ADR 0007](../lab/reference/architecture/adr/0007-unified-provider-factory.md): one provider factory builds every outbound model request.
- [ADR 0008](../lab/reference/architecture/adr/0008-workspace-single-authority.md): one authority for song versions; storage and workspace CLI layers.
