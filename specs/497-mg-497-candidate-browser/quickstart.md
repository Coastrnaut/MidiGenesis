# Quickstart: MG-497 Candidate browser

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.candidate_browser|test_candidate_browser_panel" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.candidate_browser
```

Expected: `candidate_browser_check: OK` (field, filter and reopen oracles, zero writes, timing line) and the panel test
passing offscreen. See [contract](contracts/candidate-browser.md).
