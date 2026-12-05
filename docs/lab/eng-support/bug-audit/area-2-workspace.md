# RP-178 area 2: song workspace
Tree: research/paper b12537c8 (main f75e3cb3) | Programs: Release build of 2026-12-04 11:19 (reports source a77af73-dirty; main was 3c6faaa9) | Date: 2026-12-04 | Auditor: area 2

All runs: Git Bash, `PATH=/c/Qt/6.11.1/msvc2022_64/bin:out/rp178/bin:$PATH`, scratch profile
(`APPDATA`, `LOCALAPPDATA`, `USERPROFILE`, `HOME`, `TEMP`, `TMP` under out/rp178/area2/profile/), `QT_QPA_PLATFORM=offscreen`,
`timeout 120`, working folder out/rp178/area2/. `ws` below means `timeout 120 midigenesis_ws.exe`. Request driver scripts
(drv*.py, drvlib.py) are in out/rp178/area2/; they read `snapshot.read`, change the score JSON and send
`change.commit` / `change.stage` / `revision.restore` / `branch.create` requests on stdin.

## Flows walked
| id | flow | walked (yes/code-only/not exercisable) | coverage (covered/partial/none) | tests / proposed test |
|---|---|---|---|---|
| W2-01 | create, info, history, validate, health on a new and an imported workspace | yes | covered | test_ws_cli (workspace_qt), docs.check mg-verify blocks |
| W2-02 | import .mid / .mgproj / .mgl, failed imports (bad MGL, truncated MIDI, missing file, non-empty target) leave nothing | yes | covered | workspace_import.cmake, test_ws_cli |
| W2-03 | .mgproj round trip (import then export): semantically identical (key order differs for a hand-made fixture) | yes | covered | test_ws_cli canonical byte-identity |
| W2-04 | export: refuse overwrite without --overwrite, refuse inside the workspace (case and `..` variants), missing folder, unknown format, --revision of another branch | yes | partial | test_ws_cli; proposed: format/extension mismatch (F2-08) |
| W2-05 | `command` edits: manual_edit, lock_change, noop, agent_patch refused for the person, actor field ignored | yes | covered | core.workspace_service_standalone, ws_cli_check.py |
| W2-06 | locks: edit / add / delete / mute / rename on a locked track and a locked note | yes | partial | region_locks_check, section_lock_notes_check; proposed: duplicate track names (F2-02) |
| W2-07 | stale revision refused (old token, token two versions back) | yes | covered | core.workspace_service_standalone |
| W2-08 | undo / redo / restore through `revision.restore` (durable stacks), redo past the top, bogus target | yes | partial | core.workspace_service_standalone; proposed: exit codes (F2-05) |
| W2-09 | branch create (duplicate, case duplicate, empty name), draft edit, merge preview + apply with token, re-merge | yes | covered | test_r6_ws_promote_merge, r6_mcp_promote_merge_check |
| W2-10 | compose (rounds 1) then reopen, history, re-compose | yes | partial | workspace_cli.cmake compose tests; proposed: killed compose (F2-07) |
| W2-11 | disk-space guard: `health`, `command`, `import`, `compose` with --min-free-mb 99999999 and 1073741824; negative and text values | yes | covered | test_workspace_disk_faults, test_ws_cli |
| W2-12 | corrupted copies: truncated to half, 4 KiB scrambled in the middle, emptied file; validate / info / health / export | yes | covered | test_ws_cli (damaged copy), test_fault_corruption |
| W2-13 | interrupted writes: compose killed (SIGKILL) at 0.5 / 1.2 / 2.0 / 2.8 s; reopen, validate, health, re-run | yes | partial | test_workspace_crash, test_workspace_powerloss; proposed: F2-07 |
| W2-14 | concurrent writers: two composes on one folder, `command` while compose runs, `info` while held | yes | covered | workspace.ws_cli_process, test_workspace_lock |
| W2-15 | paths with spaces and non-ASCII (create, import, history, export, validate, health) | yes | none | proposed: ws_cli test with `sp ace/Ünïcødé 曲` paths |
| W2-16 | unknown and misspelled options on every subcommand | yes | none | proposed: F2-03 acceptance test |
| W2-17 | studio autosave (debounce 0.5 s / max 2 s), 10-second draft checkpoint, Retry save | code-only + Qt tests | covered | test_studio_autosave, test_studio_checkpoint, test_studio_disk_fault (all exit 0 offscreen) |
| W2-18 | studio close with pending edits after a failed save (retry / close anyway / cancel) | code-only | partial | test_studio_shutdown covers cancel and close anyway only; proposed: F2-01 |
| W2-19 | studio crash recovery, restore, backup, portable archive export / import | code-only + Qt tests | covered | test_studio_recovery, test_studio_restore, test_workspace_backup, test_workspace_archive, test_workspace_archive_import, test_workspace_restore (all exit 0) |
| W2-20 | studio opens a CLI-made workspace (`--smoke-test --workspace`), CLI validates afterwards; studio on a missing folder | yes | partial | studio smoke CTest; L2-02 |
| W2-21 | backup / archive / restore from the command line | not exercisable (no command) | none | F2-04 |
| W2-22 | promote a compose candidate from the CLI | not walked (time) | covered | test_r6_ws_promote_merge |

## Findings

### F2-01 [blocker] Studio closes and drops unsaved edits after the third failed save retry
- Impact: anyone whose save fails (disk full, permission, I/O; MG-335 makes the failure sticky, so every later edit stays pending in memory) and who clicks "Save" in the close dialog to retry. After the third retry fails, the window closes anyway without asking again; every pending edit since the failure is lost. The dialog also mislabels the choices: it asks "Save changes before closing?" with Save / Discard / Cancel, where Save means retry and Discard means close and lose the pending edits; it does not mention Edit > Save Recovery Copy.
- Reproduction (trace): src/gui/mainwindow.cpp:1886 `for (int attempt = 0; !st.ok() && attempt < 3; ++attempt)`; each pass calls `closeDecider_()` (0 = retry) and `doc_->shutdown(...)` again; when the third retry still fails the loop ends with `st` failed and control falls through to `saveLayout(); e->accept();` (mainwindow.cpp:1895-1897). Pending edits live only in `ws_->autosave` (document.cpp:99 `dirty()` = `autosave->hasPending()`); attached mode writes no recovery journal (document.cpp:478-479 `if (ws_) return okStatus();`), so nothing persists them. The dialog text is mainwindow.cpp:615-618.
- Expected: a failed close never discards pending edits without an explicit "close and lose N edits" choice; the dialog says the save failed, why, and offers Retry / Save Recovery Copy... / Close without saving / Cancel.
- Actual: after three failed retries the close is accepted silently; the choices read as a normal "unsaved changes" prompt.
- Location: src/gui/mainwindow.cpp:1886
- Fix: replace the bounded loop with a loop that only ends on success, Cancel or an explicit close-anyway; after the last failure fall back to `e->ignore()` plus a status/alert message; give attached mode its own dialog ("Your last N edits could not be saved: <reason>. Retry / Save recovery copy... / Close and lose them / Cancel") wired to the existing Save Recovery Copy action.
- Acceptance test: test_studio_shutdown new case `closeRetriesNeverDropEdits`: inject a store failure (test_studio_disk_fault fixture), make an edit, `setCloseDecider([]{ return 0; })`, call `close()` four times; observable: window still visible, `doc->hasPendingEdits()` true, decider called each time. Fails now (window closes after 3 retries).
- Dedup: new

### F2-02 [major] Track locks are matched by track name: two tracks with the same name freeze the whole song
- Impact: songs imported from MIDI files with repeated track names (common: "Piano", "Strings", untitled tracks). Locking the second of two same-named tracks makes every later change refused as "alters locked material", even a tempo-only change or an edit of the other, unlocked track. Unlocking one of two locked same-named tracks is refused too. Same service path for the studio, CLI and MCP.
- Reproduction (run): built `dup.mid` with two tracks both named `Piano`; `ws import dup.mid --into d2` → `['Piano', 'Piano']`; lock_change setting `tracks[1].locked=true` → ok #3; manual_edit changing one note of the UNLOCKED `tracks[0]` → observed: `exit 7 {"code": "ws.service.locked", "message": "change alters locked material: track:Piano"}`. Same with canon (`d1`, track ECHO renamed LEAD, second LEAD locked): a tempo-only change → `exit 7 ... track:LEAD`.
- Expected: a lock protects that track (by its id); edits to other tracks and global edits that do not alter it are accepted.
- Actual: `findTrack(name)` returns the first track with that name in the new score, which differs from the locked one, so a violation is always reported.
- Location: src/orchestration/state.cpp:337
- Fix: key track locks by track id (`track:<id>`, name kept only for messages) in `lockViolations` and in `lockKeys` (src/workspace/service.cpp:91) and the lock summary; until then, make import and rename give unique names (append " 2") so names stay a valid key.
- Acceptance test: core test `lock_duplicate_track_names`: score with two tracks named "Piano", second locked; editing a note of the first and changing the tempo both commit; editing the second is refused with `ws.service.locked`; unlocking only the second via lock_change commits. Fails now on the first two.
- Dedup: new

### F2-03 [major] Misspelled or unknown options are ignored: commands act on the wrong branch or with the default margin
- Impact: CLI and script users. A typo picks a default silently: `export --brach idea` exports main, `history --brach idea` lists main, `health --min-free 99999999` checks with the 64 MiB default and says "can save yes". A user who exports or checks "the draft" gets main and acts on it. `create DIR --title --json` makes a song titled "--json".
- Reproduction (run): `ws export w2 --out e6.mid --brach idea` → observed: `exported version #8 rev_01a241f9-43a2-... as mid` (main's head; idea's head is #5) exit 0; `ws health w2 --min-free 99999999` → `can save yes` exit 0; `ws create w5 --title --json; ws info w5` → `title     --json`.
- Expected: exit 2 `ws.cli.usage: unknown option --brach (did you mean --branch?)`, nothing written; an option value that starts with `--` refused.
- Actual: `parseArgs` accepts any `--name` and each command reads only the keys it knows; only `compose` checks for unknown options.
- Location: src/cli_ws/ws_cli.cpp:66
- Fix: give each subcommand its allowed option set (from the usage table) and refuse anything else with exit 2 naming the option and the closest known one; refuse a value starting with `--` for options that take a value.
- Acceptance test: ws_cli test `unknownOptionsRefused`: for every subcommand, `--brach x` exits 2 with "unknown option --brach" on stderr, and the workspace and target files are byte-identical before/after. Fails now (exit 0 for export/history/health/info/validate).
- Dedup: new

### F2-04 [major] No command-line way to back up, archive or restore a song, although the CLI's own advice says to restore a backup
- Impact: people and scripts (Claude Code over CLI/MCP, experiment runners) that never open the studio have no backup at all: scheduled backups run only while the studio has the song open, and backup, portable archive and restore exist only as studio File menu items. When the database is damaged, `validate`/`health` tell them to "restore a backup or archive into a new workspace", which they cannot make or restore from the CLI. A half-truncated copy (W2-12) cannot be exported either, so the song is lost.
- Reproduction (run): `truncate -s 245760 c1/workspace.sqlite` (copy of w2) → `ws validate c1` → observed: `...database disk image is malformed... Keep it as it is and restore a backup or archive into a new workspace` exit 5; `ws export c1 --out c1.mgproj` → exit 5; `midigenesis_ws --help` lists no backup/archive/restore command; `grep -n backup src/cli_ws/ws_cli.cpp` only finds the advice strings (lines 286, 335).
- Expected: `midigenesis_ws backup DIR [--name TEXT]`, `midigenesis_ws archive export DIR --out FILE.mgarchive` / `archive import FILE --into NEWDIR`, and `midigenesis_ws restore BACKUP_DIR --into NEWDIR`, each with the same verification the studio uses; and MCP read-only `song.backup` for the writer host.
- Actual: none exist; the advice names a recovery path the CLI user does not have.
- Location: src/cli_ws/ws_cli.cpp:286
- Fix: add the three commands over the existing Qt-free/workspace_qt implementations (src/workspace/backup.cpp, archive.cpp, archive_import.cpp, restore.cpp), read-only for backup/archive (VACUUM INTO, no project lock, like `export`), new-folder-only for restore/import; list them in docs/guides/workspace-cli.md and in the advice text.
- Acceptance test: ws_cli test `backupRestoreRoundTrip`: `backup w` then corrupt w, `restore <backup> --into w2` exits 0, `validate w2` prints "no problems found" and `history w2` equals the pre-corruption history; `archive export`/`archive import` gives the same. Fails now (unknown subcommand, exit 2).
- Dedup: new (MG-676 changes archive contents, not the CLI)

### F2-05 [minor] Exit codes disagree with the documented table: refusals and parse errors exit 3 (I/O)
- Impact: scripts that branch on the exit code treat "nothing to redo", a mistyped revision id or a damaged MIDI file as disk/I/O trouble; an oversized request file and the same request on stdin get different codes.
- Reproduction (run): redo past the top → `exit 3 {"code": "ws.service.undo", "message": "nothing to redo on this branch"}`; `revision.restore` with `"target":"rev_bogus"` → `exit 3 {"code": "ws.id.length", "message": "a UUID has 36 characters"}`; `ws import bad.mid --into g3` (1-byte file) → `ws.import.read: midi.truncated ...` exit 3; 1.1 MB request: `--request big.json` → `ws.cli.io ... file exceeds size limit` exit 3, same file on stdin → exit 4 (docs/guides/workspace-cli.md: "4 malformed or oversized request (over 1 MiB)").
- Expected: nothing-to-undo/redo and restore refusals → 7; malformed ids → 2 with "not a revision id"; malformed source file → 4 or 5; oversized request → 4 on both paths.
- Actual: `exitCodeFor` falls back to 3 for every code not listed (ws.service.undo, ws.service.restore, ws.id.*, ws.import.read).
- Location: src/cli_ws/ws_cli.cpp:1649
- Fix: map `ws.service.undo`/`ws.service.restore` to 7, `ws.id.*` to 2 (and reword to "'rev_bogus' is not a revision id"), import parse errors to 4, the request-size error to 4; add a test that every error code the service and CLI can emit is mapped explicitly (no default branch).
- Acceptance test: ws_cli test `exitCodesFollowTable`: the four cases above exit 7, 2, 4, 4. Fails now (all 3).
- Dedup: covered:MG-662 (unified exit table for the `studio` family; these `midigenesis_ws command`/`import` codes need the same mapping)

### F2-06 [minor] Lock refusals for deleting or renaming locked material give a misleading reason
- Impact: a person deleting a locked note or track, or renaming a locked track, is told "lock changes need kind lock_change" instead of which locked item the change touches. Following that advice (send kind lock_change) deletes the locked material in one step without a separate unlock.
- Reproduction (run): on w2 with track LEAD and note 27 locked: delete note 27 → `exit 7 {"code": "ws.service.locked", "message": "lock changes need kind lock_change"}`; delete track LEAD → same; rename LEAD → same; the same deletion staged with `"kind":"lock_change"` → `exit 0 ok` (change.stage). Editing a locked note gives the good message `change alters locked material: note:27`.
- Expected: "change removes locked note 27 (track ECHO) / renames locked track LEAD; unlock it first", like the edit case.
- Actual: the generic kind message, because removal changes the lock key set (src/workspace/service.cpp:514-519).
- Location: src/workspace/service.cpp:518
- Fix: when the key set changes and the kind is not lock_change, list the vanished keys with `describeLockViolations` wording ("removes locked ..."); consider requiring that a lock_change only changes lock flags, with content edits in a separate version.
- Acceptance test: core test: deleting a locked note with manual_edit is refused with a message containing "note:27" and "unlock"; fails now.
- Dedup: new

### F2-07 [minor] A killed compose leaves unlabeled half-finished draft branches and `info` does not say the session was interrupted
- Impact: a user whose compose was interrupted (closed terminal, crash, timeout) sees 7 new draft branches (`song/plan-9`, `parallel/batch-10..15`) with no proposal and no mark that they are incomplete; re-running adds 7 more (`song/plan-9-2`, `parallel/batch-17..22`). `info` says `in use no` and nothing about the unclean end (the lock file still says `"state":"held"`; the library does report "interrupted"). There is no CLI command to archive or remove branches.
- Reproduction (run): `timeout -s KILL 2.8 midigenesis_ws.exe compose k2.8 --rounds 1 --seed 3` → exit 137; `ws info k2.8` → `branches  9 ... parallel/batch-15 [draft] ... in use    no`; `ws validate` clean; second compose → `branches  16`. `ws library list` on a copy → `interrupted: the previous session ended without closing the workspace`.
- Expected: `info` prints "the last session (midigenesis_ws compose, started ...) ended without closing; drafts ... are incomplete"; compose branches carry a run id and the report names the branches of an incomplete run; a `branch.archive` command.
- Actual: as above; no data is lost (main and earlier versions intact).
- Location: src/cli_ws/ws_cli.cpp:211 (info output)
- Fix: read the lock file state in `info` (held + dead holder = interrupted) as the library does; record a compose session row so incomplete runs are listed; add `branch.archive` to mg.workspace.command/1 (the `archived` column exists).
- Acceptance test: ws_cli test: kill a compose child after the first stage commit; `info --json` has `interrupted: true` and lists the incomplete compose branches. Fails now.
- Dedup: new

### F2-08 [minor] Export writes MIDI bytes into a file named .mgproj (format and extension disagree)
- Impact: a user who passes `--format mid` with a `.mgproj` name (or the reverse) gets a file that later fails to open as a project, with no warning.
- Reproduction (run): `ws export w2 --out e1.mgproj --format mid` → observed: `exported version #8 ... as mid (1430 bytes)` exit 0; the file is 1430 bytes of SMF.
- Expected: exit 2 "the file name ends in .mgproj but --format is mid; rename the file or drop --format", nothing written.
- Actual: written silently.
- Location: src/cli_ws/ws_cli.cpp:365
- Fix: when both `--format` and a known extension are given and they differ, refuse with exit 2.
- Acceptance test: ws_cli test `formatExtensionMismatch`: the command exits 2 and the target does not exist. Fails now.
- Dedup: new

### F2-09 [minor] The `command` request format is not documented for users; errors do not list valid values
- Impact: docs/guides/workspace-cli.md says `command` runs "one mg.workspace.command/1 request" but lists no command names, parameters, change kinds (`manual_edit`, `lock_change`, `undo`, ...), branch kinds or checkpoint reasons; the developer guide names only the commands. A user trying a checkpoint gets `unknown checkpoint reason` without the allowed values (`timer`, `stage`, `close`, `manual`).
- Reproduction (run): `{"command":"checkpoint.create","params":{"branch":"main","reason":"periodic"}}` → `exit 4 {"code": "ws.command.param", "message": "unknown checkpoint reason"}`; `grep -n "change.commit\|lock_change" docs/guides/workspace-cli.md` → no match.
- Expected: a request reference (each command, params, kinds, an edit and a lock example) in workspace-cli.md, and enum errors that list the valid names.
- Actual: as above.
- Location: src/workspace/commands.cpp:182
- Fix: add the reference section (generated from `commandNames()` and the kind tables) and append "(use one of: ...)" to every unknown-kind/reason error in commands.cpp.
- Acceptance test: docs check that every name in `commandNames()` and every change kind appears in workspace-cli.md; core test that the unknown reason message contains "manual". Fail now.
- Dedup: new (MG-684 catalogs the `studio` family, not mg.workspace.command/1 params)

### F2-10 [polish] Small CLI wording and shape inconsistencies
- Impact: confusion for CLI users and parsers.
- Reproduction (run): `ws compose k1 ...` → `approve it in the studio to make it main` although `midigenesis_ws promote/merge` do this from the CLI; `ws command w2 --request req_edit.json --min-free-mb 99999999` → JSON error without the `"schema"` field that every other command error carries; `ws create w4` (no --title) → the whole usage text without saying `--title` is missing.
- Expected: hint names `midigenesis_ws promote ... --apply` as well; one error envelope shape; "create needs --title TEXT".
- Actual: as above.
- Location: src/cli_ws/ws_cli.cpp:87
- Fix: add `schema` to `refuse()` JSON when the command is `command`; name the missing option before printing usage; extend the compose hint.
- Acceptance test: ws_cli test: low-space `command` response has `schema == mg.workspace.command/1`; `create w` stderr contains "--title". Fail now.
- Dedup: new

## Leads

### L2-01 Tempo and key changes are allowed while tracks are locked
- Suspicion: a locked track is protected in ticks only; a global tempo change (652174 → 400000 µs per quarter accepted with LEAD locked, w2 #4) changes how the locked part sounds. Users may expect a lock to keep it sounding the same.
- Why not verified: product decision (DAWs usually allow it); no spec line found either way.
- What would verify it: the MG-443/MG-655 lock spec or owner decision on whether global time/key edits need a warning when locks exist.

### L2-02 Studio `--workspace` on a missing or mistyped folder silently creates a new empty song
- Suspicion: `midigenesis_studio.exe --smoke-test --workspace <missing>` exit 0 created `typo_dir/` with `workspace.sqlite`, `workspace.lock` and `backups/` (observed). A typo opens an empty "Untitled" song instead of saying the folder does not exist; the CLI refuses the same case (`not a directory`).
- Why not verified: the status bar message cannot be read in the offscreen smoke run; not checked whether File > Open / the start screen take the same path (mainwindow.cpp:103-129, `attachWorkspace(dir, "Untitled")`).
- What would verify it: a Qt test opening a missing folder through the start screen's Open and asserting no folder is created without a confirmation.

### L2-03 A pending edit refused at close is dropped with no message
- Suspicion: src/workspace/shutdown.cpp:25-27 treats a refused flush (locked/stale) as non-blocking; when the close is otherwise clean, MainWindow::closeEvent accepts without showing `summary` (mainwindow.cpp:1883-1897), so the last edit vanishes silently.
- Why not verified: needs a studio test with a lock change racing a pending edit; a single writer makes stale unlikely.
- What would verify it: test_studio_shutdown case: pending edit then lock the edited track via the service, close; observable: an alert or status naming the dropped edit.

### L2-04 Library entry for two copies of one song mixes their facts
- Suspicion: `library list` on a clean copy and a killed copy with the same identity shows one `[ambiguous]` entry with `versions 16, branches 9` (the killed copy's counts) and `interrupted`, without saying which copy each fact belongs to. The restore procedure (workspace-format.md step 7) creates exactly this situation.
- Why not verified: copies made with `cp`, not through the studio restore.
- What would verify it: restore a backup as a new workspace, edit one copy, `library list`; check whether counts/marks are per location.

## Environment notes
- Qt test programs print nothing on success; each named test was run alone and exited 0: mg_studio_tests test_studio_autosave, test_studio_shutdown, test_studio_checkpoint, test_studio_recovery, test_studio_disk_fault, test_document_workspace, test_studio_restore; mg_qt_tests test_workspace_lock, test_workspace_crash, test_workspace_disk_faults, test_workspace_atomic, test_workspace_powerloss, test_workspace_archive, test_workspace_archive_import, test_workspace_restore.
- Studio only run as `-platform offscreen --smoke-test --workspace <copy>` (exit 0; the CLI then validated the copy clean, history unchanged). No window shown, no network, no key used.
- `workspace.lock` stays in the folder after each CLI run (`"state":"released"`, or `"held"` with a dead pid after a kill); writers take it back correctly. This matches the format guide, so it is not reported.
- Interrupted-write simulation is SIGKILL of the CLI process; power loss was not simulated beyond the existing test_workspace_powerloss.
- A cleanup `rm` with a glob (out/rp178/area2/libroot/*) was blocked by the safety check and nothing ran; the library test used a fresh folder out/rp178/area2/libroot2/ instead. All scratch workspaces stay under out/rp178/area2/.
- Not run: `promote` from the CLI, `album` commands (other area), MCP `song.*` tools.
