# Quickstart: MG-1205

From the slot root, through the build and test tokens (CLAUDE.md slot rules):

1. Build: `cmake --build --preset agent-ninja-release -j 8` (wrapped in msvc_env and build_token).
2. Test: `ctest --preset agent-ninja-release -R "^test_claude_cli_flags$" --timeout 900` (test pool).

Expected: the test passes; it covers fake replay byte equality, the record, hang/exit/slow modes, the flag check on the
fake's help (16/16 required present, `mock: true`), each single required flag removed (fails naming it) and the
2.1.332-like help without `--max-turns` (passes, absent recorded).
