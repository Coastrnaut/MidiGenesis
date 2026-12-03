# MG-342 Manual edit autosave: research notes

Round 3 research note (one file per feature). New sources S640 and S641 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-11-30, read-only page fetches). Reused: S463 (response-time
limits). Claims are paraphrased. Nothing was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S640 | QTimer Class (Qt 6) | Detailed Description; Accuracy and Timer Resolution; start() | start() on a running timer restarts it; coarse timers may wake up to 5% early; busy systems fire late. | The core decides due-ness from a monotonic clock; the studio timer only wakes it and re-arms. | Sleeping thread; trusting the wake-up. | `core.workspace_autosave_standalone`, `test_studio_autosave` |
| S641 | What is AutoSave? (Microsoft 365) | What is AutoSave?; version history notes | Saves every few seconds while editing; history versions are coarser; the page shows no saved/saving indicator. | Finished edits are stored within seconds without Save; bursts coalesce; an explicit badge states the save status. | Manual save only; a version per keystroke. | `core.workspace_autosave_standalone` checkBurstAndMaxDelay |
| S463 (reused) | Response Times: The 3 Important Limits | 0.1 s / 1 s / 10 s limits | About 1 s keeps the flow of thought uninterrupted. | Saving never blocks input; a 2 s cap bounds the window of unsaved work. | Blocking save per gesture. | `test_studio_autosave` debouncedStoreAndBadge |

## Design summary

`mg::ws::EditAutosave` (Qt-free) keeps a pending working copy of completed edits and a deadline
min(last edit + 500 ms, first pending edit + 2000 ms). Stores go through `DocumentBridge::edit`, the single
compare-and-commit path, so lock, stale and permission checks are unchanged. Previews are a separate transient slot that
never writes and never touches the save status. The MG-337 `SaveTracker` moves to saved only after a successful commit
with the committed token, so the badge names the stored head ("Saved (version N)"). Storage failures keep the pending
copy, are sticky and pause paid work (critical persistence unavailable); there is no timer retry loop. Workspace
refusals (locked, stale, read-only, invalid) discard the pending copy and are not storage failures. The studio flushes
before undo, redo, approvals, plan compiles, export, close and when an assistant reads the revision token.

## Observed result (this host, 2026-11-30)

Core check with simulated milliseconds: one edit stored at exactly 500 ms and not before; a burst of 10 edits stored as
1 version; continuous edits every 300 ms stored at first + 2000 ms; 500 preview updates over 10 simulated minutes caused
0 commit attempts; the badge named the stored head at every checked step; an injected commit failure kept the edit and
was stored by an explicit retry; a locked-note edit and a read-only store were refused without a failure. The studio test
ran on a real SQLite workspace with the document's timer (see .autonomy/evidence/MG-342/).

## Limits

Process-level evidence only (simulated time, injected commit faults, real temporary workspaces); no power-cut or
hardware claim. The piano roll applies edits on mouse release only (MG-327), so there is no live drag preview wired in
the editor yet; the preview slot is exposed on the document for the layered roll (MG-411 onward). No human study of the
badge wording was performed.
