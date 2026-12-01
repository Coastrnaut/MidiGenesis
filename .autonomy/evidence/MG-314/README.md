# MG-314 evidence (agent worktree run, 2026-11-30)

Automated measurement, not user research. Release build and Qt-free core build only (lead gate runs Debug).

| Log | Command | Result |
|---|---|---|
| red-phase.log | `python -I tests/scripts/test_ux_baseline.py` before the harness and baseline existed | 22 pass, 1 expected FAIL (no committed baseline), exit 1 |
| build-release.log | `cmake --build --preset windows-msvc-release -j 16` | exit 0, no warnings |
| write-baseline.log | `python -I scripts/ux_baseline.py write --tool <Release>/ux_baseline.exe --runs 10` at bedceb0 | 12 plans, 5 probes, 10 runs, 0 defects |
| ctest-release-ux.log | `ctest --preset windows-msvc-release -R "^(ux\|design\|governance\|docs)\." -j 16` | 48/48 passed |
| ctest-release-policy.log | `ctest ... -R "policy\.\|governance\.research"` | 6/6 passed |
| core-configure.log, core-build.log | `cmake --preset windows-msvc-core`; `cmake --build --preset windows-msvc-core-debug -j 16` | exit 0 |
| core-ctest.log | `ctest --preset windows-msvc-core-debug -R "^(ux\|design\|governance\.research)" -j 16` | 13/13 passed |
| ctest-release-final.log | after the convergence render change: `ctest ... -R "^(ux\|design\|docs)\.\|governance\.research\|policy\.repo_hygiene"` | 22/22 passed (ux.usability_baseline 3-run rerun included) |

Host: Intel Core i9-14900K, 32 logical cores, Windows 11 (kernel 10.0.26300), MSVC 19.51, Qt 6.11.1, offscreen platform.
The Python interpreter path in core-configure.log is redacted.
