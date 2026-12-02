# Contract: collaborative journey

Journey `collaborative`, feature `MG-556`, launch Workspace. Steps: `open_composer`, `approvals_tab`, `select_plan`,
`approve_plan`, `run_policy_tab`, `choose_collaborative`, `suggest_milestones`, `apply_policy`, `mock_agent_milestone_1`
(MOCK), `approvals_tab_review`, `refresh`, `select_milestone_1`, `approve_milestone_1`, `mock_agent_milestone_2` (MOCK),
`quit`, `reopen`, `open_composer_again`, `approvals_tab_again`, `select_milestone_2`, `approve_milestone_2`.

Record test: `task_success_check.py .autonomy/evidence/MG-556/collaborative.json --record --require collaborative
--require-acceptance "collaborative:draft_persists=met;collaborative:main_protected=met"` -> `OK journeys=1 runs=3`.
