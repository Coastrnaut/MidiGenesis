# MG-390 Portable history: evidence

Source base: see source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine,
MSVC 19.51 + Qt 6.11.1. Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest in Release
(lead rule change 2026-12-01; the earlier core Debug build directory was removed); Debug not built.

| Log | What |
|---|---|
| red-phase-build.log, red-phase-ctest.log, red-phase.log | Core check against the stub: failed at the first check; the Qt test did not compile in that first build (deprecated `std::filesystem::u8path` under /WX), fixed with QFile before the green build |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release.log | Targeted Release ctest: 157/157 passed (history manifest, history portability, every backup/restore/archive/recovery suite, all `workspace_*` core checks and `test_workspace_*` SQLite suites, storage, promotion, history search, `ux.*`, `docs.*`, `governance.*`, `research.*`, architecture) |
| core-build.log, core-ctest.log | Qt-free core-only build in Release; core tests 52/52 passed |
| arch_check.log, research_check.log, research_review_check.log | Architecture rules clean; research register OK |

One regression found and fixed during verification: a first version also re-checked every listed object while
verifying a backup copy, which pre-empted the MG-349 restore decode and changed the expected refusal code of
`core.workspace_restore_standalone` (ws.backup.mismatch instead of ws.restore.content). Object bytes are already
re-hashed by the store's integrity report and decoded on restore, so that extra pass was removed; the explicit
`verifyHistoryObjects` check runs after import in the test.

What the tests show. Core (memory store): the history description of a planted workspace (main, an alternative, an
assistant candidate with an MG-363-style record, a promotion, a merge, a version name and a recorded cleanup) lists every
version with ordered parents and part hashes, every branch with head, kind and fork point, the active name, the removed
sequence and every referenced object including the candidate record; it is deterministic, survives a JSON roundtrip, a
tampered JSON is refused by its digest, a new name, version or branch changes the digest, a corrupted object is
reported, the backup summary carries it and an older manifest without it parses. SQLite (`test_history_portability`):
the workspace above plus a stored transcript (the vault refuses a key-shaped fake string outright; a private marker text
is stored and confirmed present in the live database) is exported as an .mgarchive; the archive's backup manifest
carries a history equal to the source's; neither the marker nor the key appears in the archive or the imported
database, which holds no transcript; the imported workspace's history equals the source's exactly; every version decodes
with the same content hash; the graph check with content is clean; alternatives and the version name are intact. A
backup whose manifest history was altered is refused (digest) and a manifest without history still verifies.

Limits: automated tests only; the manifest size bound for very large histories is an estimate.
