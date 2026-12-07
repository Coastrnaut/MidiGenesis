# MG-992 Linux unknowns (input for the first MG-993 Linux CI run)

Inspection on 2026-12-07 of the six test areas (core, cli, research tests/r6, governance, repo_check, ledger_cpp) on a
Windows host without a Linux toolchain. Nothing here is verified on Linux; the first `linux-ci` run on main is the
measurement. A Linux failure caused by a product portability defect is fixed in a scoped follow-up (MG-994..MG-999 for
freeze-critical items, otherwise a new id), never by adding the test to tests/windows_only.cmake.

## Fixed or labelled in MG-992

| Test | Change | Windows effect |
|---|---|---|
| test_transcript_dpapi | registry entry (Windows DPAPI) | label and reason property only |
| governance.job_run | registry entry; non-Windows branch prints `SKIPPED (windows_only)` instead of a different OK line that would have failed the pass expression | label and reason property only; Windows branch unchanged |
| governance.r6_ledger_cpp_bind_start_failure | registry entry; non-Windows branch no longer prints the pass line `all cases ok` (a fake pass) | label and reason property only; Windows branch unchanged |

## Known on inspection, left for the CI run or a later group (reversible lead decisions)

1. The 41 in-process experiment entry tests (tests/r6/eNN/test_eNN.py) look for `midigenesis_ws.exe` (and in two
   cases `midigenesis.exe` or `midigenesis_ws_mcp.exe`) in the dev bin folder. Off Windows the file is not found, so
   the real-entry dry run prints `skip: ... (Qt-free core)` and the test passes on its remaining checks. The skip is
   printed, so it is visible, but the reason text names the wrong cause on Linux. Not edited here: these files are the
   subject of the harness groups HD and HE (MG-976..MG-982), whose residual-site baseline counts them; the C++
   conversion takes the suffix from the platform. If the Linux record needs them earlier, a one-line suffix fix per
   file (`"midigenesis_ws" + (".exe" if os.name == "nt" else "")`) keeps Windows byte-identical.
2. tests/r6/e15/test_e15.py measures process trees with `powershell.exe` on Windows; its Linux path is unverified.
3. governance.lab_bin_drop (tests/repo_check/r6-284/lab_bin_driver.cmake) writes `.exe` stand-ins; the lab-bin tool
   tries `<name>.exe` first, then `<name>`, and the PE-import cases are already guarded by CMAKE_HOST_WIN32.
4. Tests with existing host branches on both sides (governance.build_token, the compiler cache and sccache opt-in
   checks, the r6-288 perf runners, the r6-289 owner tools, the r6-281 install check, ledger_cpp round_diff and
   ledger_cases) are expected to run on Linux; unverified.
5. Qt loader tests (test_fluidsynth_loader, test_projectm_loader) use `.dll` names and PE byte stand-ins; off Windows
   the loaders fail the load with the same typed error, and the projectM stub cases are compiled only on Windows.
6. Tests registered only inside Windows CMake branches (perf stress fixture tools, projectM stubs) do not exist on
   Linux; they keep their Windows registration.
