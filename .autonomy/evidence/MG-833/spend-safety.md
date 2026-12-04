# MG-833 (R6-257) spend safety: evidence

Revision tested: 03ab02cb77bf201dde7402eadcfcd9b5666b7e5c (feat/mg-833-spend-safety after merging main e60237bad).
Scripted providers and mock adapters only: zero real provider calls, zero outbound connections, 0 USD.

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| Red build (role stamp disabled, GUI unchanged) | `cmake --build --preset windows-msvc-release -j 8` (belownormal) | 1 (test compile error, fixed) | build-red.log | 9caa0f6d2c5cbb4e3169a6d895a9254648281da39c7b1923fc7c2f41f40604ae |
| Red core test | `ctest --preset windows-msvc-release -R "^core\.r6_role_request_journalled$"` | 8 (FAIL probe.seenRole == "lead_composer") | red-core.log | be2f9704342d10e67ec5ac79b2e570a7be7223c44226c5fe8fa66656c8addab5 |
| Red GUI tests (ctest) | `ctest ... -R "^(gui\.r6_composer_respects_session_limits\|gui\.r6_cost_panel_shows_spend)$"` | 8 | red-gui.log | 6c4f8e565e68eb08aee8a48b70012cc84be984ac93d98a389354742dc587a008 |
| Red GUI slots (QtTest text, offscreen) | `mg_studio_tests test_r6_spend_safety -o red-gui-slots.txt,txt` | 7 (7 of 8 slots fail; the reopen-uncertain slot already passed because the attach recovery was in that build) | red-gui-slots.txt | 791041c26927e241eff6e0ff90b3ff8c094afaa1c5736f80625374d626a837b1 |
| Release build (after merging main) | `cmake --build --preset windows-msvc-release -j 8` (belownormal) | 0 | build-release.log | b967d742e49747fb1937fc934d5995e6a596d5a5758509a6d4c67b484d97e4e2 |
| Test-count check | `ctest --preset windows-msvc-release -N -R "^(gui\.r6_composer_respects_session_limits\|gui\.r6_cost_panel_shows_spend\|core\.r6_role_request_journalled)"` | 0 (Total Tests: 3) | count-check.log | e80734f160b61a9bfbe1ed114c5abeb6ee2fbb69333358ccd4d0f6848d5de2b7 |
| Named tests | `ctest --preset windows-msvc-release -R "<same regex>" -j 8` | 0 (3/3) | named-tests.log | db30ef35508ed1068bfaf3b832a12f05094455c2db97a5b03c73b92b36932e05 |
| Full Release suite | `ctest --preset windows-msvc-release -j 8` (belownormal) | 0 (1314/1314) | full-release.log | 1234cf06b877b2210de8029dbd3dcff63741d7d28bcda712e1a6cc6d7afc7fad |
| Release build after final merge of main (d41fb7d55) | `cmake --build --preset windows-msvc-release -j 8` (belownormal) | 0 | build-release-final.log | 7166d7c18db9542e669ed5423b18ad8a55ac196d685dd9f368542ba8d3d73f80 |
| Full Release suite after final merge (d41fb7d55) | `ctest --preset windows-msvc-release -j 8` (belownormal) | 0 (1316/1316) | full-release-final.log | f24d7196f72bbced118c0e88131e11d078b80b6269990937e8264ea89a5c83e6 |
| Core-release build and tests | skipped (B6, the lead's gate covers) | - | - | - |

Notes
- The first full run before the recovery scoping failed test_cost_token_panel (empty-state text) and the MG-558/559
  fault tests test_crash_before_dispatch / test_crash_after_dispatch (a ledger-wide recovery on attach closed
  journal-linked reservations); fixed by recovering only the studio's own `studio ...` periods and keeping the
  "No AI budget" wording. The rerun of those three passed, then the full suite above.
- Acceptance mapping: US1-1..5 -> gui.r6_composer_respects_session_limits; US2-1..4 -> gui.r6_cost_panel_shows_spend;
  US3-1..4 -> core.r6_role_request_journalled.
