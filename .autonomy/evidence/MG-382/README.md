# MG-382 Branch switch: evidence

Source base: see source-revision.txt (the feature commit follows it; MG-377..MG-381 and MG-392..MG-396 merged from main).
Host: owner's Windows 11 development machine, MSVC + Qt 6.11.1 (QSQLITE). Light-check policy: Release build + targeted
ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_branch_switch_standalone` built before the origin guard and selection carry existed: build failed |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| build-core-check.log | Release build of the core check after implementation |
| ctest-release.log | Targeted Release ctest (branch switch, workspace, edit sync, candidate, conflict resolution, workbench, composer, document, studio, keymap, accessible naming, focus, `ux.*`, `docs.*`, `governance.*`, research, MCP, session, shell): 191/191 passed |
| core-build.log, core-ctest.log | Qt-free core-only build (configure log core-configure.log) and core tests matching workspace, edit sync, candidate, conflict, branch switch, timeline, selection: 43/43 passed |

What the tests show. Core (memory store): main -> alternative -> main keeps main's head token, content and MG-379 undo
state; every alternative version stays reachable (graph check clean); resolving a target and listing pending work write
nothing (version, event, decision and branch counts equal); unknown and archived branches are refused. With two
branches whose heads are the same version, the person's approve with an origin, commitEnvelope, the workbench preview,
a saved composer/assistant candidate and a stored session candidate are all refused on the wrong branch
(ws.bridge.branch, counts unchanged) and accepted on their own branch; a candidate record without a branch keeps its
exact JSON and stays approvable under the stale rule. Pending work per branch lists the session targeting it, its
tasks, the pending proposal of a journal task in a session on that branch and the checkpoint draft keys; the other
branch lists none. The synchronized document runs no pass on a foreign branch (an edit there that collides with the
session's candidate stores no rebase), and on return runs one pass from the last main head it saw. Selection carry
matches an independent oracle over 1,000 seeded selections and applying it reproduces the state.
Studio (real files): heads, undo availability and drafts belong to their branch; a pending debounced edit is stored on
the leaving branch first; a refused save (stale) refuses the switch and keeps the active branch; work prepared for main
is refused on a twin branch with the same version (nothing written) and accepted after switching back; a read-only
second window switches without changing the database file; the selection follows by stable id with the dropped count;
the window's Switch branch command has Ctrl+Alt+B and the status bar shows "Branch: <name>" with an accessible name.

Also changed deliberately: `test_edit_sync` (MG-366) asserted that switching to another branch runs a synchronization
pass there; MG-382 keeps the session's work on its own branch, so that test now asserts no pass on the foreign branch
(renamed branchSwitchKeepsSessionWorkOnItsBranch). Regenerated: docs/round3/ux/inventory.json/.md (Switch branch action
and dialog); capability-map rows for actionSwitchBranch and branchBadge. The MCP song.propose result now also reports
origin_branch.

Limits: automated tests only; no usability claim. The active branch is not remembered across restart. The studio window
does not own a shared selection instance yet (MG-434 views receive one only in tests), so the window's switch carries no
selection; the document API carries one when passed. User-profile paths in logs are replaced by %USERPROFILE%.
