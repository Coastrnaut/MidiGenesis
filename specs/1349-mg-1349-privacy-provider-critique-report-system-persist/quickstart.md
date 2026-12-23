# Quickstart: MG-1349

Prerequisite: an agent Release build (`agent-ninja-release`) of mg_core_tests.

1. `ctest --preset agent-ninja-release -R "^backlog\.cap_0063\.ac01_keep_critic_schema_within_provider_l$"` → pass: every
   sent critic schema inside the limits, planted defects reported with schema name and path, the step-skipped run
   reports nothing (contracts/critic-schemas.md).
2. Regression: `ctest -R "^(core\.prompt_kit|core\.durable_critique_standalone|core\.mgl_schema_provider)$"`
   pass unchanged, and the critic-guided unit test (tests/unit/test_critic_guided.cpp) in its own suite.
3. Governance: `ctest -R "^governance\.(interface_index|r6_test_honesty)$"` (nothing new in the interface index).

No step contacts a provider or runs a model.
