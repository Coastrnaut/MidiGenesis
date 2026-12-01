# MG-373 Parallel role execution: research notes

Round 3 research note. New source S743 (read live on 2026-12-01, read-only page fetch); reused S580 (tool-use pricing,
MG-361/MG-494 research), S634 (git rebase: stop on conflicts; MG-365) and S520 (optimistic offline lock; MG-327).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S743 | SQLite locking v3 | 3.0 Locking; 5.0 Writing | One writer at a time; a second writer is refused with busy while readers continue. | Workers only compute; one writer records results in plan order after join, so order never depends on timing. | Each worker commits its own result. | `parallel_roles_check` checkMergeAndDeterminism. |
| S580 | Tool use with Claude | Pricing | Tool definitions and tool_use/tool_result blocks are input tokens of every request; each round trip is a new request. | Charge every tool-loop turn as one call with its tokens against the one shared budget. | One charge per task. | `parallel_roles_check` checkToolLoopTurns. |
| S634 | git-rebase | DESCRIPTION | Stop on conflicts, leave resolution to the person. | Overlapping results are stored as separate candidates and reported, never merged. | Automatic merge. | `parallel_roles_check` conflict cases. |

Design notes: overlap is decided with the MG-206 footprint (`overlapCells`: same track and bar, same track property,
same chord bar, same plan path; a whole-song footprint overlaps everything). MG-362 note patches can only produce
note-cell footprints, so the reachable conflict cases are same-cell (conflict) and same-bar-other-track or other-bar
(disjoint). The shared in-process budget does not replace the durable MG-485 ledger: both hold under concurrency
(the ledger's limit is checked in one write transaction), which the check exercises with four threads.

Limitations: timing is not measured (no speed-up claim); mock providers only; no human evaluation.
