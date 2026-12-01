# MG-356 Persistence end-to-end: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1 (QSQLITE). Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built here.

| Log | What |
|---|---|
| first-run-build.log, first-run-output.txt | first build and run of the matrix (10/10 incl. init/cleanup): it passed at once, because it integrates features that already exist; no red phase in the usual sense |
| test_workspace_persistence_e2e-output.txt | final run with per-stage content expectations and the sensitivity case: 11/11 passed; each stage's fingerprint is printed (QINFO) |
| build-release.log | Release build, /W4 /WX clean, exit 0 |
| ctest-release.log | Release ctest `workspace|sqlite|ws_|studio_backup|transcript|ux.|governance|docs|research`: 159/159 passed |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace|transcript` core tests: 48/48 passed |

What the tests show. For each of 8 stages a child process built a song on a real SQLite file through the production
paths (session with a brief blob; task and request intent; dispatch through a stand-in sender that writes one line to a
local log; validated receipt as candidate and pending proposal; a stored role candidate; approval through the document
bridge; undo; a manual edit), printed the fingerprint of what it had acknowledged and was killed with TerminateProcess.
Reopening gave the identical fingerprint in 8 of 8 stages (main revision id and token, both branch heads, undo/redo
depth, session with its brief, task, attempt state, proposal status, decision count, candidate record hash); the stand-in
log held exactly the lines written before the kill (0 or 1) after reopening, exporting and importing; the dispatched
attempt stayed `dispatched` after reopening (not resent); per-stage counts matched the data-model table (for example
undo depth 2 after approval, 1 after undo, 2 after a later edit); each restarted song exported to a portable archive and
imported into a new folder had the identical fingerprint. A changed proposal status produced a different fingerprint
(the oracle is not vacuous). While writing the expectations, my first undo-depth numbers (3 and 4) were wrong; the
service reported 1 and 2, which is the documented undo semantics (undo moves back one step and adds a redo step; a new
edit clears redo), and the expectations were corrected.

Limitations: process termination only, no power cut; no provider (stand-in request log); events are excluded from the
comparison by design; decisions stayed 0 in this flow (approving a role candidate commits a version without a decision
row), which the fingerprint records as such.
