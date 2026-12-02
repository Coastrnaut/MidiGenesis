# Contract: professional journey

Journey id `professional`, feature `MG-554`, launch Workspace. Steps (ids stable for the report):
`edit_workspace`, `show_active_notes` (only when no pressable note is visible), `select_note_1`, `transpose_1`,
`next_track`, `show_track_notes` (only when needed), `select_note_2`, `transpose_2`, `open_composer`, `regions_tab`,
`region_bars`, `region_request`, `show_scope`, `save_request`, `open_workbench_tab`, `proposals_tab`, `generate`,
`select_proposal`/`compare`/`approve` (when generation is allowed), `candidate_comparison_panels` (gap, MG-511),
`export_midi`, `choose_folder`.

Implementation notes (convergence): `open_workbench_tab` is a menu step (View > Composer workbench) because the AI
composer's tab row scrolls and the Workbench tab is out of view after the Regions tab; the plan-detached case is
recognised from the song's plan state (`detached`), because the workbench disables Generate and sets no refusal code on
that path (finding F3 in docs/round3/evaluation/task-success.md).

Record test: `task_success_check.py .autonomy/evidence/MG-554/professional.json --record --require professional
--require-acceptance "professional:shared_revision=met;professional:no_inactive_track_change=met"` ->
`task_success_check: OK journeys=1 runs=3`.
