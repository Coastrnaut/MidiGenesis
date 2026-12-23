# Research: MG-4049

## R1 Fault confirmed (2026-12-22, slot 7, read at 072554fce7)
src/gui/document.cpp:1029-1163: attachImpl opens the writable store (:1048), reads the head (:1058), then writes the recovery
marks (:1104), the session start checkpoint (:1110) and the budget recovery (:1119); `integrityProblems` and
`HealthGuardedStore` are not used anywhere in src/gui. mainwindow.cpp:199-200 then says every edit is saved.

## R2 Where the check runs
Decision: before the writable store opens, on a worker thread with its own read-only connection; the UI thread waits while
processing events (the open observer already pumps events for the progress dialog, mainwindow.cpp:174-192).
Rationale: the writable open and the first writes come after it, so a damaged file is never written (byte-identical).
Alternative: check after the open, in the background, and stop saving when it reports (rejected: the session start mark and
recovery marks would already be written).

## R3 Damaged newest version
`DocumentBridge::attach` reads `service.snapshot(branch)`, which fails with ws.blob.* on a damaged head. Decision: in the
read-only damaged open, `attachNewestIntact` walks `service.history(branch, limit)` newest first and attaches the first
`snapshotAt(revision)` that reads; it records which version is shown and which were skipped. Only for read-only services, so no
write can build on it.

## R4 The rule with MG-4113
The studio's open check is the whole-history check of MG-4113 AC-2 (open, health, backup); later writes in the studio go through
the existing service and are covered by MG-4113's write check (current version plus what the write uses).

## R5 Recursion through the recovery question
attachImpl calls itself for the read-only reopen after the recovery question (:1097). The second call checks again; this path is
rare (the person declined recovery) and the check is read-only, so it is kept simple.
