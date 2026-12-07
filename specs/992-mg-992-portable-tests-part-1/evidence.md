# MG-992 evidence (Windows, slot build windows-msvc-ninja Release)

- Test count before (main 387fe0603 configuration): 1784. After: 1785 (+1: governance.r7_windows_only_labels).
- `ctest -R "^(governance\.r7_windows_only_labels|governance\.job_run|governance\.r6_ledger_cpp_bind_start_failure|test_transcript_dpapi|governance\.r6_test_honesty|governance\.r6_repo_check_batch_parity)$"`: 6/6 passed. The three
  windows_only tests run on Windows as before (none disabled).
- governance.r7_windows_only_labels: `windows only labels: OK tests=1785 windows_only=3 platform=windows`, self-test
  `OK (8 cases)`, 4.7 s (SC-005: under 60 s).
- Mutation: the same Windows listing checked with the non-Windows rules (`--platform posix`) is refused with one
  defect per windows_only test (3 defects, exit 1), the state a Linux listing would have if the registry did not
  disable them.
- Linux: not run (no Linux toolchain on this host). First measured by the MG-993 `linux-ci` job on main.
