# Quickstart: MG-3001

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -j 8 -R "^(cli\.mgl_validate_duplicates_(once|planted)|backlog\.cap_0264\.ac01_lint_summary_counts_match|core\.r6_mgl_diag_(registry|quality)|core\.r6_mgl_fixits(_no_new_errors)?|unit\.r6_mcp_validate_matches_cli)$"
```

Expected: five duplicate error lines and `errors=5` for tests/fixtures/mgl/mg3001/five_duplicates.mgl, one skipped
line, `duplicate harmony name`; both planted outputs rejected. See [contracts/validate-lint-text.md](contracts/validate-lint-text.md).
