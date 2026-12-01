# MG-389 History storage budget: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC 19.51 + Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built. The Release build was run with -j 8 after one "compiler is out of heap space" failure at -j 16 while other agents
were building (no code change involved).

| Log | What |
|---|---|
| red-phase-build.log, red-phase-ctest.log, red-phase.log | `core.workspace_storage_budget_standalone` against stubs: built, failed at the first report check |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest: 150/150 passed (storage budget, studio storage, promotion, history search, revision graph, all `workspace_*` core checks, `test_workspace_*` SQLite suites incl. backup/restore/power-loss, studio backup/restore/merge, candidate, workbench, accessible naming, focus, palette, `ux.*`, `docs.*`, `governance.*`, `research.*`, architecture) |
| core-build.log, core-ctest.log | Qt-free core-only build; core tests 47/47 passed |
| arch_check.log, edit_paths_check.log, research_check.log, research_review_check.log | Architecture rules clean (delete operations added to `workspace-writes-service-only`); edit paths 27; research register OK |

What the tests show. Core (memory store): the report's referenced, stored and shared bytes equal an independent oracle
that re-reads every version's component blobs; growth per version sums to the stored version bytes and a restore adds
0 bytes; totals equal the blob store's statistics. Budget thresholds are exact (799/800/1000/1001 of 1000 at 80%), the
default is 2 GiB at 80%, the person's budget survives a service re-open, classification removes nothing, invalid budgets
and assistants are refused. Candidates: rejection is marked from a reject decision and from a guided-mode patch
rejection; ineligibility reasons are reported for base of other work, merge parent, another branch's head (promoted),
decision, version name, content accepted elsewhere, more versions on the branch and newest version (sequence counter).
Preview gives an exact plan with a SHA-256 code; empty, ineligible, wrong-code, read-only and assistant requests remove
nothing; the confirmed cleanup removes exactly the previewed branches, versions and content (blob count and bytes drop by
exactly the plan), every other branch head, history and name is unchanged, every kept version decodes, the graph check
with content is clean (removed sequences recorded), and one history.cleanup record is appended. Studio
(`test_studio_storage`, real SQLite workspace): report and level shown, budget applied without removing anything, a named
candidate cannot be checked, preview and removal free exactly the previewed bytes with SQLite foreign keys and the
integrity report clean, the graph check clean, every kept version loads after reopening and the budget persists; Tools >
Storage and cleanup exists with an access key.

Not done (reported): compression of stored payloads (format change needing a migration). Automated tests only.
