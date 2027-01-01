# Quickstart: MG-4017

1. Build `mg_core_tests` and `mg_studio_tests`.
2. Run
   `ctest --preset agent-ninja-release -R "^(backlog.cap_0089.ac0[1-4]_.*|cli.cap_0089_budget_overruns|test_role_config_panel|test_cost_token_panel)$"`
   through the test tokens. Every test passes; the words are in contracts/studio-panels.md.
3. Then the tests of the area: `test_composer_role_tools`, `test_safe_questions`, `test_visualization_integration`, `test_round4_accessibility_gate`.

By hand, without a connection: View > Roles > Role settings, choose a role and a provider, set "Input limit" to 65 (the preview refuses it),
then to 3, and save.
