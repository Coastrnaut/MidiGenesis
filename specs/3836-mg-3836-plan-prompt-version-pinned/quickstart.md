# Quickstart: MG-3836

1. Build `mg_core_tests`.
2. `ctest -R "^core\.(plan_prompt_version_pinned|plan_rule_arms)$"`: both pass.
3. Planted fault: let the repair turn take options without a version. `core.plan_prompt_version_pinned` fails and names the arm.

Expected: no request leaves the machine; see [the contract](contracts/version-rule.md).
