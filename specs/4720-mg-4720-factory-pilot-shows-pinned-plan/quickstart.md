# Quickstart: validate MG-4720

Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_studio_tests`

Run (offscreen): `ctest --preset agent-ninja-release -R "^test_factory_panel$" -j 8`, plus the factory runner and CLI tests
(`ctest --preset agent-ninja-release -R "factory" -j 8`)

Expected:
- `runPagePilotIsThePinnedPilot`: mismatch refused `factory.pilot_pinned`, no consent; match shows pilot 1 and the
  `run.json` sha; one song sent before `factory.pilot_hold`.
- `runPlanApproveStartRerun`, `approvalNamesRestartAndCoversReruns`: pass with the studio resolver (guard wrapper).
- New check in `runPlanApproveStartRerun`: change Jobs after Plan -> no plan sha, Approve and Start refuse `consent.required`.
- `runPagePinsRunOptions`: a new plan holds `run_options`; Jobs 3 on a folder pinned at 2 refused
  `factory.run_options_changed`; an older `run.json` without `run_options` keeps its sha and says "not pinned".
- `runPageRefusalsReachNoRoute` (FR-008): each new refusal resolves no route, writes no attempt folder and leaves
  `consent.json` unchanged; a changed `request.txt` is still refused `factory.request_changed`; the guard still refuses.
- Runner/CLI: `factory plan --jobs 2` pins it; `factory run --jobs 3` on that folder refused `factory.run_options_changed`,
  nothing sent; `factory run` without `--jobs` uses 2.
- `runRouteUnavailableAndFlags`: an API arm refused `factory.route_unavailable`; a Claude Code arm without connected Claude
  Code refused `factory.cli_missing`; no attempt folder written.
