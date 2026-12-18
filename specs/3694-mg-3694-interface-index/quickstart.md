# Quickstart: MG-3694

1. Build Release (agent token wrapper).
2. Regenerate: `cmake -DRUNNER=build/windows-msvc-ninja/Release/mg_core_tests.exe -DRC_EXE=build/windows-msvc-ninja/Release/mg_repo_check.exe -DROOT=. -DWORK=build/ii -DMODE=write -P tests/governance/interface_index/interface_index.cmake`
3. Check: `ctest --preset agent-ninja-release -R "^governance\.interface_index(_selftest)?$"` passes with `0 defects` and `interface-index self-test: OK (<n> cases)`.
4. Look up `mg.memory.event/1` in the index: support `read-only` with a reason; `cli midigenesis chart-replace`'s
   mcp-route row is `unsupported`.
5. Planted: delete one row from the committed index and re-run the check: `INDEX missing ...`, exit 1.
