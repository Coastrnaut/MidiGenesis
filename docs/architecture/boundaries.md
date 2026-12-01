# Architecture boundaries (MG-009)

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
2. `policy.repo_hygiene` (tests/cmake/repo_hygiene_test.cmake) fails if a core-module source includes a Qt header.
3. The `windows-msvc-core` preset builds and tests core + CLI with Qt disabled (no Qt in the CMake cache).

## Round 2 layers (MG-143)

Round 2 adds the Music Genesis Language, composer orchestration, provider transport and an MCP tool
service. The layer contract is machine-readable in [dependency-rules.json](dependency-rules.json) and
enforced by `python -I scripts/arch_check.py` (CTest `governance.architecture`, every preset).

| Layer | Contents | May depend on |
|---|---|---|
| core (`mg_core`) | core, midi, theory, generators, ai, analysis, evolution, export, **mgl**, **orchestration state** | nothing outside the core; no Qt, no network headers |
| service (`mg_qtsupport`) | provider transport, credentials, network policy (MG-139), workers, playback, library, extensions | core |
| tool service (`midigenesis_mcp`) | MCP stdio server, no listening socket by default | core, service; never the studio or Qt Widgets/Gui |
| studio (`mg_gui`, `midigenesis_studio`) | Qt Widgets application | core, service |
| CLI (`midigenesis`) | headless command line | core only |

Decisions and their rules:

- [ADR 0001](adr/0001-qt-free-network-free-core.md): the core is Qt-free and network-free.
- [ADR 0002](adr/0002-mgl-in-core.md): MGL lives in the core.
- [ADR 0003](adr/0003-orchestration-state-in-core.md): orchestration state lives in the core; providers are reached through an interface.
- [ADR 0004](adr/0004-provider-transport-in-service-layer.md): provider transport lives in the Qt service layer.
- [ADR 0005](adr/0005-mcp-tool-service-process.md): the MCP tool service is a separate headless process.
- [ADR 0006](adr/0006-cli-and-studio-composition.md): the CLI uses the core only; the studio composes all layers.
