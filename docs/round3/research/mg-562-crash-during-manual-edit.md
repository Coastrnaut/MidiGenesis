# MG-562 Crash during manual edit: research notes

Registered sources S910 and S912 (added with MG-558); reused S641 (Microsoft 365 AutoSave) and S459 (SQLite atomic
commit).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S641 | Microsoft, What is AutoSave? | AutoSave behaviour | Editors save automatically every few seconds while the person works. | A short, bounded debounce (500 ms, at most 2000 ms) limits what a crash can take, and the badge tells the person what is not yet saved. | Save on every mouse event (rejected: database write per gesture); save only on close (rejected: unbounded loss). | `duringDebounce`, `afterMaximumDelay` |
| S459 | SQLite, Atomic Commit In SQLite | 1; 4.2-4.6 | A committed transaction survives a process crash; an uncommitted one is rolled back. | Killing at any statement of the edit's save shows the previous version or the edit, the edit exactly after COMMIT. | Kill only after the save returned. | `everyCommitStatement` |
| S910 | Microsoft, Terminating a Process | How Processes are Terminated | No code runs after termination. | The debounce timer cannot rescue a pending edit after the kill; the loss is exactly the pending edit. | Graceful exit. | every kill |
| S912 | Zheng et al., Torturing Databases (OSDI 2014) | Abstract | Systematic fault points expose crash bugs that sampling misses. | Every statement of the save is a kill point. | Random kill timing. | `everyCommitStatement` |

Decisions:

- The helper drives the studio document through its public API (attach, autosave options, completed edit, preview,
  flush, badge) with the studio window's settings; no change to the document (parallel undo-grouping work).
- Transient loss = the drag preview (never stored, never pending) and a completed edit inside the autosave window (badge
  "Unsaved changes"); bounded by the 2000 ms maximum delay, shown by a kill after 2600 ms of event processing.

Limitations:

- Process-kill simulation only; no power cut (MG-351 owner step).
- Timer behaviour depends on the host; a heavily loaded host can delay the autosave timer (which would fail the bound
  check visibly, not pass it wrongly).
