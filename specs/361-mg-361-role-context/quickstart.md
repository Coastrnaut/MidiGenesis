# Quickstart: MG-361 Role context

## Run the tests

Release build and its tests:

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_role_context|test_mcp_role_tools|core.role_tools|core.orchestration_tasks|test_tool_loop|test_mcp_" -j 16
```

Qt-free core build and its role-tools check:

```powershell
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core.role_tools"
```

Research source check:

```powershell
python -I scripts/research_check.py
```

## Expected results

| Check | Expected |
|---|---|
| Role tool sets | All 20 sets validate. |
| Selected notes | The selected notes equal the independent filter. |
| Mock tool loop | The main branch stays unchanged and exactly 1 proposal is staged. |
| Calls to tools that were not offered | They are refused and run no handler. |
| Research check | It reports OK. |

The interfaces are documented in [contracts/role-context.md](contracts/role-context.md).
