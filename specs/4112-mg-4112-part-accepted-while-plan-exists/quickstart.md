# Quickstart: MG-4112

Build (agent): `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=6 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build
--preset agent-ninja-release -j 5 --target mg_studio_tests mg_core_tests`

Run: `ctest --preset agent-ninja-release -R "^backlog\.mg4112\." --output-on-failure`

Expected:
- `backlog.mg4112.ac01_accept_on_command_line`: import morning_canon.mgl, one part alternative, `studio proposals accept`
  exits 0, main's plan is detached; `studio proposals list` shows it accepted (AC-3).
- `backlog.mg4112.ac01_branch_merge`: a second alternative merged with `studio branch merge` exits 0 with no plan question.
- `backlog.mg4112.ac01_accept_in_studio`: the studio window's Promote candidate (stage) accepts it; the plan is shown as
  detached.
- `backlog.mg4112.ac02_plan_conflict_core`: a different plan on the incoming side (and on both sides) is still a plan
  conflict with keep_current only.

Planted fault (scratch `slot7-plant-4112.patch`, env `MG_PLANT_MG4112`): today's comparison; the ac01 tests fail.

Neighbours: `core.workspace_selective_merge`, `core.r6_studio_branch_stock_`, `^test_studio_promotion$`,
`test_r6_ws_promote_merge`, the merge dialog tests.
