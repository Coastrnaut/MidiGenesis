# Quickstart: MG-4053

Build (agent): `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=6 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build
--preset agent-ninja-release -j 5 --target mg_studio_tests mg_core_tests`

Run: `ctest --preset agent-ninja-release -R "^backlog\.mg4053\." --output-on-failure`

Expected:
- `backlog.mg4053.ac01_apply_detaches_plan`: after a kept candidate is applied the workbench says the plan is detached and
  the head version has no plan text; another edit stays detached; loading the plan again attaches it.
- `backlog.mg4053.ac02_undo_brings_plan_back`: Undo of the apply shows the plan as live and the version before.
- `backlog.mg4053.ac03_apply_rule_core`: the four ways give the same plan state and mirror as a studio edit; a stored old
  detached version with its mirror reads back unchanged.

Planted fault (scratch `slot7-plant-4053.patch`, env `MG_PLANT_MG4053`): applyManualEdit and changeFrom keep the mirror as
before; ac01 and ac03 fail.

Neighbours: `^test_workbench_workspace$`, `^test_candidate_flow_gui$`, `core.workspace_envelope`, `core.r6_studio_branch_stock_`
(its hash pins change, research R6), the reimport, section-lock, workspace service and song_plan_reports checks, and the
tests registered from tests/workspace and tests/workspace_qt (touched area).
