# Song workspace command line (`midigenesis_ws`)

MG-332. A separate program from the legacy `midigenesis` command line, which stays unchanged and Qt-free (it keeps
reading and writing `.mgproj`, MIDI and JSON files). `midigenesis_ws` opens song workspace directories through the
same workspace service, project lock and command format as the studio. It makes no network connections.

How a workspace is stored (folder, schema by migration, versions, recovery, backups, portable archive, upgrades)
and the restore procedure are in the [workspace format guide](workspace-format.md).

## Commands

| Command | What it does | Changes the workspace? |
|---|---|---|
| `midigenesis_ws create DIR --title TEXT` | New workspace in a missing or empty directory | creates it |
| `midigenesis_ws info DIR` | Identity, title, schema, branches and heads, newest version, whether another session is editing | no |
| `midigenesis_ws history DIR [--branch B] [--limit N]` | Versions of a branch, newest first (N 1..1000, default 20) | no |
| `midigenesis_ws validate DIR` | Database integrity, foreign keys, stored-object hashes, every version decodes | no |
| `midigenesis_ws export DIR --out FILE [--branch B \| --revision R] [--format mid\|mgproj\|json] [--overwrite]` | Writes a copy of one version; a .mid copy prints its export report (rewrites, approximated keys) on stderr and in `--json` as `export_report` (MG-830) | no |
| `midigenesis_ws export DIR --out FILE.mgarchive [--format archive] [--overwrite]` | Writes the whole song, every version, into one checked archive file; stored AI transcripts and AI drafts that were refused or not accepted are left out | no |
| `midigenesis_ws backup DIR [--label TEXT] [--into FOLDER]` | Makes a checked copy of the whole song in `DIR/backups`, or in FOLDER; stored AI transcripts are left out | no |
| `midigenesis_ws restore BACKUP_FOLDER\|FILE.mgarchive --into NEWDIR` | Makes a new song folder from a backup or an archive | creates a new one |
| `midigenesis_ws command DIR --request FILE\|-` | Runs one `mg.workspace.command/1` request as you (the person) | only for write commands |
| `midigenesis_ws compose DIR [--brief TEXT\|BRIEF.json] [--preset ID] [--seed N] [--tempo BPM] [--key NOTE:scale] [--form F] [--title TEXT] [--rounds 0..3]` | Composes a full song offline with critique/revision rounds as draft proposals ([below](#composing-a-song-with-revision-rounds)) | draft branches only; main unchanged |
| `midigenesis_ws merge DIR --from SOURCE --into BRANCH [--base TOKEN --apply]` | Merges a branch, revision or named version into the branch you name, like the studio's Merge from branch ([below](#merging-and-promoting-from-the-command-line)) | only with `--apply` |
| `midigenesis_ws promote DIR --candidate REV --hash HASH --into BRANCH [--base TOKEN --apply]` | Promotes an assistant's candidate into the branch you name, like the studio's Promote candidate | only with `--apply` |
| `midigenesis_ws reimport DIR FILE.mid [--branch NAME\|ID]` | Brings a MIDI file that was changed in another program back as the next version of this song, with the author `import` and the file's name and SHA-256; the version before it stays ([details](../../../cli/README.md#from-the-daw-back-into-the-song)) | yes, one new version |

Add `--json` to `create`, `info`, `history`, `validate`, `export`, `compose`, `merge`, `promote` and `reimport` for one
machine-readable document.

## Safety rules

- Reading never takes the project lock: `info`, `history`, `validate`, `export` and read requests open the database
  read-only, so they work while the studio has the song open. SQLite may create the `-wal`/`-shm` companion files
  next to the database when they are missing (SQLite WAL documentation, section 5); the database file and the lock
  file are not changed.
- Writing needs the project lock. When the studio or another session holds it, write commands stop with exit code 7,
  name the holder (application, version, start time) and write nothing. Close the song there and run again.
- Requests act as the person whatever fields they contain (an `actor` field is ignored). A request prepared against an
  older version is refused as stale; locked notes and tracks stay protected.
- A command line never clears a lock by itself: a `command` request whose change (or restore) removes a track, chord,
  note, section or region lock is refused with `ws.service.lock_override_required` (exit 7) and nothing is stored,
  unless you add `--allow-lock-override`. The version written with the override records who drove the command
  line in its history: `user:lock-override` (a person at a terminal), `script:lock-override` (no terminal) or
  `agent-session:lock-override` (an agent's shell: `MIDIGENESIS_AGENT_SESSION`, `CLAUDECODE` or `CODEX_SANDBOX` set). A change of kind `lock_change` may change locks only; one that also edits the
  material it unlocks is refused with `ws.service.lock_change_content` (exit 7): unlock first, then edit.
- Exports are copies, never a second master: they are written to a temporary file and renamed into place, are never
  written inside the workspace directory and never replace an existing file unless you pass `--overwrite`.
- `validate` never repairs. When it finds problems, keep the workspace as it is and export an intact version
  (`export DIR --revision ID --out FILE`), or recover into a new folder: `restore BACKUP_FOLDER --into NEWDIR` (backups
  are in the workspace's `backups` folder) or `restore FILE.mgarchive --into NEWDIR`; in the studio File > Restore Backup
  as New Workspace or File > Import Portable Archive as New Workspace.
- `backup` and `export` to an archive need the song for themselves: while the studio has it open they are refused (exit 7).
  `restore` checks the source completely, never opens the original song and never writes into a folder that exists or
  lies inside the folder of a song. The new
  folder keeps the song's identity, so the library lists the two as copies of one song.

## Importing legacy songs (MG-333)

```text
midigenesis_ws import [SOURCE] --into DIR [--journal FILE] [--format mgproj|midi|mgl|songtext] [--title TEXT] [--seed N] [--json]
```

- SOURCE is a v1 `.mgproj` project, a `.mid`/`.midi` file, an MGL plan (`.mgl` text or `.json`) or a song text (`.txt`,
  the line format of the 26-track songs, MG-3545). The format comes from the extension unless `--format` is given.
- `--journal` adds the old studio's recovery journal (`recovery.mgj`): its last complete snapshot becomes the draft
  branch `recovered-journal` next to the imported project (compare and decide; nothing is merged). A journal alone
  becomes the main version.
- DIR must be new or empty. Every source is read and checked first; if anything fails, whatever the import created is
  removed. Source files are never changed.
- The imported version holds exactly the score the legacy reader produces (same content hash), keeps locks, and
  records the format, the file name (not the folder) and the SHA-256 of the source. A canonical v1 project exported
  back with `export` is byte-identical to the original.

What is not imported (listed in the report under "not imported"):

| Format | Not imported |
|---|---|
| `.mgproj` v1 | any field the score model does not read, by JSON Pointer path (for example `/tracks/0/colour`) |
| MIDI | SysEx messages, unsupported meta events, note-offs without a note-on, markers and keys that cannot be used (MG-830: markers become sections and key signatures of any track become the key or key changes; the rest is listed as `import.marker_unused`, `import.key_conflict`, `import.key_unsupported`, `import.key_text_ignored`); dangling note-ons are closed at the track end; importer warnings are listed |
| MGL | nothing (the plan is kept attached); compile warnings are listed |
| Song text | every line that cannot be read, with its number and the reason; at most 200 are listed, then their count. Remarks, for example about a pattern that is never used, are listed as warnings |
| Journal | earlier snapshots and a torn tail |
| All | v1 undo history (never saved), journal timestamps, folder paths |

## Song library (MG-334)

```text
midigenesis_ws library rebuild --index FILE --root DIR [--root DIR]... [--depth N] [--json]
midigenesis_ws library list    --index FILE [--recent N] [--json]
midigenesis_ws library resolve ID --index FILE --root DIR [--root DIR]... [--json]
midigenesis_ws library opened  DIR --index FILE [--json]
midigenesis_ws library forget  ID --index FILE [--json]
```

- The library is only an index: one entry per workspace identity with title, location, version and branch counts,
  last change, last opening and an "interrupted" mark. It can be deleted and rebuilt at any time; songs live in their
  workspaces and are never changed by the library (scans open workspaces read-only and never take the project lock).
- `rebuild` scans the folders (depth 1..8, default 4; links and junctions are not followed). It keeps last-opened
  times from a readable previous library file, replaces an unreadable one, lists damaged workspaces as unreadable, and
  keeps songs it no longer finds as "missing" until you `forget` them.
- `resolve` finds a song by identity: at its remembered location if that still holds it (other copies are listed,
  never chosen); otherwise at its single new location (the library is updated); with several copies and no
  remembered location it reports "ambiguous" and lets you choose; a different song now living at the remembered
  location is never returned.
- "Interrupted" means the last session ended without closing the workspace, or the composer session has tasks not
  finished or proposals waiting for a decision. Nothing is resumed or sent automatically.
- `library rebuild` never loses a damaged library file: it copies it to `FILE.damaged-DATE-TIME` beside it, prints that
  name, and only then writes the new file. When the copy fails, nothing is changed (exit 3). "Last opened" times and
  songs outside the given folders may be in the kept copy only.
- The library file holds identities, titles, counts, times and the locations under the folders you chose to index;
  no song content and no credentials.

## Workspace health (MG-335)

```text
midigenesis_ws health DIR [--min-free-mb N] [--json]
```

- Reports whether the stored data is intact (integrity, foreign keys, stored-object hashes), the last saved version
  (number, time, author, branch), the free space available to you versus the safety margin (default 64 MiB), whether
  the workspace is read-only and why (open in another session, opened read-only, file not writable), and whether new
  changes can be saved. Every problem comes with what is safe and what to do. The check never writes and never takes
  the project lock.
- Exit 0 when saving is allowed, 5 when the data is damaged or could not be checked, 7 when saving is refused for
  space or read-only reasons.
- Every write of `midigenesis_ws` (`command` write requests, `import`) is guarded: the integrity check runs when the
  workspace is opened for writing, the free space is checked before each write, and a save that failed with disk
  full, an I/O, permission or corruption error stops further saves until the workspace is checked again. A refused
  or failed save never changes the versions already saved. `--min-free-mb N` sets the margin for these commands.
  Each `midigenesis_ws` run checks the workspace again when it opens it, so after fixing the cause you simply run the
  command again.
- Disk-full behaviour is tested by simulation (a margin above the drive's free space, and an injected store failure),
  not by filling a real drive.

## Albums (MG-629)

A workspace can hold one album: a bible (album motifs as MGL THEME bodies, a harmonic signature, an instrument
palette, a tempo band and a key set) and an ordered track list. Each produced track is a branch of the workspace named
`album-<track id>`. The album format is `mg.album/1`; [tests/fixtures/album/album.json](../../../../tests/fixtures/album/album.json)
is a 4-track example.

| Command | What it does | Changes the workspace? |
|---|---|---|
| `midigenesis_ws album show DIR` | The album, its revision token and its tracks | no |
| `midigenesis_ws album set DIR --file ALBUM.json [--base TOKEN] [--reason TEXT]` | Saves the whole album as a new revision (`--base` is required once an album exists) | yes |
| `midigenesis_ws album add-track DIR --mgl FILE --id ID --base TOKEN [--title T] [--slot S] [--seed N]` | Compiles the plan into the new branch `album-ID` and adds or completes the track; key, tempo and energy come from the plan | yes |
| `midigenesis_ws album sequence DIR [--apply --base TOKEN]` | Orders the tracks by the arc template; a preview unless `--apply` | only with `--apply` |
| `midigenesis_ws album check DIR` | Arc report: readings per track and every template rule with the numbers that decided it | no |
| `midigenesis_ws album metrics DIR` | Album motif recurrence across tracks and the energy, tempo and density curves (guards and descriptors, not quality scores) | no |
| `midigenesis_ws album history DIR` | Every album revision, oldest first | no |
| `midigenesis_ws album export DIR --out FOLDER [--overwrite]` | Writes `NN-title.mid` and `NN-title.mgl` per track plus `manifest.json` | no |

- **Arc template `classic-v1`**: the opener has the most energy (within the margin), energy alternates between
  neighbours, the tempo peaks inside the album (not first or last), the closer is calmer than the opener and not
  weaker than the weakest inner track by more than the margin, and neighbours do not share key, tempo and form. Tempo
  outside the band and keys outside the key set are reported as album findings. Key flow (distance on the circle of
  fifths) only breaks ties.
- **Energy** of a produced track is the mean of its bar-weighted plan ENERGY (sections without ENERGY count 0.5),
  notes per second divided by 32 (at most 1) and mean velocity divided by 127. A planned track without music uses its
  planned energy. The margin (default 0.05) lets a fast middle track be slightly denser than the opener.
- These readings are guards, not judgements of quality; only listening can judge the album.
- Every change names the revision it was prepared against and is refused as stale (exit 7) when the album changed in
  between. Album changes are the person's: assistants may read the album but cannot change it. A track's song
  version and the album revision that names it are saved together.
- Export writes only to the folder you name, never inside the workspace, never over an existing folder without
  `--overwrite`, and through a temporary folder so the target never holds a partial album.

## Composing a song with revision rounds

`midigenesis_ws compose DIR` runs the full-song workflow and its critique/revision loop offline, with the built-in
engines only: no provider is contacted and nothing is spent. It composes in durable stages (plan skeleton, foundation:
piano and lead tracks, rhythm section: bass and drums, orchestration: every other track), each stage in 8-bar windows on its own
draft branch, then runs `--rounds` critique/revision rounds (0..3, default 1). Each round measures the draft with the
critic's findings (metric values far from the song's own typical value, with their bars) and tries seeded
regenerations of those regions; a round is kept only when the finding load (the sum of the findings' deviations) falls
without adding findings, and every kept round is stored as a candidate on its own draft branch. The revision is
deterministic seeded regeneration (generate and test), not a hand-written note repair.

Without song options it composes the reference study (five minutes, seven tracks, D minor, 128 BPM). `--preset`,
`--seed`, `--tempo`, `--key`, `--form` (a template id or `label:bars,...`) and `--title` choose another song. `--brief`
describes one in words (or names an `mg.composer.brief/1` file): genre, tempo, key, metre and length are read from it, and
the options above win over it. What to expect:

- A brief without a metre takes the metre of its genre, so a jig runs in 6/8.
- With `--preset` the preset replaces the genre only: tempo, key, metre, length and the instruments named in the text still
  count. What the text does not say is left to the preset, its form included.
- `--tempo` together with a stated length changes the number of bars, so that the song keeps the length.
- The composer works from 40 to 200 BPM. A brief that asks for more or less gets a song at the limit and a line that says
  so ("the brief asks for 220 BPM, the composer's limit is 200; ..."); `--tempo` outside these limits is refused.

Without `--title` the song is named after the brief, else after its preset. `compose`
needs an existing workspace: create it first (on a folder without a workspace it stops with `ws.service.no_workspace` and
leaves `workspace.sqlite` and `workspace.lock` behind; delete that folder and run `create`).

```
midigenesis_ws create out/song1 --title "Song 1"
midigenesis_ws compose out/song1 --preset pop --form intro:4,verse:8,chorus:8,outro:4 --seed 7 --rounds 2
```

The output (or `report` with `--json`, schema `mg.fullsong.report/1`) lists the stages with their draft branches, the
critique stop reason, the size of the song and `provider_calls` 0; `proposal.branch` names the newest kept revision
(the composed draft when no round was kept). The main branch is never written: listen with
`midigenesis_ws export DIR --branch BRANCH --out song.mid` and approve the proposal in the studio to make it main.
Like other write commands, `compose` needs the project lock (exit 7 when the studio holds it). Unknown options,
`--rounds` outside 0..3, an unknown preset or a malformed key exit 2 with nothing written.

## Merging and promoting from the command line

`merge` and `promote` run the studio's merge and candidate promotion as your explicit action, so scripts and experiment
runners can merge draft work without the studio. The target branch is always named with `--into`; nothing is ever
merged or promoted on its own.

```
midigenesis_ws merge out/song1 --from idea --into main --json                            # preview: writes nothing
midigenesis_ws merge out/song1 --from idea --into main --base TOKEN --apply --json       # one merge version on main
midigenesis_ws promote out/song1 --candidate REV --hash HASH --into main --base TOKEN --apply
```

Without `--apply` the command opens the workspace read-only and reports (schema `mg.ws.merge/1`) the target branch and
its token, the incoming version, the common ancestor, the changes it would take and the conflicts (kind, identity and
reason: `both_changed`, `delete_modify`, `add_add`, `locked`, `plan_not_merged`, `missing_track`); it exits 0 even when it
lists conflicts. `--apply` needs `--base TOKEN`, the target token from the preview: the merge is stored as you against
that version, so if the target changed since you reviewed it the command is refused (`ws.service.stale`, exit 7). Any
conflict refuses the apply (`ws.merge.conflicts`, exit 7); a change to a locked region refuses the merge
(`ws.merge.locked`, exit 7); resolve conflicts in the studio. `promote` checks that `--candidate` is an assistant's version
whose content hash is `--hash` (`ws.promote.hash` / `ws.promote.candidate`, exit 7). Already merged sources exit 7
(`ws.merge.nothing`), unknown sources exit 2 (`ws.merge.unknown`). Like other write commands `--apply` takes the
project lock (exit 7 while the studio holds it). Refusals write nothing. The stored version (kind merge, the incoming
or candidate version as second parent, a merge or promote decision) is the one the studio would store.

## Exit codes

0 ok, 2 usage or unknown branch/version, 3 I/O (missing directory, not a workspace, cannot open or write),
4 malformed or oversized request (over 1 MiB), 5 validation problems, 6 export failure, 7 refused (in use, stale,
locked, read-only, busy, no change, existing target, target inside the workspace, create on a non-empty directory).

Every command accepts only the options in its usage line. An unknown or misspelled option (`--brach`) and an option
that needs a value but has none (`--title` at the end, or followed by another option) stop with exit 2 before anything
is opened or written; the message names the option and, for a near match, the one you probably meant
(`unknown option --brach for export (did you mean --branch?)`). The legacy `midigenesis` command line follows the same rule,
and so do the `studio` commands: an option they do not know is an error and is never ignored.

The `studio` command family (`midigenesis_ws studio ...`, MG-662) uses the same numbers and adds 1 (internal error),
8 (consent required), 9 (budget) and 10 (provider failure); one table for all command lines is in
[the studio command line guide](../cli/studio-cli.md).

## Assistant access (`midigenesis_ws_mcp`)

`midigenesis_ws_mcp --workspace DIR [--grant-propose]` is a local stdio MCP server bound to one workspace. It offers
the song tools from MG-331 (`song.info`, `song.read`, `song.history`, and `song.propose` only with
`--grant-propose`) and `song.export`. With `--grant-propose` it also offers `song.compose_draft`, the assistant's form
of `compose`: the same offline workflow and revision rounds, stored as draft candidates by the assistant, returning
the proposal branch and hash (`provider_calls` is always 0). Without the grant it opens the workspace read-only and takes no lock; with it, it takes the lock
(exit 7 when held). There is no tool that approves or changes locks: you approve proposals in the studio. Only when
you start the host with `--grant-merge BRANCH` does it also open as the writer and offer `song.merge` and
`song.promote`, the MCP form of `merge` and `promote` (preview by default, `apply` with `base_revision`), which merge
only into the branch you named (`mcp.song.merge_target` otherwise) and store the version as yours. The legacy `midigenesis_mcp` server is unchanged.
