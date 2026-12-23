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

- `backlog.mg4112.locked_bars_merge_core`: two drafts, the lock made never, before or after them, a promotion, two different
  plans and a draft that changes a locked bar; once with a stored plan, once with the plan as text.
- `backlog.mg4112.locked_bars_merge_<mgl|mgproj>_<never|before|after>`: the same two merges with the real program.
- `backlog.mg4112.plan_apply_locked_bars`: a changed plan applied beside locked bars; one that changes them is refused.
- `research.r6_e06_dry_run` (preset with the label tier_extended): 7 of 7; this is where the fault showed.

Planted faults of the last three (`C:/GIT/MidiGenesis-tmp/spec-handover/mg4112-locked-bars-plants.patch`, env
`MG4112_PLANT`): `state_counts`, `carried_plan_ignored`, `lock_takes_plan_off`, `bars_no_lock`.

Planted fault (scratch `slot7-plant-4112.patch`, env `MG_PLANT_MG4112`): today's comparison; the ac01 tests fail.

Neighbours: `core.workspace_selective_merge`, `core.r6_studio_branch_stock_`, `^test_studio_promotion$`,
`test_r6_ws_promote_merge`, the merge dialog tests.
