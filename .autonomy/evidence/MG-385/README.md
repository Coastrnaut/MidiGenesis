# MG-385 Three-way conflict UI contract: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC + Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not built.
The Release build and the test runs were shared with MG-384 and MG-386 (logs under MG-386).

| Log | What |
|---|---|
| red-phase-build.log, red-phase-ctest.log, red-phase.log | `core.workspace_merge_conflicts_standalone` against the stub contract: built, test failed |
| ../MG-386/build-release.log, ctest-release.log, core-*.log | Shared Release build, targeted Release ctest (214/214 passed (branch switch, workspace, edit sync, candidate, conflict, merge, restore, provider, version, workbench, composer, document, studio, keymap, accessible naming, focus, `ux.*`, `docs.*`, `governance.*`, research, MCP, session, shell)) and Qt-free core build and tests (48/48 passed (workspace, edit sync, candidate, conflict, timeline, selection)) |

What the tests show. Core (memory store): one row per conflict kind (note both changed, note delete/modify, track,
chord, locked note) with base / current / incoming text, "(absent)" for a missing side and the allowed options (keep
current first; lock and plan rows keep current only); 100 repeats of the fixture and 200 seeded merges built twice give
identical rows; keep current everywhere reproduces the staged content exactly (same hash); take incoming, take base and
a manual chord value are applied exactly; missing, duplicate, unknown, disallowed and wrong-kind resolutions are
refused; without a common ancestor (no base, and a branch with a separate root inserted in the store) the merge is
refused before any row and nothing is written; resolving writes nothing and the person's commit adds one merge version.
Studio (`test_studio_merge`, real files): the merge dialog's prepare writes nothing, the table shows base/current/
incoming text with keep current as the default, take incoming merges as one version with two parents, every control has
an accessible name, and an unknown source is refused.

Limits: text rows, not a visual piano-roll merge editor; the dialog offers the three fixed choices (manual values exist in
the contract). Automated tests only; no usability claim.
