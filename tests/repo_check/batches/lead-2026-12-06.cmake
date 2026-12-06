# Lead chore 2026-12-06 (no MG id): mg_repo_check cmake-script-policy. Every CMake script under cmake/ or tests/ that is
# run with `cmake -P` calls cmake_minimum_required(VERSION ...) before IN_LIST, if, foreach, while, function or macro
# (rule and planted cases in tools/repo_check/checks/cmake_script_policy.cpp).
mg_add_repo_check(NAME governance.cmake_script_policy CHECK cmake-script-policy
    PASS_REGULAR_EXPRESSION "cmake script policy: OK")
mg_add_repo_check(NAME governance.cmake_script_policy_selftest CHECK cmake-script-policy ARGS --self-test
    PASS_REGULAR_EXPRESSION "cmake-script-policy self-test: OK")
