# Batch plan item 292 (MG-868): portability guard for the tooling. mg_repo_check tooling-portable scans tools/, tests/oracles/,
# the top-level cmake/*.cmake and the CTest drivers (CMake files under tests/, C++ under tests/repo_check/drivers/) for
# Windows headers, Win32/COM calls, shell launches, cmd, PowerShell and Windows-only CMake commands, outside an
# explicit allowlist kept in tools/repo_check/checks/tooling_portable.cpp. New check: the parity record
# tests/repo_check/parity/r6-292.json replaces no file.
mg_add_repo_check(NAME governance.r6_tooling_portable CHECK tooling-portable
    PASS_REGULAR_EXPRESSION "tooling portable: OK")
mg_add_repo_check(NAME governance.r6_tooling_portable_selftest CHECK tooling-portable ARGS --self-test
    PASS_REGULAR_EXPRESSION "tooling-portable self-test: OK")
