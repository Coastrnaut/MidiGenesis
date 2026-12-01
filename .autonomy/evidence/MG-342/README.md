# MG-342 Manual edit autosave: evidence

Source base: see source-revision.txt (the feature commit follows it; base = main 9348e79 merged with the MG-337..MG-341
branch worktree-agent-a1c82768e324ac8e8). Host: owner's Windows 11 development machine, MSVC + Qt 6.11.1 (QSQLITE).
Light-check policy (round 3 agent rules): Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_autosave_standalone` built against the autosave stubs and failing (before implementation) |
| configure.log, build-release.log | Release configure and build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest: autosave, studio autosave, document/MGL/session/workbench workspace bridges, durability, studio, keyboard map, accessible naming, focus traversal, composer session/workbench, MGL editor, `ux.*`, `docs.*`, `governance.*`, research: 86/86 passed |
| ctest-converge.log | `test_studio_autosave` after the convergence test T022 (close with pending edit / failing store): 1/1 passed |
| core-configure.log, core-build.log, core-ctest.log | Qt-free core-only build and `workspace` core tests: 18/18 passed |

What the tests show: with simulated milliseconds, one completed edit is stored at exactly 500 ms (not before); 10 edits
100 ms apart become 1 version; continuous edits are stored at first + 2000 ms; 500 preview updates over 10 simulated
minutes cause 0 commit attempts and leave the save status unchanged; at every checked step a "saved" badge names the
stored head's sequence read back independently; an injected commit failure keeps the edit, is sticky, pauses paid work
(critical persistence unavailable) and is stored by an explicit retry; locked-note and read-only refusals discard the
pending edit without a failure. On a real SQLite workspace the studio stores the burst once after the timer, flushes
before undo and when the token is read, shows the accessible badge, stores a pending edit on close, and refuses the
close (decider: cancel) when the store fails, with Retry save enabled.

Also regenerated: docs/round3/ux/inventory.json/.md (new `actionRetrySave` and `saveBadge`), capability-map and
keyboard reference rows. Limits: process-level only; no power-cut claim; no human study of the badge wording; the
piano roll has no live drag preview yet (it edits on release), so the preview path is exercised through the document
API. User-profile paths in logs are replaced by %USERPROFILE%.
