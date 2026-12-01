# MG-387 History search: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC 19.51 + Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built.

| Log | What |
|---|---|
| red-phase-build.log, red-phase-ctest.log, red-phase.log | `core.workspace_history_search_standalone` against the stub (empty index): built, test failed (`index.size() == 9`) |
| configure.log, build-release.log | Release configure and full build of the worktree (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest: 82/83 passed (history search, studio history search, restore, merge, keyboard map, accessible naming, focus, palette, diff, merge, restore, branch switch, `ux.*`, `docs.*`, `governance.*`, `research.*`) |
| ctest-history-search-verbose.log | Verbose run of the core check after convergence (read-only case added) |
| core-configure.log, core-build.log, core-ctest.log | Qt-free core-only build; core tests 10/10 passed (history search, diff, merge, conflicts, restore, branch switch and creation, graph, names, undo) |
| arch_check.log, edit_paths_check.log, research_check.log, research_review_check.log | Architecture rules clean; edit-path inventory unchanged (search writes nothing); research register OK |

The one failing Release test, `test_keyboard_action_map` (accessKeyAndShortcutDriveCommands: `w.reducedMotion()` false
after toggling), is environmental: this host currently has Windows client-area animations switched off
(SystemParametersInfo SPI_GETCLIENTAREAANIMATION = false), so the MG-536 reduced-motion preference starts on and the
toggle turns it off. The test does not involve MG-387 code; it passed on this host in the MG-386 run when animations were
on.

What the tests show. Core (memory store, injected clock): 9 planted versions (person, agents `bass` and `harmony` through
two provider profiles, merge, approval, restore, a rejected proposal) - each filter category (agent role and kind,
provider profile and model, inclusive time window, instrument by name / program / track id, section by label / start
bar, decision including reject) returns exactly the expected versions newest first, combined filters narrow, unknown
branch and malformed filters are refused (`ws.service.branch`, `ws.search.query`); 200 seeded histories x 20 random
queries (4000) give identical pages from the index and the reference scan, paging concatenates to the unpaged result
without repeats or gaps, the entries examined never exceed the matches of the most selective single filter, and an index
extended incrementally equals a fresh build (including rejections recorded later for older versions); searching writes
nothing (blob count and bytes, sequence, events unchanged) and works on a read-only workspace. Timing on this host
(informational, not a claim for other hardware): index of 501 versions about 1 s, query below 0.1 ms. Studio
(`test_studio_history_search`, real SQLite workspace): dialog filters by author, instrument and section, invalid
program refused with no results, nothing written, identical ordered results after closing and reopening; Edit > Search
history (Ctrl+Alt+H) exists with an access key; every filter control has an accessible name.

Limits: automated tests only; no owner walkthrough of the dialog. The index is in memory (rebuilt per dialog).
