# Quickstart: MG-1273

Check QUIET; reconfigure and build through the build token (new source file); then through the test pool:
`ctest --preset agent-ninja-release -R "^core\.(plan_rule_arms|prompt_kit_plan|llm_song_plan)$" --timeout 900`
Expected: pass; `plan_rule_arms_check: OK`.
