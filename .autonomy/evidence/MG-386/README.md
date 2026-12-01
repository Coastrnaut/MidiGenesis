# MG-386 Revision restore: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC + Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not built.
This build and these test runs also cover MG-384, MG-385 and the agent-provider follow-up.

| Log | What |
|---|---|
| red-phase-build.log, red-phase-ctest.log, red-phase.log | `core.workspace_revision_restore_standalone` against the stub restore: built, test failed |
| build-release.log | Release build of the worktree (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest: 214/214 passed (branch switch, workspace, edit sync, candidate, conflict, merge, restore, provider, version, workbench, composer, document, studio, keymap, accessible naming, focus, `ux.*`, `docs.*`, `governance.*`, research, MCP, session, shell) |
| core-build.log, core-ctest.log | Qt-free core-only build and core tests: 48/48 passed (workspace, edit sync, candidate, conflict, timeline, selection) |

What the tests show. Core (memory store): restoring version 2 of 5 appends one version whose content hash equals
version 2's, adds exactly one restore decision, records the target in the MG-378 metadata, keeps all five versions
loadable with their hashes and the graph check with content clean; undo returns to the pre-restore content and redo
forward again; restoring version 5 returns exactly to it; restore by named version and from another branch (whose head
does not move) give equal hashes; the preview summary equals the MG-383 diff summary and writes nothing; equal content
(ws.restore.nothing), unknown targets, a stale head and a read-only workspace are refused with nothing written; like
undo, a restore brings back the target's lock state. Studio (`test_studio_restore`, real files): restore by id and by
name with equal hashes, preview summary, undo, equal content refused, every version still loadable after reopening the
workspace with a clean graph check; Edit > Restore version and Merge from branch exist with access keys.

Limits: whole-version restore (partial restore is selective merge). Automated tests only.
