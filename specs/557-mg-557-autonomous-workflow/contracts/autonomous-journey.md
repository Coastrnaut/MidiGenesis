# Contract: autonomous journey

Journey `autonomous`, feature `MG-557`, launch Workspace. Steps: `open_composer`, `run_policy_tab`, `choose_autonomous`,
`request_limit`, `apply_policy`, `run_controls_tab`, `start_run`, `mock_agent_run` (MOCK), `cancel_run`,
`confirm_cancel`, `mock_agent_after_cancel` (MOCK), `session_promote_control` (gap, MG-369), `merge_from_draft`,
`choose_draft`, `prepare_merge`, `commit_merge`.

Record test: `task_success_check.py .autonomy/evidence/MG-557/autonomous.json --record --require autonomous
--require-acceptance "autonomous:no_main_overwrite=met;autonomous:no_unapproved_provider_calls=met"` ->
`task_success_check: OK journeys=1 runs=3`.
