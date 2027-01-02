# Quickstart (MG-4772)

1. Build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests` and `mg_repo_check`.
2. `ctest -R "^cli\.mg4772\."`: one test per route, each with an old version (refused, nothing stored), the current version (stored), the
   same content after an undo (stored), an unknown version (refused) and no argument (as before).
3. Put one fault back per route (the patch outside the repository) and see that route's test fail.
4. Existing suites of the routes: `ctest -R "mcp_authoring|propose|album|studio_plan|ws_cli|workspace_service"`.

Expected refusals: [contracts/made-from.md](contracts/made-from.md).
