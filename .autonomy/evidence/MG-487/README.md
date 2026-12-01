# MG-487 Payload inspector - evidence

Worktree agent run on 2026-11-30, on top of MG-486 (commit f33b624). This feature was moved ahead of MG-485 like
MG-486. The divergence is recorded in the spec and plan.

- `red-phase-build.log`: `test_payload_inspector` failed to compile before the API existed (C2065 `PayloadApproval`,
  missing `payloadApproval`, `previewPayload`, `payloadDigest`).
- `configure.log`, `build-release.log`: Release build (/W4 /WX), clean.
- `ctest-release-targeted.log`: 25/25 passed. It covers `test_payload_inspector`, `test_payload_inspector_dialog`,
  `test_privacy_payload`, `test_provider_studio`, `test_provider_factory`, `test_consent_gate`, the Claude adapter suites
  (messages, streaming, structured, tool use), the local/compatible suites, `test_studio_prefs`, `test_budget_http`,
  `test_resilience_http`, `test_provider_entrypoints`, `test_composer_session`, `test_provider_panel`,
  `test_streaming_studio`, `test_provider_smoke` and `test_hybrid_run`.
- `build-release-converge.log`, `ctest-release-converge.log`: convergence task T015 (a budget retry after a consumed
  approval is refused, and only 1 request reaches the server). Run directly: 9/9 functions passed.
- `ctest-release-governance.log`: `ux|design|governance|docs|research`, 55/56 passed. The one failure is the
  pre-existing `governance.research_register` from main (see MG-486 evidence). The UX capability map gained rows for
  the inspector dialog controls and the studio opt-in, and `docs/round3/ux/inventory.{json,md}` were regenerated from
  the live studio (181 controls, 18 dialogs).
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset, 219/219 passed.
- `arch-check.log`, `research-check.log`: the architecture is clean; sources S436 and S437 were added.

Every destination is a 127.0.0.1 mock server, and the keys and tokens are fakes. No real provider was contacted.
