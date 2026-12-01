# MG-383 Version diff: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC + Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not built.

| Log | What |
|---|---|
| red-phase-build.log, red-phase-ctest.log, red-phase.log | `core.workspace_version_diff_standalone` against the stub diff: built, test failed |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest (version diff, workspace, `docs.*`, `governance.*`, research): 103/103 passed |
| core-build.log, core-ctest.log | Qt-free core-only build and workspace core tests: 33/33 passed (the core check reports the 100k-note time only in this Debug build) |

What the test shows (memory store, independent oracle in the test): planted additions, removals, moves by start and by
track and field changes are reported exactly by stable ID with no extra entries; identical content is empty ("No
differences."); each lock kind toggled alone (note, track, chord by start, section by start bar, region) gives exactly
one lock change and no content change; chord, section, constraint, title, plan state (attached vs detached with the
same plan hash) and controller counts are reported in their categories; 500 seeded random edit sequences match the
oracle (kinds, counts, lock changes) and are deterministic; versions resolve by revision id, branch and named version;
an unknown name is refused (ws.diff.unknown) and no event is written. A 100,000-note comparison took about 0.3-0.5 s in
the Release build on this host (bound of 2 s asserted only in optimized builds; Debug core build reports the time only).

Limits: position identity for chords and sections (a moved chord is removed plus added); no GUI view in this feature.
