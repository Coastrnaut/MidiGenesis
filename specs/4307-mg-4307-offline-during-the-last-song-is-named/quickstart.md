# Quickstart: checking MG-4307

Stand-ins only; no provider and no Claude Code.

1. Build the targets of the tests named in [plan.md](plan.md) in Release.
2. Run `test_factory_ask`, `core.factory_run`, `test_studio_chain_live_network`, `cli.studio_critique_s5a_loopback`, the tests of tests/core_standalone/provider_budget_check.cpp and of tests/cli/factory/test_factory_auto_usage.cpp: all green.
3. Read the page's text in the output of `lastSongNamesOffline` and compare it with [contracts/endings.md](contracts/endings.md), text B.
4. Planted faults: one build each, taken back afterwards. A fault that turns no test red, or another one, is a finding.
