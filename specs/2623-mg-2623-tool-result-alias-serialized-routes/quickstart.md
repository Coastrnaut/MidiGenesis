# Quickstart: MG-2623

Build (token): `--target mg_qt_tests`. Run: `ctest --preset agent-ninja-release -R "^(backlog\.r8_350\.ac01|test_tool_result_alias_routes|test_privacy|core\.r6_tool_result_redaction)$"`.
Expected: pass; see contracts/serialized-routes.md.
