# Quickstart: MG-3785

Build `mg_repo_check` and `mg_package_standin` (Release), then:

```text
ctest --preset agent-ninja-release -R "package_check_loader_status|cap_0270.ac05|r6_install_without_python|qt_attribution|lab_bin"
```

Expected: all pass. With the code as it was before the commit "MG-3785 code": build.package_check_loader_status is red (there is no `cmake/start_clean.cmake`),
backlog.cap_0270.ac05_packaged_start_smoke is red ("exited 1"), and in governance.qt_attribution the cases `launch_crash_code`, `launch_missing_dll_named` and
`launch_records_missing` are red. governance.lab_bin_drop is green before and after. See [contracts/fail-line.md](contracts/fail-line.md).
