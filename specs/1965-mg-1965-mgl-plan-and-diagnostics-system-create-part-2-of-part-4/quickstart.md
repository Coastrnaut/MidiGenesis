# Quickstart: MG-1965

1. Build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^ai\.prompt_defaults_marked$"` prints `prompt_defaults_check: OK`.
3. Regression: `ctest -R "prompt_kit|plan_unstated|accept_plan_value|repair_turn|song_create|songwriter"` stays green and
   tests/fixtures/pins-manifest.json is unchanged.
