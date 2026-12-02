# Quickstart: validating MG-611

Prerequisites: configured worktree build (`cmake --preset windows-msvc`), Release build, core-only Release build.

1. Table and rules (Qt-free): `ctest --preset windows-msvc-core-release -R "core\.(role_tools|role_tool_use)$"`
   - expected: `role_tools_check: OK`, `role_tool_use_check: OK` (kinds, counts, admissibility, prompts, tool path vs
     single send, budget refusal mid-loop, propose → staged proposal, locked change refused, cancellation).
2. MCP binding and role context: `ctest --preset windows-msvc-release -R "^test_(mcp_role_tools|mcp_role_ingestion|role_context)$"`.
3. GUI: `ctest --preset windows-msvc-release -R "^test_composer_role_tools$"` (checkbox default on, cost note, policy
   reaches the session, Roles panel note).
4. Doc: `ctest --preset windows-msvc-release -R core.role_toolsets_doc` (runs `python -I scripts/role_toolsets_doc.py check --exe <role_tool_use_check>`) → `role toolsets doc: OK`.
5. Governance/docs: `ctest --preset windows-msvc-release -R "^(governance|docs)\."`.

No step contacts a real provider.
