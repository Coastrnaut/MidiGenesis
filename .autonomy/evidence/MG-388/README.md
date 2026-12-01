# MG-388 Candidate promotion: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC 19.51 + Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built.

| Log | What |
|---|---|
| red-phase-build.log, red-phase-ctest.log, red-phase.log | `core.workspace_candidate_promotion_standalone` against stubs: built, failed at the first check |
| build-release.log | Release build of the worktree (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest: 98/98 passed (promotion, studio promotion, history search, restore, merge, conflicts, workbench, candidate, composer, document bridge, accessible naming, focus, palette, `ux.*`, `docs.*`, `governance.*` incl. edit paths, `research.*`, architecture) |
| core-build.log, core-ctest.log | Qt-free core-only build; core tests 15/15 passed |
| arch_check.log, edit_paths_check.log, research_check.log, research_review_check.log | Architecture rules clean; edit-path inventory 26 paths (two MG-388 rows); research register OK |

What the tests show. Core (memory store): an assistant (`bass`, provider local-qwen / qwen3) saves a candidate through
the shared saveCandidate path; the candidate list shows it with role, provider and hash. Promotion to the named
alternative "Darker bass" (with version name and a matching MG-363-style record) creates exactly one alternative branch
whose head and fork point are the candidate version, one version name, one `promote` decision (base = the candidate's
first parent, result = the candidate) and one `candidate.promoted` record naming the candidate hash and record; the
captured world of every other branch (head token, history, undo target), the other names and the stored content count
and bytes is unchanged, the candidate's hash is identical before and after, the graph check with content is clean and
a re-opened service sees everything. Staging against main writes nothing; accepting adds one version whose parents are
[old main head, candidate] with a `promote` decision naming the candidate hash; the candidate's change is taken and a
later main edit kept; staging again is refused (`ws.merge.nothing`). A moved main (`ws.service.stale`) and a note
locked on main (`ws.merge.conflicts`) refuse acceptance with nothing written. Nine refusals write nothing: wrong hash,
the person's own version, unknown version, branch name taken ignoring case, version name taken, assistant caller,
record naming another version, unreadable record, read-only workspace. Studio (`test_studio_promotion`, real SQLite
workspace): listing, promotion to an alternative with main unchanged, wrong hash refused, staging writes nothing,
acceptance with the candidate as second parent, everything intact after reopening; Edit > Promote candidate exists
with an access key and runs both paths.

Limits: automated tests only; conflicting staged patches are resolved with the existing merge dialog.

Process note (added after the merge of main): the speckit-implement skill was run for MG-388 after the code had been
written, against the existing tasks.md: all 13 tasks were verified done and ticked, every named file, edit-path row,
keyboard and capability row and the research note (source renumbered S801 -> S871) exist; nothing needed fixing. The
feature tests were rerun on the merged branch (see the MG-391 post-merge logs).
