# Contract: guided journey

Journey `guided`, feature `MG-555`, launch Workspace. Steps: `open_composer`, `approvals_tab`, `select_plan`,
`approve_plan`, `mock_agent_candidates` (MOCK), `refresh`, `select_candidate_2`, `reject_candidate_2`, `quit`, `reopen`,
`open_composer_again`, `approvals_tab_again`, `select_candidate_1`, `approve_candidate_1`, `select_candidate_3`,
`approve_stale_candidate_3` (refused_expected), `reject_candidate_3`.

Record test: `task_success_check.py .autonomy/evidence/MG-555/guided.json --record --require guided --require-acceptance
"guided:main_only_when_authorized=met;guided:decisions_saved=met"` -> `task_success_check: OK journeys=1 runs=3`.
