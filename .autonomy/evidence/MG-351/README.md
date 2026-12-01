# MG-351 Power-loss testing: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1 (QSQLITE), local SSD. Light-check policy: Release build + ctest, Qt-free core build + core ctest; Debug not
built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | `test_workspace_powerloss` against a helper stub that never saves: failing (the build log also holds an intermediate compile error of the merge follow-up, fixed before the run) |
| build-release.log | Release build (/W4 /WX clean, exit 0) |
| ctest-release-full.log | Full Release ctest: 722/722 passed |
| core-build.log, core-ctest.log | Qt-free core-only build (clean) and the full core ctest: 335/335 passed |
| test_workspace_powerloss-output.txt | One line per termination point, kill cycle and simulated failure |

## 1. Process termination (REAL, process level)

The helper `workspace_powerloss_child` saved versions through the workspace service on a real SQLite file and printed
`ACK` only after each commit returned. In its third save it terminated itself (TerminateProcess on itself, from the
adapter's statement hook) before and after each of the 24 statements of that save's write transaction: 48 termination
points, each on a fresh copy of a two-save workspace. After every termination the file was reopened by the test: all
acknowledged versions present with the same envelope hash; the version being saved present only when the commit
statement had run (1 of 48 points: after statement 24, the commit; complete and decodable) and absent otherwise; the
integrity check clean; a new save succeeded. Ten more cycles on one file killed the helper from outside (QProcess::kill)
right after READY or an acknowledgement: all 13 acknowledged versions kept, integrity clean.

## 2. Simulated write failure (SIMULATED, in process)

The statement hook returned a simulated `ws.store.io` before each of the 23 statements of one in-process commit (the
in-process save runs one statement fewer than the helper's; the count is measured, not assumed): every commit failed,
the snapshot summary (versions, blobs, events, heads) was identical before and after, the head was unchanged, the
integrity check was clean, and the next save succeeded each time.

## 3. Hardware power cut: NOT PERFORMED, NOT CLAIMED

Process termination leaves the operating system's file cache and the drive's write cache intact; it says nothing
about power loss. The optional owner procedure (separate real validation) is in
docs/round3/research/mg-351-power-loss-testing.md. No result of that kind exists for this feature.

Integration also verified with this run: the request journal now moves orchestration tasks only through the MG-357
lifecycle (fix commit before MG-347) and honours `ResolveOptions::keepTaskStatus` from MG-370/371 (merge follow-up).
