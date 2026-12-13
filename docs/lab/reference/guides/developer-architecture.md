# Developer architecture guide (MG-577)

This guide is for contributors. It explains how MidiGenesis is put together in Round 3: the one authority that changes
a song, the command layers, the state graphs, the piano-roll render backends and the contracts an extension can use.
It does not replace the decisions themselves: every rule here comes from an ADR (see "ADR index") and from the
machine-readable rule file `docs/architecture/dependency-rules.json`, which `mg_repo_check architecture` enforces
(CTest `governance.architecture`). The original layer picture is in [Architecture boundaries](../architecture/decisions.md#architecture-boundaries-mg-009).

## Layers

| Layer | Targets and folders | May use |
|---|---|---|
| core | `mg_core`: core, midi, theory, generators, analysis, evolution, export, ai (contracts), mgl, orchestration, workspace, pianoroll, timeline, shell models | the standard library only: no Qt, no network headers |
| storage | `mg_workspace_qt` (`src/workspace_qt`) | core, Qt Core and Qt Sql only |
| service | `mg_qtsupport` (`src/qt`): provider transport, credentials, network policy, workers, playback | core |
| tool service | `midigenesis_mcp` and the MCP library (`src/mcp`) | core, service; never the studio |
| workspace command line | `mg_ws_cli`, `midigenesis_ws`, `midigenesis_ws_mcp` (`src/cli_ws`) | core, storage, tool-service library; no Widgets, Gui or Network |
| studio | `mg_gui`, `midigenesis_studio` (`src/gui`) | everything above |
| command line | `midigenesis` (`src/cli`) | core only |

The core never links Qt or network code. Two rules enforce it, `core-no-qt` (includes) and `core-links-no-qt` (links,
transitively), and the `windows-msvc-core` preset builds and tests the core and command line with Qt absent from the
CMake cache (ADR 0001).

## The one authority: the workspace service

A song in a workspace project has exactly one authority: `WorkspaceService` (ADR R3-0001, ADR 0008). Every change -
manual note edit, lock change, MGL compile, undo, redo, restore, agent patch, merge, approval - is one call to its
compare-and-commit path:

- A change request names the revision token it was prepared against. Inside the single write transaction the branch
  head is read again; a different token is refused as stale (`ws.service.stale`) and the commit writes no record. The service
  never merges silently.
- Locks are checked before every mutation (`lockViolations`, the same check the coordinator uses). Only a person may
  change locks; an agent may never commit to the main branch or approve.
- The caller (actor) is bound by the host, never read from a request payload.
- The service talks to storage only through the store port: a `StoreReader` is a consistent snapshot, a
  `StoreTransaction` is the single write transaction. `MemoryWorkspaceStore` is the Qt-free reference
  implementation used by core tests; the SQLite adapter in `mg_workspace_qt` is the production one.
- **Writer queue.** One writer thread per workspace owns the database connection. Every mutation is a job run there in
  submission order; submitting never waits, and a full queue refuses at once (`ws.queue.full`). The queue never retries
  or rebases a stale commit; it returns it to the submitter. Readers open their own store on their own thread.
- **Read models.** Readers (piano roll, timeline, library index) receive an immutable published snapshot of one
  committed version. Publishing a newer one never changes a snapshot a reader holds; a render started from an older
  token is discarded as stale.
- Network and generation work happen outside database transactions; results are committed before they are shown as
  available.

**No competing authority.** Two construct rules keep it that way: `workspace-writes-service-only` (only the service and
the storage implementations call the store's write operations) and `workspace-open-hosts-only` (only the storage
adapter, the studio document and the workspace command line open workspace databases or project locks). Every edit
path is listed in the [edit-path inventory](../../../../tools/repo_check/data/edit-paths.md) and checked against the tree by
`mg_repo_check edit-paths` (CTest `governance.edit_paths`). Legacy paths that do not write workspace songs remain:
the `midigenesis` command line with `.mgproj` files, the in-memory MCP sessions of the stdio tool server, and the older
in-memory composer session panel. A new front end calls the service, directly or through the shared command contract.

## Command bus

There are two command layers, one for songs and one for the studio's actions.

- **Shared workspace command contract** (`include/midigenesis/workspace/commands.h`). One JSON request and response
  format for every front end over the same service: the workspace command line, the studio and the assistant tool
  server. Commands: `workspace.info`, `branch.list`, `branch.create`, `snapshot.read`, `change.stage`,
  `change.commit`, `revision.restore`, `history.list`, `checkpoint.create`, `checkpoint.latest`. The host binds the
  caller (`hostActor`): the command line and studio act for the person, the tool server as an agent, and payload fields
  such as "actor" are ignored. Unknown commands are refused (`ws.command.unknown`); service errors pass through.
- **Studio command dispatcher** (`include/midigenesis/shell/commands.h`). One registered command per identifier (the
  action object names, for example `actionUndo`), started the same way from a menu, shortcut, button, command search or
  script, with one refusal order: unknown, disabled, no song, read-only, stale. The handler's own commit path stays the
  authority for stale refusals during the commit.

## State graphs

| Graph | What it is | Persisted or derived |
|---|---|---|
| Revision graph | Immutable versions with ordered parent links (first parent = prepared on, further parents = merged) and one head per branch. `verifyRevisionGraph` reports structural and content-hash findings and never repairs. | Persisted (revisions, parents, branch heads); the graph view is derived per snapshot |
| Task DAG | A song session's plan: tasks with a kind, a region and a role; edges that would close a cycle are refused; a task is ready when its prerequisites succeeded. | Persisted by the session service (sessions, tasks, dependencies, events) |
| Session lifecycle | Task states move only by appending a transition event with the status projection; stale moves are refused; reopening applies the restart rule (running tasks become interrupted or uncertain) and sends nothing. | Persisted; loading replays events to the stored status |
| Coordinator staging state | `CompositionState`: the Qt-free staging and validation engine (stage, preview, lock invariant) used by the older composer session. | In memory; its approved result is committed by the service, not published by itself |

## Render backends

- **Draw list.** One scene, layer order, viewport and theme produce a deterministic, backend-neutral `DrawList`. Any
  `RenderBackend` executes it.
- **Raster backend.** `QPainterRollBackend` (`src/gui/pianoroll_raster.h`) is always available.
- **Accelerated backend.** `RollGlSurface` (`src/gui/pianoroll_accel.h`) presents the same draw list through
  OpenGL. `decideBackend` turns a preference (off by default) and a probe into a path and a stated reason; remote
  sessions, missing modules, old GL, software renderers (for "auto") and an earlier context loss keep the raster path.
  Hit testing and the accessible note list never depend on the path, and a context loss falls back without losing an
  edit in progress.
- **Render cache.** `buildDrawListCached` reuses the static grid prefix of a frame and returns exactly what
  `buildDrawList` returns.
- **Async jobs and thread roles.** `JobScheduler` (`include/midigenesis/core/jobs.h`) runs bounded worker threads with a
  bounded queue; a full queue refuses at once (`jobs.queue.full`) and cancellation is cooperative. The UI thread only
  paints and handles input: the network transport and song generation ask `onUiThread()` and refuse there.

## Extension contracts

- **MCP tool registry** (`include/midigenesis/mcp/tool_registry.h`). Every tool is a typed musical contract: name,
  version, bounded input and output schemas, capabilities from a closed set and one side-effect class. Names or
  capabilities that mention shell, process, file, network or credentials are refused.
- **Curated role tools** (`include/midigenesis/mcp/role_tools.h`). A role offered to Claude or a local model gets a
  strict projection of at most its curated read/analyze/propose tools; propose only stores a candidate on a draft branch.
- **Song-workspace tools** (`include/midigenesis/mcp/song_workspace.h`). A host that binds a workspace registers
  `song.info`, `song.read`, `song.history` and `song.propose`. There is no tool that approves, restores or changes
  locks; the person approves in the studio. `song.merge` and `song.promote` (MG-654) exist only when the person starts
  `midigenesis_ws_mcp --grant-merge BRANCH`: they merge only into that branch, as the person, with the studio's stale,
  lock and conflict checks.
- **Provider adapters.** Only the provider factory constructs the Claude and OpenAI-compatible adapters
  (`provider-adapter-factory-only`), only the guarded transport creates network objects
  (`network-objects-transport-only`), and consent is granted only at the user-facing sites
  (`consent-grant-user-sites-only`) (ADR 0007). A chain for a provider that needs consent but has no way to ask is
  refused (`factory.consent_missing`). A new adapter goes into the factory, behind the same layers.
- **Worker extensions.** Discovery only reads manifests; an extension process starts only after the person enables it,
  and experimental generators run in an AppContainer sandbox without network, loopback or user-file access.

## Dependency rules

Every rule of `docs/architecture/dependency-rules.json`, with the ADR that decides it.

| Rule | Kind | ADR | What it forbids |
|---|---|---|---|
| `core-no-qt` | include | ADR 0001 | Qt headers in the core |
| `core-no-network` | include | ADR 0001 | socket, HTTP and curl headers in the core |
| `core-no-outer-layers` | include | ADR 0002 | core including service, studio or tool-server headers |
| `orchestration-no-transport` | include | ADR 0003 | orchestration including the provider transport, network policy or provider headers |
| `service-no-studio` | include | ADR 0004 | the service layer including studio, tool-server or widget headers |
| `toolservice-no-studio` | include | ADR 0005 | the tool service including studio or widget headers |
| `cli-core-only` | include | ADR 0006 | the command line including Qt, service, studio or tool-server headers |
| `storage-no-gui-network` | include | ADR 0008 | the storage adapter including widget, GUI, network, service, studio or tool-server headers |
| `wscli-no-gui-network` | include | ADR 0008 | the workspace command line including widget, GUI, network or studio headers, or any service header; only `src/cli_ws/studio_host.cpp` may include the provider factory and provider settings |
| `visualhost-no-studio` | include | ADR 0004 | the visualiser host including studio, tool-server, storage or widget headers |
| `core-links-no-qt` | link | ADR 0001 | `mg_core` linking Qt, the service or the studio, transitively |
| `cli-links-core-only` | link | ADR 0006 | `midigenesis` linking Qt, the service or the studio |
| `toolservice-links-no-studio` | link | ADR 0005 | `midigenesis_mcp` linking the studio, Qt Widgets or Qt Gui |
| `service-links-no-studio` | link | ADR 0004 | `mg_qtsupport` linking the studio or Qt Widgets |
| `storage-links-core-sql-only` | link | ADR 0008 | `mg_workspace_qt` linking Qt Network, Widgets, Gui, the service or the studio |
| `wscli-links-no-gui-network` | link | ADR 0008 | the workspace MCP host linking Qt Network, Widgets, Gui, the service or the studio |
| `wscli-links-no-gui` | link | ADR 0008 | `mg_ws_cli` and `midigenesis_ws` linking Qt Widgets, Gui or the studio |
| `studio-cli-links-core-mcp-only` | link | ADR 0006 | `mg_studio_cli` and its Qt-free studio host (src/cli/studio_core_host_main.cpp) linking Qt, the service, the studio, the storage adapter or the workspace command line |
| `visualhost-links-no-studio` | link | ADR 0004 | `midigenesis_visualhost` linking the studio, the tool service, the storage adapter or Qt Widgets |
| `provider-adapter-factory-only` | construct | ADR 0007 | constructing provider adapters outside the factory |
| `network-objects-transport-only` | construct | ADR 0007 | creating network objects outside the guarded transport |
| `consent-grant-user-sites-only` | construct | ADR 0007 | granting consent outside the user-facing consent sites |
| `workspace-writes-service-only` | construct | ADR 0008 | calling store write operations outside the service and storage implementations |
| `workspace-open-hosts-only` | construct | ADR 0008 | opening workspace databases or project locks outside the allowed hosts |

## ADR index

| ADR | Decision |
|---|---|
| ADR 0001 | [Qt-free, network-free core](../architecture/decisions.md#adr-0001-the-composition-core-is-qt-free-and-network-free) |
| ADR 0002 | [MGL in the core](../architecture/decisions.md#adr-0002-mgl-lives-in-the-core) |
| ADR 0003 | [Orchestration state in the core](../architecture/decisions.md#adr-0003-orchestration-state-and-role-contracts-live-in-the-core) |
| ADR 0004 | [Provider transport in the service layer](../architecture/decisions.md#adr-0004-provider-transport-lives-in-the-qt-service-layer) |
| ADR 0005 | [MCP tool service as a separate process](../architecture/decisions.md#adr-0005-the-mcp-tool-service-is-a-separate-process-without-gui) |
| ADR 0006 | [Command line and studio composition](../architecture/decisions.md#adr-0006-the-cli-depends-on-the-core-only-the-studio-composes-all-layers) |
| ADR 0007 | [Unified provider factory](../architecture/decisions.md#adr-0007-one-provider-factory-for-every-outbound-model-request) |
| ADR 0008 | [Workspace single authority and checked boundaries](../architecture/decisions.md#adr-0008-one-authority-for-song-versions-and-checked-workspace-boundaries) |
| ADR R3-0001 | [One authoritative song workspace database with Qt-free contracts](../../engineering/rounds/round3/adr/0001-workspace.md) |

## Limitations

- The rule checker matches includes, link edges and construct patterns in source text; it does not prove the absence
  of every possible indirect dependency.
- ADR R3-0001 is marked "Proposed"; its decision is implemented and enforced through ADR 0008's rules.
- The workspace command line and tool-server targets still depend on Qt Core and Qt Sql through the storage adapter
  until a Qt-free SQLite adapter is approved (ADR R3-0001, alternative A).

## Related documents

- [Architecture boundaries](../architecture/decisions.md#architecture-boundaries-mg-009) and [edit-path inventory](../../../../tools/repo_check/data/edit-paths.md).
- [AI composer guide](../../../guides/ai-composer.md) and [privacy and security guide](../../../guides/privacy-security.md).
- [Build guide](../../../guides/build.md) and [workspace command line](workspace-cli.md).

## Source facts

Checked by `mg_repo_check guide-facts --guide developer-architecture` (CTest
`docs.guide_developer_architecture`).

| Claim | File | Symbol | Test | Code |
|---|---|---|---|---|
| The workspace service is the single authority | `include/midigenesis/workspace/service.h` | `class WorkspaceService` | `core.workspace_service_standalone` | - |
| Commit refuses a stale revision token | `include/midigenesis/workspace/service.h` | `Result<CommitResult> commit(const ChangeRequest& request, const Actor& caller);` | `core.workspace_service_standalone` | `ws.service.stale` |
| Stage validates without storing | `include/midigenesis/workspace/service.h` | `Result<StagedChange> stage(` | `core.workspace_service_standalone` | - |
| Locks are checked with the coordinator's invariant | `include/midigenesis/orchestration/state.h` | `lockViolations` | `core.region_locks` | - |
| Store port: snapshot readers and one write transaction | `include/midigenesis/workspace/store.h` | `class StoreTransaction : public StoreReader` | `core.workspace_atomic_standalone` | - |
| Qt-free reference store | `include/midigenesis/workspace/store.h` | `class MemoryWorkspaceStore` | `core.workspace_service_standalone` | - |
| One writer thread; a full queue refuses | `include/midigenesis/workspace/writer_queue.h` | `class WriterQueue` | `core.workspace_writer_standalone` | `ws.queue.full` |
| Writer queue on SQLite | `include/midigenesis/workspace/writer_queue.h` | `class WriterQueue` | `tests/workspace_qt/test_provider_budget_sqlite.cpp::writerQueuePortOnSqlite` | - |
| Immutable published read models | `include/midigenesis/workspace/read_model.h` | `class ReadModelPublisher` | `core.workspace_read_model_standalone` | - |
| Stale renders are discarded | `include/midigenesis/workspace/read_model.h` | `struct RenderTicket` | `core.workspace_read_model_standalone` | - |
| Edit paths are inventoried and checked | `tools/repo_check/checks/edit_paths.cpp` | `edit-paths.md` | `governance.edit_paths` | - |
| Architecture rules are checked | `tools/repo_check/checks/architecture.cpp` | `dependency-rules.json` | `governance.architecture` | - |
| Python and PowerShell tooling stays in the allowed places | `tools/repo_check/checks/no_python_tooling.cpp` | `no-python-tooling` | `governance.r6_no_python_tooling` | - |
| The shared command contract | `include/midigenesis/workspace/commands.h` | `Json executeCommand(WorkspaceService& service, const Json& request, const Actor& caller);` | `core.workspace_service_standalone` | `ws.command.unknown` |
| The host binds the caller | `include/midigenesis/workspace/commands.h` | `Actor hostActor(Host h` | `core.mcp_song_workspace_standalone` | - |
| The workspace command line runs commands | `src/cli_ws/ws_cli.cpp` | `executeCommand` | `test_ws_cli` | - |
| The studio command dispatcher | `include/midigenesis/shell/commands.h` | `class CommandDispatcher` | `core.shell_presentation` | - |
| Revision graph verification | `include/midigenesis/workspace/revision_graph.h` | `verifyRevisionGraph` | `core.workspace_revision_graph_standalone` | - |
| Task DAG per song | `include/midigenesis/orchestration/task_dag.h` | `planSongDag` | `core.orchestration_tasks` | - |
| Sessions persist tasks and events | `include/midigenesis/orchestration/session_service.h` | `Orchestration sessions (MG-359)` | `test_session_sqlite` | - |
| Coordinator staging state | `include/midigenesis/orchestration/state.h` | `class CompositionState {` | `core.orchestration_standalone` | - |
| Backend-neutral draw list | `include/midigenesis/pianoroll/drawlist.h` | `class RenderBackend` | `core.pianoroll_layers` | - |
| Raster backend | `src/gui/pianoroll_raster.h` | `class QPainterRollBackend` | `tests/gui/test_layered_roll_accel.cpp::sameDrawingRoutineAndOutput` | - |
| Accelerated backend | `src/gui/pianoroll_accel.h` | `class RollGlSurface` | `tests/gui/test_layered_roll_accel.cpp::everyRefusalKeepsSoftware` | - |
| Backend selection keeps software when needed | `include/midigenesis/pianoroll/backend_select.h` | `decideBackend` | `core.pianoroll_backend` | - |
| Hits identical across paths and context loss | `include/midigenesis/pianoroll/backend_select.h` | `Hit testing never depends on the path` | `tests/gui/test_layered_roll_accel.cpp::hitsIdenticalAcrossPathsAndContextLoss` | - |
| Context loss keeps the edit | `include/midigenesis/pianoroll/backend_select.h` | `describeFallback` | `tests/gui/test_render_fallback.cpp::dragAcrossContextLossCommitsSameEdit` | - |
| Render cache returns the same draw list | `include/midigenesis/pianoroll/render_cache.h` | `buildDrawListCached` | `core.pianoroll_stress` | - |
| Bounded jobs; full queue refused | `include/midigenesis/core/jobs.h` | `class JobScheduler` | `core.jobs_standalone` | `jobs.queue.full` |
| Transport refuses on the UI thread | `include/midigenesis/core/jobs.h` | `bool onUiThread();` | `tests/gui/test_async_jobs.cpp::transportRefusesOnUiThread` | - |
| Tool registry refuses shell, file and network tools | `include/midigenesis/mcp/tool_registry.h` | `class ToolRegistry` | `tests/unit/test_mcp_registry.cpp::noShellFileOrNetworkTools` | - |
| Role tools: strict projection, propose stages only | `include/midigenesis/mcp/role_tools.h` | `buildRoleClientTools` | `tests/unit/test_mcp_role_tools.cpp::toolLoopStagesProposalOnly` | - |
| Song-workspace tools registered by a host | `include/midigenesis/mcp/song_workspace.h` | `registerSongWorkspaceTools` | `core.mcp_song_workspace_standalone` | - |
| Only the factory builds provider chains | `include/midigenesis/qt/provider_factory.h` | `class ProviderFactory` | `tests/qt/test_provider_factory.cpp::layerOrderClaudeFullChain` | `factory.consent_missing` |
| Extensions start only after explicit enable | `include/midigenesis/qt/extensions.h` | `class ExtensionHost` | `tests/qt/test_extensions.cpp::discoveryValidationAndExplicitEnable` | - |
| Sandboxed workers have no network or user files | `include/midigenesis/qt/sandbox.h` | `runSandboxed` | `tests/qt/test_sandbox.cpp::networkAndLoopbackDenied` | - |
