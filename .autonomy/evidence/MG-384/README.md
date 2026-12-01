# MG-384 Selective merge: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC + Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not built.
The Release build and the test runs were shared with MG-385, MG-386 and the agent-provider follow-up (one build of the
worktree; logs under MG-386).

| Log | What |
|---|---|
| red-phase-build.log, red-phase-ctest.log, red-phase.log | `core.workspace_selective_merge_standalone` against the stub merge: built, test failed |
| ../MG-386/build-release.log | Release build (/W4 /WX clean, exit 0) |
| ../MG-386/ctest-release.log | Targeted Release ctest: 214/214 passed (branch switch, workspace, edit sync, candidate, conflict, merge, restore, provider, version, workbench, composer, document, studio, keymap, accessible naming, focus, `ux.*`, `docs.*`, `governance.*`, research, MCP, session, shell) |
| ../MG-386/core-build.log, core-ctest.log | Qt-free core-only build and core tests: 48/48 passed (workspace, edit sync, candidate, conflict, timeline, selection) |

What the test shows (memory store; oracle written independently in the test): the three-way rule table per item
(incoming-only taken, current-only and identical kept, both changed and delete/modify are conflicts with the current
value kept); deterministic conflicts; scope by tracks and by tick region, chords/sections/constraints only when asked;
note, track, chord and region-covered locks are lock conflicts and no locked item changes; notes created on both
branches with the same ID are renumbered; an incoming plan change is a plan conflict (plans never merged); staging
writes nothing; the merge commit adds one version of kind merge with the incoming version as second parent (MG-378
metadata) and leaves the incoming branch unchanged; the graph check with content is clean; staging again reports
nothing to merge; conflicts, a stale target and the wrong branch are refused with nothing written; 300 seeded
fork/edit scenarios match the oracle.

Limits: chords and sections use position identity; a final lock check refuses anything the item rules do not cover.
