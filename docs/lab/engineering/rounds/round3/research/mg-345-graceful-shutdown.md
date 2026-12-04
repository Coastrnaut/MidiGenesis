# MG-345 Graceful shutdown: research notes

Round 3 research note (one file per feature). New sources S646 and S647 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetches). Claims are paraphrased. Nothing
was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S646 | WM_QUERYENDSESSION (Win32) | Return value; Remarks | Answer at once, defer cleanup, avoid prompts; blocking apps are listed after about five seconds. | The same close sequence runs at session end without prompts. | Prompting at logoff; nothing at session end. | `core.workspace_shutdown_standalone` (logoff itself not automated) |
| S647 | QGuiApplication (Qt 6) session management | commitDataRequest; saveStateRequest | Commit data when asked, no user interaction, do not exit in the handler, direct connection. | commitDataRequest calls the document's shutdown. | Save only in closeEvent. | `test_studio_shutdown` (document shutdown) |

## Design summary

`mg::ws::gracefulShutdown` (Qt-free) runs on the store's thread: (1) the host stops new dispatch (the studio cancels a
running composer session); (2) the MG-342 autosave stores the pending edit; (3) every active or paused orchestration
session gets the MG-357 restart rule recorded by the MG-359 session service (running → interrupted, or uncertain when a
dispatch intent was recorded; the session becomes interrupted; queued tasks and received results untouched; never
dispatches); (4) only when 2 and 3 succeeded, the MG-343 close checkpoint is written with the drafts. Nothing is deleted
or sent. A failure leaves every record as it was; the studio offers retry, close anyway (no close record, so recovery
is offered on reopen) or cancel. A read-only window writes nothing. A legacy window clears the shared recovery journal
only when it wrote or recovered it itself, so closing an unrelated window never erases another window's recovery data.

## Observed result (this host, 2026-12-01)

Core (memory store): the dispatch hook ran before any write; a pending edit and a draft were stored and the close
checkpoint named the stored head; with tasks running (one with a recorded dispatch intent) the close moved them to
interrupted and uncertain, left queued tasks and a saved candidate unchanged, interrupted the session, and a second
close moved nothing; an injected failure at the edit store or at the close checkpoint gave "not clean" with no close
record and nothing deleted; a locked-note edit was reported but the close stayed clean; a read-only store wrote nothing.
Studio (real files): see .autonomy/evidence/MG-345/.

## Limits

Process-level only; no power-cut claim. The Windows logoff path (commitDataRequest) is wired but not exercised by
automation. Closing does not wait for a provider response already in flight; it is classified on reopen (MG-341).
