# RESUME MG-1955
Done: specify..analyze; implement T001-T009 committed (role_tools.h/.cpp binding, check program, registration).
Next: T010 build mg_core_tests (token), run `ctest --preset agent-ninja-release -R "^mcp\.role_tools_draft_snapshot$|^core\.role_tool|content_scope|toolsafety|test_mcp_role" -j 8 --timeout 900`; converge; remove this file.
Known failures: none yet (not built).
