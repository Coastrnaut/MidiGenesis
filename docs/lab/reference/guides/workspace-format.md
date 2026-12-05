# Song workspace format

MG-572. How MidiGenesis stores a song: the folder, the database tables and the migration that created each one, how a
change becomes a version, what happens after a crash, backups, the portable archive, schema upgrades, and the procedure
for getting a song back from a backup. The commands are in the [workspace command line guide](../../../guides/workspace-cli.md); this
guide explains the format they work on.

Every `mg-verify` example below is run by CTest `docs.check` against the built `midigenesis_ws` in an empty scratch
folder, so the output shown is the output you get (generated ids and times are shown as `...`). Behaviour that needs the
studio cites the automated test that exercises it; CTest `docs.round3_guide_mg572` checks that every cited test is
registered, that the schema table below equals the migration files and that every menu name exists.

## The workspace folder

A song workspace is a folder (the studio and the command line both accept any folder name; examples use
`song.mgworkspace`). It must be on a local drive: the database's write-ahead journal needs local shared memory, and
network shares and cloud-sync folders can lose writes or break the lock (ADR
[R3-0001](../../engineering/rounds/round3/adr/0001-workspace.md#durability-and-backup)). Use the portable archive to move a song.

| Entry | What it is | Written by |
|---|---|---|
| `workspace.sqlite` | The song: every version, branch, session, task, candidate, proposal and decision | the workspace service only |
| `workspace.sqlite-wal`, `workspace.sqlite-shm` | The database engine's write-ahead journal and its index; part of the database while it is open | the database engine |
| `workspace.lock` | Which program holds the song for writing (`mg.workspace.lock/1`: application, version, start time, session) | the writer that holds the lock |
| `backups/` | Default folder for verified backups (one subfolder per backup) | File menu backup commands |
| `migration-backups/` | Safety copies made before a schema upgrade (one subfolder per upgrade) | opening an older workspace |

Never copy `workspace.sqlite` alone while the song is open: recent versions can still be in the `-wal` file. Make a
backup or a portable archive instead; both take a consistent copy through the database engine.

### What is never stored

The workspace holds no credentials, API keys, account e-mail addresses or personal folder paths. A provider is named
only by an opaque profile id. Raw provider transcripts are optional, encrypted with the Windows account's protection,
kept out of the main tables and left out of backups and archives by default (MG-355). Prompts you typed are your own
musical data (prompt history, migration 0008); erasing one keeps a dated empty marker and never removes music.

## Schema by migration

The database is SQLite with STRICT tables, `journal_mode=WAL`, `synchronous=FULL` and foreign keys on; every
connection sets and reads these back before use. Identifiers are typed ids (`wsp_`, `brn_`, `rev_`, `ses_`, `tsk_`,
`att_`, `cnd_`, `prp_`, `dec_`, `evt_`, `chk_` followed by a UUID version 7, 40 characters); content is stored once in
`blobs` under its SHA-256 hash. History is never deleted by cascade (`ON DELETE RESTRICT` everywhere). The migration
files in `src/workspace/schema/` are applied in order inside one transaction and each one's SHA-256 is pinned in the
program; a file is never edited, a change is always a new file. The current schema version is **10**.

| Migration | File | Tables created (or `table.column` added) | Purpose |
|---|---|---|---|
| 0001 | `0001_initial.sql` | `schema_migrations`, `workspace`, `blobs`, `branches`, `revisions`, `revision_parents`, `sessions`, `tasks`, `task_dependencies`, `attempts`, `candidates`, `proposals`, `decisions`, `events`, `checkpoints`, `audit`, `view_preferences` | Identity, content store, version graph, AI work records, checkpoints, audit |
| 0002 | `0002_provider_budget.sql` | `provider_budgets`, `provider_attempts` | Durable spending limits and reservations per session and role |
| 0003 | `0003_provider_audit.sql` | `provider_audit` | One audit row per provider request (no request bodies or keys) |
| 0004 | `0004_provider_transcripts.sql` | `transcript_settings`, `provider_transcripts` | Optional encrypted transcripts with expiry |
| 0005 | `0005_request_journal.sql` | `request_journal` | Intent journal: a digest of each request before it is sent |
| 0006 | `0006_request_journal_provider_link.sql` | `request_journal.provider_attempt_id` | Links a journal entry to its budget reservation so a request is charged once |
| 0007 | `0007_history_indexes.sql` | none (indexes only) | Faster history, proposal and decision listings |
| 0008 | `0008_prompt_history.sql` | `prompt_history` | Your musical instructions, recorded when work starts |
| 0009 | `0009_revision_engine_version.sql` | `revisions.engine_version` | The engine version (`midigenesis <version>`) that produced each version; versions saved before it read as unknown |
| 0010 | `0010_revision_build_provenance.sql` | `revisions.build_compiler`, `revisions.build_fp_mode`, `revisions.build_type` | The build that produced each version: compiler and its full version, floating-point mode and build type; versions saved before it read as `unknown` |

What the main tables hold:

| Table | Holds |
|---|---|
| `workspace` | One row: the workspace identity (`wsp_...`), title, schema version, creation time and program version |
| `blobs` | Content-addressed objects: score, MGL plan, constraints, locks, version envelope, patch, candidate, brief, diagnostic, response, draft |
| `branches` | `main`, drafts and alternatives, each with its head version and the version it was made from |
| `revisions` | Versions: a sequence number, branch, the hashes of score, plan (attached, detached or none), constraints and locks, author, reason and scope, and (from schema 9) the engine version and (from schema 10) the compiler, floating-point mode and build type that produced it |
| `revision_parents` | Parents of each version (more than one for a merge) |
| `sessions`, `tasks`, `task_dependencies`, `attempts` | Composer sessions (guided, collaborative, autonomous), their task graph and each provider attempt with reserved budget and usage |
| `candidates`, `proposals`, `decisions` | Validated musical results, the proposals shown to you and your approve, reject, restore, merge or promote decisions |
| `events`, `audit`, `checkpoints` | Event log, audit log, draft checkpoints |

The full column list is the migration files themselves; CTest `core.workspace_schema_standalone` and
`governance.workspace_schema_oracle` check the schema with the program's validator and with an independent SQLite
oracle.

## How a change becomes a version

- One path for every change: note edits, lock changes, MGL compiles, undo and redo, assistant proposals you approve,
  merges and restores all go through the workspace service. Each request names the version it was prepared against; a
  request against an older version is refused as stale, never merged silently (`core.workspace_service_standalone`).
- One transaction per version: the new version, its content, the decision that produced it and its events are
  committed together or not at all (`core.workspace_atomic_standalone`, `test_workspace_atomic`). Locked notes, tracks
  and chords are checked before every change.
- History is append-only: undo, redo and Edit menu restores add versions; nothing is rewritten.
- One writer per song: the program that holds `workspace.lock` writes; every other program opens the song read-only
  and is told who holds it (`test_workspace_lock`). Reading never takes the lock.
- Manual edits are saved on their own: half a second after the last edit, and at most two seconds after the first one
  of a burst (MG-342). Drafts that are not versions yet (for example the MGL editor text) are checkpointed every
  10 seconds while they change (MG-343). Results that cost money are stored the moment they arrive (MG-339).
- A save that fails (disk full, permission, input/output or corruption error) is sticky: the song is not marked
  saved, paid work pauses, and **Edit > Retry save** tries again (`test_workspace_disk_faults`).

## After a crash

When a song was not closed normally, the studio checks it before anything is written. It reports the stored head,
the latest checkpoint and its drafts, tasks that were running and proposals waiting for you, and offers Recover, Open
read-only or Export. Recover marks requests that may have been sent as uncertain and tasks that were running as
interrupted; it never resends a request, resumes a task or deletes anything (`core.workspace_recovery_standalone`,
`test_studio_recovery`; killed child processes in `test_workspace_crash`). Process
termination at every commit step is tested (`test_workspace_powerloss` simulates the abrupt stop); a real power cut is
not claimed.

## Backups

**File > Back Up Now**, **File > Create Named Backup...** and scheduled backups each write one folder under
`backups/`, named `<UTC time>-<8 hex>`, holding exactly `backup.sqlite` and `manifest.json` (`mg.backup/1`). The copy
is taken by the database engine (`VACUUM INTO`), never by copying the live file; transcripts are scrubbed from the copy
by default. Before the folder appears it is checked: integrity, foreign keys, every stored object re-hashed, the
summary (workspace id, branches and heads, every version id, object digest, counts, full history description)
recomputed from the copy and compared with the manifest (`test_workspace_backup`).

Scheduled backups run when the song is open and the interval has passed (default every 24 hours, keep 7, at most
1 GiB). Rotation removes only scheduled backups, oldest first, never the newest one and never a backup that holds the
only copy of a version; manual and named backups are never removed. **File > Backup Status...** shows the last
success, a failure that stays visible until the next success, and when the next backup is due
(`core.workspace_backup_schedule_standalone`, `test_studio_backup`).

## Portable archive

**File > Export Portable Archive...** writes one `.mgarchive` file: a ZIP file with stored (uncompressed) entries in
this order: `mgarchive.json` (`mg.archive/1` manifest with the SHA-256 and size of every other entry),
`backup/manifest.json`, `backup/backup.sqlite` (a verified backup of the whole history) and optional `assets/<name>`
files with the licence statement you give for each (`test_workspace_archive`). Transcripts are excluded by default.
Limits: below 4 GiB, no compression, no encryption.

**File > Import Portable Archive as New Workspace...** always creates a new workspace; it never merges into an
existing song. Before anything is extracted it refuses entries whose names could leave the target folder or name a
device, links, duplicate names, compressed entries, size or ratio claims that do not add up, a damaged or altered
manifest and archives from a newer schema (`core.workspace_archive_import_standalone`); then the backup inside is
verified like any backup (`test_workspace_archive_import`). A refused import leaves no folder behind.

## Schema upgrades

Opening a workspace made by an earlier MidiGenesis version upgrades it in one transaction. Before the first upgrade
statement the program writes a safety copy to `migration-backups/pre-v<from>-to-v<to>-<UTC time>-<8 hex>/`
(`backup.sqlite` plus `manifest.json`, `mg.migration-backup/1`) and verifies it. A failure or a killed process at any
statement leaves the workspace at its old version with every row (`core.workspace_migration_safety_standalone`,
`test_workspace_migration`). Safety copies are never removed by the program. An older workspace is never upgraded
through a read-only opening: that opening is refused until the song is opened once for writing. A workspace from a newer MidiGenesis is refused
and left unchanged; this version cannot know what a newer layout means. Restoring a safety copy is not offered in the
studio (it is a plain database at the old version) and is not covered by an automated test.

## Restore procedure

Use this when `health` or `validate` reports damage, or when you want an earlier state of the whole song back as a
separate copy. To go back to an earlier version inside a healthy song, use **Edit > Restore version...** instead; it
adds a new version and removes nothing.

1. Check the song: run `midigenesis_ws health DIR`. Exit 5 means the stored data is damaged; exit 7 means saving is
   refused for space or read-only reasons (free space or close the other program, then run it again; no restore
   needed).
2. Keep the damaged folder exactly as it is. Close the song in the studio. Nothing in MidiGenesis repairs a workspace
   in place, and the restore below never opens the original for writing.
3. If you need the last state that still reads, copy it out first: `midigenesis_ws export DIR --out rescue.mgproj`
   (add `--revision` or `--branch` to pick an intact version). The export is a copy, never a second master.
4. Pick the source: a backup folder listed by **File > Backup Status...**, or a `.mgarchive` file.
5. Restore into a new folder: **File > Restore Backup as New Workspace...** or **File > Import Portable Archive as New Workspace...**.
   The backup is verified first (manifest, file hash and size, integrity, foreign keys, every object
   re-hashed, every version decoded); an altered, truncated or newer-schema backup is refused and nothing is created
   (`test_workspace_restore`, `test_studio_restore`, `test_workspace_archive_import`).
6. Check the new folder: `midigenesis_ws validate NEWDIR` must print `no problems found`, and
   `midigenesis_ws history NEWDIR` lists the versions you expect.
7. Open the new folder with **File > Open...** and continue there. The restored song keeps the workspace identity of
   the backup, so the song library may list two copies; `midigenesis_ws library resolve` lets you choose and
   `library forget` removes an entry without touching any folder.

## Examples

Create a song, read it and check it. `info` names the schema version the workspace uses (10, the current one) and
whether another program is editing it:

```mg-verify
$ midigenesis_ws create song.mgworkspace --title "Format demo"
created workspace wsp_...
$ midigenesis_ws info song.mgworkspace
workspace wsp_...
title     Format demo
schema    10 (written by ...)
branches  1
main [main] head rev_...
latest    #1 rev_... by system at ... on main
in use    no
$ midigenesis_ws history song.mgworkspace
#1 rev_... system - workspace created
$ midigenesis_ws validate song.mgworkspace
checked 1 branches and 1 versions
no problems found
$ midigenesis_ws health song.mgworkspace
integrity  ok
last save  #1 rev_... by system at ... on main
read-only  none
can save   yes
nothing was changed by this check
```

Import a MIDI file as a new song, list its history and export a copy. The import is version 2 on top of the version
that created the workspace; a second export to the same file is refused (exit 7) and changes nothing:

```mg-verify
$ midigenesis_ws import samples/morning_canon.mid --into canon.mgworkspace --title "Canon"
imported midi morning_canon.mid as version #2 of workspace wsp_...
the source files were not changed
$ midigenesis_ws history canon.mgworkspace --limit 5
#2 rev_... user - import midi morning_canon.mid
#1 rev_... system - workspace created
$ midigenesis_ws export canon.mgworkspace --out canon.mid --format mid
exported version #2 rev_... as mid (...)
$ midigenesis_ws export canon.mgworkspace --out canon.mid --format mid
error: ws.cli.exists: the target file already exists and was not changed; pass --overwrite to replace it
[exit 7]
```

Write refusal while another program holds the lock (exit 7, holder named, nothing written) is tested with a real second
process by CTest `workspace.ws_cli_process`; damaged-copy validation (exit 5) by `test_ws_cli`.

## Related

- [Workspace command line](../../../guides/workspace-cli.md): every `midigenesis_ws` command and exit code.
- [Troubleshooting](../../../guides/troubleshooting.md).
- [ADR R3-0001](../../engineering/rounds/round3/adr/0001-workspace.md): why one SQLite workspace, durability and identity rules.
- AI composer sessions, privacy and the developer architecture have their own guides (MG-575..MG-577).
