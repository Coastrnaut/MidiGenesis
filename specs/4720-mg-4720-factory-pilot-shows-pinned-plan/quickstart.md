# Quickstart: validate MG-4720

Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_studio_tests`

Run (offscreen): `ctest --preset agent-ninja-release -R "^test_factory_panel$" -j 8`

Expected:
- `runPagePilotIsThePinnedPilot`: mismatch refused `factory.pilot_pinned`, no consent; match shows pilot 1 and the
  `run.json` sha; one song sent before `factory.pilot_hold`.
- `runPlanApproveStartRerun`, `approvalNamesRestartAndCoversReruns`: pass with the studio resolver (guard wrapper).
- New check in `runPlanApproveStartRerun`: change Jobs after Plan -> no plan sha, Approve and Start refuse `consent.required`.
- `runRouteUnavailableAndFlags`: an API arm refused `factory.route_unavailable`; a Claude Code arm without connected Claude
  Code refused `factory.cli_missing`; no attempt folder written.
