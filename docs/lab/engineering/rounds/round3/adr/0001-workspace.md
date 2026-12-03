# ADR R3-0001: One authoritative song workspace database with Qt-free contracts

**Status**: Proposed
**Date**: 2026-11-30
**Feature**: MG-317 (spec: specs/317-mg-317-workspace-adr/). Builds on ADR 0001 (Qt-free, network-free core),
ADR 0003 (orchestration state in core) and ADR 0006 (CLI and studio composition) in docs/architecture/adr/.

## Context

Round 3 (autocreator.md section 5) requires one source of truth for a song: the score, the MGL plan or an explicit
detached-plan state, intent constraints, locks, stable IDs, the full revision graph, sessions, tasks, attempts,
candidates, proposals, decisions, events and checkpoints must survive restart independently of provider transcripts.
Today several components each hold their own mutable `Composition` (see the ownership table): the studio document with
its undo stack and recovery journal (MG-122), the composer session panel and its coordinator state (MG-221/MG-218),
the composer workbench (MG-293), the MGL editor (MG-162), the CLI (files) and the MCP workspace sessions (MG-185,
read-only in memory). The v1 `.mgproj` file plus `MGJ1` journal detects torn records by SHA-256 but has no
multi-record transaction, no referential integrity and flush-only durability.

Constraints: native Windows x64/MSVC/Qt 6; `mg_core` never links Qt or network (MG-009 CMake guard); offline by
default; no automatic downloads; MIT licence preserved; existing `.mgproj` import/export kept.

## Sequencing divergence

The ledger names MG-316 as the conservative predecessor of MG-317. The lead moved the P0 workspace contracts
MG-317..MG-321 ahead of the human-factors and DAW research phase MG-302..MG-316, following autocreator.md section 7
(P0 = research and architecture contracts; prioritize shared storage, revision and provider contracts before broad
UI). None of MG-317..MG-321 consumes an output of MG-302..MG-316; those features inform UI and interaction design.
If their findings later contradict this ADR, it is revised by a new ADR, not silently edited.

## Local availability

Observed on the owner's development host on 2026-11-30 without downloading anything.

| Candidate | Where | Version | Pinned | How observed |
|---|---|---|---|---|
| SQLite bundled in Qt's QSQLITE driver | Qt 6.11.1 msvc2022_64 distribution (plugins/sqldrivers) | 3.53.0 (source id dated 2026-04-09) | yes, by the project's Qt version | SQLite source-id string found in the plugin binary |
| Windows SDK system SQLite (winsqlite3) | Windows SDK 10.0.26100 header and import library; system DLL | 3.53.4 (DLL file version) | no, follows Windows servicing | SDK file search; DLL version resource |
| Python `sqlite3` module | Python runtime used by the test scripts | 3.49.1 | no (developer tool) | `sqlite3.sqlite_version` |
| Vendored SQLite amalgamation (`sqlite3.c`/`sqlite3.h`) | repository, Qt and Visual Studio trees | absent; not downloaded | would be pinned by commit | filename search found no `sqlite3.h` outside the SDK's `winsqlite3.h` |

The Qt plugin does not export the SQLite C functions and Qt ships no `sqlite3.h`, so the C-only facilities (online
backup API, `sqlite3_limit`) are not reachable through Qt Sql. Python's `sqlite3` is used only as an independent
test oracle that executes the schema DDL (MG-319); it is never a runtime dependency.

## Alternatives

Cells cite sources from docs/lab/engineering/research/source-register.md (S360..S377) or the local availability table above.

| Option | Durability (local disk) | Multi-table transactions | Referential integrity | Consistent live backup | Payload bounds | Licence | Version pinning | Qt dependence | Offline availability now | CLI/MCP impact |
|---|---|---|---|---|---|---|---|---|---|---|
| A. Pinned SQLite C API (vendored amalgamation) in a Qt-free service library | WAL + synchronous=FULL is ACID-durable (S360, S361); no hardware guarantee (S368) | yes, BEGIN IMMEDIATE single writer (S376) | foreign keys per connection (S362) | online backup API or VACUUM INTO (S363, S368) | sqlite3_limit plus CHECK constraints (S369) | public domain (S364) | exact, by vendored commit | none | absent; needs an approved download | Qt-free CLI and MCP could open workspaces directly |
| B. Qt Sql with the SQLite driver bundled in the pinned Qt distribution, in a separate Qt service library | same engine: WAL + synchronous=FULL (S360, S361, S365) | yes, BEGIN IMMEDIATE through QSqlQuery (S376) | foreign keys per connection, verified (S362) | VACUUM INTO + verification; no backup API (S368, S363) | CHECK constraints + application limits; no sqlite3_limit (S369) | SQLite public domain (S364) inside Qt (LGPL obligations already inventoried) | pinned with the Qt version (3.53.0 observed) | Qt Core + Qt Sql in the adapter only | present (Qt 6.11.1) | CLI/MCP need separate workspace-enabled targets |
| C. Windows SDK system SQLite (winsqlite3) through the C API | as A (S360, S361) | as A (S376) | as A (S362) | backup API available (S363) | sqlite3_limit available (S369) | system component of Windows | not pinned: version follows Windows updates (3.53.4 observed) | none | present on this host | as A, but behaviour may differ per host |
| D. Files plus append-only journal (current .mgproj v1 + MGJ1) | flush only, no fsync of file or directory; torn tails detected by SHA-256 | no; each file written separately | none (application checks only) | copy of closed files only | application limits | MIT (own code) | n/a | none | present | unchanged |

Rejected: D cannot commit a candidate, its task outcome, usage and event atomically (autocreator.md section 5 commit
protocol) and offers no referential integrity; it stays as the import/export format. C is unpinned, so two hosts
could run different engines with different defaults and bugs; it remains a fallback if Qt ever stops bundling
SQLite. A is the best long-term fit but requires downloading and vendoring third-party code, which the owner must
approve first (no automatic downloads); it is recorded as the migration path.

## Decision

**Decision**: The authoritative store of a song is one SQLite database `workspace.sqlite` inside the workspace directory, accessed only through the Qt Sql adapter library `mg_workspace_qt` (QSQLITE driver with the SQLite bundled in the project's pinned Qt distribution); all workspace contracts are Qt-free in `mg_core`.

Module placement:

- `mg_core` gains a `workspace` module (`include/midigenesis/workspace/`, `src/workspace/`), Qt-free, network-free
  and filesystem-free except where existing core file APIs are reused for import/export:
  identifiers and UTC timestamps (MG-318), the versioned schema DDL text and its structural validator (MG-319), the
  canonical revision envelope and its hash (MG-320), the content-addressed blob port with an in-memory reference
  implementation (MG-321) and the workspace service API with its storage port (MG-322).
- `mg_workspace_qt` (MG-323) implements the storage port with Qt Core + Qt Sql only (no Qt Network, no Widgets). It is
  a separate library from `mg_qtsupport` so that no provider transport is linked into storage.
- The existing Qt-free `midigenesis` CLI and `midigenesis_mcp` targets stay unchanged and keep their MG-009 link
  guards (legacy `.mgproj` and MGL paths). Workspace access for command line and MCP arrives as separate
  workspace-enabled targets linking `mg_workspace_qt` (autocreator.md section 5: "add a separate workspace-enabled
  target rather than quietly break the architecture").
- If the owner later approves vendoring a pinned SQLite amalgamation (alternative A), a Qt-free adapter implementing
  the same storage port replaces `mg_workspace_qt` without changing any `mg_core` contract, and the workspace-enabled
  CLI/MCP targets can drop Qt.

Engine requirements checked by the adapter at open, refusing with a typed error otherwise: effective
`sqlite_version()` at least 3.37.0 (STRICT tables, S377); `journal_mode=WAL`, `synchronous=FULL` and
`foreign_keys=ON` set outside any transaction and read back (S361, S362); `application_id` and the schema version
match (MG-319).

## Ownership of musical state

Rule: there are no competing mutable score copies. Every component below is either a reader of immutable published
snapshots or a requester that submits changes through the single compare-and-commit path of the workspace service.

| Component (today) | Holds today | After migration |
|---|---|---|
| StudioDocument (src/gui/document.*) | mutable `Composition`, `UndoHistory`, 60 s recovery journal | reader of the published head snapshot; each edit gesture is one commit request; undo/redo become revision moves in the service; the journal is replaced by workspace checkpoints. MG-327: implemented as `ws::DocumentBridge` (attached mode behind the `--workspace` migration flag; legacy mode unchanged) |
| Composer session panel (src/gui/composer_session.*) | own `CompositionState` + coordinator copy; approval copies the score into the document | coordinator reads snapshots; candidates and decisions are persisted by the service; approval is a commit request validated against the current revision. MG-327: approvals carry the session base token. MG-330: `ComposerSessionService` (owned by the window) holds the session; panels are views; staged candidates and the `mg.composer.session/1` record are saved in the workspace and restored offline on reopen |
| Coordinator state (orch::CompositionState, src/orchestration/state.cpp) | in-memory snapshots, pending changes, history | kept as the Qt-free staging/validation engine (stage, preview, lock invariant); its approved result is committed by the service, not published by itself |
| Composer workbench (src/gui/composer_workbench.*, orch::wb) | plan stored in `metadata["mgl.plan"]`, applies proposals to the document | proposals become persisted candidates; approve = commit request; the plan moves into the revision envelope (attached or detached). MG-328: plan load is an explicit `mgl_compile` version; `mgl.plan` is a mirror present only while attached, so proposals refuse on a detached plan. MG-329: each preview is saved as an `agent:workbench` candidate on its own draft branch; approval commits exactly that candidate (head hash = preview hash) |
| MGL editor (src/gui/mgl_editor.*) | unsaved source text; compile replaces the document | source draft stays an unsaved draft (not the accepted plan); compile result is a commit request; manual edits not representable by the plan mark it detached. MG-328: `ws::compilePlan` (kind mgl_compile against the previewed token), detach removes the `mgl.plan` mirror, drafts in the checkpoint bundle `mg.studio.drafts/1` |
| CLI (src/cli) | reads/writes `.mgproj`, MIDI, JSON files | unchanged legacy path; a separate workspace-enabled CLI target issues service commands |
| MCP workspace sessions (src/mcp/workspace.cpp) | read-only in-memory projects and temporary candidates | unchanged legacy path; workspace-enabled MCP target reads snapshots and submits candidates; approval remains user-only. MG-331: `registerSongWorkspaceTools` (song.info/read/history with score.read, song.propose with candidate.write) bound by a host to a workspace service; candidates on draft branches as `agent:assistant`; no approve, restore, merge or lock tools |
| Library index (mg_qtsupport library DB, MG-105) | SQLite index of files | rebuildable index only, never authoritative |

Exports (`.mgproj` v1, MIDI, MusicXML, JSON, WAV) are derivatives produced from a committed revision; importing one
creates a new revision in a workspace and never overwrites the original file.

## Commit path

- One compare-and-commit path for manual note edits, lock changes, MGL compile, undo/redo, agent patches, merges and
  approvals. A request names the exact revision token it was prepared against; the token covers the score, the
  canonical MGL AST or detached-plan state, constraints, locks and stable IDs, plus a monotonically increasing
  sequence that prevents ABA reuse (MG-320). A stale token is refused, never merged silently.
- Locks and scope are checked before every mutation, reusing `orch::lockViolations`, `mgl::applyTransaction` and the
  existing footprint logic; no new music compiler is written.
- When a manual edit cannot be represented faithfully by the current MGL plan, the plan is marked detached (or the
  exact patch is stored); the score is never silently recompiled and edits are never discarded.
- The unsaved MGL source draft is separate from the accepted plan.
- Single serialized writer per workspace on a thread-owned connection (Qt Sql connections may only be used by their
  creating thread, S366); every commit is `BEGIN IMMEDIATE` (S376); busy is a typed, retryable error. Readers use
  their own connections and immutable published read models; WAL lets them proceed while the writer commits (S360).
- A project lock file admits one writer instance; a second instance opens read-only.
- Network and generation work happen outside database transactions; results are committed atomically before they are
  shown as available (autocreator.md section 5 commit protocol).

## Durability and backup

- `journal_mode=WAL`, `synchronous=FULL` (durable commits in WAL mode, S361), `foreign_keys=ON` on every connection
  and verified by reading the pragmas back (S362). WAL checkpoints run off the UI thread (S360).
- The workspace must live on a local filesystem: WAL needs same-host shared memory (S360) and network filesystems can
  lose writes or break locks (S368, S374). The app warns on network shares and cloud-sync folders; the portable
  archive is the transfer format.
- Backups use `VACUUM INTO` a new file followed by `PRAGMA integrity_check`, `PRAGMA foreign_key_check` and blob hash
  verification of the copy; the live database file is never copied (S368). The online backup API (S363) becomes
  available only with alternative A or C.
- Disk full, permission errors, busy timeouts and corruption are typed errors; save failures are sticky and pause
  billable provider work.
- No hardware-level zero-loss promise: drives may acknowledge unsynced writes (S368). Process-kill and simulated I/O
  fault results are reported separately from power-cut behaviour, which is not claimed.
- This ADR measures nothing; MG-323 onward record actual durability and fault-injection evidence.

## Identity, hashing and authorization

- Workspace, branch, revision, session, task, attempt, candidate, proposal, decision, event and checkpoint IDs are
  RFC 9562 UUIDs (version 7, lowercase text), minted once and never derived from names or paths, so they survive
  rename, export/import and concurrent sessions (S367, MG-318). Timestamps are UTC milliseconds.
- Content hashes are SHA-256 (S371) over canonical bytes with a type header in the style of Git objects (S372); equal
  objects share one blob; a blob whose bytes do not hash to its name is reported corrupt.
- Hashes and IDs are integrity names and never authorization (S367 section 8, S373): presenting a hash or an ID never
  grants read or write access, never skips validation and never approves a change. Dedupe hits are byte-compared.
- The workspace stores opaque provider profile IDs only, never credentials, API keys, account e-mail or personal
  paths; raw transcripts are optional, encrypted, kept outside the database and excluded from the portable archive
  by default.

## Consequences

- Positive: one authority and one commit path remove the stale-overwrite class between document, session and
  workbench; atomic multi-table commits make candidates, tasks, usage and decisions survive restart together; the
  core and its tests stay Qt-free (MG-318..MG-322 build in the core-only preset).
- Negative: the adapter depends on Qt Core + Qt Sql, so workspace-enabled CLI/MCP targets need Qt until a pinned
  C build is approved; the C backup API and run-time limits are unavailable (VACUUM INTO and CHECK constraints are
  used instead); the effective SQLite version changes when the project upgrades Qt and must be re-verified.
- Follow-ups: MG-318 identities, MG-319 schema, MG-320 revision envelope, MG-321 blob layer, MG-322 service API,
  MG-323 adapter with pragma verification and fault tests; compatibility ADR for `.mgworkspace`/`.mgarchive`.
- Owner decision (not blocking this ADR): approve or decline vendoring a pinned SQLite amalgamation (alternative A).

## Sources

S360 WAL; S361 pragmas; S362 foreign keys; S363 online backup; S364 SQLite copyright; S365 Qt SQL drivers;
S366 Qt threads and SQL; S367 RFC 9562; S368 how to corrupt; S369 limits; S370 RFC 8785; S371 FIPS 180-4;
S372 Git objects; S373 Git hash transition; S374 SQLite over a network; S375 SQLite as application file format;
S376 BEGIN TRANSACTION; S377 STRICT tables. Full entries: docs/lab/engineering/research/source-register.md; research note:
docs/lab/engineering/rounds/round3/research/workspace-storage.md.
