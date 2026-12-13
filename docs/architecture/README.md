# Architecture overview

What this is: the architecture overview for contributors: layers, dependency rules and the one service that changes a
song.
How to run it: nothing to run; the dependency rules are checked by the normal Release test suite (`ctest --preset
windows-msvc-release`).

This page is for contributors. It shows how MidiGenesis is put together: the layers, which way dependencies may
point, the one authority that changes a song, and how the rules are checked. Every rule here comes from a design
record (ADR) in [the architecture decisions](../lab/reference/architecture/decisions.md) and from the machine-readable rule file
[dependency-rules.json](dependency-rules.json) in this folder.

## Layer picture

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
  versioned protocol; they are separate processes and never linked into mg_core.
```

Allowed dependency directions: `cli → core`, `gui → qtsupport → core`, tests → anything.
Forbidden: `core → Qt/AI/audio`, `cli → Qt`, `core → gui`.

## Layers

| Layer | Targets | May depend on |
|---|---|---|
| core | `mg_core`: core, midi, theory, generators, ai (contracts), analysis, evolution, export, mgl, orchestration, workspace, pianoroll, timeline, arrange, shell and composer | the standard library only: no Qt, no network headers |
| service | `mg_qtsupport`: provider transport, credentials, network policy, workers, playback, library, extensions | core |
| tool service | `mg_mcp`, `midigenesis_mcp`: MCP stdio server, no listening socket by default | core only; never the service, the studio or Qt |
| storage | `mg_workspace_qt`: Qt Sql workspace store and project lock | core, Qt Core and Qt Sql |
| workspace command line | `mg_ws_cli`, `midigenesis_ws`, `midigenesis_ws_mcp` | core, storage, `mg_mcp`, `mg_studio_cli`; no Qt Widgets, Gui or Network |
| studio | `mg_gui`, `midigenesis_studio` | core, service, `mg_mcp`, storage |
| command line | `midigenesis` | core only |
| studio command family | `mg_studio_cli`, `midigenesis_studio_core`: Qt-free studio commands | core and `mg_mcp`; no Qt, service, studio, storage or workspace command line |
| visualiser host | `midigenesis_visualhost`: optional projectM host | service and Qt Gui; no studio, tool service, storage or Qt Widgets |

The core never links Qt or network code. The `windows-msvc-core` preset builds and tests the core and the command
line with Qt absent from the CMake cache (see the [build guide](../guides/build.md)).

## The one authority: the workspace service

A song in a workspace project has exactly one authority, the workspace service. Every change (a manual note edit,
a lock change, an MGL compile, undo, redo, restore, an agent patch, a merge, an approval) is one call to its
compare-and-commit path:

- A change request names the revision it was prepared against. Inside the single write transaction the branch head is
  read again; a different revision is refused as stale and nothing is written. The service never merges silently.
- Locks are checked before every change. Only a person may change locks; an agent may never commit to the main branch
  or approve.
- The host binds the caller (person or agent); a caller named inside a request payload is ignored.
- The service reaches storage only through a store port: readers get a consistent snapshot, writers get the single
  write transaction. A Qt-free in-memory store serves the core tests; the SQLite adapter in `mg_workspace_qt` is the
  production one.
- One writer thread per workspace owns the database connection and runs every change in submission order. A full
  queue refuses at once; a stale commit is returned to the caller, never retried or rebased.
- Readers (piano roll, timeline, library index) receive an immutable snapshot of one committed version. A render
  started from an older version is discarded as stale.
- Network and generation work happen outside database transactions; results are committed before they are shown.

Two rules keep any competing authority out: only the service and the storage implementations call the store's write
operations, and only the storage adapter, the studio document and the workspace command line open workspace
databases or project locks. A new front end calls the service, directly or through the shared workspace command
contract (one JSON request and response format used by the workspace command line, the studio and the assistant
tool server). The older `midigenesis` command line with `.mgproj` files and the in-memory MCP sessions of the stdio
tool server do not write workspace songs.

## How the rules are enforced

- **Dependency rules.** [dependency-rules.json](dependency-rules.json) lists every rule with its ADR. There are
  three kinds: include rules (for example `core-no-qt`, `core-no-network`, `cli-core-only`), link rules (for example
  `core-links-no-qt`, `cli-links-core-only`) and construct rules (for example `provider-adapter-factory-only`,
  `network-objects-transport-only`, `workspace-writes-service-only`). The architecture check
  (`mg_repo_check architecture`, CTest `governance.architecture`) enforces them in every preset.
- **Configure-time link checks.** Configure fails if `mg_core` links Qt, AI or audio code, if the CLI links more
  than `mg_core`, or if `mg_mcp` links more than `mg_core`.
- **Qt-free source check.** `governance.qt_free_core` (`mg_repo_check qt-free-core`) refuses Qt headers anywhere in
  the core layer.
- **Qt-free build.** The `windows-msvc-core` preset builds and tests the core and the CLI with Qt disabled.

The checker matches includes, link edges and construct patterns in source text; it does not prove the absence of
every possible indirect dependency.

## Design records

The decisions behind these rules are in [the architecture decisions](../lab/reference/architecture/decisions.md):

- [0001](../lab/reference/architecture/decisions.md#adr-0001-the-composition-core-is-qt-free-and-network-free): the core is Qt-free and network-free.
- [0002](../lab/reference/architecture/decisions.md#adr-0002-mgl-lives-in-the-core): MGL lives in the core.
- [0003](../lab/reference/architecture/decisions.md#adr-0003-orchestration-state-and-role-contracts-live-in-the-core): orchestration state lives in the core; providers are reached through an interface.
- [0004](../lab/reference/architecture/decisions.md#adr-0004-provider-transport-lives-in-the-qt-service-layer): provider transport lives in the Qt service layer.
- [0005](../lab/reference/architecture/decisions.md#adr-0005-the-mcp-tool-service-is-a-separate-process-without-gui): the MCP tool service is a separate headless process.
- [0006](../lab/reference/architecture/decisions.md#adr-0006-the-cli-depends-on-the-core-only-the-studio-composes-all-layers): the CLI uses the core only; the studio composes all layers.
- [0007](../lab/reference/architecture/decisions.md#adr-0007-one-provider-factory-for-every-outbound-model-request): one provider factory builds every outbound model request.
- [0008](../lab/reference/architecture/decisions.md#adr-0008-one-authority-for-song-versions-and-checked-workspace-boundaries): one authority for song versions; storage and workspace command-line layers.

## More detail

- [Architecture boundaries](../lab/reference/architecture/decisions.md#architecture-boundaries-mg-009) (full copy).
- [Developer architecture guide](../lab/reference/guides/developer-architecture.md) (full copy: command layers,
  state graphs, piano-roll render backends, extension contracts and the full rule table).
- [Contributing](../../CONTRIBUTING.md) and the [build guide](../guides/build.md).
