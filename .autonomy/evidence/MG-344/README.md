# MG-344 Checkpoint compaction (journal maintenance): evidence

Source base: see source-revision.txt (the feature commit follows it; the tree contained main 04f18567 merged, plus the
working-tree rename MG-334 `Resolution` -> `LibraryResolution` the lead also made on main as 255892aa; that rename is not
part of the MG-344 commit). Host: owner's Windows 11 development machine, MSVC + Qt 6.11.1 (QSQLITE). Light-check
policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `core.workspace_journal_maintenance_standalone` and `test_workspace_journal` built against stubs (port defaults only) and failing |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest: journal (core + real files), SQLite adapter, durability, crash, atomic, writer, session SQLite, checkpoint, autosave, document/MGL/session workspace, studio, keyboard map, accessible naming, library, `ux.*`, `docs.*`, `governance.*` (incl. workspace_access), research: 93/93 passed |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace` core tests: 24/24 passed |

What the tests show (real files): 300 versions + draft checkpoints; passive fold with no readers folded every journal page;
a reset fold left a 0-byte journal; per-version content hashes and branch/event counts equal before and after through an
independent read-only connection; with a second connection holding an old snapshot, the request returned in < 50 ms, an
edit committed during maintenance, the reset fold reported deferred and "journal large", the reader kept its snapshot,
and after it closed the next run reset the journal; journal_size_limit read back 67108864; read-only opens report the
journal as not maintainable; a fold inside an open transaction is refused (ws.store.busy). Core (scripted store): policy
table and bounds, one queued request, busy flag / partial fold / busy error = deferred, other errors pass through, save
status unchanged, stop refuses. Studio smoke: a writable document's request returns at once and a report arrives; legacy
and read-only documents have no maintainer.

An initial run failed `governance.workspace_access` (the journal_size_limit pragma was built from a value); fixed by a
literal with a static_assert, rerun 93/93. Limits: process-level only; no power-cut claim; timing on this host only.
User-profile paths in logs are replaced by %USERPROFILE%.
