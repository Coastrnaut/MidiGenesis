# Contract: MG-988 tests

## governance.r7_repo_check_portable
`cmake -DROOT=<repo> -DWORK=<dir> -P tests/governance/r7/repo_check_portable_test.cmake`
- Scans tools/repo_check/checks/{performance_gate,release_readiness,screenshot_inventory,ux_json,offline_probe}.cpp and
  perf_report.h for `_WIN32` outside `//` comments; allowed only in offline_probe_os_windows.cpp / _posix.cpp (not scanned).
- Checks tools/repo_check/CMakeLists.txt adds exactly one of the two layers per host.
- Planted self-test: a scratch copy with `#ifdef _WIN32` is detected. Pass: `r7_repo_check_portable: OK`.

## governance.r7_cmake_scripts_portable
`cmake -DROOT=<repo> -DWORK=<dir> -P tests/governance/r7/cmake_scripts_portable_test.cmake`
- posix: `cmake -DMG_SIMULATE_HOST=posix -P cmake/msvc_env.cmake -- cmake -E true` exits 0; with `cmake -E false`
  exits non-zero; output has no "vswhere"/"vcvars".
- posix: `gate.cmake -DGATE_ACTION=commands` lists only `linux-gcc*` presets; real host on Windows lists today's
  `windows-msvc*` text exactly.
- posix: `agent_slot.cmake -DACTION=host` prints `preset=linux-gcc` and `exe=`; windows prints `windows-msvc` / `.exe`.
- invalid `MG_SIMULATE_HOST=beos` fails. Pass: `r7_cmake_scripts_portable: OK (<n> checks)`.
