# Quickstart (MG-711)

1. Build Release (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^(core\.r6_property_harness|core\.r6_property_shrink|core\.r6_property_planted_bug)$"`.
3. Regenerate the committed planted-bug sample: `mg_core_tests r6_property_planted_bug_check --write tests/r6/metamorphic/harness/counterexamples`.
