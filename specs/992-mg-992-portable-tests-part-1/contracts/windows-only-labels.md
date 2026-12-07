# Contract: `mg_repo_check windows-only-labels`

```
mg_repo_check windows-only-labels --ctest-json FILE --registry FILE --platform windows|posix [--root DIR]
mg_repo_check windows-only-labels --self-test
```

- Exit 0 and one line `windows only labels: OK tests=<n> windows_only=<k> platform=<p>` when no defect.
- Exit 1 with one `DEFECT <file>:<line> <text>` line per defect:
  - `test '<name>' has the windows_only label but no MG_SKIP_REASON`
  - `test '<name>' has MG_SKIP_REASON but not the windows_only label`
  - `test '<name>' has a skip reason shorter than 10 characters`
  - `test '<name>' is windows_only and disabled on Windows`
  - `test '<name>' is windows_only and not disabled off Windows`
  - `registry name '<name>' is not a registered windows_only test (stale)` (windows only)
- Exit 2 when an input cannot be read or an argument is missing or invalid.
- Self-test: 5 planted cases (missing reason, reason without label, disabled on Windows, enabled off Windows, stale
  registry name) each refused with its defect, and one clean listing accepted.

# Contract: `mg_windows_only_tests(REASON <text> TESTS <name>...)` (tests/cmake/MidiGenesisWindowsOnly.cmake)

- For each name that is a registered test: appends label `windows_only`, sets `MG_SKIP_REASON`, and off Windows
  sets `DISABLED TRUE`. Names not registered are recorded as absent. FATAL_ERROR on an empty or short reason.
- Appends `<name>\t<reason>\t<present>` to `<build>/windows_only/registry.tsv` (file rewritten at each configure).

# Contract: CTest `governance.r7_windows_only_labels`
- Labels `governance`; judged by its exit code (no pass expression, so no test-honesty reason is needed); prints `r7_windows_only_labels: OK ...`; timeout 300 s; runs on every platform.
