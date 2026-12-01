# MG-486 Consent gate - evidence

Worktree agent run on 2026-11-30, on top of main with MG-482..MG-484. MG-486..MG-489 were moved ahead of MG-485
(budget ledger, which waits for workspace persistence) at the lead's request. The divergence is recorded in the spec
and plan.

- `red-phase-arch.log`: `test_arch_check.py` failed on the new `test_consent_grant_outside_user_sites` case before
  the rule existed.
- `red-phase-build.log`: the new tests failed to compile (C1083: `midigenesis/ai/consent_policy.h` missing) before the
  header existed. It holds the targeted red build plus the error lines of the first full Release build of the session.
- `configure.log`, `build-release.log`: Release build (/W4 /WX), clean. Debug is not built in worktrees (lead rule of
  2026-11-30).
- `ctest-release-targeted.log`: 22/22 passed. It covers `test_consent_policy`, `test_consent_gate`,
  `test_consent`, `test_consent_dialog`, `test_provider_factory`, `test_provider_settings`, `test_local_compatible`,
  `test_provider_local`, `test_provider_entrypoints`, `test_composer_session`, `test_provider_studio`,
  `test_provider_panel`, `test_privacy_payload`, `test_llm_client`, `test_claude_messages`, `test_hybrid_run`,
  `test_provider_smoke`, `test_role_routing`, `test_provider_profiles_store`, `core.provider_routing`,
  `governance.architecture` and `governance.architecture_negative`.
- `build-release-converge.log`, `ctest-release-converge.log`: convergence task T019, the composer-session local route
  under "require". 2/2 passed. Both new GUI functions were also run directly and passed.
- `ctest-release-ux.log`: the first run flagged the new Models-panel control. `docs/round3/ux/capability-map.md` gained
  its row, and `docs/round3/ux/inventory.{json,md}` were regenerated from the live studio with `scripts/ux_inventory.py
  generate`. The regeneration added one control and renamed the consent-dialog entry function to
  `MainWindow::ensureConsent`.
- `ctest-release-governance.log`: `ux|design|governance|docs|research`, 55/56 passed after the update. The one failure,
  `governance.research_register` (`test_round3_feature_in_informs_accepted`), predates this work and comes from main.
  That test appends MG-304 to S001 and then expects a clean check, but main's feature map now lists MG-304. This
  feature's sources (S435) are unrelated, and `python -I scripts/research_check.py` passes.
- `core-configure.log`, `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset, 217/219, including
  `core.provider_routing` with the consent-rule smoke. The two failures, `ux.capability_map` and its negative test, were
  orphan rows for the new control (and for the MG-487 dialog files present in the tree at that time). They were fixed by
  the capability-map rows above, and `ux.capability_map` passes in `ctest-release-governance.log`.
- `arch-check.log`, `arch-negative.log`: the architecture is clean with the new rule `consent-grant-user-sites-only`,
  and the negative suite passes (24 tests).

Every destination in these tests is a 127.0.0.1 mock server that counts connections, or a scripted mock adapter. No
real provider was contacted.
