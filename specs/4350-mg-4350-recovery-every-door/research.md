# Research: MG-4350

## R1. Which doors exist today, and what each does (by reading combo/slot7-r2 b96424f2be)

| Door | Code | Asked today | After-open steps today |
|---|---|---|---|
| start with the song (`--workspace`) | main.cpp:51, mainwindow.cpp:148-173 | yes | yes (constructor calls openSongWorkspace) |
| start screen's recent song | start_screen.cpp:298 -> MainWindow::openSongWorkspace | no (decider only with `--workspace`) | yes |
| second song in the same window | openSongWorkspace | refused `doc.ws.attached` before any scan (red run, 2026-12-23) | - |
| quick start | quick_start_wizard.cpp:306 -> doc->attachWorkspace | no (new folder: nothing to ask) | no |
| new AI song | ai_new_song_window.cpp:115 -> doc->attachWorkspace | no (new folder) | no |
| File > Open | mainwindow.cpp:772-776, `.mgproj` and song texts only | not a door | - |
| drop a folder, double click, second window | none (no drop handling, main.cpp reads only `--workspace`, one window) | not a door | - |

- Decision: the start screen gets the question (a second song in a window that shows one is refused today; MG-4349); the New Song ways get the after-open steps; the
  four non-doors are named out of scope.
- Rationale: these are the only ways a song folder enters the window today.

## R2. One place for the question

- Decision: the document's existing `RecoveryDecider`, installed once per window whenever the question is on.
- Rationale: attachImpl already asks at the right moment (after the scan, before the recovery marks and the session
  start marker are written) and already turns every non-Recover answer into a read-only open that writes nothing.
- Alternatives: asking in `openSongWorkspace` before the attach (would need a second scan and a second open); asking in
  each door (several places, the problem this feature removes).

## R3. One place for the after-open steps

- Decision: a document signal at the end of a successful `attachWorkspace`, connected to `afterSongAttached()`.
- Rationale: the New Song ways reach the document, not the window; a signal reaches the window without them knowing it.
  Emitted after MG-4349's journal clear and after the busy guard ends (agreed with a45ab8de59e4ba1fb).
- Alternatives: changing both New Song ways to call `openSongWorkspace` (they have no window pointer; more lines in files
  other agents own).

## R6. Export that writes nothing (after the reading of 2026-12-23, fault 9)

- Finding: `attachImpl` ended the open with `ws.recovery.exists` or `ws.recovery.export`, so the person had no song.
- Decision: keep the refusal to overwrite, open read-only as after a written export, keep the reason in the document and
  let the window say it. MG-346's contract named the two codes as refusals of the attach: amendment 001 there.
- Alternatives: asking for another file at once (a loop of dialogs before anything is shown); writing over the file (MG-346
  forbids it).

## R4. The draft-branch close

- Finding: `switchBranch` (document.cpp:1047-1077) recreates the checkpoint scheduler on the new branch, so the close
  (MG-345) is recorded there; the next open attaches main (`DocumentBridge::attach` default "main"), and
  `scanRecovery(main)` finds no close after the stage checkpoint of the earlier session (startup_recovery.cpp:120-145).
- Decision (amended on the lead's review): open on the branch the studio window last showed, remembered as a view
  preference of the song (`studio.window` / `shownBranch`), else main.
- Rationale: that is where the person was; the close record and the plan text are both there; no change to the scan.
- Rejected after review: the branch with the song's newest checkpoint. Checkpoints have other writers: the workspace
  command `checkpoint.create` (src/workspace/commands.cpp:173-178, CLI and MCP), plan_bridge.cpp:213 and
  composer/quickstart.cpp:312; a song could open on an AI's draft nobody looked at. View preferences are written only by
  the studio (studio_shell.cpp:2451, consent_store.cpp:364 with its own scope; no command or MCP tool writes them).
- Alternatives: recording the close on main too (two close records, and the plan text still on the draft); changing the
  scan to look across branches (core change, and the scan's reasons would mix branches).

- After the reading of 2026-12-23 (fault 7): a branch opened by `switchBranch` had no start mark, and `scanRecovery` needs a
  checkpoint to call a session dirty (startup_recovery.cpp:119-137), so a stop there was silent. Decision: the start mark
  at every branch change, before the branch is remembered. If the mark can't be written, the branch isn't remembered: the
  song then opens on the branch shown before, which has one.
- The first open after the update: the window's close holds its draft bundle (checkpoint_scheduler.cpp:55, always), the close
  of Run controls holds none (session_controls.cpp:294), and `checkpoint.create` holds only what the caller gives. So "the
  newest record is a close with a draft bundle" tells the window's close from the others. Used only while no branch is
  remembered.

## R5. MG-4355

- Finding: `MainWindow::checkRecovery` (mainwindow.cpp:1451) offers the legacy autosave journal at start; Keep moves it to
  `recovery-2.mgj`, which nothing offers again. That is the legacy document's journal, a different question.
- Decision: not taken in; reported to the lead.
