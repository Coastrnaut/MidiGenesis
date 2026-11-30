# Research: MG-144
## Test-name resolution
- **Decision**: registered names = `add_test(NAME <n>)` in tests/CMakeLists.txt ∪ stems of `tests/{unit,qt,gui}/test_*.cpp` (registered by the glob helper).
## Surface policy
- **Decision**: scan `src/{mgl,orchestration,mcp,qt,ai}` and `include/midigenesis/{mgl,orchestration,mcp,qt,ai}` for `system(`, `_popen(`, `popen(`, `ShellExecute`, `CreateProcess`, `QProcess`, `WinExec`, `socket(`, `WSAStartup`, `QTcpSocket`, `QUdpSocket`. Allowlist: `src/qt/worker.cpp` (QProcess for manifest-approved sandboxed workers/extensions; MG-068/MG-120), `src/qt/sandbox.cpp` (CreateProcess inside AppContainer + Job Object; MG-091 sandbox), `src/qt/llm.cpp` (QNetworkAccessManager only after MG-139 policy) — each with justification.
## Threat source
- **Decision**: STRIDE (Microsoft threat modeling) categories; entries derived from autocreator.md section 2 provider/MCP contracts and docs/security.md.
