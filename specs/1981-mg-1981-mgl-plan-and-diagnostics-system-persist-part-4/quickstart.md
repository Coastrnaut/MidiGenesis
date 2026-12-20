# Quickstart: Plan instrument name follows a program change (MG-1981)

```text
cmake --build --preset agent-ninja-release --target mg_core_tests
ctest --preset agent-ninja-release -R "^mgl\.instrument_name_follows_program$"
```

Expected: `instrument_name_follows_program_check: OK`.
