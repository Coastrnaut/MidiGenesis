# Round 4 integration (2026-12-02): evidence notes

- `red-ctest.log`, `red-test_ai_connection_e2e.log` (2 passed, 5 failed: no connection installed in the shell),
  `red-test_local_detect.log` (23 passed, 3 failed: the MG-588 derivation was still a stub returning the interim rule).
- `green-*.txt`: QtTest outputs after the wiring (e2e 7/7, local detect 26/26, start screen 15/15, text scale 6/6,
  session view restore 7/7, keyboard action map 14/14).
- `green-targeted-ctest.log`: Release ctest over the Round 4 tests (MG-585..595 core checks and Qt tests, the e2e test,
  provider factory and parameter tests), the keyboard action map, shell parity, text scale, session view restore,
  playback accessibility, `release.offline_pre_acceptance` and every `ux.*`, `governance.*`, `docs.*` test:
  129/133; the four failures (capability row for `statusBarFit`, the consent-grant rule for the new user-facing consent
  site, the regenerated UX inventory) were fixed afterwards and re-run in `green-ux-governance-docs-rerun.log`.

Every provider here is a mock and labelled as one: a scripted Claude models port, a scripted adapter behind the real
MG-482 factory chain, and mock loopback HTTP servers on random ports. Nothing contacted Claude or the owner's LM Studio
(port 1234 is never probed: the tests set the detection ports). Offscreen runs; no timing measurements; not a
screen-reader walkthrough. The Qt-free core sources are unchanged by this pass (no core build was needed).
