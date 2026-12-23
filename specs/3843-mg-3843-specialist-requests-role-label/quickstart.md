# Quickstart: MG-3843

Build and run the check (from the slot root, through the tokens):

```text
cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^core\.(mg3843_specialist_role_label|role_run_report|r6_role_request_journalled)$"
```

Expected: all three pass; the new check prints `mg3843_specialist_role_label_check: OK`. Without the fix the check fails
on the first specialist with "request without role label". See [contracts/role-label.md](contracts/role-label.md).
