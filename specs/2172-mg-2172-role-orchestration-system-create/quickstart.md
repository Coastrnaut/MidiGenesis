# Quickstart: MG-2172

Build: `cmake --build --preset agent-ninja-release --target mg_core_tests` (through the build token).

Run:
```
ctest --preset agent-ninja-release -R "backlog\.cap_0536\.|core\.role_tool|toolsafety" --timeout 900
```
Expected: `critic_tools_dispatch_check critic_tools: OK` and `critic_tools_dispatch_check dispatch: OK`; the role tool
and tool-safety tests pass with the regenerated goldens.
