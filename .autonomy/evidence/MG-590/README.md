# MG-590 Connection status and fallback: evidence

- `red-core.log`, `red-test_connection_status_indicator.log`, `red-test_provider_factory_outcome.log`,
  `red-test_ai_connection_wiring.log`: red runs against stubs (core check failed; 6, 3 and 3 slots failed, one process
  per slot).
- `green-core.log` (`connection_status_check: OK`), `green-test_connection_status_indicator.log` (8/8),
  `green-test_provider_factory_outcome.log` (5/5), `green-test_ai_connection_wiring.log` (5/5).
- `full-release-suite-before-capability-rows.log`: full Release suite after the full build, 992/994; the two failures
  were `ux.capability_map` / `ux.capability_map_negative` (the four new object names had no capability rows). Rows
  were added to `docs/round3/ux/capability-map.md`; both tests then pass (`governance-ux-docs-rerun.log`).
- `core-release-suite.log`: Qt-free core Release build and suite, 447/447 (includes `core.connection_status`).

No provider is contacted: failures are typed values or scripted mock adapters through the factory test seam; the Retry
check in the wiring test is an injected checker. No screen-reader session was run; accessibility is checked through
the accessible properties, focus policies and the MG-537 alert history. Host note: one core build attempt failed
because the agent edited `tests/CMakeLists.txt` while that build regenerated its projects; the rerun is the recorded one.

Divergence: the Claude Retry check uses the MG-587 key check through `AiConnectionWiring::setClaudeChecker`; until
MG-587 wires it, the next AI request reports the outcome. The binder has no Round 4 ledger records, so the spec
directory was created with `create_new_feature.py --number 590`.
